<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Los 127 lugares de parámetros de cada pista

Cada pista del FM-1 guarda **127 números** (`P_COUNT`, en `firmware/src/core.h`). Proyectos, presets de usuario, la
automatización y el editor web usan el **número de lugar**: por eso no se puede agregar uno más sin cambiar el formato de
los proyectos (los guardados no abrirían igual en firmwares viejos, y al revés).

Cómo leer la tabla:
- **Qué es en el FM-1**: lo que hace ese lugar hoy en YELL.
- **Página**: dónde se ve (sección > página). Las páginas OP1..OP4 ENV y OP LEVEL son del motor DIGITAL, que ya no
  está en el FM-1 (`FELUCCA_FM4 0`); las páginas SAMPLES, PITCH, TRAVEL, TRIG, REC y SOURCE son de la versión para
  computadora (`FELUCCA_HOST_POWER`), no del FM-1.
- **Otros nombres**: los alias del código. Del 61 al 80 eran los 20 valores del motor DIGITAL (retirado); JIANT y
  YELL (antes FACTORY) los fueron reusando, por eso uno tiene varios nombres según el motor o la página.

**Libres hoy en el FM-1:** ninguno. Los dos últimos que quedaban (72 y 80) son ahora el compresor (1.4.0).
**Candidatos si hace falta otro** (con cuidado, cada uno tiene su trampa):
- **83–89** (niveles de DRUM-X): libres en las pistas que **no** son DRUM-X, pero solo para cosas que no tengan sentido en
  la batería. El **90** ya es el envío al DLY2 (1.6.0).
- **8** (ENV LOOP) y **45–48** (AUTO PAN): ya se reusaron una vez; no están libres.
- Ampliar `P_COUNT` (cambio de formato de proyecto): la única forma de sumar algo para todas las pistas.

| # | Nombre interno | Qué es en el FM-1 | Página | Otros nombres en el código |
|---|---|---|---|---|
| 0 | `P_LEVEL` | LEVEL de la pista (volumen) |  |  |
| 1 | `P_ATK` | ENV: ataque | ENV > ENV |  |
| 2 | `P_DEC` | ENV: decaimiento | ENV > ENV |  |
| 3 | `P_SUS` | ENV: sostenido | ENV > ENV |  |
| 4 | `P_REL` | ENV: liberación | ENV > ENV |  |
| 5 | `P_ED_FLT` | ENV → FILTRO | ENV > ENV DEST |  |
| 6 | `P_ED_PIT` | ENV → TONO | ENV > ENV DEST |  |
| 7 | `P_ED_SHP` | ENV → FORMA | ENV > ENV DEST |  |
| 8 | `P_ED_FX` | ENV LOOP (antes ENV → FX) | ENV > ENV DEST; ENV > STAGE | P_ELOOP |
| 9 | `P_LRATE` | LFO: velocidad | LFO > LFO |  |
| 10 | `P_LWAVE` | LFO: onda | LFO > LFO |  |
| 11 | `P_LPHASE` | LFO: fase (LFO 2) |  |  |
| 12 | `P_LFADE` | LFO: fade | LFO > LFO |  |
| 13 | `P_LD_PIT` | LFO → TONO | LFO > LFO DEST |  |
| 14 | `P_LD_FLT` | LFO → FILTRO | LFO > LFO DEST |  |
| 15 | `P_LD_SHP` | LFO → FORMA | LFO > LFO DEST |  |
| 16 | `P_LD_AMP` | LFO → VOLUMEN | LFO > LFO DEST |  |
| 17 | `P_AMODE` | ARP: modo | ARP > ARP |  |
| 18 | `P_ARATE` | ARP: velocidad | ARP > ARP |  |
| 19 | `P_AOCT` | ARP: octavas | ARP > ARP |  |
| 20 | `P_AGATE` | ARP: gate | ARP > ARP |  |
| 21 | `P_ASWING` | ARP: swing | ARP > ARP 2 |  |
| 22 | `P_APROB` | ARP: probabilidad | ARP > ARP 2 |  |
| 23 | `P_AHOLD` | ARP: hold | ARP > ARP 2 |  |
| 24 | `P_AORDER` | ARP: orden | ARP > ARP 2 |  |
| 25 | `P_ROOT` | ESCALA: tónica | SCL > SCL |  |
| 26 | `P_SCALE` | ESCALA: tipo | SCL > SCL |  |
| 27 | `P_QUANT` | ESCALA: cuantizado | SCL > SCL |  |
| 28 | `P_TRANS` | transposición |  |  |
| 29 | `P_SLEN` | SEQ: largo | SEQ > PATTERN |  |
| 30 | `P_SDIV` | SEQ: división | SEQ > PATTERN |  |
| 31 | `P_SSWING` | SEQ: swing | SEQ > PATTERN |  |
| 32 | `P_SGATE` | SEQ: gate | SEQ > PATTERN |  |
| 33 | `P_DIST` | DIST (cantidad, y envío) | EDIT > FILTER; FX > DIST; FX > FX; TRK > SENDS |  |
| 34 | `P_CHOR` | envío a CHORUS | FX > FX; TRK > SENDS |  |
| 35 | `P_DLY` | envío a DELAY | FX > FX; TRK > SENDS |  |
| 36 | `P_REV` | envío a REVERB | FX > FX; TRK > SENDS |  |
| 37 | `P_VOICE` | VOICE: modo (poly, mono, legato) | EDIT > VOICE |  |
| 38 | `P_GLIDE` | GLIDE | EDIT > VOICE |  |
| 39 | `P_PAN` | PAN |  |  |
| 40 | `P_MUTE` | MUTE |  |  |
| 41 | `P_GLMODE` | GLIDE: modo | EDIT > VOICE |  |
| 42 | `P_PRIO` | VOICE: prioridad | EDIT > VOICE |  |
| 43 | `P_ALLOC` | VOICE: asignación | EDIT > VOICE 2 |  |
| 44 | `P_DETUNE` | DETUNE | EDIT > VOICE 2 |  |
| 45 | `P_SLCR` | AUTO PAN: profundidad (era SLICER) | FX > AUTO PAN | P_APDEP |
| 46 | `P_SLPAT` | AUTO PAN: velocidad | FX > AUTO PAN | P_APRATE |
| 47 | `P_SLRATE` | AUTO PAN: onda | FX > AUTO PAN | P_APWAVE |
| 48 | `P_SLDEPTH` | AUTO PAN: sync | FX > AUTO PAN | P_APSYNC |
| 49 | `P_M1SRC` | MOD 1: fuente | LFO > MOD |  |
| 50 | `P_M1DST` | MOD 1: destino | LFO > MOD |  |
| 51 | `P_M1AMT` | MOD 1: cantidad | LFO > MOD |  |
| 52 | `P_M2SRC` | MOD 2: fuente |  |  |
| 53 | `P_M2DST` | MOD 2: destino |  |  |
| 54 | `P_M2AMT` | MOD 2: cantidad |  |  |
| 55 | `P_M3SRC` | MOD 3: fuente |  |  |
| 56 | `P_M3DST` | MOD 3: destino |  |  |
| 57 | `P_M3AMT` | MOD 3: cantidad |  |  |
| 58 | `P_M4SRC` | MOD 4: fuente |  |  |
| 59 | `P_M4DST` | MOD 4: destino |  |  |
| 60 | `P_M4AMT` | MOD 4: cantidad |  |  |
| 61 | `P_FM1_ATK` | (DIGITAL OP1 ATK) LOFI RTRG · VOICE idioma de las palabras | EDIT > OP1 ENV; EDIT > RETRIG; EDIT > SAMPLES; EDIT > WORDS | P_DXSMORPH (drum_smp.c), P_LRTRG , P_VLANG |
| 62 | `P_FM1_DEC` | (OP1 DEC) SEQ > CHANCE | EDIT > OP1 ENV; SEQ > TRACK | P_TCHAN |
| 63 | `P_FM1_SUS` | (OP1 SUS) HUMAN velocidad | EDIT > OP1 ENV; SEQ > TRACK | P_HVEL |
| 64 | `P_FM1_REL` | (OP1 REL) MUTATE sonido | EDIT > OP1 ENV; SEQ > MUTATE | P_MSND |
| 65 | `P_FM1_LEVEL` | (OP1 LEVEL) HUMAN tiempo | EDIT > OP LEVEL | P_HTIM |
| 66 | `P_FM2_ATK` | (OP2 ATK) MUTATE patrón | EDIT > OP2 ENV; SEQ > MUTATE | P_MPAT |
| 67 | `P_FM2_DEC` | (OP2 DEC) MUTATE cantidad | EDIT > OP2 ENV; SEQ > MUTATE | P_MAMT |
| 68 | `P_FM2_SUS` | (OP2 SUS) HUMAN gate | EDIT > OP2 ENV | P_HGAT |
| 69 | `P_FM2_REL` | (OP2 REL) MUTATE modo | EDIT > OP2 ENV; SEQ > MUTATE | P_MMODE |
| 70 | `P_FM2_LEVEL` | (OP2 LEVEL) REC Q | EDIT > OP LEVEL; SEQ > TRACK | P_HRQ |
| 71 | `P_FM3_ATK` | (OP3 ATK) MORPH | EDIT > MORPH; EDIT > OP3 ENV | P_MORPH |
| 72 | `P_FM3_DEC` | (OP3 DEC) **FX > COMPRESS: SPEED** (1.4.0) | EDIT > OP3 ENV; EDIT > PITCH; EDIT > SAMPLES; FX > COMPRESS | P_CSPD , P_DXSBLEND (drum_smp.c), P_GXQUANT (eng_grain.c) |
| 73 | `P_FM3_SUS` | (OP3 SUS) DRIFT | EDIT > MORPH; EDIT > OP3 ENV | P_DRIFT |
| 74 | `P_FM3_REL` | (OP3 REL) DRUM-X IMAGE · VOICE letra | EDIT > OP3 ENV; EDIT > STEREO; EDIT > WORDS | P_DXIMG , P_VLYR |
| 75 | `P_FM3_LEVEL` | (OP3 LEVEL) WHEEL DUST | EDIT > OP LEVEL; EDIT > ROTOR; EDIT > SAMPLES 2 | P_DXSLEVEL (drum_smp.c), P_WDUST |
| 76 | `P_FM4_ATK` | (OP4 ATK) CHORD: tipo | EDIT > OP4 ENV; SCL > CHORD | P_CHRD |
| 77 | `P_FM4_DEC` | (OP4 DEC) CHORD: voicing | EDIT > OP4 ENV; SCL > CHORD | P_CVOI |
| 78 | `P_FM4_SUS` | (OP4 SUS) WHEEL profundidad del rotor | EDIT > OP4 ENV; EDIT > PITCH; EDIT > ROTOR; EDIT > SAMPLES | P_DXSMAP (drum_smp.c), P_GXDAMP (eng_grain.c), P_WRDEP |
| 79 | `P_FM4_REL` | (OP4 REL) CHORD: strum | EDIT > OP4 ENV; SCL > CHORD | P_CSTR |
| 80 | `P_FM4_LEVEL` | (OP4 LEVEL) **FX > COMPRESS: COMP** (1.4.0) | EDIT > OP LEVEL; EDIT > SAMPLES; FX > COMPRESS | P_COMP , P_DXSSLOT (drum_smp.c) |
| 81 | `P_SOFS` | SEQ: corrimiento de pasos (ROTATE) |  |  |
| 82 | `P_POFS` | SEQ: corrimiento de tono | SEQ > TRACK |  |
| 83 | `P_LN0` | DRUM-X: nivel KICK | EDIT > LEVELS; EDIT > TRAVEL; EDIT > TRIG | P_GXTRAV (eng_grain.c), P_SXTRIG (eng_sample.c) |
| 84 | `P_LN1` | DRUM-X: nivel SNARE | EDIT > LEVELS; EDIT > TRAVEL; EDIT > TRIG | P_GXREG (eng_grain.c), P_SXAMT (eng_sample.c) |
| 85 | `P_LN2` | DRUM-X: nivel CLAP | EDIT > LEVELS; EDIT > TRAVEL; EDIT > TRIG | P_GXFB (eng_grain.c), P_SXRATE (eng_sample.c) |
| 86 | `P_LN3` | DRUM-X: nivel HAT C | EDIT > LEVELS; EDIT > TRAVEL; EDIT > TRIG | P_GXSHIM (eng_grain.c), P_SXSLC (eng_sample.c) |
| 87 | `P_LN4` | DRUM-X: nivel HAT O | EDIT > LEVELS 2; EDIT > REC; EDIT > SOURCE | P_GXWIN (eng_grain.c), P_SXREC (eng_sample.c) |
| 88 | `P_LN5` | DRUM-X: nivel TOM | EDIT > LEVELS 2; EDIT > REC; EDIT > SOURCE | P_GXWIDTH (eng_grain.c), P_SXWOW (eng_sample.c) |
| 89 | `P_LN6` | DRUM-X: nivel RIM | EDIT > LEVELS 2; EDIT > REC; EDIT > SOURCE | P_GXSRC (eng_grain.c), P_SXSTOP (eng_sample.c) |
| 90 | `P_LN7` | DRUM-X: nivel BELL. **Las demás pistas (1.6.0): envío al DLY2**, guardado al revés (127 = sin envío) | EDIT > LEVELS 2; FX > SENDS y GLO > SENDS (KNOB 1); EDIT > REC; EDIT > SOURCE | P_DLY2 (core.h), P_GXREC (eng_grain.c), P_SXDEC (eng_sample.c) |
| 91 | `P_DTYPE` | DIST: tipo | FX > DIST |  |
| 92 | `P_DTONE` | DIST: tono | FX > DIST |  |
| 93 | `P_MSLEN` | MSEQ: largo | LFO > MSEQ |  |
| 94 | `P_MSDIV` | MSEQ: división | LFO > MSEQ 2 |  |
| 95 | `P_MSSLW` | MSEQ: slew | LFO > MSEQ |  |
| 96 | `P_MS0` | MSEQ: nivel del paso 1 | LFO > MSEQ |  |
| 97 | `P_MS0+1` | MSEQ: nivel del paso 2 |  |  |
| 98 | `P_MS0+2` | MSEQ: nivel del paso 3 |  |  |
| 99 | `P_MS0+3` | MSEQ: nivel del paso 4 |  |  |
| 100 | `P_MS0+4` | MSEQ: nivel del paso 5 |  |  |
| 101 | `P_MS0+5` | MSEQ: nivel del paso 6 |  |  |
| 102 | `P_MS0+6` | MSEQ: nivel del paso 7 |  |  |
| 103 | `P_MS0+7` | MSEQ: nivel del paso 8 |  |  |
| 104 | `P_MS0+8` | MSEQ: nivel del paso 9 |  |  |
| 105 | `P_MS0+9` | MSEQ: nivel del paso 10 |  |  |
| 106 | `P_MS0+10` | MSEQ: nivel del paso 11 |  |  |
| 107 | `P_MS0+11` | MSEQ: nivel del paso 12 |  |  |
| 108 | `P_MS0+12` | MSEQ: nivel del paso 13 |  |  |
| 109 | `P_MS0+13` | MSEQ: nivel del paso 14 |  |  |
| 110 | `P_MS0+14` | MSEQ: nivel del paso 15 |  |  |
| 111 | `P_MS15` | MSEQ: nivel del paso 16 |  |  |
| 112 | `P_FTYPE` | FILTER: tipo (OFF, BP, COMB) | EDIT > FILTER |  |
| 113 | `P_FCUT` | LP: corte | EDIT > HP+LP |  |
| 114 | `P_FRES` | LP: resonancia | EDIT > HP+LP |  |
| 115 | `P_HCUT` | HP: corte | EDIT > HP+LP |  |
| 116 | `P_HRES` | HP: resonancia | EDIT > HP+LP |  |
| 117 | `P_BCUT` | BP/COMB: corte | EDIT > FILTER |  |
| 118 | `P_BRES` | BP/COMB: resonancia | EDIT > FILTER |  |
| 119 | `P_E0` | E1: parámetro 1 propio del motor (EDIT 1 / EDIT 2) | EDIT > WORDS |  |
| 120 | `P_E1` | E2: parámetro 2 propio del motor (EDIT 1 / EDIT 2) |  |  |
| 121 | `P_E2` | E3: parámetro 3 propio del motor (EDIT 1 / EDIT 2) |  |  |
| 122 | `P_E3` | E4: parámetro 4 propio del motor (EDIT 1 / EDIT 2) |  |  |
| 123 | `P_E4` | E5: parámetro 5 propio del motor (EDIT 1 / EDIT 2) | EDIT > HP+LP |  |
| 124 | `P_E5` | E6: parámetro 6 propio del motor (EDIT 1 / EDIT 2) | EDIT > HP+LP |  |
| 125 | `P_E6` | E7: parámetro 7 propio del motor (EDIT 1 / EDIT 2) | EDIT > FILTER |  |
| 126 | `P_E7` | E8: parámetro 8 propio del motor (EDIT 1 / EDIT 2) |  |  |

Generada leyendo `core.h` (la lista), los `#define P_x P_y` de todo `firmware/src/` (los alias) y `PAGES` de
`params.c` (las páginas). Si se agrega un alias o una página, conviene regenerarla.
