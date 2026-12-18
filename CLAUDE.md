# FactoryFM

Firmware propio para el **M-VAVE FM-1**. Es un fork de **JIANT FM** (juanjiant-bit/JIANT, GPL-3.0-only), que a su vez parte de **Felucca** (Leo Kuroshita, Hügelton Instruments). La base es el commit `fb95ab4` del original. Este repo **no se sincroniza** con el original: es una versión propia.

El dueño del proyecto es músico y artista visual, no programador. Respondé en español, explicá simple y avisá antes de tocar algo delicado. Este archivo resume lo aprendido hasta ahora.

## Reglas de trabajo

- **No podés escuchar el audio.** Todo valor de sonido (presets, kits) es una propuesta que hay que confirmar de oído en el equipo. No digas "suena bien".
- **Nunca flashees nada.** Compilar es seguro, instalar no: recordá siempre hacer backup del flash y tener a mano el firmware original y M-UPGRADE.
- Cambios mínimos y localizados. Los comentarios del código van en inglés y los cambios propios se marcan así: `(YELL)` (hasta la 1.4.1 eran `(FACTORY)`; se cambiaron todos) o `(genres)`.
- Conservá todos los avisos de copyright y la pantalla de créditos (GPL-3.0). Al agregar archivos propios, poné la licencia `GPL-3.0-only`.
- Commits chicos y con mensaje claro. Preguntá antes de hacer `push` o de borrar ramas.

## Estado actual de lo que se cambió (sobre `fb95ab4`)

1. **24 presets nuevos** para synth pop, electro punk, post punk e industrial: 4 kits de batería (SYNTH POP, ELECTROPUNK, POST PUNK, EBM FACTORY), 16 de ANALOG, 4 de PHASE y 1 de NOISE (IND CLANG). Van **primero** en cada lista; los originales siguen detrás en su orden.
2. **Orden de motores:** DRUM-X, ANALOG, PHASE, FM6, LOFI, NOISE, ANIMAL, VOICE, WHEEL (`ENGINE_ORDER` en `engines.c`).
3. **Arranque** (power-on, INIT SYSTEM, NEW PROJECT): T1 DRUM-X POST PUNK, T2 ANALOG HOOK BASS, T3 ANALOG PUNK LEAD, T4 ANALOG FACTORY PAD, T5 PHASE DARK GLASS, T6 NOISE IND CLANG. El kit de arranque es POST PUNK con el snare enviado al reverb (34/63).
4. **Paleta FACTORY** (colores medidos de la tapa de un libro sobre Factory Records; la paleta **sigue llamándose FACTORY**, decisión del dueño), **logo propio** de inicio (dibujo del dueño, `assets/ref/FactorYell_LOGO_REF.png`, redibujado en la 1.5.0: variante D de las hojas de diseño) y **punks** en el HOME.
5. **Nombre: YELL** (1.5.0, decisión del dueño). Todo lo visible dice YELL: inicio ("YE" blanco + "LL" rojo, en Michroma), ABOUT, aviso de fallo, instalador y editor web. Los presets FACTORY PAD y EBM FACTORY y la paleta FACTORY no cambian de nombre. El repo de GitHub se renombró a **YELL** el 2026-12-17 (`github.com/laureanomarenco/YELL`, sitio `laureanomarenco.github.io/YELL/`; la carpeta local sigue siendo `FactoryFM`). Créditos visibles: "YELL es una versión de JIANT FM (Juan Jiant), basada en Felucca (Leo Kuroshita). GPL-3.0-only. No afiliado a M-VAVE."
6. **Filtros** (EDIT > TONE): página nueva **HP+LP** (3/8: HP CUT, HP RES, LP CUT, LP RES) antes de **FILTER** (4/8: OFF, BP, COMB con CUT y RES propios). Van uno detrás del otro: LP → HP → BP o COMB (`voice.c` `track_filter`), con el mismo dibujo en las dos páginas (`ui_lzedit.c` `graph_filter_lz`).
7. **Perillas** (pedido del dueño): una vuelta a velocidad normal recorre todo el rango; a menos de 8 clics por segundo suma de a 1 (`ui_input.c` `accel_by`: `ACC_TURN` clics por vuelta, `ACC_FULL`, `ACC_SLOW`). El cursor del SEQ y el tempo (GLO + SELECT) siguen con la curva vieja. Se apaga con KNOB SPEEDUP. Cuántos clics tiene una vuelta real no está medido (se supuso 24).
8. **SIDES** (pedido del dueño, 1.2.0). De una **parte**: SAVE + G4 A4 B4 C5 va entre lo que tiene y lo que tenía antes del último guardado (NAME, LOOP/SONG y SONG REC se corrieron a D5, E5, F5). De un **instrumento**: EDIT + A3 cambia entre dos tomas (notas, LEN, DIV, automatización; el sonido es el mismo). Guía para el dueño: `docs/GUIA-CANCION.md`. (La 1.4.0 pintaba la tecla SIDE en grises según lo que había del otro lado; la **1.4.1 lo sacó** a pedido del dueño: no se entendía y con él aparecieron cosas raras al tocar partes. La tecla volvió a como estaba en la 1.3.0.) **1.4.1, instrumento:** la tecla EDIT + A3 dice adónde va (en A "SIDE: B", en B "SIDE: A"), nunca se enciende, y va en gris claro si esa toma está vacía y con el gris del teclado si tiene notas (`ui_layer.c` `LS_LITE`, `song_main.c` `track_side_full`). La LED de la tecla ya no se enciende en el lado B.
9. **Nivel inicial de los presets** (pedido del dueño, 1.3.0; sale de su backup `assets/ref/JIANT-backup-2026-12-15.json`, que está solo en la copia local del dueño y no se sube, donde bajaba 10..25 dB los sonidos de arranque contra la batería). Cada preset de fábrica tiene su LEVEL de partida (`engines.c` `PRESET_LVL`, `*_LVL`): todos a una misma sonoridad según su rol (bajo y pad −29 LUFS, lead −34, el resto −32, kits −23.6; tope 112). El arranque usa el suyo; al pasar de un preset de fábrica a otro el LEVEL se corre por la diferencia (`ui.c` `lvl_follow`: el ajuste propio de la pista se mantiene). Presets de usuario: no se tocan. Proyectos guardados: no cambian. Lo mide `tests/level_test.c` (`LT_SUGGEST=1` da el valor para un preset nuevo).
10. **Caja que se apagaba con el bombo** (1.3.0). No era fase ni pico: con el procesador exigido el firmware baja el cupo de voces (`gov_cap`, hasta 4) y la regla de robo tomaba la caja (la batería suelta sus voces al golpear, y el bombo se salvaba por ser la nota más grave). Ahora un golpe fresco (~80 ms, `eng_drum.c` `drum_fresh`) es lo último que se roba, y un bombo o una caja frescos no se roban (`voice.c` `voice_victim`, `DRUM_KEEP`; `audio.c` `shed_voice`). Prueba: `tests/drum_steal_test.c`.
11. **GEN fuera del HOME** (pedido del dueño, 1.4.0, para liberar flash: ~20 KB). Se sacó la pantalla GEN (HOME + SELECT, GEN 1..3) y todo lo que armaba la canción entera (sonidos, kits, mezcla, forma, EXPLORE). **Queda** el núcleo que usa el dado de secuencia, **SEQ + SELECT** (`gen.c` `dice_seq`: géneros, armonía, partes por rol). Sacarlo también liberaría ~20 KB más pero se pierde ese dado (decisión del dueño). HOME: ECO, MACROS, BEING, ROUTES. Las pruebas que usaban GEN para fabricar una canción usan `test_song(seed)` (`tests/ui_test.c`: el dado de SEQ en cada pista).
12. **Compresor por pista** (pedido del dueño, 1.4.0): **FX > COMPRESS** (4.ª página de TRACK, después de AUTO PAN; se llama COMPRESS porque "COMP" ya es la página de componentes de SEQ). COMP 0..100 % (umbral −1,5..−28,5 dB, relación 2:1..6:1, codo de 6 dB, compensación automática) y SPEED (ataque 25..0,5 ms, liberación 400..40 ms). Va después del DIST (`fx.c` `track_comp`, `comp_curve`); dibujo en `ui_lzfx.c` `fxg_comp` (curva, umbral, punto del nivel, medidor GR). Usa los dos últimos lugares libres en el FM-1: `P_COMP` = `P_FM4_LEVEL` (guardado al revés: 127 = apagado, que es lo que traen todos los proyectos y presets anteriores) y `P_CSPD` = `P_FM3_DEC`. Apagado no toca el audio (bit a bit). Prueba: `tests/comp_test.c`. Tabla de los 127 lugares: `docs/PARAMETROS.md`.

13. **YELL** (1.5.0, pedido del dueño): nombre, logo D, punks con cabeza (elenco de 6: PUNK, LIBERTY, CHELSEA, ROCKABILLY, BOB, GORRO; las mujeres con pollera), BEING y ROUTES con la cabeza del punk, animaciones de los motores con la cara compartida (`ui_yface.c`; ANIMAL y DRUM-X sin cambios), nada que vuele, instalador y editor con la identidad YELL. Hojas de diseño en el escritorio del dueño (`FactoryFM\hojas-YELL`).
14. **Studio y sitio propio** (pedido del dueño, 1.5.0): el Studio de JIANT (`web/studio`) adaptado a YELL: solo YELL (sin JIANT BYTE ni EAR), busca las herramientas al lado suyo en el mismo sitio (`studio.js` `YELL_BASE`; desde un archivo en disco, `YELL_SITE`), y esconde las páginas que YELL no puede usar (`YELL_OFF`: proj, wt, smp, radio, ports). Todo el sitio (instalador, editor, Studio, emulador, manuales) lo arma `tools/yell_site.py` y lo publica en GitHub Pages el workflow `.github/workflows/yell-pages.yml` (**solo a mano**: Actions > Run workflow). Guía para el dueño: `docs/PUBLICAR-EN-GITHUB.md`. El emulador (`web/emu`) y el manual interactivo (`web/manual`) también dicen YELL; el Studio solo ofrece ese manual. Los workflows de JIANT quedaron apagados en `.github/jiant-workflows/` (fallaban en cada push y uno publicaba en Pages).
15. **Guitarras** (pedido del dueño, 1.5.1): 6 guitarras eléctricas distorsionadas en ANALOG: PUNK GTR (power chord en una tecla: INT +7), POST GTR (fina, chorus), SCRATCH GTR (corta, rasposa), IND GTR (palm mute, octava abajo), FUZZ GTR (pared, HARD) y LEAD GTR (mono, sostiene). Van **al final** de `ANALOG_PRESETS` (41..46, `ANALOG_GTR`): ningún número guardado se mueve; PRESETS las muestra después de los 16 de los géneros (`ui.c` `ANALOG_ORDER`, como `LOFI_ORDER`). Un `preset_t` solo guarda el envío de DIST: el TYPE (AMP / HARD), TONE, el HP y el compresor los pone `engines.c` `PRESET_XFX` / `preset_xfx` (llamado en `ui.c` `apply_preset_to` y en `tests/hostsim.c`). Prueba en `tests/ui_test.c` (test_init_dry). Valores medidos con espectro y envolvente en la PC, **no escuchados**.
16. **LEN sin cruces** (pedido del dueño, 1.5.2): si cambia el LEN de una pista mientras suena (perilla, dados, STRETCH, REPEAT, SIDE de pista), se calla y arranca desde el paso 1 cuando vuelve a su paso 1 la pista con el ciclo más largo (LEN × DIV) entre las otras que suenan con notas; sin ninguna, enseguida. PLAY o una parte que entra cortan la espera. LIVE (LOOP / CORTE) no espera. `seq.c` `len_was`, `len_wait`, `len_ref`, `len_sync` (después del `seq_tick` de todas las pistas); prueba `tests/len_sync_test.c`. Decisiones del dueño: con la más larga, al alargar o acortar, callada mientras espera.
17. **CHORD pasa a POLY** (pedido del dueño, 1.5.3): los acordes de SCL > CHORD solo suenan en POLY (`seq.c` `chord_build`: en MONO / LEGATO / UNISON, la nota sola; así venía de JIANT). Al encender CHORD con la perilla en una pista que no es POLY, la pista pasa a POLY y avisa `CHORD: VOICE POLY` (`ui_input.c`, al final del giro de perilla). Prueba en `tests/ui_test.c` (test_chord).
18. **DLY2** (pedido del dueño, 1.6.0): un segundo delay corto y sucio para feedback y ruido. **FX > SENDS** (y GLO > SENDS) es ahora CHORUS · DLY · REV · DLY2 (orden del dueño); el DIST quedó solo en **FX > DIST**. Las páginas del delay de siempre se llaman **DLY 1/3, DLY 2/3, DLY 3/3** (eran DLY, DLY 2, DLY 3: se confundían con DLY2); los títulos se buscan por texto en `ui_lens.c`, `ui.c` `FX_MHEAD`, las pruebas, `tools/video` y `tools/gen_manual.py`. Con un paso mantenido, la perilla vacía de una batería no graba el BELL (`ui.c` `lock_id`). Páginas **DLY2** (TIME 1..740 ms, FEEDBK, TONE, LEVEL) y **DLY2 FX** (GRIT, MOVE, RATE, SWEEP), en el grupo DELAY (las pestañas admiten 8 grupos) y como 7.º módulo de BUSES (grilla de 4). Línea propia de 8 KB (`fx.c` `d2`, mu-law de 8 bits a 11025 Hz, `d2_step`, `dly2_block`), directa a la mezcla; sin nada enviado y la línea callada no corre (bit a bit igual). El envío por pista es `P_DLY2` = `P_LN7` (nivel del BELL de DRUM-X; decisión del dueño), guardado al revés (127 = sin envío: proyectos y presets viejos abren sin envío); las pistas DRUM-X no mandan (`dly2_amt`, `dly2_none`, `page_desc` deja vacía la perilla). Globales `G_D2*` en el bloque `'D' '2'` del proyecto, después de `'T' 'S'`. Prueba `tests/dly2_test.c`. **Editor web** (`web/editor.html`): FX = CHORUS DLY REV DLY2 (sin DLY2 en una batería), páginas DLY 1/3..3/3, DLY2 y DLY2 FX, formato `F.PCTINV`; solo con un YELL 1.6.0 o más nuevo (`yellDly2`: 79 globales y versión `JIANT v1.x`), con firmwares viejos queda como antes. El firmware le da al editor el nombre DLY2 o BELL según el motor (`editor.c` `ed_tdesc`) y el editor lo relee al cambiar de motor. Sonido no escuchado.
## Comandos (Linux x86-64 / WSL 2, sin Docker)

Dependencias: `sudo apt install -y build-essential git python3 python3-pil python3-fonttools python3-numpy`.

```sh
# 1) cabeceras generadas (build/gen). Repetir si cambian tools/gen_*.py
python3 -c "import sys; sys.path.insert(0,'tools'); import build; build.generate()"

# 2) regresión de audio de TODOS los presets (clipping, DC, nivel, voces que terminan)
mkdir -p build/host
cc -O2 -w -Ibuild/gen -Ifirmware/src -o build/host/regress tests/regress.c -lm
build/host/regress tests/golden.txt tests/cpu_baseline.txt
#    un preset editado cambia de hash a propósito: aceptarlo con
GOLDEN_UPDATE=1 build/host/regress tests/golden.txt tests/cpu_baseline.txt

# 3) suite completa (~4 min sin firmware, ~8 con). Sin firmware compilado: ~750 " ok" y termina con
#    "run ./build.sh first". Con firmware compilado corren muchas más (~4820 " ok", 0 FAIL) y tarda ~13 min. Termina
#    igual con "HOST TESTS FAILED" por `tools/gen_nav_map.py --check` ("OPERATOR 2" no entra en su recuadro): ya fallaba
#    en el JIANT original (fb95ab4), no es de FACTORY.
sh tests/run_tests.sh > /tmp/tests.txt 2>&1; grep -c FAIL /tmp/tests.txt

# 4) pantallas dibujadas con el código real de la UI (para MIRARLAS)
FV=$(sed -n 's/^#define FELUCCA_VERSION "\([^"]*\)".*/\1/p' firmware/src/felucca.c)
cc -O1 -w "-DFELUCCA_VERSION=\"$FV\"" -Ibuild/gen -Ifirmware/src -Itests -o build/host/ui_render tests/ui_render.c -lm
mkdir -p /tmp/ui_x/ppm /tmp/ui_x_slot && build/host/ui_render /tmp/ui_x /tmp/ui_x_slot
#    esperado: "0 lint findings". Imágenes: /tmp/ui_x/ppm/<PALETA>_<pantalla>.ppm (240x240)
#    ⚠ cada corrida ocupa más de 1 GB: usar una carpeta fuera del repo y BORRARLA al terminar.
#    Para verlas: convertir con Pillow (PPM -> PNG) y abrir la imagen.

# 5) compilar el firmware (primera vez: bajar toolchain y SDK, ver BUILDING.md)
tools/get_toolchain.sh
git clone --depth 1 --branch AC79NN_SDK_V1.2.1_2023-12-13 https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK.git ~/fw-AC79_AIoT_SDK
./build.sh        # -> build/felucca.bin, build/loader/ota.bin, build/felucca.fwsc
```

Instalar: `python3 tools/fm1_install.py build/felucca.fwsc` o el instalador web del proyecto (después de hacer backup del flash).

**Después de cualquier cambio:** regresión sin fallas de salud, suite completa sin FAIL, `ui_render` con 0 hallazgos, y mirar las imágenes si se tocó la interfaz.

## Dónde está cada cosa (`firmware/src/`)

| Qué | Dónde |
|---|---|
| Presets de ANALOG / PHASE / NOISE / DRUM | `eng_analog.c`, `eng_phase.c`, `eng_noise.c`, `eng_drum.c` (`*_PRESETS`) |
| Sonidos de cada kit de batería | `drumx_voice.c`, `DX_KITS` |
| Orden de motores, sonidos de arranque | `engines.c`: `ENGINE_ORDER`, `TRK_DEF`, `TRK_OLD`, `TRK_PR_*`, `*_NGEN` |
| Paleta de la UI | `tools/gen_ui_palettes.py` → `build/gen/ui_palettes.h` |
| Rampas de color de los gráficos y seres | `ui_graph.c` `heat_col`, `ui_engvis.c` `VK_HC`, `ui_organic.c` `JIANT[]` (RGB565) |
| Logo y nombre de inicio | `tools/gen_scream_logo.py` (dibujo por coordenadas: `FACE`, `EYE`, `tongue()`, `beams()`; el nombre "YELL" con letras de Michroma, en dos partes YE / LL) → `firmware/src/ui_signature.h` (polígonos); se dibuja y anima en `ui_draw.c` (`sig_fill`, `splash_mark`, `SPL_*`). En la web: el mismo dibujo como SVG dentro de `web/index_pkg.html` y `web/editor.html` |
| Cabeza compartida (punks, motores) | `ui_yface.c` (`yf_head`: cráneo, mandíbula, orejas, nariz, ojos, boca que grita, peinados `YC_*`; `yf_wcrest`: cresta que sigue una onda; elenco `YF_CAST` / `YF_HAIR`) |
| Punks del HOME | `ui_lzhome.c`: `eco_step` (tamaño, velocidad del salto), `eco_punk` (cuerpo, pollera), `eco_yhead` (su cabeza); ROUTES y BEING: `eco_being` |
| Animaciones de los motores | `ui_engvis.c`: `vx_analog`, `vx_phase`, `vx_noise` (cresta), `vx_fm6` / `vx_fm_bicho` (6 cabezas), `vx_wheel` (9 bocas), `vx_lofi` (cabeza de píxeles), `vx_voice` (boca). ANIMAL (`vx_animal`) y DRUM-X (`vx_kit`, `vx_bug`) son los de JIANT |
| Nivel inicial de cada preset | `engines.c` `PRESET_LVL` (`*_LVL`, `preset_level`); `ui.c` `lvl_was` / `lvl_follow`, `power_sound_of`; medición en `tests/level_test.c` |
| Robo de voces con batería | `voice.c` `voice_victim` (`DRUM_KEEP`), `eng_drum.c` `drum_fresh`, `audio.c` `shed_voice`; `tests/drum_steal_test.c` |
| SIDES de partes e instrumentos | `song_main.c` `section_side`, `track_side`; `trk_side.c`; pruebas en `tests/side_test.c` |
| Compresor (FX > COMPRESS) | `fx.c` `track_comp`, `comp_curve`; `ui_lzfx.c` `fxg_comp`; `params.c` `COMP_DESC`; `tests/comp_test.c` |
| Qué es cada uno de los 127 parámetros | `docs/PARAMETROS.md` |
| ABOUT y créditos | `ui_menu.c` |
| Leer / escribir el FM-1 en modo boot desde Windows (rescate) | `tools/fm1_uboot.py` (`lectura`, `escribir`, `restaurar`; PowerShell como administrador; necesita `wl82loader.bin`, ver su ayuda). Usado con éxito el 2026-12-11 en el FM-1 del dueño (chip `0xB36014`); su copia y los archivos están en `C:\Users\laure\FactoryFM-rescate` |

## Trampas que ya aparecieron (leer antes de tocar presets)

- Los presets se identifican por **número de posición**. Dependen de eso: favoritos, proyectos guardados, Program Change MIDI y las constantes `TRK_PR_*`. Si se agregan, mueven o borran presets **al principio** de una lista, actualizar esas constantes (no se verifican solas). `TRK_OLD` y las migraciones de `project.c` (`DRUM_DEF_KIT`) están desplazados por `DRUM_NGEN`/`ANALOG_NGEN`/`PHASE_NGEN`: mantenerlos al día.
- **Para agregar presets sin mover números**, ponerlos al final de la lista y mostrarlos antes con un orden de recorrido (`ANALOG_ORDER`, `LOFI_ORDER` en `ui.c`). El proyecto guarda el número de preset de cada pista: si se mueve, el nombre mostrado y el ajuste de LEVEL al cambiar de preset (`lvl_follow`) salen mal.
- Cada lista de presets tiene su tabla de **LEVEL inicial** en `engines.c` (`ANALOG_LVL`, …, mismo orden). El compilador verifica la cantidad, no el orden: si se agrega, mueve o borra un preset, mover su valor también (`LT_SUGGEST=1 build/host/level_test` sugiere el de uno nuevo).
- `DRUM_PRESETS` y `DX_KITS` tienen que tener el **mismo orden y cantidad** (lo verifica el compilador con `_Static_assert`).
- El kit **POST PUNK está duplicado** a propósito: en `DX_KITS` y en las macros `DX_KIT_INIT` / `DX_LAY_INIT` / `DX_SND_INIT` (es el kit de arranque). Cambiarlo en los dos lugares.
- DRUM-X tiene **un solo kit por sección**: si hay dos pistas DRUM-X, el firmware bloquea cambiar de kit desde la lista de presets ("KIT OF Tn KEPT").
- Los números de Program Change siguen el orden de `ENGINE_ORDER`.
- Para comprobar que un cambio no alteró sonidos existentes: comparar los hashes de `tests/golden.txt` por nombre de preset antes y después, y hacer un experimento de control restaurando lo original.
- El nombre interno de la paleta sigue siendo `UI_JIANT_INDEX` (índice 10, hoy FACTORY): es un nombre de macro, no texto visible.
- Los punks guardan su fase de salto en `eco_fc.ms[c + ECO_N]` (el arreglo tiene 36 lugares y se usan 6). Si se agrega más estado por ser, usar otro lugar.
- El logo de inicio son polígonos rellenos, no trazos: `gen_signature.py` y `gen_factory_logo.py` generan el formato viejo (`SIG_PTS`), que `ui_draw.c` ya no dibuja.
- **Si "todo suena doble" o los bombos tienen un clic: primero desenchufar el USB de la PC.** Con el FM-1 conectado, la PC puede devolverle las notas o el audio con retraso (le pasó al dueño el 2026-12-12). Antes de tocar un sonido, pedir que lo escuche sin USB.
- **La página local del instalador (`~/factoryfm-site`, `localhost:8000`) lleva su propia copia del firmware**: después de cada `./build.sh` que se vaya a instalar, regenerarla con `python3 web/make_site.py build/felucca.fwsc X.Y.Z <carpeta temporal>` y copiarla encima, borrando el `.fwsc` viejo. El 2026-12-12 todavía ofrecía el build sin el arreglo del chip: instalarlo deja al equipo sin guardar y sin aceptar más actualizaciones (`noupdate`).
- **`P_COUNT` está en 127, el máximo:** no entra ni un parámetro de pista más (el 127 es `MOT_DJF`, y en MIDI LEARN `P_E0` quedó justo debajo de `ML_E0`). Desde la 1.4.0 **no queda ningún lugar libre** en el FM-1 (los dos últimos, 72 y 80, son el compresor). Ver `docs/PARAMETROS.md`. Los lugares 61..80 (del DIGITAL retirado) tienen alias en varios archivos (`core.h`, `drum_smp.c`, `eng_grain.c`): buscar en todos antes de reusar uno.
- **Filtros y proyectos viejos:** hasta la 1.0.0 había un solo filtro con TYPE (LP HP BP COMB). Al abrirlos, `flt_from_type` (`core.h`) pasa HP, BP y COMB a sus valores nuevos, con sus automatizaciones (`proj_flt_split`). Lo prueba `tests/filter_test.c` con un proyecto escrito por la 1.0.0 real. **Al revés no:** la 1.0.0 no abre proyectos guardados con esta versión.
- **SIDE B de una parte = la otra copia del flash** (`storage.c` `st_other`): cada parte ya se guardaba en dos sectores alternados. Por eso nada debe llamar a `st_save` sobre una parte sin querer correr los lados: para no tocar el otro, `st_save_keep` (así renombra `project_rename`). Guardar lo mismo no escribe (`sec_same`). Estado en `live.alt/sb/swap` (`song_chain.c`), escritura en `sec_flush` (`project.c`), acción en `section_side` (`song_main.c`).
- **Restaurar un backup** (`editor_backup.c` `ed_bk_commit`): una parte se escribe como **única copia** (`storage.c` `st_save_only`: sin lado B de lo que había antes) y una vacía (tamaño 0) borra las dos copias. Antes escribía un registro vacío y la LIBRARY marcaba todas las partes como guardadas. Por las dudas `lib_scan` y `sec_scan` (`project.c`) tampoco cuentan un registro vacío. Prueba: `tests/backup_test.c` (FACTORY).
- **Tomas de los instrumentos** (`trk_side.c`, `track_side` en `song_main.c`): van empaquetadas en `trk_alt` y en el bloque `'T' 'S'`, el **último** de FUNC. Firmwares anteriores abren el proyecto sin ellas. Si no entran en la parte, se guarda sin ellas y avisa (`NO ROOM FOR T SIDES`). Si se cambia `project_t` después de capturar, recalcular `sum` (`proj_sum`).
- **Memoria al 1.6.0:** quedan ~32 KB de programa, ~10 KB de POOL (el mínimo es 8), ~5,5 KB de código en RAM. `.data`+`.bss` usa 92 KB de 96: quedan **~6 KB** (el DLY2 se llevó 8,4). Algo grande nuevo ya no entra en RAM sin achicar otra cosa.
- `docs/MANUAL*.md`, `docs/guide`, el mapa de navegación (SVG) y las hojas de `tools/gen_cheatsheets.py` son de **JIANT V10** (otro firmware): todavía dicen C5 NAME, D5 LOOP/SONG, E5 SONG REC, y el sitio de YELL no los publica.
- **Manual interactivo** (`web/manual`, 1.5.0): es el de JIANT **0.9.18** (commit `dae50491`, la base de YELL; el que traía el repo era de V10) con lo de YELL en `data.js` (marcado `(YELL)`; novedades `YELL x.y.z` arriba y `JIANT FM x.y.z` abajo). El mapa (`nav.js`) y las pantallas (`shots/`) salen de este firmware: `ui_render` y después `python3 tools/gen_manual.py <carpeta con AIR_FACTORY_*.png pasados a PNG, sin el prefijo>`. Los textos del mapa están en `tools/gen_nav_map.py` (`L`). Prueba: `node web/test_manual.mjs`.
- ENV y LFO → FILTER mueven el LP; si el LP está abierto del todo, mueven el BP, y si no hay BP, el HP (`tf_swept`).
- **Versión propia:** `FELUCCA_VERSION` en `felucca.c` (desde 1.0.0; la base es JIANT v0.9.18). Hoy: 1.6.0.
- **Los FM-1 con logo en el frente** traen el chip de memoria `0xB36014`. La base `fb95ab4` no lo reconocía (el arreglo de JIANT V10.6z está en otra rama): FACTORY quedaba solo en RAM (`SAVED (NO FLASH)`) y rechazaba toda actualización (`noupdate`). Arreglado en `project.c` `persist_boot`, pero un equipo con el FACTORY viejo no puede recibirlo por MIDI: hay que escribirlo por el modo boot.
- Para `regress`, la suite y `ui_render` hace falta `build-essential` (ya instalado).
- **Dos kits "de fábrica" distintos** (`engines.c`): `DX_KIT_DEF` / `DX_SND_DEF` / `DX_LAY_DEF` son el kit de **arranque** (POST PUNK: power-on, INIT SYSTEM, NEW PROJECT, INIT SOUND). `DRUM_OLD_KIT` / `DX_KIT_OLD` / `DX_LAY_OLD` son el **DRUM-X original** de JIANT: lo que cargan los proyectos viejos importados y SAMPLE PERC. No mezclarlos.
- Muchas pruebas comparan bit a bit con JIANT 0.9.0: para eso `tests/ui_test.c` tiene `jiant_kit()` (pone el DRUM-X original), `old_preset(e, i)` y `jiant_preset(e, p)` (pasan entre números de preset de JIANT y de FACTORY). Usarlos en vez de cambiar los valores esperados.
- **Pruebas web (Node):** `tests/run_tests.sh` las saltea si no hay `node`. Node oficial se puede bajar a una carpeta temporal (nodejs.org, `node-vXX-linux-x64.tar.xz`, verificando el SHA256) y ponerlo en el `PATH` para correr `node web/test_web.mjs`, `web/studio/studio_test.mjs`, `web/test_backup.mjs`, `web/test_manual.mjs`. `test_web.mjs` falla en "matrix parameters 49..60" (ya fallaba en JIANT `fb95ab4`) y en "mock tables == firmware" (el modo demo del editor, sin FM-1, no tiene los presets, filtros ni compresor de FACTORY/YELL: 56 diferencias en JIANT, 120 desde FACTORY, 128 desde el DLY2). No afecta al editor con el equipo conectado (lee todo del firmware).
- **Cuidado con los reemplazos de texto en todo el repo:** el cambio de marcas `(FACTORY` → `(YELL` rompió `unpack(FACTORY_PK[k])` en `web/editor.html` (los patches de fábrica de FM6 en el editor web); ya está arreglado. Buscar con `git grep -n "(YELL[A-Z_]"` después de algo así.
- Con GCC 14 o más nuevo, llamar a una función antes de declararla es error: la suite compila con `-Wno-error=implicit-function-declaration` (en `tests/run_tests.sh`). Sin eso se cortaba a mitad de camino (en `text_ref_test`) y no corrían ~3300 pruebas.

## Nombres que NO se cambiaron a propósito

No renombrar sin preguntar y probar el instalador, el editor web y el guardado:

- `storage.c`: `ST_DATA_FAMILY "JIANT"` (identidad de los datos en el flash).
- `editor.c`: `"JIANT " FELUCCA_VERSION` (los editores web reconocen el firmware por ese texto).
- `usb.c` (nombres USB) y `console.c` (banner).
- Enlaces y QR de ABOUT (apuntan al proyecto original, de donde viene el código).

## Pendiente / ideas

- Escuchar en el equipo (1.3.0): los LEVEL iniciales (sobre todo los presets que no usaste) y la caja con el bombo con muchas pistas sonando. Con cupo 4 (procesador muy exigido) el arreglo de la caja puede pasar el cupo por 1 voz un momento; el guardián de sobrecarga sigue activo. Si aparecen chasquidos con canciones muy cargadas, avisar.
- Escuchar en el equipo (1.4.0): el compresor (COMP y SPEED) en batería, bajo y pad; el costo de CPU con varias pistas comprimiendo (en la PC: un cuarto de lo que cuesta el DIST).
- Escuchar en el equipo: proyectos viejos con el DRUM-X original (antes usaban POST PUNK por error), y el golpe GHOST del hat cerrado en POST PUNK (57 % del nivel; en el DRUM-X original las pruebas piden menos de 55 %).
- Mirar en el equipo (1.5.0): el logo D y su animación, los punks, las caras de los motores (sobre todo LOFI y WHEEL, que son chicas), y el instalador / editor web con el nombre nuevo (no se pudieron ver en un navegador).
- Escuchar en el equipo (1.5.1): las 6 guitarras, sobre todo el tipo de distorsión (AMP / HARD), el brillo (TONE), el largo de SCRATCH e IND y si el power chord de PUNK GTR suena bien en notas graves. Sus LEVEL salen de la medición.
- Probar en el equipo (1.5.2): LEN sin cruces con varias pistas sonando; la pantalla no muestra que la pista está esperando (el cursor queda quieto).
- Escuchar en el equipo (1.6.0): el DLY2 (TIME, FEEDBK alto, GRIT, MOVE, SWEEP) y su costo de CPU con varias pistas mandando.
- Rama `bombos-sin-clic`: bombos más suaves para los 4 kits propios (menos barrido de tono). El dueño decidió no usarla por ahora.
- Lo que volaba (seres del inicio, gránulos de los paneles) está apagado con `YELL_FLY 0` (`core.h`); el código queda por si se quiere volver a usar.
- Una paleta clara inspirada en la tapa (fondo crema, tinta negra).
- Migrar los nombres internos de la lista de arriba, de a uno y con pruebas.
- No medido en el equipo real: fluidez del inicio y del HOME, ritmo del pogo, colores en la pantalla física.
