# Publicar YELL en tu GitHub (instalador, editor, Studio y emulador)

Esta guía explica cómo poner en internet, gratis y en tu propio GitHub, todo lo de YELL que se usa desde el navegador:

| Qué | Dirección (el repo se llama `YELL`) |
|---|---|
| Portada | `https://laureanomarenco.github.io/YELL/` |
| Studio (todo junto) | `…/YELL/studio/` |
| Instalador | `…/YELL/webapp/installer/` |
| Editor | `…/YELL/webapp/editor/` |
| Emulador (YELL en el navegador, sin el equipo) | `…/YELL/emu/` |
| Manual interactivo | `…/YELL/manual/` |

Lo hace **GitHub Pages** (las páginas gratis de GitHub) con un **workflow** (una receta que GitHub ejecuta en sus
computadoras): `.github/workflows/yell-pages.yml`. Compila el firmware desde el código, arma el emulador, junta todo con
`tools/yell_site.py` y lo publica. **Solo corre cuando vos apretás el botón**: subir cambios no publica nada.

> ⚠️ El sitio es público: cualquiera con el link puede instalar YELL en su FM-1. Publicá solo versiones que ya
> probaste en tu equipo. El instalador hace un backup antes de escribir, pero igual conviene tener a mano el firmware
> original y M-UPGRADE.

---

## Una sola vez: preparar el repo

1. **El repo tiene que ser público** (GitHub Pages gratis solo publica repos públicos). `YELL` ya lo es.
2. **Que el código de YELL esté en `main`**: el workflow publica la rama que elijas, pero GitHub solo deja publicar
   desde `main` (ver "Si algo falla"). Pedile a Claude que suba la rama `yell` y la junte con main, o hacelo vos.
3. **Activar Pages**: en GitHub, abrí el repo → **Settings** (Configuración) → en la columna izquierda, **Pages** →
   en **Build and deployment**, **Source**: elegí **GitHub Actions**. Se guarda solo, no hay botón de guardar.
   - Abajo GitHub muestra recetas sugeridas (**GitHub Pages Jekyll**, **Static HTML**, cada una con un botón
     **Configure**). **No toques ninguna**: son para otros tipos de sitio y YELL ya trae la suya
     (`.github/workflows/yell-pages.yml`). Si apretaste Configure por error, salí sin hacer *Commit changes*.
   - Para comprobar que quedó: al recargar la página de Pages, Source sigue diciendo *GitHub Actions*.

> Los workflows que vinieron con JIANT están apagados (movidos a `.github/jiant-workflows/`): fallaban en cada push y
> uno de ellos publicaba en Pages y podía pisar el sitio de YELL. No los vuelvas a `.github/workflows/`.

## Cada vez que quieras publicar

1. Abrí el repo en GitHub → pestaña **Actions**.
2. A la izquierda, **YELL: publicar el sitio**.
3. A la derecha, **Run workflow** → rama **main** → botón verde **Run workflow**.
4. Esperá. La primera vez tarda **15 a 25 minutos** (baja el compilador del chip y Emscripten); las siguientes,
   unos 10. Cuando termina aparece un tilde verde ✅ y, dentro de la corrida, en **deploy**, el link al sitio.
5. Abrí el link y fijate que la portada diga la versión nueva (por ejemplo `v1.5.0`).

Qué hace la receta, en orden (si algo de esto falla, no publica nada y el sitio anterior sigue igual):

1. Prueba el sonido de todos los presets (la misma regresión que corrés en tu compu).
2. Baja el compilador de JieLi y tres archivos de su SDK (de gitee, un servidor chino que a veces corta: reintenta solo).
3. Compila el firmware (`build/felucca.fwsc`).
4. Compila el emulador con Emscripten.
5. Arma el sitio (`tools/yell_site.py`) y lo publica.

## Usar el sitio

- El instalador, el editor y el Studio hablan con la FM-1 por **USB MIDI**: hace falta **Chrome o Edge en una
  computadora** (Safari no tiene MIDI; en el celular, solo Chrome en Android). La primera vez el navegador pide permiso
  para usar dispositivos MIDI: aceptalo.
- **Antes de usarlo, desenchufá otros programas que usen la FM-1** (un DAW, M-UPGRADE): el puerto MIDI no se comparte.
- El emulador funciona en cualquier navegador moderno, sin el equipo.

## Probarlo en tu compu antes de publicar (opcional)

```sh
./build.sh                                   # el firmware
python3 tools/yell_site.py /tmp/yell-sitio   # el sitio, sin el emulador si no tenés Emscripten
cd /tmp/yell-sitio && python3 -m http.server 8001
```

Y abrí `http://localhost:8001/studio/` en Chrome. (Ocupa ~180 MB: borrá `/tmp/yell-sitio` al terminar.)
La página local del instalador de siempre (`~/factoryfm-site`, `localhost:8000`) sigue funcionando igual.

## Si algo falla

- **"Get Pages site failed" o "Not Found" en deploy**: falta activar Pages con *Source: GitHub Actions* (paso 3 de
  arriba).
- **"Branch … is not allowed to deploy to github-pages"**: corriste el workflow desde una rama que no es `main`. Corrélo
  desde `main` (o en Settings → Environments → github-pages, agregá la rama).
- **Falla en "JieLi toolchain and SDK files"**: gitee cortó la conexión. Apretá **Re-run jobs** (arriba a la derecha);
  una vez que baja bien, GitHub lo guarda y no lo vuelve a bajar.
- **Falla en "the sound regression"**: un preset cambió de sonido y no se aceptó en `tests/golden.txt`. Es lo mismo que
  ver una falla en tu compu: hay que revisarlo antes de publicar.
- **El link muestra la versión vieja**: el navegador guardó la página. Recargá con Ctrl+Shift+R.

## Qué tiene y qué no el Studio de YELL

Es el Studio de JIANT FM (de Juan Jiant), adaptado:

- Solo YELL: se sacaron las opciones de JIANT BYTE y JIANT EAR (otros firmwares de Juan).
- Están escondidas las páginas que YELL no puede usar: la **biblioteca de proyectos** y los **proyectos viejos**
  (necesitan comandos de versiones de JIANT posteriores a la base de YELL), **Wavetables** (de JIANT BYTE),
  **Samples** (de JIANT EAR), **Radio** (usa el generador GEN, que YELL no tiene) y **Ports** (SMK-37 y MPC).
- Quedan: instalar, editar, la pantalla grande en vivo, el emulador, grabar, el editor de audio, "Cómo funciona", los
  manuales, el rescate, JIANT EYES y Análisis. **No se pudieron probar en un navegador** (no había uno en la compu donde
  se adaptó): revisalas la primera vez. La grabación por pistas separadas (stems) depende de lo que mande el equipo por
  USB; con YELL puede que solo grabe la mezcla. Algunas lecciones de "Cómo funciona" hablan de cosas de JIANT que YELL
  no tiene (por ejemplo GEN).
- El **manual interactivo** es el de JIANT FM 0.9.18 (la base de YELL) con lo de YELL: sin GEN, con SIDES, HP+LP,
  COMPRESS, los sonidos de arranque, las teclas nuevas de SAVE, las novedades de YELL y las pantallas reales de YELL.
- El manual en texto, las hojas de ayuda y el mapa de navegación de JIANT **no se publican**: describen JIANT FM V10,
  otro firmware, y confundirían. Los videos de "Cómo funciona" siguen siendo los de JIANT FM.
- El **emulador** es YELL de verdad: se compila desde este código, con el nombre y los colores de YELL alrededor.
- Si alguna parte dice que hace falta "JIANT FM V10.8…", es una función de JIANT más nueva que YELL no tiene.

## Si cambiás el nombre del repo

La dirección pasa a ser `https://laureanomarenco.github.io/NOMBRE-NUEVO/`. Todo sigue funcionando solo, salvo un detalle:
si alguien abre el Studio **desde un archivo en su disco** (no desde internet), busca las herramientas en la dirección
escrita en `web/studio/studio.js` (`YELL_SITE`). Cambiala ahí y en los links del pie (`web/studio/index.html`).
