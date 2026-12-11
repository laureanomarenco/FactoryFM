#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# (FACTORY) FactoryFM's own tool.
# The UBOOT1.00 / LoaderV2 protocol as rescue/firmware/src/jieli_uboot.c has it (a fork of Leo Kuroshita's FM-1
# Transporter, MIT), itself ported from kagaimiq's jl-uboot-tool (MIT); the .fwsc parsing as rescue/builder.js
# (after Quixotic7's MvaveFM1Unbricker, MIT).
"""FM-1 in the chip's boot mode (WL80UBOOT), from a Windows computer over plain USB.

  py fm1_uboot.py lectura   [--paquete X.fwsc]                     READ-ONLY: chip, a full backup, a comparison
  py fm1_uboot.py escribir  --paquete X.fwsc --backup fm1_backup_...bin
  py fm1_uboot.py restaurar --backup fm1_backup_...bin             the backup's firmware area back

Run it in a PowerShell opened as administrator; the FM-1 in boot mode: OCT- + OCT+ held 5 s on a running FM-1 (the
screen goes black). Every action: finds the FM-1 among the computer's USB disks (only INQUIRY to the others; only one
whose product starts with "UBOOT" is used), uploads JieLi's wl82loader (24064 B, checked by its SHA-256) into the
chip's RAM, checks the chip key (0x980F) and the flash id (0x856014 / 0xB36014), and ends with RUN_APP.

lectura: reads the whole 1 MiB twice, compares, saves fm1_backup_<fecha>.bin (+ .sha256); with --paquete, how many
  sectors a write would change. Nothing is erased or written in the flash.
escribir: only the firmware area 0x4000..0x92FFF, as rescue/firmware/src/jieli_uboot.c (the boot head below 0x4000
  and the data from 0x93000 up are never written, whatever the files say). Before: the package must be a FM-1_9xx
  one with a flash.bin of exactly 0x93000, Felucca's loader in the package and a firmware area not blank; the backup must match its .sha256; the typed word ESCRIBIR;
  the FM-1's firmware area read now must equal the backup's (the same unit, as it was). Then only the sectors that
  differ, each erased, written, read back and compared (a command up to 6 tries, a sector up to 10), the first one (0x4000) last; then
  the whole area read again and compared with the package.
restaurar: the same, with the backup's own firmware area as the target (no check of the current contents).
Windows only (SCSI pass-through to the USB disk); Python 3.8+, standard library only.
"""
import argparse
import ctypes
import datetime
import hashlib
import os
import sys
import time

LOADER_LEN = 24064
LOADER_SHA256 = "d41da6126760c9d66660bcc0cac8d27d221806c5e369a8036921efe68dca5376"
LOADER_ADDR = 0x1C02000
LOADER_ARG = 0x0001
CHIP_KEY = 0x980F
FLASH_IDS = {0x856014: "Puya, los FM-1 de antes", 0xB36014: "el chip nuevo, los FM-1 con logo en el frente"}
FLASH_SIZE = 0x100000
FW_START, FW_END = 0x4000, 0x93000
SECTOR = 0x1000
IO = 512
READ_MAX = 4096

# ROM UBOOT1.00
CMD_WRITE_MEMORY, CMD_JUMP = 0xFB06, 0xFB08
# LoaderV2
CMD_READ_FLASH, CMD_READ_KEY, CMD_GET_ONLINE_DEVICE = 0xFD05, 0xFC09, 0xFC0A
CMD_ERASE_SECTOR, CMD_WRITE_FLASH = 0xFB01, 0xFB04
LOADER_MARK = b"FELUCCA-LOADER-1"
WRITTEN = [False]                                   # (set before the first erase: the messages on a failure)
CMD_GET_USB_BUFF_SIZE, CMD_RUN_APP = 0xFC14, 0xFC0C


def say(msg=""):
    print(msg, flush=True)


class Fail(Exception):
    pass


# ---------------------------------------------------------------- checksums ---

def crc16(data, crc=0):
    """CRC-16/XMODEM with a given init"""
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def crc_cipher(buf):
    """jl_crc_cipher, key 0xFFFFFFFF"""
    magic = bytes([0xC3, 0xCF, 0xC0, 0xE8, 0xCE, 0xD2, 0xB0, 0xAE, 0xC4, 0xE3, 0xA3, 0xAC, 0xD3, 0xF1, 0xC1, 0xD6])
    crc = crc16(b"\xff\xff", 0xFFFF)
    out = bytearray(buf)
    for i in range(len(out)):
        crc = crc16(magic[i % 16:i % 16 + 1], crc)
        out[i] ^= crc & 0xFF
    return bytes(out)


# ----------------------------------------------------- Windows SCSI pass-through ---

if sys.platform == "win32":
    from ctypes import wintypes

    class SPTD(ctypes.Structure):
        _fields_ = [("Length", wintypes.USHORT), ("ScsiStatus", ctypes.c_ubyte), ("PathId", ctypes.c_ubyte),
                    ("TargetId", ctypes.c_ubyte), ("Lun", ctypes.c_ubyte), ("CdbLength", ctypes.c_ubyte),
                    ("SenseInfoLength", ctypes.c_ubyte), ("DataIn", ctypes.c_ubyte),
                    ("DataTransferLength", wintypes.ULONG), ("TimeOutValue", wintypes.ULONG),
                    ("DataBuffer", ctypes.c_void_p), ("SenseInfoOffset", wintypes.ULONG),
                    ("Cdb", ctypes.c_ubyte * 16)]

    class SPTDWB(ctypes.Structure):
        _fields_ = [("sptd", SPTD), ("Filler", wintypes.ULONG), ("Sense", ctypes.c_ubyte * 32)]

    IOCTL_SCSI_PASS_THROUGH_DIRECT = 0x4D014
    k32 = ctypes.WinDLL("kernel32", use_last_error=True)
    k32.CreateFileW.restype = wintypes.HANDLE
    k32.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p,
                                wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
    k32.DeviceIoControl.restype = wintypes.BOOL
    k32.DeviceIoControl.argtypes = [wintypes.HANDLE, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD,
                                    ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
    k32.CloseHandle.argtypes = [wintypes.HANDLE]
    INVALID = wintypes.HANDLE(-1).value


class Disk:
    """one SCSI device opened for pass-through"""

    def __init__(self, path):
        self.path = path
        self.h = k32.CreateFileW(path, 0xC0000000, 3, None, 3, 0, None)   # R/W access, share R/W, OPEN_EXISTING
        if self.h in (INVALID, None):
            raise OSError(ctypes.get_last_error(), "open " + path)

    def close(self):
        if self.h not in (INVALID, None):
            k32.CloseHandle(self.h)
            self.h = None

    def scsi(self, cdb, data_out=None, data_in_len=0, timeout=5):
        """one command; returns the bytes read (data-in) or b''. Raises Fail on a transport / status error"""
        s = SPTDWB()
        s.sptd.Length = ctypes.sizeof(SPTD)
        s.sptd.CdbLength = len(cdb)
        s.sptd.SenseInfoLength = 32
        s.sptd.SenseInfoOffset = SPTDWB.Sense.offset
        s.sptd.TimeOutValue = timeout
        for i, b in enumerate(cdb):
            s.sptd.Cdb[i] = b
        if data_out is not None:
            buf = ctypes.create_string_buffer(bytes(data_out), len(data_out))
            s.sptd.DataIn, s.sptd.DataTransferLength = 0, len(data_out)
        elif data_in_len:
            buf = ctypes.create_string_buffer(data_in_len)
            s.sptd.DataIn, s.sptd.DataTransferLength = 1, data_in_len
        else:
            buf = None
            s.sptd.DataIn, s.sptd.DataTransferLength = 2, 0
        s.sptd.DataBuffer = ctypes.cast(buf, ctypes.c_void_p) if buf is not None else None
        got = wintypes.DWORD()
        ok = k32.DeviceIoControl(self.h, IOCTL_SCSI_PASS_THROUGH_DIRECT, ctypes.byref(s), ctypes.sizeof(s),
                                 ctypes.byref(s), ctypes.sizeof(s), ctypes.byref(got), None)
        if not ok:
            raise Fail(f"el comando {cdb[0]:02X}{cdb[1]:02X} no llegó (error de Windows {ctypes.get_last_error()})")
        if s.sptd.ScsiStatus != 0:
            raise Fail(f"el comando {cdb[0]:02X}{cdb[1]:02X} fue rechazado (estado {s.sptd.ScsiStatus}, "
                       f"sense {bytes(s.Sense[:18]).hex()})")
        if data_in_len:
            return buf.raw[:s.sptd.DataTransferLength]
        return b""


def inquiry(disk):
    d = disk.scsi(bytes([0x12, 0, 0, 0, 36, 0]), data_in_len=36)
    if len(d) < 36:
        return None
    return (d[8:16].decode("ascii", "replace").strip(), d[16:32].decode("ascii", "replace").strip(),
            d[32:36].decode("ascii", "replace").strip())


def find_fm1(wait_s):
    """the single device whose INQUIRY product starts with UBOOT. Only INQUIRY is sent to the others"""
    paths = [rf"\\.\PhysicalDrive{i}" for i in range(32)] + [rf"\\.\HardDiskVolume{i}" for i in range(1, 64)] + \
            [rf"\\.\CdRom{i}" for i in range(8)]
    t0, shown, denied = time.time(), set(), 0
    while True:
        found = []
        for p in paths:
            try:
                d = Disk(p)
            except OSError as e:
                if e.errno == 5:
                    denied += 1
                continue
            try:
                q = inquiry(d)
                if q and p not in shown:
                    shown.add(p)
                    say(f"   visto: {p}: {q[0]} {q[1]} {q[2]}")
                if q and q[1].upper().startswith("UBOOT"):
                    found.append((p, q))
            except Fail:
                pass
            finally:
                d.close()
        # (Windows shows one device as a disk and as a volume too: the disk is the one, a volume only without it)
        disks = [f for f in found if "PhysicalDrive" in f[0]]
        if disks:
            found = disks
        if len(found) == 1:
            return found[0]
        if len(found) > 1:
            raise Fail("hay más de un dispositivo en modo boot conectado: dejá solo el FM-1")
        if denied and not shown:
            raise Fail("Windows no deja abrir los discos: abrí PowerShell como ADMINISTRADOR y repetí")
        if time.time() - t0 > wait_s:
            raise Fail("no encontré el FM-1 en modo boot (WL80UBOOT). Con el FM-1 prendido, mantené OCT- + OCT+ "
                       "5 segundos (la pantalla queda negra), esperá unos segundos y repetí")
        denied = 0
        time.sleep(1)


# ---------------------------------------------------------------- protocol ---

def cdb(cmd, args=b""):
    c = cmd.to_bytes(2, "big") + bytes(args)
    return c + b"\xff" * (16 - len(c))


class Uboot:
    def __init__(self, disk):
        self.d = disk
        self.chunk = IO
        self.retries = 0
        self.max_chunk = READ_MAX

    def exec(self, cmd, args=b""):
        r = self.d.scsi(cdb(cmd, args), data_in_len=16)
        if len(r) < 2 or int.from_bytes(r[:2], "big") != cmd:
            raise Fail(f"el comando {cmd:04X} respondió otra cosa ({r.hex()})")
        return r

    def start_loader(self, blob):
        """the loader into RAM (it is shipped ciphered: sent as it is), then jump to it"""
        for off in range(0, len(blob), IO):
            part = blob[off:off + IO]
            args = (LOADER_ADDR + off).to_bytes(4, "big") + len(part).to_bytes(2, "big") + b"\x00" + \
                crc16(part).to_bytes(2, "little")
            self.d.scsi(cdb(CMD_WRITE_MEMORY, args), data_out=part)
        self.exec(CMD_JUMP, LOADER_ADDR.to_bytes(4, "big") + LOADER_ARG.to_bytes(2, "big"))
        time.sleep(0.2)
        try:
            r = self.exec(CMD_GET_USB_BUFF_SIZE)
            size = int.from_bytes(r[2:6], "big")
            c = min(size, READ_MAX)
            c -= c % IO
            if c >= IO:
                self.chunk = min(c, self.max_chunk)
        except Fail:
            pass

    def info(self):
        r = self.exec(CMD_READ_KEY, (0x00AC6900).to_bytes(4, "big"))
        k = crc_cipher(bytes([r[2 + 5], r[2 + 4]]))
        key = k[0] | k[1] << 8
        r = self.exec(CMD_GET_ONLINE_DEVICE)
        p = r[2:]
        return key, p[0], int.from_bytes(p[2:6], "little")

    def read(self, addr, n):
        d = self.d.scsi(cdb(CMD_READ_FLASH, addr.to_bytes(4, "big") + n.to_bytes(2, "big")), data_in_len=n)
        if len(d) != n:
            raise Fail(f"lectura en {addr:06X}: llegaron {len(d)} de {n} bytes")
        return d

    def read_retry(self, addr, n):
        """a read is harmless: on a failure, wait, try again; after two failures in a row, smaller reads"""
        last = None
        for t in range(6):
            try:
                if t >= 2 and n > IO:                   # (the same bytes, 512 at a time)
                    return b"".join(self.read(addr + o, IO) for o in range(0, n, IO))
                return self.read(addr, n)
            except Fail as e:
                last = e
                self.retries += 1
                print(f"\n   (reintento {t + 1} en {addr:06X}: {e})", flush=True)
                time.sleep(0.3 * (t + 1))
        raise Fail(f"la lectura en {addr:06X} falló 6 veces seguidas: {last}")

    def dump(self, label):
        out = bytearray()
        for a in range(0, FLASH_SIZE, self.chunk):
            out += self.read_retry(a, self.chunk)
            if a % 0x20000 == 0:
                print(f"\r   {label}: {a * 100 // FLASH_SIZE:3d} %", end="", flush=True)
        print(f"\r   {label}: 100 %", flush=True)
        return bytes(out)

    def read_area(self, label, lo=FW_START, hi=FW_END):
        out = bytearray()
        for a in range(lo, hi, self.chunk):
            out += self.read_retry(a, min(self.chunk, hi - a))
        say(f"   {label}: leída")
        return bytes(out)

    def cmd_retry(self, cdb_, data_out=None, data_in_len=0, what=""):
        """an erase or a write of the same bytes can be sent again: on a transport failure, up to 6 times"""
        last = None
        for t in range(6):
            try:
                return self.d.scsi(cdb_, data_out=data_out, data_in_len=data_in_len, timeout=10)
            except Fail as e:
                last = e
                self.retries += 1
                print(f"\n   (reintento {t + 1}, {what}: {e})", flush=True)
                time.sleep(0.3 * (t + 1))
        raise Fail(f"{what}: falló 6 veces seguidas: {last}")

    def write_sector(self, addr, data):
        """erase, write 512 B at a time, read back, compare; up to 10 tries. Only inside [FW_START, FW_END)"""
        if addr < FW_START or addr >= FW_END or addr % SECTOR or len(data) != SECTOR:
            raise Fail(f"escritura en {addr:06X} rechazada (solo sectores de 0x4000..0x92FFF)")
        for t in range(10):
            WRITTEN[0] = True
            self.cmd_retry(cdb(CMD_ERASE_SECTOR, addr.to_bytes(4, "big")), data_in_len=16, what=f"borrar {addr:06X}")
            for o in range(0, SECTOR, IO):
                part = data[o:o + IO]
                args = (addr + o).to_bytes(4, "big") + IO.to_bytes(2, "big") + b"\x00" + \
                    crc16(part).to_bytes(2, "little")
                self.cmd_retry(cdb(CMD_WRITE_FLASH, args), data_out=part, what=f"escribir {addr + o:06X}")
            if self.read_retry(addr, SECTOR) == data:
                return t
            self.retries += 1
            print(f"\n   (sector {addr:06X}: lo leído no coincide con lo escrito, intento {t + 1}; de nuevo)", flush=True)
            time.sleep(0.3)
        raise Fail(f"el sector {addr:06X} no quedó bien después de 10 intentos")

    def run_app(self):
        try:
            self.exec(CMD_RUN_APP, (1).to_bytes(4, "big"))
        except Fail:
            pass                                    # (the chip may reset before it answers)


# --------------------------------------------------------------- the package ---

def jl_enc(buf):
    out, k = bytearray(buf), 0xFFFF
    for i in range(len(out)):
        out[i] ^= k & 0xFF
        k = ((k << 1) ^ (0x1021 if k & 0x8000 else 0)) & 0xFFFF
    return bytes(out)


def parse_fwsc(data):
    """.fwsc -> (identity, flash.bin): rescue/builder.js parseFwsc"""
    blk, nmark = 0x2F, 20
    stride = blk + 1
    if len(data) < stride * nmark:
        raise Fail("el paquete es demasiado corto")
    img, ident = bytearray(), ""
    for i in range(nmark):
        img += data[i * stride:i * stride + blk]
        m = data[i * stride + blk]
        if m != 0x7D:
            ident += chr((m - i - 1) & 0xFF)
    img += data[stride * nmark:]
    hdr = jl_enc(img[:0x40])
    if crc16(hdr[2:0x40]) != int.from_bytes(hdr[0:2], "little"):
        raise Fail("no es un paquete .fwsc del FM-1 (CRC de la cabecera)")
    n = int.from_bytes(hdr[8:10], "little")
    if not 0 < n <= 11 or crc16(img[0x40:0x40 + n * 0x50]) != int.from_bytes(hdr[2:4], "little"):
        raise Fail("paquete dañado (lista de entradas)")
    fl = None
    for i in range(n):
        e = jl_enc(img[0x40 + i * 0x50:0x90 + i * 0x50])
        if int.from_bytes(e[0:2], "little") == 0:
            fl = (int.from_bytes(e[8:12], "little"), int.from_bytes(e[12:16], "little"))
    if not fl or fl[0] + fl[1] > len(img) or fl[1] < FW_END:
        raise Fail("el paquete no trae un flash.bin completo")
    return ident, bytes(img[fl[0]:fl[0] + fl[1]])


# -------------------------------------------------------------------- main ---

def load_backup(path):
    img = open(path, "rb").read()
    if len(img) != FLASH_SIZE:
        raise Fail(f"{path} no mide 1 MiB: no es una copia de fm1_uboot.py")
    try:
        want = open(path + ".sha256").read().split()[0]
    except OSError:
        raise Fail(f"falta {path}.sha256 junto a la copia")
    if hashlib.sha256(img).hexdigest() != want:
        raise Fail(f"{path} no coincide con su .sha256: la copia está dañada")
    return img


def connect(a, blob):
    say("1) Buscando el FM-1 en modo boot (WL80UBOOT)...")
    path, q = find_fm1(a.esperar)
    say(f"   FM-1 encontrado: {path} ({q[0]} {q[1]} {q[2]})")
    d = Disk(path)
    u = Uboot(d)
    u.max_chunk = a.bloque
    say("2) Cargando el programa del chip en su RAM...")
    u.start_loader(blob)
    say(f"   listo (lee de a {u.chunk} bytes)")
    say("3) Datos del chip:")
    key, dev, fid = u.info()
    say(f"   clave del chip: 0x{key:04X} " + ("(la del FM-1: bien)" if key == CHIP_KEY else "(¡NO es la del FM-1!)"))
    say(f"   chip de memoria: 0x{fid:06X} " + (f"({FLASH_IDS[fid]})" if fid in FLASH_IDS else "(desconocido)"))
    if key != CHIP_KEY or fid not in FLASH_IDS:
        d.close()
        raise Fail("el chip no es el esperado: no sigo")
    return d, u


def do_read(a, blob, pkg):
    d, u = connect(a, blob)
    try:
        say("4) Leyendo toda la memoria (1 MiB) dos veces...")
        t = time.time()
        r1 = u.dump("lectura 1")
        r2 = u.dump("lectura 2")
        if r1 != r2:
            bad = sum(r1[i:i + SECTOR] != r2[i:i + SECTOR] for i in range(0, FLASH_SIZE, SECTOR))
            raise Fail(f"las dos lecturas no coinciden ({bad} sectores distintos): la conexión no es confiable. "
                       "Probá otro cable o puerto USB")
        stamp = datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
        out = os.path.join(a.salida, f"fm1_backup_{stamp}.bin")
        open(out, "wb").write(r1)
        sha = hashlib.sha256(r1).hexdigest()
        open(out + ".sha256", "w").write(f"{sha}  {os.path.basename(out)}\n")
        say(f"   las dos lecturas coinciden ({time.time() - t:.0f} s, {u.retries} reintentos). Copia guardada: {out}")
        say(f"   sha256 {sha}")
        if pkg:
            ident, flash = pkg
            diff = [x for x in range(FW_START, FW_END, SECTOR) if r1[x:x + SECTOR] != flash[x:x + SECTOR]]
            say(f"5) Comparado con {ident or 'el paquete'}: una escritura cambiaría {len(diff)} de "
                f"{(FW_END - FW_START) // SECTOR} sectores de la zona del programa (0x4000..0x92FFF)")
            head_same = r1[:FW_START] == flash[:FW_START]
            say("   cabecera de arranque (0x0000..0x3FFF, nunca se escribe): " +
                ("igual a la del paquete" if head_same else "distinta a la del paquete (normal: es la de fábrica)"))
        say("6) Saliendo del modo boot: el FM-1 vuelve a arrancar su firmware...")
        u.run_app()
    finally:
        d.close()
    say("\nPRUEBA DE LECTURA TERMINADA. No se escribió nada en la memoria del FM-1.")
    say("Si la pantalla sigue negra, apagalo y prendelo.")


def do_write(a, blob, target, label, current):
    """target: the firmware area to leave (FW_END - FW_START bytes); current: what it must be now, or None"""
    diff = [x for x in range(FW_START, FW_END, SECTOR)
            if current is None or current[x - FW_START:x - FW_START + SECTOR] != target[x - FW_START:x - FW_START + SECTOR]]
    say(f"\nSe va a escribir: {label}")
    say(f"Sectores a escribir: {len(diff)} de {(FW_END - FW_START) // SECTOR} (zona del programa 0x4000..0x92FFF).")
    say("No se tocan la cabecera de arranque (0x0000..0x3FFF) ni tus datos (0x93000 en adelante).")
    say("Durante la escritura: NO desconectes el cable, NO apagues el FM-1, NO cierres esta ventana.")
    if not diff:
        say("No hay nada que escribir.")
        return
    if input('Para seguir escribí ESCRIBIR (en mayúsculas) y Enter: ').strip() != "ESCRIBIR":
        raise Fail("cancelado por vos")
    d, u = connect(a, blob)
    try:
        if current is not None:
            say("4) Comprobando que el FM-1 tenga lo mismo que la copia...")
            now = u.read_area("zona del programa")
            if now != current:
                bad = sum(now[i:i + SECTOR] != current[i:i + SECTOR] for i in range(0, len(now), SECTOR))
                raise Fail(f"el FM-1 no tiene lo mismo que la copia ({bad} sectores distintos): hacé una 'lectura' "
                           "nueva y usá esa copia")
            say("   igual a la copia: sigo")
        order = [x for x in diff if x != FW_START] + ([FW_START] if FW_START in diff else [])
        say(f"5) Escribiendo {len(order)} sectores (cada uno se verifica)...")
        t = time.time()
        for n, x in enumerate(order, 1):
            u.write_sector(x, target[x - FW_START:x - FW_START + SECTOR])
            print(f"\r   {n}/{len(order)} sectores", end="", flush=True)
        say(f"\r   {len(order)}/{len(order)} sectores escritos y verificados ({time.time() - t:.0f} s, "
            f"{u.retries} reintentos)")
        say("6) Verificación final: leyendo toda la zona del programa...")
        for rnd in range(3):
            now = u.read_area("zona del programa")
            bad = [x for x in range(FW_START, FW_END, SECTOR)
                   if now[x - FW_START:x - FW_START + SECTOR] != target[x - FW_START:x - FW_START + SECTOR]]
            if not bad:
                break
            say(f"   {len(bad)} sectores no coinciden: los escribo de nuevo")
            for x in bad:
                u.write_sector(x, target[x - FW_START:x - FW_START + SECTOR])
        else:
            raise Fail("la verificación final no dio igual después de 3 rondas")
        say("   toda la zona del programa es igual a lo que se quería escribir")
        say("7) Saliendo del modo boot: el FM-1 arranca su firmware nuevo...")
        u.run_app()
    finally:
        d.close()
    say("\nESCRITURA TERMINADA Y VERIFICADA. Si la pantalla sigue negra, apagalo y prendelo.")


def main():
    ap = argparse.ArgumentParser(description="FM-1 en modo boot (Windows, PowerShell como administrador)")
    ap.add_argument("accion", choices=["lectura", "escribir", "restaurar"])
    here = os.path.dirname(os.path.abspath(__file__))
    ap.add_argument("--loader", default=os.path.join(here, "wl82loader.bin"))
    ap.add_argument("--paquete", default=None, help="el .fwsc (lectura: para comparar; escribir: el que se escribe)")
    ap.add_argument("--backup", default=None, help="una copia hecha con 'lectura' (escribir, restaurar)")
    ap.add_argument("--salida", default=here)
    ap.add_argument("--bloque", type=int, default=READ_MAX, choices=[512, 1024, 2048, 4096],
                    help="bytes por lectura (más chico: más lento, más tolerante)")
    ap.add_argument("--esperar", type=int, default=60, help="segundos esperando el FM-1 en modo boot")
    a = ap.parse_args()
    if sys.platform != "win32":
        raise Fail("esta herramienta corre en Windows (WSL no ve el USB del FM-1)")

    blob = open(a.loader, "rb").read()
    if len(blob) != LOADER_LEN or hashlib.sha256(blob).hexdigest() != LOADER_SHA256:
        raise Fail(f"{a.loader} no es el wl82loader esperado (24064 bytes, sha256 {LOADER_SHA256[:16]}...)")
    pkg = None
    if a.paquete:
        raw = open(a.paquete, "rb").read()
        ident, flash = parse_fwsc(raw)
        pkg = (ident, flash)
        say(f"Paquete: {a.paquete}: identidad {ident or '?'}, flash.bin {len(flash)} bytes")

    if a.accion == "lectura":
        return do_read(a, blob, pkg)
    if not a.backup:
        raise Fail("falta --backup: la copia hecha con 'lectura'")
    bk = load_backup(a.backup)
    if a.accion == "restaurar":
        return do_write(a, blob, bk[FW_START:FW_END], f"la zona del programa de la copia {a.backup}", None)
    if not pkg:
        raise Fail("falta --paquete: el .fwsc a escribir")
    ident, flash = pkg
    if len(ident) != 8 or not ident.startswith("FM-1_9") or not ident[6:].isdigit():
        raise Fail(f"el paquete no es de la familia Felucca / JIANT / FACTORY (identidad {ident or '?'})")
    if len(flash) != FW_END:                        # (the checks of rescue/builder.js checkPackage)
        raise Fail("el paquete no tiene la forma esperada (flash.bin de 0x93000)")
    if LOADER_MARK not in raw:
        raise Fail("el paquete no lleva el cargador de Felucca: no lo hicieron las herramientas de JIANT / FACTORY")
    if all(b in (0, 0xFF) for b in flash[FW_START:FW_END]):
        raise Fail("la zona del programa del paquete está vacía")
    do_write(a, blob, flash[FW_START:FW_END], f"{a.paquete} ({ident})", bk[FW_START:FW_END])


if __name__ == "__main__":
    try:
        main()
    except (Fail, KeyboardInterrupt) as e:
        say(f"\nERROR: {e}" if isinstance(e, Fail) else "\nCancelado.")
        if WRITTEN[0]:
            say("ATENCIÓN: la escritura había empezado y no terminó. NO apagues el FM-1 ni lo desconectes:")
            say("copiá todo este texto y pasáselo a Claude. Si el FM-1 se apagó o reinició, su firmware puede no")
            say("arrancar; en ese caso se recupera con la copia (restaurar) o con la placa RP2040.")
        else:
            say("No se escribió nada en la memoria del FM-1. Si la pantalla quedó negra, apagalo y prendelo.")
        sys.exit(1)
