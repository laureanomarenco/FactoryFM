# Guía rápida: partes, canción y SIDES (FACTORY 1.2.0; colores de SIDE desde la 1.4.0)

Las teclas se nombran como en la pantalla: F3 es la tecla de más a la izquierda (Fa) y G5 la última (Sol).
En la 1.1.0 no hay SIDES, y NAME, LOOP/SONG y SONG REC están una tecla más a la izquierda (C5, D5, E5).

## Partes

Una **parte** (A, B, C, D) es una foto completa de la música: los 6 instrumentos, sus notas y su automatización.
Cada proyecto tiene 4, y hay 8 proyectos. Con **SAVE** mantenido:

| Teclas | Qué hacen |
|---|---|
| F3 G3 A3 B3 | tocar A, B, C, D (en el compás siguiente; parado, al instante). Varias sin soltar SAVE: giran en ese orden |
| C4 D4 E4 F4 | guardar la música en A, B, C, D |
| G4 A4 B4 C5 | SIDE A, B, C, D: cambiar esa parte de lado |
| D5 | NAME: cambiar el nombre (en USER o PROJECT) |
| E5 | LOOP / SONG: qué toca PLAY |
| F5 | SONG REC |
| G5 | ARRANGE |

## Los dos lados de una parte

- Al guardar sobre una parte, lo nuevo queda en el lado A y lo que había pasa a ser el lado B.
- SAVE + SIDE va de un lado al otro. Si la parte está sonando, el otro lado entra en el compás siguiente.
- Solo hay dos lados: guardar otra vez descarta el que no estabas usando.
- Guardar dos veces lo mismo no cambia nada.
- En SAVE > PROJECT (3/6), "A B" indica que la parte tiene lado B; el recuadro marca el que está puesto.

## Los dos lados de un instrumento

- **EDIT** mantenido + **A3** (SIDE) cambia la toma del instrumento elegido: sus notas, su largo, su división y su
  automatización. El sonido y la mezcla son los mismos en los dos.
- La primera vez el lado B está vacío: grabá ahí. Otra vez EDIT + A3, y vuelve el A.
- Las dos tomas se guardan con la parte.

## Qué te dice el color de la tecla SIDE (1.4.0)

En la pantalla, con SAVE o EDIT mantenido, la tecla SIDE se pinta según lo que hay del otro lado:

| Tecla | Qué significa |
|---|---|
| Gris más oscuro, texto apagado | No se puede cambiar: la parte no tiene lado B (o una canción está sonando) |
| Gris de siempre | Se puede cambiar, pero el otro lado no tiene notas |
| Gris más claro | El otro lado tiene notas |
| Encendida a medias, letra oscura | Estás en el lado B y el lado A no tiene notas |
| Encendida del todo | Estás en el lado B y el lado A tiene notas |

## Armar la canción

La canción es una lista de hasta 16 filas: una parte y cuántos compases dura. Toca lo *guardado* en cada parte.

**Tocándola (SONG REC):** SAVE + F5, PLAY, y lanzá las partes con SAVE + F3..B3. Al dar STOP quedan escritas como
filas. Reemplaza la canción anterior.

**A mano (ARRANGE):** SAVE + G5.

| Control | Qué hace |
|---|---|
| Perilla 1 | la fila (al final, ADD y END) |
| Perilla 2 | la parte; a la izquierda de A, borrar la fila |
| Perilla 3 | los compases, 1 a 64 |
| Perilla 4 | la escena: a la derecha guarda los mutes, los macros y los efectos de ese momento; a la izquierda la borra |
| OCT+ | agregar una fila |
| Fila END, perilla 2 | STOP, x2 a x8 o LOOP |

**Escucharla:** en ARRANGE, PLAY toca la canción. Desde otra pantalla, SAVE + E5 elige LOOP (lo que estás editando) o
SONG. Mientras suena no se puede editar, y al terminar vuelve la música que tenías antes.
