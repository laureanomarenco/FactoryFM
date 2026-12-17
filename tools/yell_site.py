#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# (YELL) YELL's whole site, ready for GitHub Pages (docs/PUBLICAR-EN-GITHUB.md; .github/workflows/yell-pages.yml)
"""Put YELL's site together in one folder:

  OUT/index.html                 the front door: to the Studio (and straight links to each tool)
  OUT/webapp/installer/          the installer   } web/make_site.py, with the package build/felucca.fwsc
  OUT/webapp/editor/             the editor      }
  OUT/firmware/                  the package and its licences
  OUT/studio/                    web/studio, YELL's (no JIANT EAR, no tests, no dev server)
  OUT/emu/                       the emulator: build/emu (web/emu/build.sh, needs Emscripten); left out if not built
  OUT/manual/                    the interactive manual (JIANT's, web/manual)
  OUT/docs/                      the manuals in HTML and the cheat sheets (JIANT's, docs/)
  OUT/.nojekyll                  (GitHub Pages: serve the files as they are)

  python3 tools/yell_site.py OUT [PACKAGE]      PACKAGE: build/felucca.fwsc by default
The version is the firmware's (FELUCCA_VERSION, without its "v").
"""
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "web"))
import make_site  # noqa: E402

STUDIO_SKIP = {"ear", "dev_server.py", "studio_test.mjs", "browser_test.mjs", "vis_test.mjs", "wavetable_test.mjs"}
FRONT = """<!doctype html>
<!-- SPDX-License-Identifier: GPL-3.0-only -->
<html lang="es"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>YELL</title>
<style>
  body {{ margin: 0; background: #000; color: #f6f3ea; font: 16px/1.6 system-ui, sans-serif; }}
  main {{ max-width: 560px; margin: 0 auto; padding: 48px 18px; }}
  h1 {{ font: 400 42px/1.1 Michroma, "Arial Black", sans-serif; letter-spacing: .03em; margin: 0 0 8px; }}
  h1 b {{ color: #e42026; font-weight: 400; }} svg {{ height: 1.1em; vertical-align: -.12em; margin-right: .3em; }}
  a {{ color: #5ca0dc; }} li {{ margin: 6px 0; }} small {{ color: #9a968c; }}
</style></head><body><main>
<h1>{logo}YE<b>LL</b></h1>
<p>Firmware para la M-VAVE FM-1 · v{version}</p>
<ul>
  <li><a href="studio/">Studio</a>: todo junto (instalar, editar, la pantalla en grande, el emulador, grabar)</li>
  <li><a href="webapp/installer/">Instalador</a> (hacé un backup antes)</li>
  <li><a href="webapp/editor/">Editor</a></li>
  {emu}
  <li><a href="manual/">Manual interactivo</a> <small>(el de JIANT FM: casi todo vale para YELL)</small></li>
</ul>
<p><small>YELL es una versión de JIANT FM (Juan Jiant), basada en Felucca (Leo Kuroshita). GPL-3.0-only.
No afiliado a M-VAVE. M-VAVE y FM-1 son marcas de sus dueños.</small></p>
</main></body></html>
"""


def logo_svg():
    """the power-on mark as an inline SVG (tools/gen_scream_logo.py's drawing)"""
    sys.path.insert(0, str(ROOT / "tools"))
    import gen_scream_logo as g

    def path(cs):
        return "".join("M" + " L".join(f"{x:.1f},{y:.1f}" for x, y in c) + "Z" for c in cs)
    return (f'<svg viewBox="0 14 196 122" aria-hidden="true"><path fill="#F6F3EA" fill-rule="evenodd" d="{path([g.FACE, g.EYE])}"/>'
            f'<path fill="#E42026" d="{path([g.tongue()])}{path(g.beams())}"/></svg>')


def main(out, pkg=ROOT / "build" / "felucca.fwsc"):
    out, pkg = Path(out), Path(pkg)
    if not pkg.is_file():
        raise SystemExit(f"{pkg}: no package (./build.sh first)")
    version = re.search(r'#define FELUCCA_VERSION "v?([^"]+)"', (ROOT / "firmware/src/felucca.c").read_text()).group(1)
    if out.exists():
        shutil.rmtree(out)
    make_site.main(str(pkg), version, str(out))
    make_site.manual(str(out))
    shutil.copytree(ROOT / "web" / "studio", out / "studio", ignore=lambda d, names: [n for n in names if n in STUDIO_SKIP])
    emu = ROOT / "build" / "emu"
    has_emu = (emu / "felucca.wasm").is_file()
    if has_emu:
        shutil.copytree(emu, out / "emu")
    else:
        print("yell_site: no build/emu (web/emu/build.sh needs Emscripten): the site goes without the emulator")
    docs = out / "docs"
    shutil.copytree(ROOT / "docs" / "guide", docs / "guide")
    for f in (ROOT / "docs").glob("cheatsheet-*"):
        if f.is_file() and "byte" not in f.name and "ear" not in f.name:
            shutil.copy(f, docs / f.name)
    (out / "index.html").write_text(FRONT.format(
        logo=logo_svg(), version=version,
        emu='<li><a href="emu/">Emulador</a>: YELL en el navegador, sin el equipo</li>' if has_emu else ""), encoding="utf-8")
    (out / ".nojekyll").write_text("")
    big = [f for f in out.rglob("*") if f.is_file() and f.stat().st_size > 95 * 2 ** 20]
    if big:
        raise SystemExit(f"yell_site: GitHub Pages takes files under 100 MB: {' '.join(map(str, big))}")
    size = sum(f.stat().st_size for f in out.rglob("*") if f.is_file())
    print(f"yell_site: {out} (v{version}, {size / 2 ** 20:.0f} MB{', with the emulator' if has_emu else ''})")


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    main(*sys.argv[1:])
