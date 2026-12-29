# Guía de estilo de 3DSpotify — sistema «Bisagra»

Instrucciones visuales para la interfaz con citro2d en ambas pantallas.

---

## 1. Principios

1. La pantalla superior muestra información; la inferior recibe la interacción.
2. Estética limpia y geométrica: esquinas rectas, colores planos y vivos, relieve con bandas
   sólidas y sombras duras. Sin transparencias, sin brillos, sin cristal.
3. Toda pulsación, táctil o física, produce una respuesta visual inmediata (§6).
4. El reproductor solo se redibuja en los casos de §9.
5. Usar exclusivamente los tokens de `source/ui/theme.h`. Ningún color ni tamaño suelto en el
   código.

---

## 2. Color

Todos los colores son opacos (alfa 255).

### 2.1 Fondo y superficies

| Token          | Hex       | Uso                                                        |
|----------------|-----------|------------------------------------------------------------|
| `fondo_sup`    | `#1A7049` | Parte superior del degradado de fondo.                     |
| `fondo_inf`    | `#136040` | Parte inferior del degradado de fondo.                     |
| `capa`         | `#0C3F28` | Superficies: filas, paneles, pestañas, barra de botones.   |
| `capa_alta`    | `#17603E` | Relleno de botón secundario, pista de las barras.          |
| `capa_luz`     | `#237A52` | Banda superior del relieve de `capa_alta`.                 |
| `sombra`       | `#08301E` | Sombra dura, banda inferior del relieve neutro.            |

### 2.2 Acento

| Token          | Hex       | Uso                                                        |
|----------------|-----------|------------------------------------------------------------|
| `clorofila`    | `#2EE87A` | Acento principal: botón primario, progreso, fila en foco.  |
| `menta`        | `#8CF5B5` | Banda superior del relieve de acento.                      |
| `musgo`        | `#1BB85C` | Banda inferior del relieve de acento, estado pulsado, descarga. |
| `lima`         | `#C6F542` | Borde de foco.                                             |
| `tinta`        | `#04140B` | Contorno de 1 px, texto sobre colores claros.              |

### 2.3 Texto

| Token          | Hex       | Uso                                         |
|----------------|-----------|---------------------------------------------|
| `texto`        | `#FFFFFF` | Texto principal.                            |
| `texto_2`      | `#C4EED6` | Artista, álbum, metadatos, ayudas.          |
| `texto_off`    | `#92C3A8` | Deshabilitado. Solo sobre `capa`.           |

### 2.4 Estado

| Token          | Hex       | Uso                                                 |
|----------------|-----------|-----------------------------------------------------|
| `coral`        | `#FF7A66` | Relleno de avisos de error, texto en `tinta`.       |
| `coral_osc`    | `#D85443` | Banda inferior del relieve de `coral`, `coral` pulsado. |
| `ambar`        | `#FFD25C` | Relleno de avisos recuperables, texto en `tinta`.   |
| `ambar_osc`    | `#C99A1F` | Banda inferior del relieve de `ambar`.              |

### 2.5 Botones físicos

| Botón  | Hex       |
|--------|-----------|
| A      | `#FF4F45` |
| B      | `#FFD23F` |
| X      | `#3FA2FF` |
| Y      | `#39D97A` |
| START / SELECT / cruceta / L / R | `capa_alta` |

### 2.6 Combinaciones de texto permitidas

| Fondo                                   | Texto permitido                         |
|-----------------------------------------|-----------------------------------------|
| `fondo_sup`, `fondo_inf`                | `texto`, `texto_2`                      |
| `capa`                                  | `texto`, `texto_2`, `texto_off`, `clorofila`, `lima` |
| `capa_alta`                             | `texto`, `texto_2`                      |
| `clorofila`, `musgo`, `lima`, `coral`, `coral_osc`, `ambar`, glifos A/B/X/Y | `tinta` |
| `texto`: solo el código QR (§5.13)      | `tinta`                                 |
| `texto_2`: solo los glifos START y SELECT (§5.6) | `tinta`                        |

El mando del interruptor apagado (§5.21) es un cuadrado `texto_2` sin texto sobre la pista
`sombra`; no es una combinación de texto.

Las superficies se separan del fondo por luminosidad además de por el contorno: `capa` contra
`fondo_inf` es 1.58:1 y `capa_alta` contra `capa` también; `texto_off` sobre `capa`, 6:1.
Comprobar en consola real con el brillo bajo antes de tocar estos valores.

Todas las combinaciones de la tabla tienen un contraste ≥ 4.5:1, también en estado pulsado
(`musgo`, `capa` y `coral_osc` con su texto). Cualquier otra combinación está prohibida.

### 2.7 Reglas

- Degradado únicamente en el fondo de pantalla (`fondo_sup` → `fondo_inf`, vertical). Todo
  lo demás, relleno plano.
- No usar transparencias ni mezclas alfa en ningún elemento. Excepciones: el logotipo
  (`romfs/gfx/logo.png`) se dibuja con su propio canal alfa, y el spinner de descarga de la
  pantalla superior va sobre un velo gris `#404040` al ~70 % de opacidad (`SCRIM_*` en
  `theme.h`), 8 px más grande que el spinner por cada lado. En las pantallas de arranque
  (§7.2) el spinner va sin velo, porque no hay nada debajo que tapar; tampoco en el mini
  reproductor (§5.18), donde va en pequeño sobre `capa`. La pantalla superior
  de Ajustes (§7.8) oscurece el fondo y el logotipo con un velo `sombra` al 80 % de opacidad
  (`ABOUT_VEIL_*` en `theme.h`); el resultado queda más oscuro que `capa`, así que el texto
  sobre él sigue las combinaciones de `capa` (§2.6). La letra (§7.5) va sobre la carátula
  desenfocada bajo un velo `tinta` al 50 % (`LYRICS_VEIL_ALPHA`), y funde al entrar, al
  salir y al cambiar de verso.
- `texto` no se usa como relleno, salvo en el código QR (§5.13): un QR necesita módulos
  oscuros sobre fondo claro para que lo lea una cámara, y es la única superficie blanca de la
  aplicación. `texto_2` solo rellena los glifos START y SELECT (§5.6) y el mando del
  interruptor apagado (§5.21).
- No usar `#1DB954` ni `#1ED760`.

---

## 3. Tipografía

### 3.1 Fuente

Fuente del sistema (`C2D_FontLoadSystem` o fuente por defecto de citro2d) para todo.

### 3.2 Escala

| Token      | Escala C2D | Uso                                          |
|------------|-----------:|----------------------------------------------|
| `t_titulo` | 0.75       | Título de canción en el reproductor          |
| `t_cabeza` | 0.60       | Cabecera de pantalla, nombre en fila         |
| `t_cuerpo` | 0.50       | Texto general, artista en fila               |
| `t_meta`   | 0.45       | Metadatos, barra de botones. Mínimo.         |

### 3.3 Reglas

- No usar escalas por debajo de `t_meta`.
- Una línea por dato. Recortar con `...` midiendo con `C2D_TextGetDimensions`. Excepciones:
  la ficha de detalle (§7.12) y la de lo que suena (§7.5) de la pantalla superior, y el
  título, el artista y el álbum del reproductor (§7.5), donde el texto que no cabe rueda
  (§5.15) en vez de recortarse. La biografía del artista se ajusta por palabras (§7.12).
- Mayúscula solo al inicio de frase.
- Alinear a la izquierda en listas y metadatos; centrar solo en pantallas de un único mensaje.
- Coordenadas de texto en píxeles enteros.
- Todo texto visible sale de `tr(STR_...)`, presente en `lang_en.c` y `lang_es.c`.
- Cada `STR_KEYS_*` debe caber en la barra de botones a `t_meta` (≈ 300 px útiles).

---

## 4. Forma y espacio

### 4.1 Pantallas

| Pantalla  | Tamaño   | Rol          |
|-----------|----------|--------------|
| Superior  | 400×240  | Información  |
| Inferior  | 320×240  | Interacción  |

- Zona de estado: con la barra de estado visible (§5.22, por defecto), la banda y 0..20 de la
  superior es suya y el contenido de cada vista empieza en y ≥ 28 (`STATUS_H + e2`); lo que va centrado en la altura se centra en y 20..240. Oculta
  desde Ajustes, la superior queda píxel a píxel como sin ella. Las medidas de cada vista con
  barra van junto a las de siempre (§7.5, §7.8, §7.12, §7.13).

### 4.2 Espaciado (unidad 4 px)

| Token | px | Uso                                       |
|-------|---:|-------------------------------------------|
| `e1`  | 4  | Separación icono-texto.                   |
| `e2`  | 8  | Margen lateral de la pantalla inferior.   |
| `e3`  | 12 | Margen lateral de la pantalla superior.   |
| `e4`  | 16 | Separación entre bloques.                 |
| `e6`  | 24 | Alto de la barra de botones.              |

### 4.3 Geometría

- Esquinas rectas en todos los elementos.
- Posiciones y tamaños en píxeles enteros; nada de coordenadas fraccionarias.
- Contorno: 1 px `tinta`.
- Relieve: banda superior de 2 px (clara) y banda inferior de 2 px (oscura).
- Sombra dura: rectángulo `sombra` del mismo tamaño, desplazado 2 px a la derecha y 2 px abajo.

### 4.4 Objetivos táctiles

- Alto mínimo 32 px.
- Separación mínima de 4 px entre objetivos.

---

## 5. Componentes

### 5.1 Superficie en relieve (base de todo)

Orden de dibujo de cualquier botón o panel elevado, todo con `C2D_DrawRectSolid`:

1. Sombra dura (§4.3).
2. Contorno 1 px `tinta` (rectángulo exterior).
3. Relleno plano.
4. Banda superior 2 px, color claro de la variante.
5. Banda inferior 2 px, color oscuro de la variante.

```
  ████████████████████        █ = tinta (contorno)
  █▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀█        ▀ = banda clara
  █     relleno      █▒       ▄ = banda oscura
  █▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄▄█▒       ▒ = sombra dura
  ████████████████████▒
    ▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒▒
```

Paneles no interactivos (barra de botones, paneles de detalle) y pestañas en reposo: relleno
`capa`, contorno 1 px `tinta`, sin relieve ni sombra.

### 5.2 Botón

| Variante   | Relleno     | Banda clara | Banda oscura | Texto / icono |
|------------|-------------|-------------|--------------|---------------|
| Primario   | `clorofila` | `menta`     | `musgo`      | `tinta`       |
| Secundario | `capa_alta` | `capa_luz`  | `sombra`     | `texto`       |
| Peligro    | `coral`     | `#FFB0A3`   | `coral_osc`  | `tinta`       |

- Alto 32 px, padding horizontal 12 px, texto `t_cuerpo`.
- Botones del reproductor: primario 48×48, anterior y siguiente secundarios 40×40, cuadrados.
- Máximo un botón primario por pantalla.
- Botón que se queda encendido (aleatorio y repetir, §7.5): secundario de solo icono, 32×32.
  Encendido se dibuja con el relleno y las bandas del primario (`clorofila`) y lleva bajo el
  icono una marca de 12×2 px en `tinta`, a 6 px del borde inferior: el estado se ve también
  por la forma, como en el interruptor (§5.21). No cuenta como botón primario. Pulsado (§6.3)
  se mueve con su marca.

### 5.3 Fila de lista

```
 ┌──────────────────────────────────────────┐ 41 px
 │ ┌────┐ Título de la canción...     3:42  │  t_cabeza · texto   /  t_meta · texto_2
 │ │ 33 │                                   │
 │ └────┘ Artista                           │  t_cuerpo · texto_2
 └──────────────────────────────────────────┘
   4 px  miniatura 33×33, texto a e2 (8 px) de ella
```

- Reposo: relleno `capa`, contorno 1 px `tinta`, sin relieve, separación 4 px entre filas.
- En foco: relleno `clorofila`, banda inferior 2 px `musgo`; título, artista y duración en
  `tinta`.
- Duración alineada a la derecha, nunca recortada.
- Miniatura de la carátula (`art_small`, 64 px) a 33×33, a 4 px de los bordes izquierdo,
  superior e inferior de la fila, con contorno 1 px `tinta`. El alto de la fila (41 px) es
  justo el título (`t_cabeza`) más el artista (`t_cuerpo`) con 4 px arriba y abajo.
- Mientras carga o si la pista no tiene carátula: cuadrado `capa_alta` del mismo tamaño con
  el icono de nota (16 px) centrado en `texto_2`. El layout de la fila no cambia cuando llega
  la imagen.
- La miniatura aparece sin transición.
- Variante con número (detalle de álbum, §7.11): todas las pistas comparten portada, así que
  en lugar de la miniatura el cuadrado 33×33 `capa_alta` lleva la posición en la lista
  (1, 2, 3…, continua entre discos) en `t_meta` · `texto_2`, centrada. También en la fila en
  foco: el cuadrado sigue siendo `capa_alta` y `tinta` sobre él apenas se leería. Sin
  descarga de miniaturas.
- Variante de colección o artista (Descargas, §7.14, y resultados, §7.4): un álbum, una
  playlist o un artista. En Descargas, con portada, en su esquina inferior izquierda una
  insignia: el icono de disco o de líneas (16 px, `texto` sobre `tinta`). En resultados no hay
  insignia: la segunda línea ya dice qué es. Sin portada, la nota de siempre sin insignia,
  salvo el artista, que lleva el icono de cuenta centrado en lugar de la nota. A la derecha va
  un chevron `>` en lugar de la duración: A la abre, no la reproduce. Se distingue de una
  canción sin depender del color, y los estados de foco no cambian.
- Segunda línea de la variante de colección: en Descargas, lo descargado («Álbum ·
  Canciones: 12», «Playlist · 8 de 40»); en resultados, qué es: «Artista», «Álbum ·
  <artista>» o «Playlist · <propietario>» («Playlist» sin propietario). Sin año: el
  servicio de búsqueda no lo da.
- Variante sin descargar (colección descargada, §7.14): título, artista y número en
  `texto_off`, y a la derecha, en lugar de la duración, el icono de su estado (reloj en
  cola, error si falló). No toma el foco ni responde al toque.
- Cabecera de sección (detalle de artista, §7.11): ocupa el hueco de una fila (41 px) sin
  superficie. Título en `t_cabeza` · `texto`, alineado con la miniatura (a `e1` del borde de
  la fila) y apoyado abajo (a `e2` del borde inferior), con una banda de 2 px `clorofila`
  del ancho del texto en el borde inferior del hueco. Si no cabe, se recorta con «...». No
  toma el foco ni responde al toque; se desplaza y se arrastra con la lista.
  - Con botón (la primera cabecera de un artista con biografía, §7.11): un botón
    secundario cuadrado de solo icono (información), a `e1` del borde derecho y de los
    bordes superior e inferior de la fila; el título se recorta antes. El botón sí toma el
    foco (la cruceta llega a él subiendo desde la primera fila) y responde al toque; el
    resto de la cabecera no. Mientras la biografía está abierta es primario.
- Lanzamiento de la discografía (§7.11): variante de colección, con portada y chevron, sin
  insignia. Segunda línea: tipo y año, «Álbum · 2004», «Sencillo · 2019», «EP · 2021»,
  «Recopilatorio · 2010»; sin año, solo el tipo.

### 5.4 Barra de progreso

- Rectángulo de 8 px de alto con contorno 1 px `tinta`; pista `capa_alta`.
- Descarga: relleno `musgo` por delante del progreso.
- Progreso: relleno `clorofila`.
- Tirador: rectángulo 6×14 px `texto` con contorno 1 px `tinta`, centrado en el extremo del
  progreso. Arrastrado con el táctil: relleno `lima` (estado pulsado, §6.3). En el
  reproductor solo se dibuja cuando se puede saltar (§5.5.1): mientras no, la barra no lo
  lleva. La ficha de la pantalla superior, que no es táctil, lo lleva siempre.
- Actualizar como máximo una vez por segundo, salvo mientras se arrastra: entonces sigue al
  dedo.

### 5.5 Barra de volumen

Igual que la barra de progreso, 6 px de alto, sin capa de descarga y sin tirador.

### 5.5.1 Barras táctiles

- En el reproductor, las dos barras se arrastran con el táctil. Su zona táctil es más grande
  que la barra: todo el ancho (la del volumen, desde la barra, sin la etiqueta «Vol.») y
  desde bajo los tiempos hasta la barra de botones, partida a medio camino entre las dos.
- Tocar dentro de la zona agarra la barra hasta levantar el lápiz, aunque se salga de ella;
  fuera de los extremos cuenta como el extremo.
- Volumen: sigue al dedo en el mismo frame (§6.7).
- Progreso: el tirador y el tiempo transcurrido siguen al dedo; la pista salta a ese punto al
  levantar el lápiz, no antes. Solo con la pista entera descargada (la capa de descarga
  llena) y mientras suena o está en pausa (no cargando ni terminada); antes, la barra no
  tiene tirador y tocarla no mueve nada (mientras suena, una burbuja pide esperar a que se
  descargue entera). Si cambia la pista durante el arrastre, el arrastre se pierde.

### 5.6 Barra de botones

- Franja de 24 px al pie de la pantalla inferior, panel `capa` (§5.1), línea superior 1 px
  `tinta`.
- Cada acción: glifo + etiqueta `t_meta` · `texto_2`.
- Glifo: rectángulo de 14 px de alto, relleno con el color del botón (§2.5), contorno 1 px
  `tinta`, letra en `tinta`. START y SELECT no tienen color propio: relleno `texto_2`.
- Glifo de la cruceta: el mismo rectángulo, 16 px de ancho (lo de un glifo de letra). Como
  START y SELECT, no tiene color propio: relleno `texto_2` con el icono de la cruceta (§5.10)
  en `tinta`; invertido (§6.5), relleno `tinta` e icono `texto_2`. Los triángulos del icono
  miden 4×7 px, del tamaño de una letra.
- Una acción que aparece en unas pantallas y no en otras de la misma vista puede ir pegada al
  margen derecho, para no cambiar de sitio (el «Tipo» de los resultados, §7.4).
- Máximo cuatro acciones. Si no caben en el ancho, se quitan etiquetas desde la última y
  quedan solo sus glifos.

```
 [A] Pausa   [◀▶] Pista   [▲▼] Vol.   [SELECT] Idioma
```

### 5.7 Indicador de carga

- Tres barras de 4×12 px, `clorofila` con contorno 1 px `tinta`, subiendo y bajando en pasos
  de 2 px, 6 frames por paso.
- Solo en pantallas de espera. Nunca en el reproductor con audio sonando.

### 5.8 Aviso

- Superficie en relieve (§5.1) con relleno `coral` (error) o `ambar` (aviso), bandas
  `#FFB0A3`/`coral_osc` o `#FFE79E`/`ambar_osc`.
- Icono 16 px a la izquierda, título `t_cabeza`, explicación `t_cuerpo`, todo en `tinta`.

### 5.9 Burbuja

- Superficie en relieve con relleno `capa_alta`, centrada a 8 px sobre la barra de botones;
  icono 16 px + texto `t_cuerpo` · `texto`.
- Aparece y desaparece sin transición. Visible 60 frames.
- Una nueva del mismo tipo sustituye a la anterior.
- Burbuja de espera: la misma superficie con el indicador de carga (§5.7) en lugar del icono.
  Visible mientras dura la espera (por ejemplo, «Buscando…» en «Búsqueda»), no 60 frames.
- Pueden convivir una burbuja de espera y una normal: la de espera ocupa el sitio de siempre
  y la otra se apila encima, a 8 px de la sombra de la primera.
- Anuncio: para una noticia que nadie pidió y conviene leer (hoy solo «Hay una versión
  nueva», §7.8). Una tarjeta flotante de 40 px de alto (128..168), a `e4` de los lados (x
  16..304), `e2` por encima de donde van las burbujas y «Mostrar más» de Inicio (176..208):
  no tapa ninguno. Relieve del botón primario (relleno `clorofila`, bandas
  `menta`/`musgo`) con su sombra; arriba a la derecha, la cuenta atrás de los segundos que
  le quedan, «(4)», en `t_meta`; el icono de descarga y el texto `t_cuerpo`, centrados
  juntos en horizontal y en vertical (un texto que llegara a la cuenta atrás se corre a
  la izquierda). Todo en `tinta`. Visible 240 frames (4 s). Lo dibuja `main.c` encima de cualquier vista (pestañas, detalles, Ajustes, el
  gestor), por debajo de la barra de pestañas (`announce.h`); no toma la entrada: lo que
  hay debajo sigue respondiendo.

### 5.10 Iconos

- 16×16 (barras, listas) y 24×24 (controles del reproductor). El juego de 24 px es:
  reproducir, pausa, anterior y siguiente (`ICONS_M` en `gen_icons.py`).
- Trazo de 2 px, formas geométricas, extremos rectos, alineados a la rejilla de píxeles, sin
  antialiasing.
- Iconos sobre `clorofila`, `coral`, `ambar`: `tinta`. Sobre `capa`, `capa_alta` y fondo:
  `texto`.
- Conjunto: reproducir, pausa, anterior, siguiente, buscar, cuenta, error, información,
  idioma, nota musical, corazón, inicio (casa), reproducción (ecualizador), ajustes
  (engranaje), aleatorio (dos flechas cruzadas), altavoz (caja, cono y dos ondas: la
  categoría «Reproducción» de Ajustes), deslizadores (tres líneas con su mando: la categoría
  «General»), atrás (chevron a la izquierda: el botón de la cabecera de página, §5.19) y, para las descargas, descargar (flecha a una bandeja), descargada (check),
  en cola (reloj), álbum (disco), playlist (líneas), sin conexión (Wi-Fi tachado),
  sincronizar (dos medios aros con punta de flecha), borrar (aspa), para la barra de estado
  (§5.22), versión nueva (flecha maciza hacia arriba, §5.12), pila (contorno con su borne, que la app rellena), cargando (rayo), Wi-Fi (un
  punto y de uno a tres arcos), auriculares (diadema y dos copas) y temporizador (luna), y
  cruceta
  izquierda/derecha y arriba/abajo (dos triángulos opuestos de 4×7 px, macizos, para el
  glifo de la barra de botones). La lista es la de `gen_icons.py`.
- Embeberlos como arrays C generados (mismo patrón que `ca_bundle.c`).
- El logotipo no es un icono: se carga en tiempo de ejecución desde `romfs:/gfx/logo.png`
  (directorio `romfs/` del repositorio, empaquetado en el `.3dsx` y el `.cia`). PNG RGBA de
  256×128 px como máximo, dibujado 1:1 sin reescalar; sin nombre ni logotipo de Spotify. Si
  no se puede cargar, se muestra el nombre de la app en `t_titulo` · `texto`.

### 5.11 Indicador de desplazamiento

```
 ┌──────────────────────────┐
 │ [⌂]  [⌕]  [▮▮▮]  [⚙]     │  barra de pestañas
 │┌───────────────────────┐▓│  ▓ = tirador `clorofila`
 ││┌──┐ Canción     3:42  │▓│  ░ = pista `capa`
 │└───────────────────────┘░│
 │ ...                     ░│  4 px, pegado al borde derecho
 │──────────────────────────│
```

- Franja de 4 px (`e1`) pegada al borde derecho de la pantalla inferior, entre la barra de
  pestañas y la barra de botones; queda a 4 px del borde derecho de las filas.
- Pista: relleno plano `capa`. Tirador: relleno plano `clorofila`. Sin contorno, sin relieve.
- Alto del tirador proporcional a la parte visible de la lista, con un mínimo de 16 px (`e4`);
  posición proporcional al desplazamiento.
- Solo cuando la lista no cabe entera en pantalla.
- Se actualiza en el mismo frame que el desplazamiento, también durante el arrastre (§6.9).
- No es un control: no responde al toque.

### 5.12 Barra de pestañas

```
 ┌────────┬────────┬────────┬────────┐  32 px
 │   ⌂    │▓▓▓⌕▓▓▓▓│  ▮▮▮   │   ⚙    │  ▓ = activa `clorofila`
 └────────┴────────┴────────┴────────┘
  Inicio   Búsqueda  Reprod.  Ajustes    (sin etiqueta: solo icono)
```

- Franja de 32 px (`TAB_H`, el mínimo táctil) arriba de la pantalla inferior, a todo el
  ancho. Sustituye a la cabecera de 24 px de las vistas.
- Cuatro pestañas de 80 px, en este orden: Inicio (casa), Búsqueda (lupa), Reproducción
  (ecualizador) y Ajustes (engranaje). Cada una lleva solo su icono de 16 px centrado, sin
  texto.
- Reposo: panel `capa` con contorno 1 px `tinta`, icono `texto`.
- Activa: relleno `clorofila`, banda inferior 2 px `musgo`, contorno 1 px `tinta`, icono
  `tinta`.
- Pulsada: relleno `musgo`, icono `tinta`. A diferencia del resto de controles (§6.3), no se
  desplaza: su borde inferior sube 4 px y la pestaña encoge solo hacia arriba. La franja que
  queda debajo se rellena con `fondo_sup`, para que las filas que pasan por debajo de la
  barra sigan ocultas.
- La pestaña activa, sin pulsar, tiene el borde inferior 2 px más arriba mientras está
  seleccionada.
- Táctil (§6.4): la pestaña se pulsa al tocarla y se activa al levantar el lápiz dentro.
- Botones (§6.5): L/R pasan a la pestaña anterior o siguiente, en cualquier pantalla; ZL/ZR
  (solo New 3DS) hacen lo mismo. Ninguna vista usa L/R para otra cosa.
  La pestaña nueva se activa en el mismo frame y muestra el estado pulsado.
- No da la vuelta: en la primera y la última pestaña, el botón hacia fuera no hace nada.
- Se dibuja después de la vista: las filas arrastradas pasan por debajo.
- Marcas fijas junto al icono de una pestaña (16 px, a `e2` del borde derecho, en el color
  del icono), que no se animan (§9): sin sesión, en «Búsqueda» (§7.15); y en «Ajustes»,
  una flecha maciza hacia arriba mientras se conoce una versión nueva que aún no se ha
  visto. Se quita al abrir Ajustes › Actualizaciones, y vuelve si aparece otra versión más
  nueva. Lo visto no se guarda, como tampoco la comprobación (§7.8): en el siguiente
  arranque vuelve hasta que se abra la página o se instale la versión. Es una forma, no un
  color.

### 5.13 Código QR

- Módulos `tinta` sobre un cuadrado `texto` (excepción de §2.6 y §2.7), con contorno 1 px
  `tinta` y sombra dura (§4.3). Sin logotipo en el centro: no se sacrifica corrección de
  errores por decoración.
- Zona tranquila de 4 módulos por cada lado, dentro del cuadrado blanco.
- Escala entera: cada módulo mide un número exacto de píxeles, nunca se reescala.
  - Caja de 148×148 px (`LOGIN_QR_BOX`): 37 módulos × 4 px, es decir, la versión 3 del código
    (29 módulos) más la zona tranquila.
  - Escala mínima de 3 px por módulo (`LOGIN_QR_MIN_SCALE`). Una URL que no quepa a esa escala
    no se muestra como QR, solo como texto.
- Corrección de errores: la más alta que quepa en la versión más pequeña que admite la URL.
- Se codifica una vez por URL (`qrcodegen`, `source/deps/`) y se pinta por tramos: un
  `C2D_DrawRectSolid` por cada racha horizontal de módulos oscuros.
- Solo lleva la URL de verificación con el código de usuario, nunca el código de dispositivo,
  que es secreto.

### 5.14 Enlace

Texto que abre otra pantalla al tocarlo (título, artista, álbum y posición en la cola en
«Reproducción», §7.5). Un enlace no es un botón:

- Zona táctil de 32 px de alto (§4.4) alrededor del texto, que se dibuja en su sitio de
  siempre y con su estilo de siempre.
- Reposo: solo el texto, sin panel, contorno ni relieve.
- Pulsado (§6.3): el texto pasa a `lima` con un subrayado `lima` de 2 px (`BEVEL_W`) bajo
  él. Sin panel, sin desplazamiento. `lima` es el único acento con contraste ≥ 4.5:1 sobre
  los dos tonos del fondo (4.78 y 5.96; `clorofila` da 3.74).
- Sin estado de foco: solo táctil. Se activa al levantar el lápiz dentro (§6.4).
- Deshabilitado (sin destino, por ejemplo una pista sin URI de álbum): no responde y no
  cambia de aspecto.

### 5.15 Texto que rueda

Para un dato que no cabe en su línea: en la ficha de detalle (§7.12) y en la de lo que suena
(§7.5) de la pantalla superior, y en el título, el artista y el álbum del reproductor, abajo
(§7.5). La biografía de un artista no rueda: un párrafo que se mueve no se puede leer
(§7.12).

- Empieza quieto en su sitio durante 1,5 s (`MARQUEE_PAUSE_MS`).
- Después se desplaza a la izquierda a 30 px/s (`MARQUEE_SPEED`), seguido de una copia del
  mismo texto 48 px (`MARQUEE_GAP`, 2·`e6`) por detrás. Cuando la copia llega a donde
  empezaba el original, vuelve a esperar: el salto no se ve.
- Recortado a su columna con el scissor de la GPU: no pisa la carátula, el margen ni el
  texto de al lado.
- Cada línea rueda por su cuenta; las que caben no se mueven. Vuelve a empezar al cambiar
  de documento.
- Lógica pura en `marquee_logic.h`.

### 5.16 Tesela

La fila de lista (§5.3) en compacto, de una sola línea, para rejillas de 1, 2 o 3 columnas
(las playlists de «Inicio», §7.7).

```
 ┌─────────────────────────┐ 32 px (TILE_H = TOUCH_MIN)
 │ ┌──┐ Nombre de la play...│ t_cuerpo · texto
 │ └──┘                    │
 └─────────────────────────┘
   4 px  portada 24×24, texto a e2 (8 px) de ella
```

- Alto 32 px: el mínimo táctil (§4.4), así que cada tesela es un objetivo válido.
- Portada 24×24 (`TILE_COVER`) a 4 px de los bordes izquierdo, superior e inferior, con
  contorno 1 px `tinta`; sin imagen, cuadrado `capa_alta` con el icono de nota centrado,
  como la fila (corazón para «Canciones que te gustan», flecha para «Descargas»). El layout
  no cambia al llegar la imagen.
- Nombre en `t_cuerpo` · `texto`, una línea, recortado con `...` (§3.3), a `e2` de la
  portada y con `e2` de margen derecho. Sin nombre: «(sin titulo)».
- Estados idénticos a la fila (§5.3, §6.3): reposo `capa` con contorno; en foco `clorofila`
  con banda inferior `musgo` y texto `tinta`; pulsada, desplazada 2 px y relleno `musgo`.
  Fila y tesela comparten el dibujo (`ui_item_frame` en `draw.c`).
- Rejilla: 304 px de ancho útil (320 − 2·`e2`) y separación `GRID_GAP` = 4 px en ambos ejes.
  El resto de la división va a las primeras columnas:

  | Columnas | Anchos      | x de cada columna | Texto útil por tesela |
  |---------:|-------------|-------------------|-----------------------|
  | 1        | 304         | 8                 | 260 px                |
  | 2        | 150, 150    | 8, 162            | 106 px                |
  | 3        | 99, 99, 98  | 8, 111, 214       | 55 / 54 px            |

- Cinco filas de teselas caben exactas entre las barras (4 + 5·32 + 4·4 + 4 = 184 px), como
  las cuatro filas de resultados. Desplazamiento por filas enteras, arrastre (§6.9) e
  indicador (§5.11) como en las listas.
- Lógica pura en `grid_logic.h`; widget en `tile_grid.[ch]`.

### 5.17 Selector de tipo (pantalla superior)

```
 SUPERIOR (400×240)
 ┌──────────────────────────────────────┐
 │                                      │ 0..24   margen
 │ [▓♪ 20▓][ ☺ 12 ][ ◉ 12 ][ ≡ 12 ]     │ 24..48  franja
 │ ┌──────────┐                         │
 │ │ portada  │  Nombre (t_titulo)      │ 56..216 ficha de §7.12
 │ │ 160×160  │  Álbum · Artista ...    │
 │ └──────────┘                         │ 216..240 margen
 └──────────────────────────────────────┘
```

- Con la barra de estado (§5.22) el bloque se centra bajo ella: franja en y 34..58,
  portada en y 66..226, 14 px libres arriba y abajo.
- Franja de x 12 a 388 (`e3` de margen) y 24 px de alto (`RESULTS_STRIP_H` = `e6`). Con
  ella, la ficha de §7.12 baja: franja, `e2` y portada (24 + 8 + 160 = 192 px) van
  centradas juntas en la altura, con 24 px arriba y abajo sin barra de estado: franja en y 24..48
  (`results_strip_y`), portada en y 56..216 (`results_card_y`), y el texto de la ficha
  centrado junto a la portada, como siempre (alineado arriba con el mini reproductor,
  §5.18).
- **No es un control:** en la pantalla superior no hay táctil, y el tipo se cambia en la
  inferior con izquierda/derecha (§6.6) o deslizando sobre la lista (§7.4). Por eso basta
  con 24 px de alto.
- Un segmento por tipo que ofrece la búsqueda, separados 4 px (`GRID_GAP`); el resto de la
  división va a los primeros, como en la rejilla:

  | Tipos | Anchos           | x de cada segmento |
  |------:|------------------|--------------------|
  | 4     | 91, 91, 91, 91   | 12, 107, 202, 297  |
  | 3     | 123, 123, 122    | 12, 139, 266       |

- Contenido centrado: icono 16 px (nota, cuenta, disco, líneas) + `e1` + recuento en
  `t_meta`. Sin nombre: no cabe en 91 px en los dos idiomas, y la ficha ya dice el tipo.
- Estados:
  - En reposo: `capa` con contorno 1 px `tinta`, sin relieve (§5.1). Icono y número en
    `texto`.
  - Activo: relleno `clorofila`, banda inferior 2 px `musgo` (`RESULTS_BAND_H`), contorno
    `tinta`. Icono y número en `tinta`.
  - Sin resultados: `capa`, icono y número en `texto_off` (§2.6). Izquierda/derecha se lo
    saltan.
- **Empujón:** al intentar pasar del primer o del último tipo con resultados, el segmento
  activo se desplaza `EDGE_SHIFT` (3 px) hacia ese lado durante `ANIM_EDGE` (6) frames y
  vuelve, por encima de su vecino.
- Solo en «Búsqueda», con la lista de resultados en pantalla y sin detalle abierto.
  Buscando, con error, vacío o antes de buscar, la superior es la de siempre.
- El spinner de descarga (centro de la pantalla) puede taparla: va encima de todo. Con
  el mini reproductor en pantalla, el spinner va dentro de él (§5.18).
- Lógica pura en `results_logic.h` (`results_strip_layout`) y `top_logic.h`
  (`top_shows_strip`); dibujo en `top_strip.[ch]`.

### 5.18 Mini reproductor (pantalla superior)

```
 SUPERIOR (400×240), ficha sola
 ┌──────────────────────────────────────────────┐
 │                                              │ 0..40 margen
 │ ┌──────────┐  Nombre (t_titulo)              │ 40 textos desde arriba
 │ │          │  líneas t_cuerpo ...            │
 │ │ portada  │                                 │ textos ≤ 152
 │ │ 160×160  │  x 188                     388  │
 │ │          │ ┌──────────────────────────────┐│ 160
 │ │          │ │┌──┐ Título de la can...    ≡ ││ t_cuerpo · texto / icono 16
 │ │          │ ││32│ Artista                 ││ t_meta · texto_2
 │ │          │ │└──┘                          ││
 │ └──────────┘ │▓▓▓▓▓▓▓▓▓▓░░░░░░░░░░░░░░░░░░░░││ 200 = borde de la portada
 │              └──────────────────────────────┘│
 │                                              │ 200..240 margen
 └──────────────────────────────────────────────┘
```

Lo que suena, en la esquina inferior derecha, mientras la pantalla superior muestra otra
cosa: la ficha de un detalle o de una vista previa (§7.12), también bajo la franja de tipos
(§5.17), el gestor de descargas (§7.13) y las páginas de Ajustes (§7.8). La biografía
completa no lo lleva: es una página para leer.

- **No es un control:** la pantalla superior no tiene táctil y no lleva ningún botón. Pausar
  y saltar se hace en «Reproducción» (§7.5).
- Siempre 200×40 y en la esquina inferior derecha, con esa esquina sobre lo que tiene al
  lado; lo demás se aparta para dejarle sitio, y solo mientras se ve:

  | Pantalla | Panel | Esquina |
  |----------|-------|---------|
  | Ficha sola (§7.12) | x 188, y 160 | Abajo, el de la portada (y 200); a la izquierda, la columna de textos (x 188); a la derecha, `e3` |
  | Ficha bajo la franja (§5.17) | x 188, y 176 | Igual: la portada acaba en y 216 |
  | Gestor de descargas (§7.13) | x 184, y 184 | Los bordes derecho e inferior de su panel (`e4`) |

- En la ficha, texto arriba y mini abajo: mientras se ve el mini, el bloque de textos
  cuelga del borde superior de la portada y el mini apoya en el inferior, así que los dos
  márgenes de la ficha (40 px arriba y abajo) quedan iguales. Sin mini, el bloque vuelve a
  centrarse en la altura de la portada.
- Sin nada en reproducción (o tras un error) no hay mini y nada se aparta.

Dentro del panel, en píxeles desde su esquina superior izquierda (en la ficha sola, sumar
188 en x y 160 en y):

| Elemento | Rect / posición | Nota |
|----------|-----------------|------|
| Panel | 0, 0, 200×40 | Panel no interactivo (§5.1): `capa`, contorno 1 px `tinta`, sin relieve ni sombra. Del ancho de la columna de textos de la ficha |
| Carátula | 4, 4, 32×32 | A `e1` dentro del panel, contorno 1 px `tinta`; sin imagen, `capa_alta` con la nota (16 px) centrada |
| Textos | x 44, 124 px de ancho | A `e2` de la carátula y hasta `e2` antes del icono |
| Título | cy 12 | `t_cuerpo` · `texto`, recortado con «...» (§3.3, sin rodar) |
| Segunda línea | cy 27 | `t_meta` · `texto_2`: el artista, recortado |
| Icono de estado | 176, 12, 16×16 | Centrado en la altura de la carátula, a `e2` del borde derecho; `texto` sobre `capa` (§5.10). En su sitio, el spinner mientras carga |
| Banda de progreso | 1, 37, 198×2 | Las dos filas interiores de abajo del panel (la de encima queda libre bajo la carátula): pista `capa_alta`, progreso `clorofila`, sin tirador ni capa de descarga |

Las dos líneas se centran como bloque en la altura de la carátula con las alturas reales de
línea (15 y 14 px con la fuente del sistema: cy 12 y 27).

| Fase del reproductor | Segunda línea | Icono | Banda |
|----------------------|---------------|-------|-------|
| Cargando (descarga al 0 %) | artista | el spinner de descarga, en pequeño | vacía |
| Sonando | artista | reproducción (ecualizador) | progreso |
| En pausa | artista | pausa | progreso |
| Terminada | «Pista terminada» | ninguno | llena |
| Sin nada o con error | — no hay mini | | |

- Sin título, «(sin título)»; sin artista, «(artista desconocido)».
- Sale también si el detalle es la misma canción que suena: una sola regla, y la banda de
  progreso es información que la ficha no da.
- Imagen: la textura de la carátula de lo que suena, reducida a 32×32, sin descargas ni
  texturas nuevas. Solo se dibuja: nunca pide otra imagen, porque el reproductor la espera
  antes de preparar la pista.
- Spinner: mientras la descarga de la pista está al 0 % (cargando, o sonando sin nada
  descargado aún), el spinner de descarga gira en el sitio del icono en lugar de en el
  centro de la pantalla: el mismo anillo de 8 bloques, con bloques de 4 px (`e1`)
  separados 2 px (`SPINNER_MINI_*`), 16×16 justos; `clorofila` el encendido, `musgo` el de
  detrás y `capa_alta` el resto, con contorno 1 px `tinta`, sin velo (está sobre `capa`).
  Avanza cada `LOADER_STEP` frames, como el grande. En las pantallas sin mini, el spinner
  sigue en el centro, como siempre (§2.7).
- La franja de tipos no lo toca.
- La raíz de Ajustes no lo lleva (§7.8); sus páginas sí, en la misma esquina que el gestor.
- Nada más se anima en él (§8): ni marquesina ni indicador de carga.
- Lógica pura en `now_layout.h` (`now_mini_*`, un rectángulo por pantalla) y `top_logic.h`
  (`top_shows_mini`); dibujo en `top_mini.[ch]`.

### 5.19 Cabecera de página

La primera línea de una página de Ajustes (§7.8): dice dónde se está, con un tamaño que la
pone por encima de las opciones, y vuelve un nivel.

```
 │ ┌─┐                      │
 │ │<│ Descargas            │ 36..68: botón 24×24 (40..64) y el nombre en t_titulo
 │ └─┘                      │
 │──────────────────────────│ 70: regla 1 px `capa_luz` a lo ancho del contenido
 │[Gestor de descargas    >]│ 72..: las filas, en t_cuerpo
```

- `{e2, 36, 304, 32}`. A la izquierda, un botón secundario cuadrado de 24×24 (`e6`, §5.2)
  con el icono de atrás (chevron a la izquierda, `texto`), centrado en el alto: más pequeño
  que una fila, para que mande el nombre. A `e3` de él, el nombre de la página en
  `t_titulo` · `texto`, centrado en el alto y recortado con «...» si no cabe (los selectores
  llevan el nombre de su elección, que puede ser largo).
- Debajo, a 2 px de la cabecera (bajo la sombra y el borde de foco del botón), una regla de
  1 px `capa_luz` a lo ancho del contenido: separa la cabecera de las filas.
- Jerarquía: el título va en `t_titulo`; las etiquetas de las filas, en `t_cuerpo` (§5.20),
  y los valores, en `t_cuerpo` · `texto_2`. Nada en la página es tan grande como su nombre.
- Solo el botón vuelve atrás: su zona táctil es un cuadrado de 32×32 (§4.4) desde el borde
  izquierdo de la cabecera, que acaba antes del nombre. Tocar el nombre no hace nada.
- Toma el foco como cualquier botón (§6.2): ▲ desde la primera fila llega a él, y es el
  extremo de arriba (▲ otra vez da el empujón de §6.6); ▼ vuelve a la primera fila. Con
  el foco en él, A sube un nivel y la barra dice `[A] Volver`; la pantalla superior muestra
  «Volver» como fila en foco. Al entrar en una página el foco va a su primera fila, no al
  botón. B sube desde cualquier fila y muestra el botón pulsado (§6.5).
- Se desplaza con la página, regla incluida: es su primer elemento.

### 5.20 Fila de ajuste

Una opción de Ajustes (§7.8), con su tipo a la vista.

```
 ┌──────────────────────────────────────────┐ 32 px
 │ Salida de sonido               Estéreo > │  t_cuerpo · texto / texto_2, `>` t_meta
 └──────────────────────────────────────────┘
```

- 32 px de alto (`TOUCH_MIN`), a lo ancho del contenido, `e1` entre filas.
- Reposo, foco y pulsada como la fila de lista (§5.3) y la tesela (§5.16): `capa` con
  contorno `tinta`; en foco `clorofila` con banda inferior 2 px `musgo` y todo en `tinta`;
  pulsada, desplazada 2 px y `musgo`.
- Etiqueta en `t_cuerpo` · `texto` a `e2` del borde izquierdo; nunca se recorta. A la
  derecha, a `e2` del borde, lo que dice el tipo:

  | Tipo | Derecha | A / toque |
  |------|---------|-----------|
  | navegación | su resumen (si lo hay) y `>` | abre la página o la vista |
  | elección | el valor y `>` | abre el selector |
  | interruptor | el interruptor (§5.21) | lo cambia al momento |
  | acción | nada | la ejecuta |
  | opción de un selector | el check (icono de descargada) si es la elegida | la elige y vuelve |

- Valor y resumen en `t_cuerpo` · `texto_2`, alineados a la derecha a `e2` del `>`
  (`t_meta` · `texto_2`), recortados con «...» si no caben.
- El tipo no se distingue por el color: lo dicen el `>`, el interruptor o su ausencia.
- Deshabilitada (§6.1): texto `texto_off`; la cruceta la salta y el toque no hace nada.
- Cabecera de sección dentro de una página: 24 px (`e6`) sin superficie, en `t_meta` ·
  `texto_2`; no toma el foco y acompaña a la fila de debajo al desplazar.

### 5.21 Interruptor

```
 ┌────────────┐
 │▪▪          │  apagado: pista `sombra`, mando `texto_2` a la izquierda
 └────────────┘
 ┌────────────┐
 │          ▪▪│  encendido: pista `clorofila`, mando `tinta` a la derecha
 └────────────┘
```

- Pista de 28×16 px con contorno 1 px `tinta`, centrada en la fila y a `e2` de su borde
  derecho. Mando de 12×12 a 1 px del contorno.
- La posición del mando dice el estado sin depender del color: en la fila en foco
  (`clorofila`) la pista encendida es del mismo color y solo la separa su contorno.
- No es un control por sí mismo: lo cambia su fila (A o toque).

### 5.22 Barra de estado

```
 SUPERIOR (400×240), barra visible
 ┌──────────────────────────────────────────────────────────┐
 │▓21:47  ◠◠◠  🎧▓▓▓▓▓▓☾ 12 min  ↓ 3▓▓▓▓▓▓▓▓▓▓⚡▮▮▮▯ 87 %▓│ 0..19  banda `capa` (cy 10)
 │██████████████████████████████████████████████████████████│ 19     línea 1 px `tinta`
 │                                                          │ 20..24 e1
 │ ┌──────────┐  Título (t_titulo)                          │ 24..   contenido
```

En las páginas de Ajustes y el gestor, el panel empieza en y 36: `e4` bajo la línea, el
mismo hueco que deja abajo con el borde de la pantalla (§7.8, §7.13).

- Banda a todo el ancho, y 0..20 (`STATUS_H`): un panel no interactivo (§5.1), relleno
  `capa` en y 0..19 y su borde de 1 px `tinta` en y 19, el lado que toca la vista. Sin
  relieve ni sombra: no es un control. Es el reflejo de la barra de pestañas de la inferior
  (§5.12) y de la barra de botones (§5.6), con la línea del lado contrario. Opaca: tapa el
  fondo y el velo de la raíz de Ajustes (§7.8), y sobre ella valen las combinaciones de
  `capa` (§2.6). Todo centrado en y 10. Los iconos de la barra son propios: caja de 16×16
  en y 2..18, pero dibujados solo en sus filas 3..12 (10 px de alto, y 5..14), así quedan
  5 px libres arriba y 4 sobre la línea. Sin escalar: la rejilla de píxeles no se emborrona.
  El Wi-Fi tachado y la flecha de descargar tienen aquí su versión pequeña (`BAR_OFFLINE`,
  `BAR_DOWNLOAD`); las de la barra de pestañas y las listas no cambian.
- Tres grupos; `e2` entre elementos y `e1` entre un icono y su texto (`status_layout.h`):
  - A la izquierda, desde x 12 (`e3`): hora, Wi-Fi y auriculares.
  - En el centro, centrado en x 200: temporizador y descargas.
  - A la derecha, alineado en x 388: todo lo de la batería (rayo, pila, porcentaje).
- Hora: `HH:MM` en 24 h, `t_cuerpo` · `texto`. Sale del reloj de la consola, que guarda la
  hora local: es la del menú HOME.
- Batería, sola a la derecha: el icono de la pila (contorno, `texto`) con un
  relleno de 6 px como mucho (x 4..9, y 6..9 del icono) proporcional a la carga, `texto`
  o `clorofila` con el cargador puesto (como se llena la barra de progreso: el único acento
  de la barra); a `e1` a su derecha el porcentaje en `t_meta` · `texto` («87 %» en
  español, «87%» en inglés), y con el cargador puesto el rayo pegado a su izquierda, a
  2 px del contorno (se coloca por las columnas que dibuja, no por su caja).
  - El porcentaje sale del MCU (`mcu::HWC`), leído cada 10 s; si la consola no deja abrir
    ese servicio, solo la pila, con el nivel de `ptm` (0..5, cada segundo).
  - Estados:

    | Estado | Con porcentaje / solo nivel | Aspecto |
    |--------|-----------------------------|---------|
    | Normal | > 20 % / nivel ≥ 2 | Pila y porcentaje sobre el fondo |
    | Baja | ≤ 20 % / nivel 1, sin cargador | Pila y porcentaje en un chip plano `ambar` (y 1..18, una fila libre sobre la línea; `e1` a cada lado) con contorno 1 px `tinta` y contenido `tinta`, como un segmento de §5.17 |
    | Crítica | ≤ 10 % / nivel 0, sin cargador | Igual, en `coral` |
    | Con cargador | cargando o llena | Rayo; nunca chip |
- Wi-Fi, a la derecha de la hora: el abanico entero (punto y tres arcos) en `texto_off` y,
  encima, los arcos encendidos según la intensidad (`osGetWifiStrength`) en `texto`, como
  se lee la señal en cualquier teléfono. Sin conexión (AC lo dice, una vez por
  segundo), el icono de Wi-Fi tachado. Con conexión y la intensidad a 0, un arco: la
  intensidad puede leerse 0 con la conexión arriba.
- La barra dice si hay **radio**; la marca de la pestaña «Búsqueda» (§7.15), si hay
  **sesión** con Spotify. Pueden no coincidir (Wi-Fi bueno y Spotify sin responder), y por
  eso se mantienen las dos.
- Auriculares, tras el Wi-Fi: su icono en `texto` mientras
  están puestos.
- Grupo del centro, colocado de izquierda a derecha y centrado en x 200:
  - Temporizador de apagado (§7.8): la luna y los minutos que quedan, `t_meta` · `texto`
    («12 min»), los mismos que dice su fila; con «Al acabar la canción», la luna sola.
  - Descargas: la flecha de descargar y el número de las que esperan (en cola o en curso),
    `t_meta` · `texto`. Sin ninguna, nada.
  - En el peor caso ocupa x 145..256; la izquierda llega a x 100 y la batería empieza en
    x 313: no se tocan. Si algún día quedara a menos de `e2` de un lado, el grupo del
    centro no se dibuja.
- No se muestran la fecha, el volumen físico (es el deslizador de la consola), el espacio
  libre en la SD (está en el gestor, §7.13, y leerlo es lento) ni la sesión con Spotify (la
  marca de §7.15).
- Se muestra en todas las vistas de las pestañas, encima de lo que dibujen y debajo del
  spinner de descarga. No en el arranque ni en el emparejamiento (§7.2, §7.3).
- Se muestra u oculta en Ajustes › General › Barra de estado (§7.8); visible por defecto.
  Oculta, la superior es exactamente la de siempre y el estado de la consola no se lee.
- Nada se anima. Con la barra visible y las pantallas encendidas, el estado se lee una vez
  por segundo (`STATUS_POLL_MS`); la superior solo marca `dirty` cuando cambia lo que se
  dibuja (§9). Sus textos se parsean solo al cambiar.
- Tras despertar, la hora puede ir hasta 1 s atrasada: se lee en la siguiente vuelta.

---

## 6. Estados e interacción

### 6.1 Estados de un control

| Estado         | Aspecto                                                                 |
|----------------|-------------------------------------------------------------------------|
| Reposo         | Superficie en relieve completa (§5.1).                                  |
| Foco           | Reposo + borde de foco (§6.2).                                          |
| Pulsado        | Ver §6.3.                                                               |
| Deshabilitado  | Relleno `capa`, contorno `tinta`, sin relieve ni sombra, texto e icono `texto_off`. |

### 6.2 Borde de foco

- Rectángulo de 2 px `lima` por fuera del contorno, separado 1 px de él.
- Aparece en el mismo frame en que el control recibe el foco.

### 6.3 Estado pulsado (obligatorio en todo control)

Al detectar la pulsación, en el mismo frame:

- El control entero (contorno, relleno, bandas y contenido) se desplaza 2 px a la derecha y
  2 px abajo, ocupando el sitio de su sombra.
- La sombra dura no se dibuja.
- Las bandas se intercambian: oscura arriba, clara abajo.
- El relleno pasa a su color oscuro: `clorofila` → `musgo`; `capa_alta` → `capa`;
  `coral` → `coral_osc`.

Duración:

- Se mantiene mientras el botón o el lápiz sigan pulsados.
- Duración mínima visible: 6 frames, aunque se suelte antes.
- Al terminar, vuelve a reposo en un solo frame.

### 6.4 Pulsación táctil

- Pulsado al tocar dentro del control.
- La acción se ejecuta al levantar el lápiz dentro del control.
- Si el lápiz sale del control antes de levantarse: volver a reposo y no ejecutar la acción.
- Tocar fuera de cualquier control: sin respuesta.

### 6.5 Pulsación con botones físicos

- La acción se ejecuta al pulsar (`hidKeysDown`).
- El control en pantalla asociado al botón muestra el estado pulsado (§6.3) con la misma
  duración.
- El glifo de ese botón en la barra de botones se invierte durante el mismo tiempo: relleno
  `tinta`, letra en el color del botón, desplazado 1 px abajo.
- X abre el detalle de la canción en foco en las listas (resultados, álbum y artista, §7.4
  y §7.11). No tiene control en pantalla: solo se invierte su glifo en la barra de botones.
- Si la acción no tiene control en pantalla (SELECT idioma, START salir, cambio de volumen
  fuera del reproductor), mostrar una burbuja (§5.9) con el resultado: «English», «Volumen 60 %».
  START, con la sesión iniciada, sale a la segunda pulsación: la primera muestra la burbuja
  que la pide.
  En Ajustes, si la fila Idioma o su selector están en pantalla, SELECT los usa como control:
  la fila (o la opción del idioma nuevo) muestra el estado pulsado y el valor nuevo; en las
  demás páginas, la burbuja.
- L/R y ZL/ZR cambian de pestaña: la pestaña nueva se activa y muestra el estado pulsado
  (§5.12) con la misma duración. No tienen glifo en la barra de botones.

### 6.6 Cruceta en listas

- El foco se mueve en el mismo frame de la pulsación.
- La nueva fila pasa al estado en foco (§5.3).
- Al intentar pasar del primer o último elemento: la fila en foco se desplaza 3 px en esa
  dirección durante 6 frames y vuelve. La cola no da la vuelta.
- El desplazamiento de la lista se aplica sin transición.
- Si un arrastre dejó filas cortadas (§6.9), la pulsación ajusta antes la lista a filas
  enteras: con botones siempre se ven 4 filas completas.
- En la lista de resultados, izquierda/derecha cambian de tipo (§7.4): sin dar la vuelta y
  saltando los tipos vacíos. En el extremo no pasa nada y el glifo de la cruceta se invierte
  mientras se pulsa. En las demás listas de 1 columna saltan 4 filas. L/R son de la barra de
  pestañas.
- Si además la fila en foco quedó cortada o fuera de la vista, esa primera pulsación (cruceta,
  A o X) solo devuelve la lista a ella: no mueve el foco, ni cambia de tipo, ni reproduce, ni
  abre el detalle.
  A y X muestran igualmente su glifo pulsado (§6.5).
- En una rejilla de teselas (§5.16), arriba/abajo cambian de fila y conservan la columna (si
  la fila de destino es más corta, al último de esa fila); izquierda/derecha cambian de
  columna dentro de la fila. Con 1 columna, izquierda/derecha saltan una página. En los bordes no hay vuelta: la tesela se desplaza 3 px hacia ese lado durante
  6 frames.
- En una lista con secciones (artista, §7.11), la cruceta salta las cabeceras; la primera
  fila de una sección trae su cabecera a la vista.
- En Ajustes (§7.8), izquierda/derecha solo actúan sobre una elección: pasan a la opción
  anterior o siguiente sin abrir el selector y sin dar la vuelta; en el extremo, la fila se
  desplaza 3 px hacia ese lado y el glifo de la cruceta se invierte mientras se pulsa. En
  el resto de filas no hacen nada: las páginas son cortas.

### 6.7 Volumen

- Arriba/abajo actualiza la barra de volumen en el mismo frame.
- En el reproductor, el glifo ▲▼ de la barra de botones se invierte (§6.5).
- En el reproductor solo la cruceta: el botón deslizante desplaza la letra (§7.5).

### 6.8 Reproducir / pausa

- El icono del botón central cambia en el mismo frame que el estado de audio.
- El botón central muestra el estado pulsado (§6.3) tanto con A como con toque.

### 6.9 Arrastre en listas

- Un toque sobre la lista pasa a ser un arrastre cuando el lápiz se desplaza 8 px (`e2`) en
  vertical desde donde tocó.
- Al empezar el arrastre, la fila tocada vuelve a reposo en ese frame y no ejecuta su acción
  (§6.4).
- Durante el arrastre la lista sigue al lápiz píxel a píxel, sin pasar del primer ni del
  último elemento. Las filas que entran o salen quedan cortadas por la barra de pestañas y la
  barra de botones; puede asomar una quinta fila.
- Solo empieza un arrastre el toque que cae dentro de la lista; el que cae en la barra de
  pestañas es de la barra.
- Al levantar el lápiz, la lista se queda donde está, aunque alguna fila quede cortada por
  la barra de pestañas o la barra de botones.
- El foco se queda en su fila aunque el arrastre la corte o la saque de la vista. La ficha
  de la pantalla superior sigue mostrando esa canción.
- Tocar una fila, cortada o no, la pone en foco sin mover la lista.
- En cuanto se usa la cruceta o A, la lista vuelve a filas enteras (4 a la vista) con la
  fila en foco visible, en el mismo frame y sin transición (§6.6).
- Inercia: si el lápiz se levanta mientras se movía (3 px por frame o más, `FLING_MIN`, con
  24 como tope por gesto), la lista sigue 16 frames (`FLING_FRAMES`, ≈ 270 ms) frenando de forma
  uniforme, sin pasar del primer ni del último elemento. Un toque mientras se mueve solo la
  detiene: no pulsa lo que hay debajo (desde ese toque se puede volver a arrastrar).
  Cualquier botón la detiene también. Vale para todas las listas, la rejilla de teselas,
  Ajustes y el gestor. Solo pide frame mientras se mueve (§9). Lógica pura en
  `list_logic.h` (`list_fling`).
- Gestos seguidos en el mismo sentido se suman, hasta 72 px por frame (`FLING_BOOST_MAX`):
  una lista larga se recorre con pocos gestos. La velocidad se recuerda 40 frames
  (`FLING_CARRY`) desde que la lista para o se la detiene con el lápiz; un botón la olvida.
- En los resultados de búsqueda, un gesto que empieza claramente en horizontal (más de
  1,5 px en horizontal por cada uno en vertical) no es un arrastre: cambia de tipo (§7.4).

---

## 7. Pantallas

### 7.1 Fondo común

Ambas pantallas: degradado vertical `fondo_sup` → `fondo_inf` a pantalla completa.

### 7.2 Arranque / sesión

Conectando:

```
 SUPERIOR 400×240                          INFERIOR 320×240
 ┌────────────────────────────────┐        ┌──────────────────────────┐
 │                                │        │                          │
 │          [logotipo]            │        │  Autenticando con el     │ t_cuerpo · texto
 │          (cy 96)               │        │  access point...         │
 │                                │        │       Paso 3 de 5        │ t_meta · texto_2
 │            ▣ ▣ ▣               │        │                          │
 │            ▣   ▣  (cy 196)     │        │──────────────────────────│
 │            ▣ ▣ ▣               │        │ [SELECT] English         │
 └────────────────────────────────┘        └──────────────────────────┘
```

- Superior: logotipo centrado en y 96 y, debajo, el spinner de anillo (`ui_spinner_ring`)
  centrado en y 196, sin velo (§2.7). Es el mismo spinner que la descarga de una pista, para
  que «cargando» se vea igual en toda la aplicación.
- Inferior: la etapa actual en `t_cuerpo` · `texto` y «Paso n de N» en `t_meta` · `texto_2`,
  centrados (pantalla de un único mensaje, §3.3). Son 5 pasos con la credencial guardada y 6
  si hay que emparejar.
- Solo se redibuja cuando avanza el spinner (cada `LOADER_STEP` frames) o cuando cambia la
  etapa o el idioma.
- La sesión arranca en un hilo de trabajo: la pantalla sigue animándose y respondiendo a
  SELECT durante los handshakes TLS.

Error:

```
 SUPERIOR 400×240                          INFERIOR 320×240
 ┌────────────────────────────────┐        ┌──────────────────────────┐
 │                                │        │ ┌──────────────────────┐ │
 │          [logotipo]            │        │ │ ! Categoria          │ │ aviso coral (§5.8)
 │                                │        │ │ Detalle del error,   │ │
 │            ┌─────┐             │        │ │ ajustado.            │ │
 │            │  !  │  coral      │        │ └──────────────────────┘ │
 │            └─────┘             │        │ [ Reintentar ][Emparejar]│ 32 px
 └────────────────────────────────┘        │──────────────────────────│
                                           │ [A] Reintentar [Y] Empar.│
                                           └──────────────────────────┘
```

- Superior: el spinner se sustituye por un cuadrado en relieve `coral` del mismo tamaño
  (44 px) con el icono de error en `tinta`.
- Inferior: un aviso de error (§5.8) a todo el ancho útil, con la categoría como título y el
  detalle como cuerpo ajustado. El aviso crece con el texto hasta el espacio disponible.
- Debajo, dos botones de 32 px en una fila: **Reintentar** (primario) y **Emparejar**
  (secundario), separados por `e4`. La cruceta mueve el foco entre ellos y el táctil los activa
  al levantar el lápiz.
- Barra de botones: `[A]` pulsa el botón con el foco y su etiqueta dice cuál, `[Y]` empareja,
  `[START]` sale y `[SELECT]` cambia de idioma. Si la barra no cabe, se quitan etiquetas
  desde la última y quedan solo los glifos (en español pierden la etiqueta START y SELECT).
- Error fatal (sin red: `socInit`, `psInit` o TLS): sin botones; la barra solo tiene START y
  SELECT.

### 7.3 Emparejamiento

```
 SUPERIOR 400×240
 ┌──────────────────────────────────────┐
 │          Vincula tu cuenta           │ t_cabeza · texto, centrado
 │ ┌──────────────────────────────────┐ │ panel capa, x 12..388
 │ │            Tu codigo             │ │ t_meta · texto_2
 │ │              JDDHV3              │ │ t_titulo × 1.5 · texto
 │ │         spotify.com/pair         │ │ t_cabeza · lima
 │ │  Abrela en el movil o el         │ │ t_cuerpo · texto_2, centrado
 │ │  ordenador, inicia sesion,       │ │
 │ │  escribe el codigo y acepta.     │ │
 │ └──────────────────────────────────┘ │
 └──────────────────────────────────────┘

 INFERIOR 320×240
 ┌──────────────────────────────┐
 │ ┌────────────┐ Tambien puedes│ t_cuerpo · texto, ajustado a 144 px
 │ │ ▀▄█▀▄ ▄▀█▄ │ escanear el   │
 │ │ █▄▀ QR ▄▀█ │ codigo QR para│
 │ │ ▄▀█▄▀▄█▀▄▀ │ iniciar sesion│
 │ └────────────┘ ▮▮▮ Esperando │ indicador §5.7 + t_meta · texto_2
 │──────────────────────────────│
 │ [B] Cancelar [SELECT] English│
 └──────────────────────────────┘
```

- Superior: el código grande es la vía principal. La URL corta sale de `verification_uri`
  quitando el esquema y el `www.`, y va en `lima` dentro del panel `capa` (§2.6).
- Si la credencial guardada caducó, el título pasa a «Sesion caducada: vincula tu cuenta de
  nuevo».
- Inferior: el QR (§5.13) en x 8, y 34, centrado en la altura útil, y a la derecha una frase y
  el estado del sondeo con el indicador de carga. Si un sondeo no llega a Spotify, el estado
  pasa a «Sin conexion, reintentando...».
- B cancela el emparejamiento sin tocar la credencial guardada y lleva a la pantalla de error.

### 7.4 Resultados

```
 INFERIOR
 ┌──────────────────────────┐
 │ [⌂] [▓⌕▓] [▮▮▮] [⚙]      │ 32 px
 │┌───────────────────────┐▓│
 ││┌──┐ Hot Fuss         > │▓│
 ││└──┘ Álbum · The Killers│░│ 4 filas
 │└───────────────────────┘░│ × 41 px
 │ ...                     ░│
 │──────────────────────────│
 │ [A] Abrir [Y]… [◀▶] Tipo │ 24 px
 └──────────────────────────┘
```

- Inferior: barra de pestañas de 32 px (§5.12) con «Búsqueda» activa, 4 filas de 41 px con
  miniatura (§5.3) separadas 4 px, barra de botones. La primera fila queda a 4 px de la barra
  de pestañas y la última a 4 px de la barra de botones: 4 + 4 × 41 + 3 × 4 + 4 = 184 px,
  exactamente el espacio entre las barras. Fijar `RESULTS_PER_PAGE` a 4.
- Superior, con resultados en pantalla: arriba la franja de tipos (§5.17), con el tipo
  activo resaltado y el recuento de cada uno; debajo, la ficha (§7.12) del elemento en foco
  como vista previa, igual que hace «Inicio» con sus teselas; las dos juntas, centradas en
  la altura (§5.17). La ficha cambia con el foco; su
  imagen grande se pide cuando el foco lleva `PREVIEW_DELAY` (18) frames quieto (antes, si ya
  está en la caché), y mientras llega se ve la miniatura escalada: la de la fila en foco desde el
  primer frame, o el hueco de sustitución si aún no la hay, nunca la carátula de otra fila. Si suena algo, el mini
  reproductor (§5.18) va en la esquina inferior derecha.
- Superior en los demás estados (buscando, vacío, error, antes de buscar): la de cualquier
  pestaña (el logotipo, o la ficha de lo que suena). Con un detalle abierto, su ficha, sin
  franja.
- **Antes de buscar:** mensaje centrado «Todavía no has buscado nada» y botón primario
  «Buscar canciones». Si hay búsquedas recientes (las 3 últimas, guardadas en la
  configuración), en lugar del mensaje: el botón, debajo la etiqueta «Búsquedas recientes»
  en `t_meta` · `texto_2` y una fila por búsqueda con el icono de buscar, con el estilo de
  foco de las listas. Arriba/abajo pasan del botón a ellas; A o un toque repite esa búsqueda.
  B vuelve a «Inicio».
- **Buscando:** filas vacías con la forma de la lista y la burbuja de espera «Buscando…»
  (§5.9). La búsqueda corre en segundo plano: se puede cambiar de pestaña mientras tanto. B
  la cancela desde su pestaña y vuelve a «Inicio».
- **Tipos:** Canciones, Artistas, Álbumes y Playlists, en ese orden fijo y nunca mezclados:
  la lista muestra un tipo cada vez. Si la búsqueda va por el respaldo (la de siempre, cuando
  el servicio por tipos no responde), hay 3 tipos: sin Playlists, y artistas y álbumes salen
  de las canciones encontradas.
- **Tipo inicial:** el del mejor resultado de Spotify, con el foco en él. Sin mejor
  resultado (respaldo), Canciones; si un tipo no tiene resultados, el primero que tenga.
- **Cambio de tipo:** izquierda/derecha (§6.6), sin dar la vuelta y saltando los tipos sin
  resultados. Cada tipo conserva su foco y su desplazamiento: al volver a él, la lista está
  como se dejó. Arriba/abajo mueven el foco; no hay saltos de 4 filas. El táctil enfoca,
  abre y arrastra como siempre, y cambia de tipo deslizando en horizontal.
- **Deslizar para cambiar de tipo:** un gesto horizontal sobre la lista hace lo mismo que
  izquierda/derecha: hacia la izquierda, el tipo siguiente; hacia la derecha, el anterior.
  Salta los tipos vacíos, no da la vuelta y en el extremo da el empujón de la franja
  (§5.17). El eje lo deciden los primeros 8 px (`DRAG_START`) del lápiz y ya no cambia: más
  de 1,5 px en horizontal por cada uno en vertical es un gesto de tipo (la fila tocada vuelve
  a reposo y no se abre); si no, es el arrastre de la lista (§6.9). El tipo cambia al levantar el
  lápiz, si se desplazó al menos 48 px (`SWIPE_MIN`) en horizontal. La barra de botones no
  cambia: `[◀▶] Tipo` sigue nombrando la acción. Lógica pura en `results_logic.h`.
- Desplazamiento continuo: la lista se mueve lo justo para mantener visible la fila en foco.
  Táctil: tocar una fila la pone en foco; tocar la fila en foco la abre; arrastrar desplaza la
  lista (§6.9). Indicador de desplazamiento (§5.11) cuando hay más de 4 filas.
- **Acciones:**
  - Canción: A, o tocarla en foco, pasa a «Reproducción» con ella, sin pantalla intermedia.
    Una canción suelta no trae lista: la cola es ella y una radio a partir de ella (§7.5). X
    abre su detalle (§7.10).
  - Artista, álbum o playlist: A, o tocarlo en foco, abre su detalle (§7.11) en la pila de
    «Búsqueda»; B vuelve a la lista tal cual. X no hace nada.
- **Barra de botones** (cuatro acciones como mucho, §5.6):
  - Canciones: `[A] Reproducir [X] Detalle [Y] Buscar … [◀▶] Tipo`. «Volver» no cabe y B
    funciona igual, como en la rejilla de «Inicio».
  - Otros tipos: `[A] Abrir [Y] Buscar [B] Volver … [◀▶] Tipo`.
  - `[◀▶] Tipo` va pegado al margen derecho: no se mueve al cambiar de tipo.
  - Con un solo tipo con resultados no hay `[◀▶] Tipo`, y en Canciones vuelve `[B] Volver`.
- **Vacío:** solo cuando ningún tipo tiene resultados: mensaje centrado «No se encontraron
  resultados» y botón primario «Buscar otra cosa».
- **Error:** aviso de error (§5.8) con el consejo según la causa y botón «Reintentar».
- B en resultados, vacío o error vuelve a la pantalla de antes de buscar.
- Lanzar una búsqueda nueva cierra los detalles abiertos en «Búsqueda».
- El teclado (`swkbd`) se deja con el aspecto del sistema; su texto de ayuda dice «Canción,
  artista, álbum o playlist».

### 7.5 Reproductor

```
 SUPERIOR                                  INFERIOR
 ┌────────────────────────────────┐        ┌──────────────────────────┐
 │ ┌──────────┐                   │        │ [⌂] [⌕] [▓▮▮▮▓] [⚙]      │ 0..32
 │ │          │  Título canción   │        │ Título canción   3 de 24 │ 36..68   enlace
 │ │ carátula │  Artista          │        │ Artista   │ Álbum    [↓] │ 72..104  2 enlaces + icono
 │ │ 160×160  │  Álbum            │        │   [◀◀]   [ ▶ ]   [▶▶]    │ 108..156
 │ │          │                   │        │ 1:24               3:42  │ 163..177
 │ └──────────┘                   │        │ ███████▌░░░░░░░░░░░░░░░░ │ 180..188
 │                                │        │ Volumen █████░░░         │ 201..207
 └────────────────────────────────┘        │ [A] Pausa  [B] Volver    │ 216..240
                                           └──────────────────────────┘
```

- Carátula 160×160, a 12 px de los bordes superior e izquierdo, contorno 1 px `tinta`,
  sombra dura de 3 px.
- Mientras carga: cuadrado `capa_alta` del mismo tamaño con el icono de nota en `texto_2`.
  El resto del layout no se mueve al llegar la imagen.
- Metadatos a la derecha de la carátula: título `t_titulo` · `texto`, artista y álbum
  `t_cuerpo` · `texto_2`.
- Superior: esta ficha (carátula 160×160, título, artista, álbum, tiempos y barra de
  progreso) en las demás pestañas; en «Reproducción», solo la carátula grande de 216×216
  centrada, a `e3` arriba y abajo. El título, el artista o el álbum que no caben en la
  columna de la ficha ruedan (§5.15). Con la superior ocupada por otra cosa (un detalle, una
  vista previa), el mini reproductor (§5.18) sigue diciendo qué suena.
- Con la barra de estado (§5.22) la ficha baja 16 px: carátula 28..188, tiempos 204..218,
  barra de progreso 221..229 (tirador 218..232), 8 px libres arriba y abajo. La carátula grande pasa
  a 200×200 en (100, 28) (`ART_BIG_BAR`): `e2` bajo la barra y `e3` abajo. Sin barra, lo
  de siempre.
- Inferior, bajo la barra de pestañas: título `t_cabeza` · `texto` con la posición en la cola
  («3 de 24») en `t_meta` · `texto_2` a la derecha, en su propio hueco de 64 px; debajo, artista y álbum en `t_cuerpo` ·
  `texto_2`, cada uno en su mitad (132 px, separadas 4 px), y a su
  derecha, a 4 px, el icono de descarga en un cuadrado de 32 px; botón central
  primario 48×48 y anterior y siguiente secundarios 40×40, centrados a 16 px; tiempo
  transcurrido y duración en `t_meta` · `texto_2`; barras de progreso y volumen debajo. La
  tabla de píxeles está en `player_logic.h`.
- El título, el artista o el álbum que no caben en su sitio no se recortan: ruedan dentro de
  él (§5.15), y vuelven a empezar al cambiar de pista o al volver a la pestaña. Pulsado, el
  subrayado de uno que rueda ocupa todo su sitio.
- Título, artista y álbum son enlaces (§5.14) de 32 px: abren el detalle de la canción
  (§7.10, con la cola como lista), del artista o del álbum (§7.11) en la pila de
  «Reproducción». Solo mientras la pista carga, suena, ha terminado o está restaurada; sin
  URI de artista o de álbum, ese enlace no responde.
- «3 de 24» es otro enlace (§5.14), aparte del título: abre la cola (§7.16), igual que Y. La
  barra añade `[Y] Cola` mientras hay cola; si las acciones no caben, la última queda solo con
  su glifo (§5.6).
- A los lados de los controles, pegados a los márgenes, dos botones encendibles de 32×32
  (§5.2): a la izquierda aleatorio (x 8..40), a la derecha repetir (x 280..312), ambos en y
  116..148. Actúan en el mismo frame y no tienen botón físico.
  - Aleatorio: el mismo ajuste que Y en las listas (§7.11); la cola se reordena desde la
    pista que suena, que sigue. En una radio está deshabilitado: no sigue el ajuste.
  - Repetir: cada toque pasa de apagado a repetir la cola y a repetir la canción, y vuelve a
    apagado. Se guarda. Encendido, el icono del bucle; repitiendo la canción, el bucle con un
    «1».
  - Repetir la canción: al terminar vuelve a empezar; anterior y siguiente siguen cambiando
    de pista. Empieza desde lo que ya está en memoria, sin pantalla de carga ni nada pedido a
    la red.
  - Repetir la cola: al terminar la última sigue la primera, y anterior y siguiente dan la
    vuelta. Mientras aún pueden llegar pistas al final (una radio, o una playlist con páginas
    por cargar, con conexión y sitio en la cola) no da la vuelta.
  - «Me gusta» no está en el reproductor: no hay un servicio confirmado para guardar y quitar
    una canción de la biblioteca.
- Letras: con el ajuste de §7.8 activado, X las muestra en la superior en lugar de la
  carátula grande, y vuelve a ocultarlas; la inferior no cambia. Solo ahí: un detalle
  abierto, la cola y las demás pestañas enseñan lo de siempre. La elección dura hasta que
  se cierra la app: una pista sin letra enseña su carátula y la siguiente, su letra.
  - Fondo: la carátula a todo el ancho (400×400, recortada arriba y abajo), desenfocada
    (`art_blur.h`: promediada a 128×128, apenas suavizada y estirada) y bajo un velo `tinta` al
    50 %. Sobre una carátula blanca, `lima` y `texto_2` quedan a unos 3 : 1, y las distingue el contorno. Sin carátula, el
    degradado de siempre, sin velo.
  - Al entrar (400 ms, frenando al final) la carátula grande crece hasta llenar la pantalla
    mientras se desenfoca y se vela, y la letra aparece cuando el velo ya está casi puesto.
    Al salir, al revés, desde donde estuviera. Al cambiar de pista se vuelve a la carátula
    sin transición.
  - Columna de x 16 a 384, de y 12 (28 con la barra de estado) a 228, texto `t_cuerpo`
    centrado, con un contorno `tinta` de 1 px que separa las letras de la carátula. Los
    versos se parten por palabras y ninguno se recorta ni se enseña a medias
    (`lyrics_layout.h`).
  - Sincronizadas: el verso que suena, centrado en la altura, en `t_titulo` · `lima`; los
    demás en `t_cuerpo` · `texto_2`, separados `e1`. Todos se parten al ancho del tamaño
    grande, así que no cambian de líneas al crecer. Al cambiar de verso la pila se desliza
    en 300 ms, frenando al final: el nuevo crece y se enciende, el anterior encoge, y los
    que entran o salen se funden. Un salto de más de tres versos (buscar en la barra) no se
    desliza. Se dibuja cada frame solo mientras dura el deslizamiento (§9).
  - Sin sincronizar: en `texto`, desde arriba; el botón deslizante las desplaza un verso
    (mantenido, sigue), con el indicador de §5.11 si no caben. La cruceta sigue siendo el
    volumen; el botón deslizante no lo cambia en esta pestaña.
  - La búsqueda es una por pista, en segundo plano y por debajo del decodificador, nunca
    mientras se prepara una pista; un fallo o una pista sin letra no se reintentan mientras
    siga puesta. X mientras se busca dice «Buscando la letra...» y la enseña al llegar (otra
    X lo anula). Sin nada que enseñar, X solo saca una burbuja (§5.9): ajuste apagado, sin
    conexión, sin letra o fallo.
- El icono de descarga dice dónde está la pista: flecha (no descargada, o falló), reloj (en
  cola), su porcentaje en `t_meta` (descargándose, tomado con el reloj: una vez por segundo)
  o check en `lima` (en la SD). El icono es estático (§9). Tocarlo
  con flecha la descarga (no tiene botón físico); una burbuja (§5.9) dice lo que pasó. La
  barra añade `[X] Letra` mientras hay una canción puesta. Borrar una descarga no se hace aquí: se hace en
  el detalle de canción (§7.10).
- Los iconos de los tres controles son del juego de 24 px (§5.10).
- Anterior y siguiente se deshabilitan (§6.1) en los extremos de la cola, salvo si la cola
  se repite.
- Pasados 3 s, anterior vuelve a empezar la pista (también en la primera de la cola), desde lo
  que ya está en memoria. Solo cuando la pista se puede buscar, es decir, descargada entera.
- Anterior y siguiente responden también mientras la pista carga y cuando ha fallado, a los
  lados del indicador o bajo el aviso. Un aviso tan largo que no les deje sitio no los dibuja:
  queda la cruceta.
- Al desenchufar los auriculares la pista se pausa, o queda pausada la que iba a sonar.
- La cola depende de dónde se eligió la canción:
  - Canción suelta (un resultado de búsqueda, o su detalle): ella y 25 recomendaciones de
    canciones parecidas, que llegan en segundo plano cuando la canción ya suena. Cuando
    quedan 2 por sonar se piden 25 más a partir de la última, sin repetir ninguna: la radio
    no se acaba. «1 de 1» crece al llegar cada tanda.
  - Álbum, artista o playlist: la lista, desde la elegida, en su orden o en aleatorio
    (§7.11). De una playlist se cargan en segundo plano las páginas que su detalle aún no
    había cargado, hasta 500 pistas, aunque se cierre el detalle. Al acabar la lista, se
    para.
  - Nada se pide a la red mientras una pista se prepara (§9).
  - En aleatorio, las pistas de una página nueva se reparten entre las que quedan por sonar
    sin cambiar el orden que estas ya tenían.
- Mientras carga (carátula, clave de audio, conexión): indicador de carga (§5.7) y el paso
  actual en `t_cuerpo` · `texto` bajo anterior y siguiente; aún no suena nada.
- Al terminar una pista empieza sola la siguiente de la cola (o la misma, o la primera, con
  repetir). Solo al final de la cola, sin repetir, queda
  «Pista terminada»: el botón central muestra «reproducir» y vuelve a empezarla; la barra de
  progreso queda llena y «Pista terminada» sustituye a los tiempos.
- Error: aviso de error (§5.8) con el detalle; A reintenta. Con conexión, a los 2 s pasa sola
  a la siguiente; al tercer fallo seguido se queda, para no recorrer la cola.
- Sin nada en reproducción: mensaje centrado «Todavía no suena nada».
- El audio sigue sonando en cualquier pestaña. B vuelve a la pestaña de la que se vino sin
  cortarlo; con un detalle abierto, B lo cierra primero.
- Al cerrar la app se guardan la cola, la posición y el punto de la pista (`queue.bin`, de la
  cuenta que la hizo). Al abrirla se muestra parada y no se pide audio ni más pistas hasta pulsar A;
  la descarga, que va desde el principio del fichero, tiene que pasar ese punto (más un margen):
  hasta entonces la vista sigue en «cargando», con «Reanudando...», y después suena desde ahí.
  Las demás pistas empiezan sin esa espera.
- Saltar con la barra de progreso (§5.5.1): el audio ya en cola se descarta y la pista sigue
  desde el punto elegido, pausada si lo estaba. La posición en bytes es una estimación
  (Vorbis tiene tasa variable): el tiempo se corrige con la posición real en cuanto el
  decodificador la encuentra, y si cae a más de 2 s del punto pedido se corrige una vez.
- Con la barra solo se salta con la pista entera descargada: saltar a una parte aún sin descargar
  dejaba la pista en silencio en la consola. La descarga por bloques (`stream_chunks.h`) sigue
  preparada para ello.
- El teclado (`swkbd`) es un applet que deja la consola sin sonido mientras está abierto: la
  pista se pausa y sigue al cerrarlo.

### 7.6 Pista terminada / error

- Superior: última carátula o, si no la hay, el logotipo.
- Inferior: dentro de la pestaña «Reproducción» (§7.5), con la barra de pestañas.

### 7.7 Inicio

```
 INFERIOR (rejilla de 6)                   INFERIOR (Mostrar más)
 ┌──────────────────────────┐              ┌──────────────────────────┐
 │ [▓⌂▓] [⌕] [▮▮▮] [⚙]      │ 0..32        │ [▓⌂▓] [⌕] [▮▮▮] [⚙]      │ 0..32
 │ Recientes                │ 36..52       │┌──────────┐┌──────────┐▓│ 36..68
 │┌──────────┐┌──────────┐  │ 56..88       ││▢ Lista 1 ││▢ Lista 2 │▓│
 ││▢ Lista 1 ││▢ Lista 2 │  │              │└──────────┘└──────────┘░│ 5 filas
 │└──────────┘└──────────┘  │              │ ...                     ░│ de 32 px
 │ (3 filas, 2 columnas)    │ ..160        │                         ░│ ..212
 │ [     Mostrar mas      ] │ 176..208     │──────────────────────────│
 │──────────────────────────│              │ [A] Abrir [Y] Buscar [B] │
 │ [A] Abrir [Y] Buscar     │ 216..240     └──────────────────────────┘
 └──────────────────────────┘
```

- Las playlists vienen del historial de reproducción de la cuenta (las más recientes
  primero), seguidas del resto de la carpeta de playlists en su orden, sin repetir; hasta
  24. Sin historial, solo la carpeta, y la etiqueta dice «Tus playlists» en lugar de
  «Recientes». El DJ de Spotify no aparece: es una sesión en vivo de otro servicio
  (atributos `lexicon_*`), sin lista de pistas que este cliente pueda leer ni reproducir.
- Rejilla de 6: etiqueta en `t_meta` · `texto_2` en 36..52; 3 filas × 2 columnas de teselas
  (§5.16) en 56..160; «Mostrar más» como botón secundario (§5.2) a todo el ancho, a `e4`
  debajo (176..208), solo si hay más de 6.
- «Mostrar más» es la misma pestaña en otro modo, no un nivel de detalle: 5 filas de
  teselas entre las barras, con indicador de desplazamiento. B vuelve a la rejilla de 6 con
  el foco en «Mostrar más».
- La segunda tesela es siempre «Descargas» (sin conexión, la única: §7.15), con el icono
  de descarga donde iría la portada: no viene del feed, así que la primera fila es `[Canciones que te gustan]
  [Descargas]`. Su vista previa dice cuántas canciones y colecciones hay en la SD.
- La primera tesela es siempre «Canciones que te gustan», con el icono del corazón
  (§5.10) donde iría la portada. Se abre como una playlist más, por páginas (§7.11); la
  lista entera llega en una petición (`context-resolve`, de la más reciente a la más
  antigua) y los nombres se piden de 50 en 50.
- La cruceta pasa de la última fila de teselas al botón «Mostrar más» y vuelve.
- Toda playlist se abre con el foco en su primera canción. «Lo ultimo» de la vista previa
  es solo informativo: esa canción a menudo ni siquiera está en la playlist (la
  reproducción automática sigue después del final).
- A, o tocar la tesela en foco, abre el detalle de la playlist en la pila de «Inicio»
  (§7.9). Tocar una tesela fuera de foco la pone en foco.
- Y abre el teclado de búsqueda desde cualquier modo.
- Barra de botones: `[A] Abrir [Y] Buscar`; en «Mostrar más», además `[B] Volver`.
- Cargando: 6 teselas esqueleto y burbuja de espera «Cargando...» (§5.9). Error: aviso
  (§5.8) con el detalle y botón primario «Reintentar». Vacío: mensaje centrado «Todavia no
  tienes playlists» y botón primario «Buscar canciones».
- La burbuja de idioma (SELECT) tapa «Mostrar más» durante 60 frames: es transitoria y no
  es un control (§5.9).
- Superior: con una tesela en foco, su ficha (§7.12) como vista previa: portada, nombre,
  «N canciones» y «Lo ultimo: <canción - artista>» si la hay. La portada se pide cuando
  el foco lleva `PREVIEW_DELAY` (18 frames, 300 ms) quieto, para no descargar al recorrer
  la rejilla. Si suena algo, el mini reproductor (§5.18) va en la esquina inferior
  derecha. Con
  el foco en «Mostrar más» o mientras carga, logotipo o la ficha de lo que suena; con un
  detalle abierto, su ficha.
  Volver a conectar y emparejar están en «Ajustes».

### 7.8 Ajustes

Una pila de páginas, propia de Ajustes: la raíz con las categorías, la página de cada una
con sus filas, y encima un selector o el gestor de descargas (§7.13). Tres niveles como
mucho. B sube uno; en la raíz, vuelve a «Inicio».

```
 Raíz (categorías)
 ├── General ............ Idioma ▸ · Pestaña al abrir ▸ · Barra de estado ◐ · Al cerrar la tapa ▸ · Borrar búsquedas
 ├── Reproducción ....... Salida de sonido ▸ · Calidad del streaming ▸ · Letras ◐ · Temporizador ▸
 ├── Descargas .......... Gestor de descargas ▸ [gestor §7.13] · Sincronizar al iniciar ◐ · Calidad ▸
 ├── Cuenta ............. Volver a conectar · Emparejar otra cuenta
 └── Actualizaciones .... Buscar actualizaciones · Novedades · Comprobar al iniciar ◐
```

```
 INFERIOR (raíz)                      INFERIOR (Descargas)
 ┌──────────────────────────┐         ┌──────────────────────────┐
 │ [⌂] [⌕] [▮▮▮] [▓⚙▓]      │ 0..32   │ [⌂] [⌕] [▮▮▮] [▓⚙▓]      │
 │┌──┐ General           >  │ 36..77  │[<]  Descargas            │ 36..68
 ││≡ │ Español              │         │──────────────────────────│ 70
 │┌──┐ Reproducción      >  │ 81..122 │[Gestor de descargas  3 >]│ 72..104
 ││◖)│ Estéreo              │         │[Sincronizar al iniciar ▢▪]│ 108..140
 │┌──┐ Descargas         >  │ 126..167│                          │
 ││↓ │ 3 en cola            │         │                          │
 │┌──┐ Cuenta            >  │ 171..212│                          │
 ││☺ │                      │         │                          │
 │──────────────────────────│         │──────────────────────────│
 │ [A] Abrir    [B] Volver  │         │ [A] Abrir    [B] Volver  │
 └──────────────────────────┘         └──────────────────────────┘
```

- Raíz: una fila de lista por categoría (§5.3, 41 px, `list_row_rect`): en lugar de la
  miniatura, un cuadrado 33×33 `capa_alta` con el icono de la categoría (16 px, `texto`),
  que sigue `capa_alta` en foco; el nombre en `t_cabeza`, debajo un resumen de su estado en
  `t_cuerpo` · `texto_2` recortado con «...», y el chevron `>` a la derecha. Caben cuatro
  enteras; la quinta, Actualizaciones, se alcanza desplazando la lista como cualquier otra.
- Resumen de cada categoría: su estado cuando hay algo vivo que contar; si no, lo que
  contiene (sus opciones se eligen una vez y casi no se miran, y enseñar el valor de una
  sola sería arbitrario):

  | Categoría | Resumen |
  |-----------|---------|
  | General | lo que contiene: «Idioma, inicio, barra, tapa y búsquedas» |
  | Reproducción | lo que contiene: «Sonido, calidad, letras y reloj» |
  | Descargas | «3 en cola» si algo espera; si no, el estado de la cola de la ficha del gestor (§7.13): «Nada pendiente», «En pausa», «Sin conexión», «La tarjeta SD está llena» |
  | Cuenta | el nombre visible (o el de usuario) con sesión online; «Sin conexión» sin ella. Es un dato personal, pero Ajustes es justo donde se muestra la cuenta |
  | Actualizaciones | «v1.3.1, al día», «v1.4.0 disponible», «Buscando actualizaciones...»; sin respuesta, la versión instalada («v1.3.1») |

  Se actualizan solos: la cola mientras descarga, la cuenta al perder o recuperar la
  conexión.
- Página de categoría: su cabecera (§5.19) y sus filas de ajuste (§5.20). Entre las barras
  caben la cabecera y cuatro filas enteras (36 + 32 + 4 + 4 × 36 = 216); con más, la página
  se desplaza por píxeles con la cabecera, sigue al foco y se arrastra (§6.9), con el
  indicador de §5.11.
  - General: Idioma y Pestaña al abrir (elecciones), Barra de estado (interruptor), Al
    cerrar la tapa (elección) y Borrar búsquedas recientes (acción), que va la última por
    ser destructiva. Son cinco: la página se desplaza para llegar a la última.
    - Pestaña al abrir: Inicio, Búsqueda, Reproducción o La última (por defecto: en la que
      se cerró). Solo cuenta al
      abrir la app: al volver de reconectar o emparejar, y al arrancar sin conexión (donde
      Inicio explica por qué), se entra en Inicio.
    - Barra de estado: muestra u oculta la barra de §5.22. Visible por defecto y guardada
      en la configuración (`statusbar`). Cambia al momento, sin parar la música: el panel
      de la superior se encoge o crece por arriba y la barra aparece o se va, que sirve de vista previa. Al
      cambiar, toda la superior se recoloca una vez (la biografía completa abierta incluida,
      con su desplazamiento recortado si se pasa).
    - Al cerrar la tapa: Seguir sonando (por defecto: con auriculares, las pantallas se
      apagan y la música sigue; sin ellos, reposo) o Reposo (la consola duerme como con cualquier juego y la música se para hasta
      abrirla).
    - Borrar búsquedas recientes: vacía la lista de la pestaña Búsqueda y la configuración.
      Si hay alguna, pide una segunda A («Pulsa A otra vez para borrarlas»); al acabar, la
      burbuja «Búsquedas recientes borradas». Sin ninguna, la burbuja lo dice y no pide
      nada.
  - Reproducción: Salida de sonido y Calidad del streaming (elecciones), Letras
    (interruptor) y Temporizador de apagado (elección).
    - Letras: encendido por defecto y guardado en la configuración (`lyrics`). Encendido,
      cada pista que suena se busca en lrclib.net (§7.5), un tercero que no es Spotify: se
      le envían título, artista, álbum y duración, y la descripción de la fila lo dice.
      Apagado, la app no contacta nunca con él. Ambos README lo cuentan.
    - Salida de sonido: estéreo o mono. En mono el DSP mezcla los dos canales en cada
      altavoz; si no suena nada, se aplica al empezar la siguiente canción.
    - Calidad del streaming: Baja (96 kbps), Normal (160, por defecto) o Alta (320). Se
      pide ese archivo si la canción lo tiene; si no, el orden de siempre (160, 96, 320).
      Cuenta desde la siguiente canción.
    - Temporizador de apagado: No (al abrir la app, siempre), 15 minutos, 30 minutos,
      1 hora o Al acabar la canción. No se guarda. Mientras corre, la fila dice «Quedan
      12 min» en lugar de la opción, y la barra de estado (§5.22) lo mismo junto a la
      luna. Al cumplirse pausa lo que suena (si aún carga, en
      cuanto empiece) o, al acabar la canción, deja la cola parada ahí; vuelve a No y sale
      la burbuja «Temporizador: música en pausa». Con la tapa cerrada, la consola entra
      entonces en reposo.
  - Descargas: Gestor de descargas (navegación, con lo que hay en cola), Sincronizar al
    iniciar (interruptor) y Calidad de las descargas (elección).
    - Calidad de las descargas: las mismas opciones que la del streaming, para las
      descargas que empiecen desde entonces; lo que ya está en la SD no cambia.
  - Cuenta: Volver a conectar y Emparejar otra cuenta (acciones). Detienen la reproducción
    y vuelven a la pantalla de sesión; sin conexión, volver a conectar lo intenta sin salir
    de las pestañas ni parar lo que suena (§7.15).
  - Actualizaciones: Buscar actualizaciones y Novedades (acciones) y Comprobar al iniciar
    (interruptor). La versión instalada es `APP_VERSION` de `build.py` (la misma que el
    título del `.cia`); la última, la etiqueta de la última versión publicada en GitHub
    (`/repos/davidabejon/3DSpotify/releases/latest`, que no incluye borradores ni
    versiones previas), comparadas como números (`update_logic.h`): «v1.10» es más nueva
    que «v1.9»; una etiqueta que no se entiende nunca avisa.
    - Buscar actualizaciones: pregunta en segundo plano, sin parar la música; la superior
      dice «Buscando actualizaciones...» mientras tanto. Al acabar, una burbuja si está al
      día («Tienes la última versión»), si falló («No se pudo comprobar») o si GitHub
      limita las peticiones («GitHub está ocupado. Prueba más tarde»); una versión nueva
      no necesita burbuja: lo dice la superior. Sin conexión, la burbuja «Sin conexión
      para comprobarlo».
    - Novedades: abre las notas de la última versión en la superior, a toda pantalla como la
      biografía (§7.12): solo el texto, sin panel ni mini reproductor. Abiertas, la cruceta
      las desplaza (arriba/abajo una línea, izquierda/derecha una página), A o B las
      cierran, y un toque también; barra `[▲▼] Desplazar [A] Cerrar [B] Cerrar`, como la
      biografía (§7.11). Cambiar de pestaña o salir de la página las cierra. Sin ninguna
      respuesta todavía, la burbuja «Busca actualizaciones primero».
    - Comprobar al iniciar: encendido por defecto y guardado en la configuración
      (`update_check`). Encendido, una vez por arranque, 5 s después de que las pestañas
      tengan conexión (para que Inicio cargue antes), la app pregunta sola. Si hay una
      versión nueva, el anuncio (§5.9) «Hay una versión nueva: mira en Ajustes», una sola
      vez, en la pantalla en la que se esté; al día
      o con error, nada. La marca de la pestaña «Ajustes» (§5.12) queda hasta que se abra
      esta página. No se guarda nada: cada arranque pregunta de nuevo. GitHub
      permite 60 peticiones por hora y dirección sin autenticar; solo se envía el nombre
      y la versión de la app como `User-Agent`.
- Confirmación: si algo suena (o carga, o está en pausa) una acción que pararía la música
  pide una segunda A sobre la misma fila mientras se ve la burbuja (2 s), el mismo patrón
  que borrar una descarga (§7.10, §7.13): «Pulsa A otra vez para volver a conectar», «Pulsa
  A otra vez para emparejar». Por toque, el segundo toque sobre la misma fila confirma.
  Con nada sonando, o «Volver a conectar» sin conexión, actúan a la primera. Sin diálogos
  modales: sería un segundo patrón de confirmación.
- Un interruptor cambia con A (o un toque) al momento.
- Una elección abre con A (o un toque) su selector: una página más de la pila, no un panel
  encima (§2.7), con la cabecera con el nombre de la elección y una fila por opción (§5.20,
  con el check en la elegida). El foco entra en la opción actual. A (o tocarla) la aplica
  al momento y sube a la página de la elección, con el foco en ella y el valor nuevo; B sube
  sin cambiar nada. Los idiomas salen de la tabla de idiomas, cada uno con su propio nombre
  («English», «Español»): uno nuevo aparece solo.
- ◀▶ sobre una elección cambia de opción sin abrir el selector, sin dar la vuelta (§6.6):
  el atajo para quien conoce las opciones.
- Sincronizar al iniciar: apagado por defecto y guardado en la configuración. Encendido, la
  primera vez que la app tiene conexión en cada arranque (al entrar online o al
  reconectar) recorre en segundo plano las playlists descargadas (también «Canciones que te
  gustan»; los álbumes no), una a una y por detrás de cualquier carga o comprobación de lo
  que está en pantalla, con la misma comprobación que al abrir una (§7.11). Se salta las que
  se están preparando o tienen canciones en cola. Las que cambiaron (o tienen pistas con
  error) se sincronizan como con «Sincronizar», borrados incluidos y sin segunda pulsación,
  y salen en el gestor como cualquier sincronización (§7.13). Al acabar, si sincronizó
  alguna, la burbuja «Playlists descargadas sincronizadas»; si todo estaba al día, nada.
  Apagarlo a medias lo detiene.
- Cruceta ▲▼ por las filas que toman el foco (salta cabeceras y deshabilitadas), sin dar
  la vuelta, con el desplazamiento de borde de §6.6. Toque: pulsa al tocar y actúa al
  levantar dentro (§6.4); arrastrar desplaza. Cada nivel recuerda su foco y su
  desplazamiento: al subir, el foco vuelve a la fila desde la que se entró. Cambiar de
  pestaña y volver deja la página donde estaba, salvo un selector, que se cierra al salir:
  encontrarse días después una lista de idiomas abierta desorienta.
- Barra de botones según la fila en foco: `[A] Abrir` en una categoría o una navegación,
  `[A] Activar` o `[A] Desactivar` en un interruptor, `[A] Elegir  [◀▶] Cambiar` en una
  elección, `[A] Elegir` en el resto; siempre `[B] Volver`.
- SELECT cambia de idioma desde cualquier sitio; con la fila Idioma en pantalla (o su
  selector), se ve pulsada con el idioma nuevo; en las demás páginas sale la burbuja con el
  nombre del idioma (§6.5).
- Implementación: las páginas y sus filas son tablas en `settings_model.h`; el layout, el
  foco y la pila, `settings_nav_logic.h`; la vista (`view_settings.c`) dibuja por tipo de
  fila y no guarda ningún valor: `main.c` se los pasa (`view_settings_set_value`,
  `view_settings_set_summary`) y aplica lo que piden sus eventos. Una opción nueva:
  1. Un `SETTINGS_ID_*` y una fila en la tabla de su página (o una página nueva y su
     categoría en la raíz). Si es una elección, sus opciones en `settings_choice_*`.
  2. Su etiqueta y su descripción (y sus opciones) en `lang_en.c` y `lang_es.c`.
  3. Su `case` en `apply_setting` de `main.c`: aplicarla, `cfg_set_async(clave, ...)` y
     `view_settings_set_value(...)`; y leerla al arrancar, como `sound_init`.
  4. Los tests de invariantes del modelo (`native_logic_test.c`) la cubren sin tocarlos.

  Ni la vista ni el layout cambian.
- Superior en la raíz: el logotipo en su sitio, oscurecido junto con el fondo por el velo de
  §2.7, y encima, con márgenes de 16 px (`about_layout.h`):

```
 SUPERIOR
 ┌──────────────────────────────────────┐
 │ ┌──────────────────────────────────┐ │ 16..80
 │ │ [foto] Nombre de la cuenta       │ │ panel `capa`, foto 48×48
 │ │        Premium - ES              │ │
 │ │        Usuario: nombre_usuario   │ │
 │ └──────────────────────────────────┘ │
 │  Desarrollo   David Abejón           │ 96..176, filas de 20 px
 │  Basado en    SpotiBacan (ohquebacan)│
 │  Códigos QR   QR Code generator, ... │
 │  Licencia     Apache License 2.0     │
 │ ──────────────────────────────────── │ 180, regla `capa_luz`
 │ Proyecto no oficial, sin relación    │ 188.., aviso de marca
 │ con Spotify AB...                    │
 └──────────────────────────────────────┘
```

  - Cuenta: panel `capa` (§5.1) con la foto de perfil a 48×48 (el icono de persona mientras
    no llega) y, centradas en su altura, hasta tres líneas: el nombre visible (`t_cabeza` ·
    `texto`; sin él, el nombre de usuario), el plan y el país (`t_cuerpo` · `texto_2`) y
    «Usuario: …» (`t_meta` · `texto_2`) cuando el nombre visible es otro. El nombre y la foto
    vienen del perfil público de spclient (`user-profile-view`); el plan y el país, de
    `/v1/me`, que suele rechazar por límite de peticiones. Se piden una vez por sesión y se
    guardan en la configuración para mostrarse al instante la próxima vez.
  - Créditos: etiqueta en `t_meta` · `clorofila` y valor en `t_cuerpo` · `texto`, recortado
    con «...». El autor y lo que nombra `NOTICE`; los nombres propios no se traducen.
  - Aviso de marca de `NOTICE` en `t_meta` · `texto_2`, en varias líneas.
  - Se muestra en la raíz siempre, suene música o no; el spinner de descarga va encima.
  - Sin mini reproductor (§5.18), suene algo o no: los créditos llegan hasta x 384 y el
    aviso de marca, que `NOTICE` exige mantener visible, ocupa todo el ancho desde y 188;
    no queda una esquina libre de 40 px sin rehacerlos.
  - Con la barra de estado (§5.22): cuenta 28..92 y créditos 108..180 en filas de 18 px; la
    regla (184) y el aviso de marca (192..) bajan 4 px.
- Superior en una página o un selector: un panel que dice dónde se está y qué hace la fila
  en foco, sobre el fondo y con las medidas de la ficha del gestor (§7.13), mini
  reproductor incluido (`settings_top_layout.h`). En el gestor, su propia ficha.

```
 SUPERIOR (página)
 ┌──────────────────────────────────────┐
 │ ┌──────────────────────────────────┐ │ panel `capa` a `e4` (16..384)
 │ │ Reproducción                     │ │ 32..56 t_titulo · texto: la página
 │ │ ──────────────────────────────── │ │ 64, regla 1 px `capa_luz`
 │ │ Salida de sonido                 │ │ 73..93 t_cabeza · texto: la fila en foco
 │ │ Estéreo                          │ │ 93..111 t_cuerpo · clorofila: su valor
 │ │ Cómo suena por los altavoces y   │ │ 115.. t_cuerpo · texto_2, por palabras,
 │ │ los auriculares.                 │ │ líneas de 15 px: 4, o 3 con el mini
 │ └──────────────────────────────────┘ │ 16..224, o 16..176 con música
 │                      ┌─────────────┐ │
 │                      │ mini §5.18  │ │ x 184..384, y 184..224
 └──────────────────────────────────────┘
```

  - Valor: «Sí»/«No» para un interruptor, el nombre de la opción para una elección; las
    navegaciones y las acciones no lo llevan, y la descripción sube a su sitio.
  - En un selector: la opción en foco y su descripción si la tiene (Estéreo y Mono sí; los
    idiomas no: sale la de «Idioma»).
  - Los textos van anclados arriba: no se mueven cuando aparece el mini, que solo quita la
    cuarta línea de la descripción. Las descripciones se escriben para caber en tres
    (unos 120 caracteres); si alguna no cabe, la última línea acaba en «...».
  - Se redibuja solo al cambiar el foco, la página, el valor, el idioma o el mini (§9).
  - Con la barra de estado (§5.22): panel 36..224 (36..176 con el mini), a `e4` bajo la
    línea de la barra como su borde inferior lo está del de la pantalla: el mismo hueco
    arriba y abajo. Lo que pierde sale de dentro: `e3` sobre el título en lugar de `e4` y
    `e1` a cada lado de la regla en lugar de `e2`. Título 16 px más abajo, regla 12 y el
    resto 8; la descripción acaba a `e2` del borde inferior del panel en lugar de `e4`, así
    que conserva sus 4 líneas (3 con el mini).
- Superior en Actualizaciones (`top_update.h`): el mismo panel y las mismas medidas, pero
  en lugar de la fila en foco, lo que encontró la comprobación:

```
 SUPERIOR (Actualizaciones)
 ┌──────────────────────────────────────┐
 │ ┌──────────────────────────────────┐ │
 │ │ Actualizaciones                  │ │ t_titulo · texto
 │ │ ──────────────────────────────── │ │ regla `capa_luz`
 │ │ Ya está disponible la v1.4.0     │ │ t_cabeza · texto: el estado
 │ │ Instalada v1.3.1 · Última v1.4.0 │ │ t_cuerpo · clorofila
 │ │ Instálala con Universal Updater ▐│ │ t_cuerpo, líneas de 15 px hasta
 │ │ o descárgala de github.com/...  ▐│ │ el borde del panel; indicador
 │ │                                  │ │ §5.11 de `e1` si no cabe
 │ │ Publicada el 2026-12-20          │ │
 │ │ Novedades ...                    │ │
 │ └──────────────────────────────────┘ │
 └──────────────────────────────────────┘
```

  - Estado: «Sin comprobar», «Buscando actualizaciones...», «Tienes la última versión»,
    «Ya está disponible la versión v1.4.0», «No se pudo comprobar» o «Sin conexión para
    comprobarlo». Debajo, «Instalada: v1.3.1» y, con respuesta, «· Última: v1.4.0».
  - Cuerpo: con una versión nueva, cómo instalarla, con «Universal Updater» en `clorofila`
    (también si el ajuste lo parte en dos líneas); la fecha de publicación; y las notas,
    pasadas de Markdown a texto (sin `#`, `**` ni enlaces, las listas con «•», sin emoji,
    que las fuentes de la consola no dibujan), ajustadas por palabras. Sin respuesta
    todavía, la descripción de la fila en foco. En `texto_2`; abiertas con Novedades, en
    `texto` y solas en la pantalla, donde va la biografía (`update_page_rect`). Lo que no cabe se lee desplazándolo, nunca se recorta.
  - Con el mini reproductor, el panel acaba encima de él y el cuerpo pierde las líneas
    que tapa, como cualquier página. Abiertas las notas, el mini no sale.

### 7.9 Detalles: navegación común

- «Inicio», «Búsqueda» y «Reproducción» tienen cada una su pila de detalles. Mientras la de
  la pestaña activa no está vacía, la pantalla inferior la dibuja el detalle de arriba en
  lugar de la vista de la pestaña, con la barra de pestañas encima y la misma pestaña
  activa; la superior muestra su ficha (§7.12).
- B cierra un nivel; con la pila vacía, B hace lo de siempre en esa pestaña (en «Inicio»,
  salir de «Mostrar más» o nada).
- L/R cambian de pestaña sin tocar las pilas: al volver, cada una está donde se dejó, con el
  foco y el desplazamiento de su lista.
- Seis niveles como máximo por pestaña; al abrir uno más se descarta el más antiguo.
- Reproducir desde un detalle pasa a «Reproducción» y cierra los detalles de esa pestaña para
  que muestre el reproductor. Si la canción ya está sonando, solo cambia de pestaña.

### 7.10 Detalle de canción

```
 INFERIOR
 ┌──────────────────────────┐
 │ [⌂] [▓⌕▓] [▮▮▮] [⚙]      │ 32 px
 │                          │
 │ [▶  Reproducir         ] │ 44..76   primario
 │ [↓  Descargar          ] │ 88..120  secundario
 │ [   Artista: Nombre    ] │ 132..164 secundario
 │ [   Album: Nombre      ] │ 176..208 secundario
 │──────────────────────────│
 │ [A] Elegir  [B] Volver   │
 └──────────────────────────┘
```

- Misma geometría que Ajustes (§7.8). El foco empieza en «Reproducir».
- El botón de descarga dice dónde está la pista, con su icono (§5.10):

  | Estado | Texto | A |
  |--------|-------|---|
  | no descargada | «Descargar» | la pone en cola |
  | en cola | «En cola» | deshabilitado (§6.1) |
  | descargando | «Descargando 42%» (una vez por segundo) | deshabilitado |
  | falló | «Reintentar descarga» | la vuelve a poner en cola |
  | en la SD | «Borrar descarga» | burbuja «Pulsa A otra vez para borrar»; otra A en 2 s la borra |
  | en la SD por un álbum o playlist | «Descargado» | deshabilitado: se quita con ellos |
  | ...y abierta desde ese álbum o playlist descargado | «Borrar de esta descarga» | burbuja «Pulsa A otra vez para borrar»; otra A en 2 s la saca de esa descarga |

  Sacarla de una descarga la borra de la SD solo si ninguna otra descarga la quiere (ni como
  canción suelta), funciona sin conexión y no la trae de vuelta al sincronizar (§7.11): se
  recuerda hasta borrar la descarga entera. Burbuja «Descarga borrada»; desde el detalle en
  línea el botón pasa a «Descargar» (descargarla entonces la deja como canción suelta), y
  desde su copia en la SD (§7.14) se vuelve a ella.

  Una burbuja (§5.9) dice lo que pasó («Añadida a descargas», o por qué no). Si el botón se
  deshabilita con el foco encima (al ponerla en cola), el foco vuelve a «Reproducir».
- «Reproducir» reproduce la canción con la lista de la que salió como cola. Si salió de
  una canción suelta (un resultado de búsqueda, o la radio que suena), empieza una radio a
  partir de ella (§7.5).
- «Artista» y «Álbum» abren su detalle en la misma pestaña; se deshabilitan (§6.1) si la
  pista no trae ese URI. El nombre se recorta con `...`: completo en la ficha de arriba.
- No necesita red: los datos ya están en memoria.

### 7.11 Detalle de álbum, de artista y de playlist

- Lista como resultados (§7.4), con su arrastre (§6.9) e indicador (§5.11). Álbum:
  filas con número (§5.3), en orden de disco; de más de 50 pistas las demás llegan por
  páginas, como en una playlist, hasta 500. En álbumes, playlists, artistas y resultados la
  pista que carga o suena lleva la marca de §7.16 (barras, «Sonando · <artista>» y título en
  `lima`), sin atenuar las anteriores. Playlist: sus pistas con
  miniatura (cada una es de un álbum distinto), por páginas de 50: la siguiente se pide sola
  cuando la lista muestra una fila a 8 o menos de la última cargada, con la burbuja de
  espera «Cargando...» (§5.9) mientras llega; la lista sigue respondiendo. Hasta 500 pistas.
  Los episodios y archivos locales se omiten.
- Artista: una lista en dos secciones, cada una con su cabecera (§5.3) y omitida si está
  vacía: «Canciones populares» (sus pistas con miniatura) y «Discografía» (álbumes,
  sencillos y EP, y recopilatorios mezclados, del más reciente al más antiguo; no
  incluye aquello en lo que solo aparece). Hasta 200 lanzamientos. 4 filas a pantalla
  completa, como resultados; el foco empieza en la primera canción. La discografía llega
  después de las canciones (hay que nombrar todos los lanzamientos para ordenarlos):
  mientras, la burbuja «Cargando...» (§5.9) y la lista ya responde; al llegar, su cabecera
  y sus filas se añaden al final sin mover la lista ni el foco. Un artista sin canciones
  populares espera a tenerla entera.
  - Sobre una canción: A, o tocarla en foco, reproduce las populares desde ella (solo ellas
    son la cola); X abre su detalle. Barra `[A] Reproducir [X] Detalle [Y] Aleatorio [B]
    Volver`.
  - Sobre un lanzamiento: A, o tocarlo en foco, abre su detalle de álbum en la misma
    pestaña. Barra `[A] Abrir [Y] Aleatorio [B] Volver`. Sin conexión, sin A.
  - Sobre el botón de la biografía: A, o tocarlo, la abre en la pantalla superior
    (§7.12); barra `[A] Biografía [Y] Aleatorio [B] Volver`. Abierta, la cruceta la
    desplaza (arriba/abajo una línea, izquierda/derecha una página), A o B la cierran, y
    tocar otra fila también; barra `[▲▼] Desplazar [A] Cerrar [B] Cerrar`. Funciona sin
    conexión.
- Álbum y playlist: la lista empieza con un botón secundario a todo el ancho que los
  descarga enteros. Ocupa el hueco de la primera fila (36..77), con el botón de
  `TOUCH_MIN` a `e1` dentro (40..72), y se desplaza con la lista: arriba del todo caben
  debajo 3 filas (81..212); al bajar, el botón pasa por debajo de la barra de pestañas como
  una fila más y la lista vuelve a tener las 4 de resultados (§7.4). El indicador (§5.11)
  cuenta ese hueco como una fila:

```
 INFERIOR                       arriba del todo            al bajar
 ┌──────────────────────────┐
 │ [⌂] [▓⌕▓] [▮▮▮] [⚙]      │ 0..32                      0..32
 │ [↓  Descargar álbum    ] │ 40..72                     (fuera)
 │ ┌──┐ Canción             │ 81..122                    36..77
 │ ┌──┐ Canción             │ 126..167                   81..122
 │ ┌──┐ Canción             │ 171..212                   126..167
 │                          │                            171..212 (4.ª fila)
 │──────────────────────────│
 │ [A] Reproducir ... [B]   │ 216..240
 └──────────────────────────┘
```

  Sin descargar, el botón dice «Descargar álbum» o «Descargar playlist» (también «Canciones
  que te gustan») y, mientras su primera descarga se resuelve en pistas, «Preparando la
  descarga...» (deshabilitado, §6.1).

  Ya en el índice, el mismo sitio lo ocupan dos botones secundarios: el izquierdo de 200 px
  (x 8..208) y «Borrar» con el icono de borrar a la derecha (x 216..312), a `e2`:

```
 │ [⟳  Sincronizar (+3 -1)  ] [✕ Borrar] │ 40..72
```

  En una playlist (también «Canciones que te gustan», descargada o no) la fila acaba en un
  botón cuadrado de 32 px con solo el icono de aleatorio (x 280..312): activa el modo
  aleatorio, si no lo estaba, y reproduce una canción al azar de las listadas (no la que ya
  suena, si hay otra). Para hacerle sitio, el botón único ocupa x 8..272, y con dos,
  x 8..168 y 176..272. Los álbumes no lo tienen.

  El izquierdo dice, por orden de precedencia:

  | Estado | Texto | Icono | A |
  |--------|-------|-------|---|
  | resolviéndose otra vez (al sincronizar) | «Preparando...» | en cola | deshabilitado |
  | con pistas en cola o descargándose | «Descargando 8 de 12» | en cola | deshabilitado |
  | sin conexión | «Sincronizar» | sincronizar | deshabilitado |
  | álbum (no se comprueba) | «Descargado» | descargada | deshabilitado |
  | comprobándose | «Comprobando...» | en cola | deshabilitado |
  | la comprobación falló | «Sincronizar» | sincronizar | la repite |
  | con diferencias (o pistas con error) | «Sincronizar (+3 -1)» | sincronizar | sincroniza; si va a borrar, pide una segunda A |
  | igual que en Spotify | «Sincronizada» | descargada | deshabilitado |

  «+3» son las que faltan y «-1» las que sobran; si no caben, el texto se recorta con «...»
  y la ficha de arriba da los números (§7.12). «Sincronizar» deja la copia de la SD como
  la playlist ahora: borra las que ya no están (de la SD solo si no siguen como canción
  suelta o en otra descarga; una en cola o descargándose se cancela; la que suena conserva
  su fichero hasta el siguiente arranque), vuelve a poner en cola las pistas con error,
  descarga solo las que faltan (las demás no se vuelven a pedir ni a nombrar), cada una en
  su sitio, y ordena la copia como la playlist. Si va a borrar alguna, la primera A saca la
  burbuja «Pulsa A otra vez para sincronizar» y otra A en 2 s sincroniza; si solo descarga,
  actúa a la primera. La burbuja dice «Sincronizando la descarga» si puso algo en cola, o
  «Sincronizada · borradas: 2» si solo borró; el botón pasa por «Preparando...» y
  «Descargando 13 de 15» hasta «Sincronizada». Las canciones que el
  usuario borró de la descarga no vuelven; las que Spotify no deja nombrar quedan fuera sin
  contar como «faltan». Las claves salen del mismo cupo que las demás descargas (§9).
  «Borrar» responde siempre, también mientras se
  descarga (lo cancela): pide una segunda A («Pulsa A otra vez para borrar»); la playlist
  sigue en pantalla, su botón vuelve a «Descargar playlist» y una burbuja dice «Descarga
  borrada».

  El foco empieza en la primera fila, y llevar el foco a ella con la cruceta vuelve a
  mostrar los botones; arriba desde ella llega al botón izquierdo si responde, si no al
  derecho (si un arrastre los dejó cortados, la lista sube hasta mostrarlos enteros);
  izquierda y derecha pasan de uno a otro (saltando el que no responde) y abajo vuelve a la
  lista, donde estaba. Un botón que deja de responder con el foco encima lo pasa al otro, o
  a la lista. Con el foco en un botón ninguna fila lo muestra, A hace lo del botón y la barra
  es `[A] Elegir [Y] ... [B] Volver`. Tocar un botón que responde hace lo de A (con su
  confirmación); solo responde la parte que queda entre las barras, y un toque que empieza
  en él y se convierte en arrastre desplaza la lista sin pulsarlo. Tocar una fila devuelve
  el foco a la lista sin reproducir.
- Playlist descargada (también «Canciones que te gustan»): al abrirla con conexión se
  comprueba en segundo plano qué canciones tiene ahora, después de la primera página, y se
  comparan con las de la SD: «faltan» las que están en la playlist y no en la copia (salvo
  las que el usuario borró de ella y las que Spotify no deja nombrar) y «sobran» las de la
  copia que ya no están. Se compara por canciones, nunca por totales. Si hay diferencias,
  una burbuja «La playlist ha cambiado», una vez por apertura. Los álbumes no se comprueban.
- A, o tocar la fila en foco, reproduce desde ella con la lista como cola; X abre el detalle
  de canción. Barra: `[A] Reproducir [X] Detalle [Y] Aleatorio [B] Volver`.
- Y alterna el aleatorio. Es un ajuste de la app, el mismo para todas las listas, y se
  recuerda entre sesiones. La etiqueta de Y dice cómo está ahora («Aleatorio» o «En orden»)
  y al cambiarlo sale una burbuja (§5.9) con el icono de aleatorio y «Aleatorio activado» o
  «Aleatorio desactivado».
- Con aleatorio, la pista elegida suena primero y el resto de la lista le sigue en orden
  aleatorio; sin él, la lista suena en su orden desde la elegida. Si lo que suena es una
  lista, cambiarlo la reordena al momento sin cortar la pista.
- Cargando: filas esqueleto, donde irán (3 bajo el sitio del botón en álbum y playlist), y
  burbuja de espera «Cargando...» (§5.9). B cancela y cierra.
- Error: aviso (§5.8) con el detalle y botón primario «Reintentar»; A reintenta.
- Sin pistas: mensaje centrado «No hay canciones».

### 7.12 Ficha de detalle (pantalla superior)

- Carátula, portada o retrato a 160×160 con contorno y sombra dura de 3 px, como la ficha de
  §7.5, pero sin tiempos ni barra: la carátula va centrada en la altura (y 40) y el bloque de
  textos, centrado junto a ella. Con el mini reproductor (§5.18), el bloque se alinea en
  cambio con el borde superior de la carátula (la línea del título empieza en el mismo
  píxel) y la esquina inferior queda para el mini. Sin imagen, o mientras llega, el icono
  de nota (la flecha para «Descargas», la cuenta para un artista).
- Título en `t_titulo` · `texto` y hasta 4 líneas en `t_cuerpo` · `texto_2`:
  - Canción: artista / álbum / «3:42 - pista 2 - disco 2» (disco solo si hay más de uno) /
    año.
  - Álbum: artista / «Album - 2004» / «11 canciones» o «24 de 31 canciones» / sello.
  - Artista: sus oyentes mensuales, «12.345.678 oyentes mensuales» («12,345,678 monthly
    listeners» en inglés; «1 oyente mensual»), pedidos en la misma carga que el resto; si
    el servicio no los da, «Artista». «Canciones populares» encabeza la lista de abajo.
    Debajo, a `e2`, el principio de su biografía en `t_meta` · `texto_2`, ajustado por
    palabras a la columna en hasta 5 líneas (4 con el mini reproductor), sin rodar; la
    última acaba en «...» si queda texto. Llega en el idioma en que la sirve Spotify. Sin
    oyentes ni biografía, «Artista». El bloque entero cabe siempre junto al retrato: 120 px
    como mucho, 106 con el mini. La biografía se ajusta al parsear la ficha (también cuando
    el mini aparece o desaparece), no al dibujar.
- Biografía completa (su botón, §7.11): la pantalla superior muestra solo el texto, entero
  (hasta 16 KB), en `t_cuerpo` · `texto`, ajustado por palabras al ancho de la pantalla
  menos `e3` a cada lado y el indicador, desde `e3` arriba, sin rodar. Si no cabe, el
  indicador de §5.11 a la derecha. Se ajusta una vez al abrirla; al desplazarse solo se
  parsean las líneas a la vista. Spotify solo la sirve en inglés: en cualquier otro
  idioma, encima del texto, a `e3` del borde y `e2` sobre él, la línea «Texto solo
  disponible en inglés» en `t_meta` · `texto_2`, que no se desplaza.
  Sin mini reproductor (§5.18), suene algo o no: es una página para leer y la ocupa
  entera. Con la barra de estado (§5.22), empieza en y 28 en lugar de `e3`, con una línea
  menos a la vista.
- La ficha de detalle (y bajo la franja de tipos, §5.17) se centra bajo la barra: la
  carátula va en y 50 en lugar de 40 (66 en lugar de 56 bajo la franja).
  - Playlist: «Playlist» / «11 canciones» o «100 de 312 canciones» (crece con cada
    página). Sin propietario: el
    servicio solo da un id de usuario opaco. Descargada y comprobada (§7.11), una línea
    más, «Nuevas: 3 · Ya no están: 1», solo si alguna no es 0 (también en su copia de la
    SD, §7.14).
  - Cargando o con error: su estado como título.
- Vista previa de un resultado de búsqueda (§7.4): se hace con los datos de la fila, sin
  pedir nada salvo la imagen, así que no hay recuentos ni año que contar:
  - Canción: la de siempre (es la pista en foco).
  - Artista: «Artista», sin oyentes.
  - Álbum: «Álbum · <artista>», sin más líneas.
  - Playlist: «Playlist · <propietario>» (aquí sí hay nombre), sin «0 canciones».
- El texto que no cabe en la columna rueda (§5.15).
- La imagen es la del detalle, nunca la de la pista que suena.
- Si suena algo, el mini reproductor (§5.18) ocupa la esquina inferior derecha, bajo la
  columna de textos y con su borde inferior en el de la portada: x 188..388, y 160..200
  (176..216 bajo la franja de tipos). Texto arriba, mini abajo: el bloque de textos acaba
  siempre a `e2` o más de él (y 152 como mucho, 168 bajo la franja). Con 4 líneas acaba en
  127 (143 bajo la franja); el artista con oyentes y 4 líneas de biografía, en 146. La
  portada y su sombra quedan a la izquierda (x ≤ 175).

---

### 7.13 Gestor de descargas

Una página de Ajustes (§7.8), la de «Gestor de descargas»: no es un nivel de detalle. B vuelve
a la página Descargas con el foco en «Gestor de descargas».

```
 INFERIOR
 ┌──────────────────────────┐
 │ [⌂] [⌕] [▮▮▮] [▓⚙▓]      │ 0..32
 │ EN CURSO                 │ cabecera, 24 px, t_meta · texto_2
 │ [▢ Canción         42% ] │ fila §5.3; el artista comparte línea
 │ [  Artista  ▬▬▬▬░░░░░  ] │   con una barra fina de 2 px
 │ EN COLA (3)              │
 │ [▢ Álbum             ◷ ] │ «Descargando 8 de 12»
 │ CON ERROR (1)            │
 │ [▢ Canción           ! ] │ el motivo en la segunda línea
 │ DESCARGADAS (48)         │ lo más reciente primero
 │ [▢ Canción           ✓ ] │
 │──────────────────────────│
 │ [A] Cancelar [X] Borrar  │ y [Y] Pausar [B] Volver
 └──────────────────────────┘
```

- Una sola lista que se desplaza por píxeles, con arrastre (§6.9) e indicador (§5.11). Las
  cabeceras no toman el foco; la primera fila de una sección trae su cabecera a la vista.
  Una sección vacía no sale.
- Secciones:
  - En curso: la canción que se descarga, con su porcentaje (leído una vez por segundo) y
    una barra fina como la del volumen (§5.5): 6 px, contorno `tinta`, `capa_alta` y
    relleno `clorofila`, que se ve igual en la fila en foco.
  - En cola: los álbumes y playlists que aún se están preparando («Preparando la
    descarga...»), los que tienen canciones esperando («Descargando 8 de 12»), y después
    las canciones sueltas, en el orden de la cola. Las de un álbum o playlist en cola no
    salen sueltas: las representa su fila. Una playlist que se sincroniza (§7.11) sale aquí
    igual: «Preparando la descarga...» y luego «Descargando 13 de 15».
  - Con error: todas las que fallaron, con el motivo.
  - Descargadas: álbumes y playlists sin nada en cola («Canciones: 12»; también los que se
    quedaron cortos por canciones con error), y las canciones en la SD que ninguno de ellos
    contiene, de la más reciente a la más antigua.
- Miniatura: la portada de la SD o de la red (§5.3); sin ella, la nota (el corazón para
  Canciones que te gustan). A la derecha, el estado: reloj, error o
  check, en el color secundario de la fila.
- A: una canción en curso o en cola, cancelar; con error, reintentar; descargada, abrir su
  detalle en «Inicio» (cambia a esa pestaña). Un álbum o playlist, descargado o aún
  descargándose («Descargando 8 de 12»), se abre igual: su copia de la SD (§7.14) con todas
  sus canciones, las que aún no han llegado sombreadas y sin poder reproducirse, que se van
  activando según se descargan. Las canciones de un álbum o playlist nunca salen sueltas en
  «Descargadas», tampoco mientras el resto se descarga: las representa su fila. X: borrar
  cualquier fila (en cola, cancelarla). Cancelar
  y borrar piden una segunda pulsación del mismo botón sobre la misma fila mientras la
  burbuja «Pulsa A otra vez para cancelar» / «Pulsa X otra vez para borrar» se ve (2 s).
  Y: pausar o reanudar toda la cola; la etiqueta dice lo que hará y una burbuja confirma.
- Táctil: tocar una fila la enfoca; tocar la enfocada hace lo de A.
- Vacío: mensaje centrado «Todavía no hay descargas».
- Superior: panel `capa` a `e4` de los bordes con «Descargas» en `t_titulo` y, en
  `t_cuerpo` · `texto`, «Canciones: 48 · Álbumes: 3 · Playlists: 2», «Ocupado: 312 MB»
  y «Libre en la SD: 5,1 GB»; debajo, en `t_cabeza` · `texto_2`, el estado de la cola:
  «Descargando», «Nada pendiente», «En pausa», «La tarjeta SD está llena» o «Sin
  conexión». El espacio libre se pide al abrir y cada 10 s, no en cada frame, y en otro
  hilo: con una descarga escribiendo, la SD puede tardar segundos en contestar y la
  interfaz no la espera. Hasta la primera respuesta, «Libre en la SD: ...». Mientras suena
  algo, el mini reproductor (§5.18) va en la esquina del panel, con sus bordes derecho e
  inferior en los del panel (x 184..384, y 184..224), y el panel acaba a `e2` sobre él, en
  y 176. Los textos van anclados arriba y no se mueven; el estado de la cola acaba hacia
  y 162, a 14 px del borde. Sin nada en reproducción, el panel es el de siempre. Con la
  barra de estado (§5.22), el panel empieza en y 36, a `e4` de la línea de la barra como
  su borde inferior del de la pantalla; dentro, `e3` sobre el título y `e2` entre el
  título y las líneas (en lugar de `e4` y `e4`): las líneas bajan 8 px y el estado de la
  cola acaba hacia y 170 con el mini, a 6 px del borde.
- Solo pide frame al pulsar, al cambiar las descargas y con el porcentaje (§9).

### 7.14 Descargas en Inicio

- La tesela «Descargas» (§7.7) abre un nivel de detalle en la pila de «Inicio» que sale del
  índice de descargas, sin red: lista como la de §7.11 con, primero, los álbumes y
  playlists descargados (completos o en curso, lo más reciente primero) con la variante de
  colección (§5.3), y después las canciones descargadas sueltas, lo más reciente primero.
- A en una canción la reproduce con las canciones sueltas como cola (respeta el aleatorio);
  A en una colección la abre. X en una canción, su detalle (con «Borrar descarga»); en una
  colección no hace nada. Barra: `[A] Reproducir` o `[A] Abrir` según la fila,
  `[X] Detalle`, `[Y] Aleatorio`, `[B] Volver`.
- Colección descargada: como el detalle de álbum o playlist (§7.11, filas con número para
  un álbum y con miniatura para una playlist), con todas sus pistas; las que aún no están en
  la SD van con la variante sin descargar (§5.3) y la cruceta las salta. Reproducir pone en
  la cola solo las que están en la SD. X en una canción abre su detalle con «Borrar de esta
  descarga» (§7.10). Encima, con conexión, los dos botones de §7.11
  («Sincronizar» y «Borrar»); sin conexión, uno a todo el ancho, «Borrar descarga». Borrar
  pide una segunda A («Pulsa A otra vez para borrar») y vuelve al nivel anterior. Es la
  única forma de ver una colección sin conexión: el detalle en línea ya reproduce desde la
  SD lo descargado.
- Las dos vistas se actualizan solas cuando cambian las descargas.
- Sin nada descargado: «Todavía no hay nada descargado».
- Superior (§7.12): «Descargas» con «Canciones: N · Álbumes y playlists: M»; una colección,
  su portada (desde la SD), «Álbum - artista» y «Canciones: 12 · 48 MB».

### 7.15 Sin conexión

- Con una credencial guardada, la app entra en las pestañas aunque no llegue a Spotify, y
  funciona con lo descargado:
  - sin Wi-Fi al arrancar, al instante (sin esperar a ningún timeout);
  - con Wi-Fi pero sin respuesta, cuando el arranque falla por la red (no encontrar el
    punto de acceso o el servidor, o no recibir respuesta al renovar la credencial o al
    abrir la biblioteca). Si Spotify contesta que no (credencial revocada, acceso
    rechazado), se va a la pantalla de error o a emparejar, como siempre.
  Sin credencial guardada, se empareja como siempre.
- Indicador fijo: el icono de Wi-Fi tachado junto a la lupa de la pestaña «Búsqueda», en
  el color del icono de la pestaña. No se anima (§9). Dice que no hay sesión con Spotify; la
  barra de estado (§5.22) dice además si hay radio. Al volver el Wi-Fi, la barra recupera
  sus arcos al momento y esta marca sigue hasta «Reintentar conexión».
- Inicio: solo la tesela «Descargas», bajo la etiqueta «Sin conexión: tus descargas», y en
  el sitio de «Mostrar más» el botón «Reintentar conexión».
- Búsqueda: el aviso de error con «Para buscar hace falta conexión...» y «Reintentar», que
  reintenta la conexión.
- Detalle de canción: «Artista», «Álbum» y «Descargar» deshabilitados (§6.1); «Borrar
  descarga» sigue. Reproductor: los enlaces de artista y álbum no responden y X no
  descarga; el icono de estado sigue.
- Reproducción: solo lo descargado. Al pasar a una pista que no está en la SD, salta a la
  siguiente descargada en la dirección en que iba la cola; si no queda ninguna, el
  reproductor muestra «Sin conexión, y nada de esta cola está descargado.».
- «Reintentar conexión» (Inicio, Búsqueda) y «Volver a conectar» (Ajustes) conectan sin
  salir de las pestañas, y lo que suena sigue sonando:
  - sin Wi-Fi, al instante, la burbuja «Sigue sin conexión» (icono de Wi-Fi tachado);
  - con Wi-Fi, «Conectando...» y el arranque en segundo plano. Si llega, «Conectado de
    nuevo»: el indicador se va, Inicio carga sus playlists y todo vuelve a funcionar, sin
    cortar la canción. Si falla por la red, «Sigue sin conexión». Si Spotify dice que no a
    la cuenta, la sesión arranca de nuevo como al abrir la app (pantalla de error o
    emparejar), y ahí sí se para la música.
  Las burbujas salen en la vista que esté en pantalla (Inicio, Reproducción o un detalle).
- Si el Wi-Fi se va con la app ya conectada (se mira una vez por segundo), las pestañas
  pasan a verse y comportarse como tras un arranque sin conexión, con la burbuja «Se perdió
  la conexión» y sin parar lo que suena desde la SD. La descarga en curso vuelve a la cola.
- Las descargas en cola esperan: el motor no descarga sin conexión.
- Una playlist descargada no se comprueba contra Spotify (§7.11) sin conexión.

### 7.16 Cola

Una página de la pestaña «Reproducción», que se abre tocando «3 de 24» o con Y (§7.5).

```
 INFERIOR
 ┌──────────────────────────┐
 │ [⌂] [⌕] [▓▮▮▮▓] [⚙]      │ 0..32
 │ [<] Cola · Álbum    4 / 11│ 32..68: cabecera
 │     The New Abnormal      │
 │ [▮▮▮ Ode To The Mets 5:51]│ 72..113: la que suena
 │ [▢ Selfless          3:42]│ 117..158
 │ [▢ The Adults Are... 5:09]│ 162..203
 │ [A] Reproducir [X] Quitar │ [B] Volver
 └──────────────────────────┘
```

- Cabecera: panel `capa` de 36 px bajo la barra de pestañas, con una línea `tinta` abajo; las
  filas pasan por debajo. A la izquierda, el botón de atrás de 24×24 de la cabecera de página
  (§5.19), táctil en 40×36; B lo muestra pulsado. A su derecha, dos líneas: qué es, en
  `t_meta` · `texto_2`, y su nombre, en `t_cuerpo` · `texto`. El nombre que no cabe rueda
  (§5.15) en vez de recortarse, y vuelve a empezar al volver a la página.

  | Origen | Primera línea | Segunda |
  |---|---|---|
  | Álbum | Cola · Álbum | su nombre |
  | Playlist o Canciones que te gustan | Cola · Playlist | su nombre |
  | Artista | Cola · Canciones populares | el artista |
  | Canción suelta | Cola · Radio | «A partir de <canción>» |
  | Descargas | Cola | Descargas |

- Al final de la primera línea, la posición («4 / 11») y, antes, los iconos de aleatorio (si la
  cola va en aleatorio) y de repetir (si repite; con «1» si es la canción), en `texto_2`.
- La cola entera en el orden en que suena, en filas de lista (§5.3) con arrastre (§6.9) e
  indicador (§5.11): 3 filas enteras. Al abrirla, la pista que suena es la primera fila
  visible y tiene el foco: debajo está lo que viene y encima lo que ya sonó.
- La pista que suena cambia su miniatura por tres barras quietas `clorofila` sobre
  `capa_alta` (la marca de la pestaña «Reproducción»), su segunda línea dice «Sonando ·
  <artista>» y en reposo su título va en `lima`. En la fila en foco las barras van en `tinta`
  sobre la propia fila. Al cambiar de pista, la marca se mueve y el foco no.
- Las que ya sonaron llevan, en reposo, el título en `texto_2`.
- A, o tocar la fila en foco, salta a esa pista y la cola sigue desde ella; en la que ya
  suena no hace nada. Tocar otra fila la enfoca. La página sigue abierta.
- X quita la pista en foco, con una segunda pulsación sobre la misma fila mientras se ve la
  burbuja «Pulsa X otra vez para quitar» (2 s, como en §7.13). La que suena no se puede
  quitar y la barra no ofrece X. Al quitarla, el foco pasa a la fila anterior (a la primera
  si no había ninguna). Lo quitado de una radio no vuelve en sus tandas siguientes
  (se recuerdan las 64 últimas).
- Mientras llegan las canciones de una radio, tras la última fila hay otra, sin superficie ni
  foco, con el reloj y «Añadiendo canciones parecidas...» en `texto_2`. Quieta (§9).
- La lista puede crecer abierta (una radio, las páginas de una playlist): el foco se queda en
  su pista y la fila en el mismo sitio de la pantalla, también durante un arrastre.
- Navegación como un detalle (§7.9): B o el botón de atrás la cierran, L/R cambian de
  pestaña y al volver sigue abierta. Elegir otra cosa que sonar (una cola nueva) la cierra.
- Superior: con el foco en la pista que suena, su ficha de reproducción (§7.5: carátula,
  título, artista, álbum, tiempos y barra de progreso), sin mini reproductor; en las demás,
  la ficha de la pista en foco (§7.12), como la de los resultados (§7.4): la imagen grande se
  pide cuando el foco lleva quieto un momento y, hasta que llega, se ve su miniatura desde el
  primer frame (o el hueco de sustitución si no la hay).
- Solo pide frame por pulsación, cambios de la cola o de la pista que suena, miniaturas,
  burbuja e idioma, y cada vez que el nombre que rueda avanza un píxel (§9).

## 8. Movimiento

- Duraciones en frames a 60 Hz. Máximo 8 frames. Única excepción: la inercia de las listas
  al soltar un arrastre, 16 frames (§6.9).
- Cambios de estado en un solo frame, sin interpolación ni fundidos, salvo las
  transiciones elegidas a propósito y listadas aquí. Cada una muestra de dónde viene o
  adónde va algo (no es adorno), nunca retrasa la entrada, se puede invertir a medias y
  solo redibuja mientras dura; pueden pasar de 8 frames.
  - La carátula que pasa a ser el fondo de la letra, y la vuelta (§7.5): 400 ms.
  - Los versos al deslizarse al siguiente (§7.5): 300 ms.
- Ninguna animación en bucle fuera de los indicadores de carga y del texto que rueda
  (§5.15).

---

## 9. Rendimiento

- Cada pantalla tiene un flag `dirty`. Llamar a `C3D_FrameBegin` / `C3D_FrameEnd` solo cuando
  `dirty` sea verdadero.
- `C2D_TextParse` + `C2D_TextOptimize` solo al cambiar el contenido, nunca en el bucle de
  dibujo.
- Carátula: textura `C3D_Tex` 256×256 RGBA8 con subtextura al tamaño real; conversión a
  formato tiled en el hilo de descarga.
- En el reproductor solo se marca `dirty` por:
  - progreso, descarga y reloj (≤ 1 vez por segundo),
  - feedback de pulsación (§6) mientras dura,
  - cambio de volumen o pausa,
  - llegada de la carátula,
  - aparición y retirada de la burbuja,
  - la barra de estado (§5.22): ≤ 1 vez por minuto, salvo cambios de batería o Wi-Fi.
- La barra de estado lee la consola una vez por segundo, solo visible y con las pantallas
  encendidas; oculta, nada. Marca `dirty` en la superior solo cuando cambia lo que dibuja.
- En el reproductor (la pantalla inferior de «Reproducción») no dibujar indicadores de carga
  ni animaciones en bucle con el audio sonando: la única es el texto que rueda (§5.15). Él y
  la ficha de lo que suena, arriba, marcan `dirty` además cada vez que un texto que rueda
  avanza un píxel; si todo cabe, quedan quietos.
- Las letras sincronizadas (§7.5) son la única animación de la superior en «Reproducción»:
  300 ms a cada cambio de verso, y quietas entre uno y otro; y el paso de 400 ms entre la
  carátula y la letra.
- Las vistas de detalle solo marcan `dirty` por pulsación, llegada de datos, imagen o
  miniaturas, y cambio de idioma. La ficha de arriba, además, cada vez que un texto que rueda
  avanza un píxel (§5.15); si todo cabe, queda quieta.
- Los detalles de álbum, artista y playlist se cargan en un hilo por debajo del
  decodificador, con una sola sesión keep-alive para la entidad y el lote de pistas. Abrir
  otro detalle cancela la carga en curso sin esperarla. De una playlist se piden páginas
  de 50 (`from`/`length`), cada una con su lote de nombres; las pistas van en un buffer
  propio del documento, hecho al abrirlo y liberado al reutilizarlo. La lista solo prepara
  el texto y las miniaturas de una ventana de 24 filas alrededor de lo visible; al moverse
  la ventana, las miniaturas que ya estaban se recolocan sin volver a descargarse.
- La comprobación de una playlist descargada (§7.11) es una petición por apertura, nunca en
  bucle, con el mismo hilo de detalles y después de las páginas que pide la lista; abierta
  otra vez antes de 60 s, se reutiliza la anterior. «Canciones que te gustan» no pide nada:
  usa la lista entera que ya trajo su primera carga. Las pistas van como ids de 16 bytes.
  La diferencia se calcula al llegar la lista y al cambiar las descargas, no por frame.
- En los resultados, la pantalla superior solo marca `dirty` cuando cambia el tipo o el
  foco, llega una imagen, rueda un texto (§5.15) o empieza y acaba el empujón de la franja
  (§5.17). Nada por frame: el audio no da tirones al recorrer la lista.
- El mini reproductor (§5.18) marca `dirty` en la pantalla superior al aparecer o
  desaparecer y, mientras se ve, solo cuando cambia la fase, la pista, la pausa, el píxel de
  la banda (no el segundo: con 198 px, una canción de 4 min avanza un píxel cada ~1,2 s), el
  idioma o llega la carátula, y cada `LOADER_STEP` frames mientras gira su spinner. Sus
  textos se parsean solo al cambiar de pista o de idioma.
- Las playlists de «Inicio» se cargan una vez al entrar en las pestañas, en otro hilo por
  debajo del decodificador y con una sesión keep-alive (historial, carpeta y la cabecera de
  las recientes que no están en ella). La rejilla solo marca `dirty` por pulsación, llegada
  de datos o miniaturas y cambio de idioma; los nombres se preparan al cambiar el contenido
  o el idioma.
- Con el audio sonando en otra pestaña, el reproductor no marca `dirty`: solo cuentan la
  pestaña visible y la barra de pestañas. Cambiar de pestaña redibuja las dos pantallas una
  vez.
- El audio se decodifica en su propio hilo (`audio.c`), por encima de la interfaz: nada que
  la bloquee corta el sonido. El bucle principal le manda órdenes por una cola y en cada
  vuelta, sea cual sea la pestaña, lee cómo va (fin, fallo, posición). Con 4 o más buffers
  en cola descansa entre uno y otro, para no parar la pantalla al empezar una pista o tras
  un salto.
- La búsqueda y cualquier otro hilo que pueda coincidir con la reproducción van por debajo
  de la prioridad del decodificador.
- Miniaturas de resultados:
  - Un único hilo de descarga con una sesión keep-alive a `i.scdn.co`; primero las filas
    visibles, luego las 4 siguientes.
  - Pool fijo de texturas 64×64 RGBA8, sin reservas por miniatura. Decodificación y conversión
    a formato tiled en el hilo; subida de la textura en el hilo principal.
  - Marcar `dirty` al llegar cada miniatura visible.
  - Pausarlas mientras se prepara la pista (token, access point, clave de audio): se pide
    parar al hilo sin esperarlo, y la preparación empieza cuando termina su petición en
    curso. Durante la descarga del audio siguen: son unos KB frente a megas de audio. Lo ya
    descargado se conserva.
  - No pararlo al salir de la pestaña «Búsqueda»: esperar a su petición en curso bloquearía
    el hilo principal, y con él la interfaz. Solo pide las filas visibles y las 4 siguientes.
- Motor de descargas:
  - Un solo hilo por debajo del decodificador, una pista (o una colección por resolver) a
    la vez. Las escrituras en la SD y el índice van en hilos de fondo, nunca en el bucle
    principal.
  - El reproductor manda: mientras prepara una pista o descarga la que suena, el motor no
    empieza nada, y la pista que estuviera bajando se para y vuelve a la cola.
  - Las claves de audio salen de un cupo que Spotify limita por cuenta y consola (unas 15
    seguidas, luego una cada 30 s). El motor deja siempre una reserva para el reproductor,
    y un rechazo por cupo pausa toda la cola un rato en vez de marcar la pista con error.
  - Las vistas leen el porcentaje como mucho una vez por segundo.

---

## 10. Implementación

### 10.1 `source/ui/theme.h`

```c
/* Tokens visuales del sistema Bisagra (docs/STYLES.md).
 * Sin dependencias de 3DS para poder testearlos en host.
 * Empaquetado RGBA con R en el byte bajo, igual que C2D_Color32().
 * Todos los colores son opacos. */
#ifndef THEME_H
#define THEME_H

#include <stdint.h>

#define THEME_RGB(r, g, b) \
	((uint32_t)(r) | ((uint32_t)(g) << 8) | \
	 ((uint32_t)(b) << 16) | 0xFF000000u)

/* Fondo y superficies */
#define COL_FONDO_SUP  THEME_RGB(0x1A, 0x70, 0x49)
#define COL_FONDO_INF  THEME_RGB(0x13, 0x60, 0x40)
#define COL_CAPA       THEME_RGB(0x0C, 0x3F, 0x28)
#define COL_CAPA_ALTA  THEME_RGB(0x17, 0x60, 0x3E)
#define COL_CAPA_LUZ   THEME_RGB(0x23, 0x7A, 0x52)
#define COL_SOMBRA     THEME_RGB(0x08, 0x30, 0x1E)

/* Acento */
#define COL_CLOROFILA  THEME_RGB(0x2E, 0xE8, 0x7A)
#define COL_MENTA      THEME_RGB(0x8C, 0xF5, 0xB5)
#define COL_MUSGO      THEME_RGB(0x1B, 0xB8, 0x5C)
#define COL_LIMA       THEME_RGB(0xC6, 0xF5, 0x42)
#define COL_TINTA      THEME_RGB(0x04, 0x14, 0x0B)

/* Texto */
#define COL_TEXTO      THEME_RGB(0xFF, 0xFF, 0xFF)
#define COL_TEXTO_2    THEME_RGB(0xC4, 0xEE, 0xD6)
#define COL_TEXTO_OFF  THEME_RGB(0x92, 0xC3, 0xA8)

/* Estado */
#define COL_CORAL      THEME_RGB(0xFF, 0x7A, 0x66)
#define COL_CORAL_LUZ  THEME_RGB(0xFF, 0xB0, 0xA3)
#define COL_CORAL_OSC  THEME_RGB(0xD8, 0x54, 0x43)
#define COL_AMBAR      THEME_RGB(0xFF, 0xD2, 0x5C)
#define COL_AMBAR_LUZ  THEME_RGB(0xFF, 0xE7, 0x9E)
#define COL_AMBAR_OSC  THEME_RGB(0xC9, 0x9A, 0x1F)

/* Botones físicos */
#define COL_BTN_A      THEME_RGB(0xFF, 0x4F, 0x45)
#define COL_BTN_B      THEME_RGB(0xFF, 0xD2, 0x3F)
#define COL_BTN_X      THEME_RGB(0x3F, 0xA2, 0xFF)
#define COL_BTN_Y      THEME_RGB(0x39, 0xD9, 0x7A)

/* Espaciado y forma (px) */
enum {
	SP_1 = 4, SP_2 = 8, SP_3 = 12, SP_4 = 16, SP_6 = 24,
	OUTLINE_W = 1,
	BEVEL_W = 2,
	SHADOW_OFF = 2,
	ART_SHADOW_OFF = 3,
	PRESS_SHIFT = 2,
	FOCUS_W = 2, FOCUS_GAP = 1,
	TOUCH_MIN = 32,
	BAR_H = 24,
	TAB_H = 32,
	ROW_H = 41,
	THUMB_SIZE = 33,
	ART_SIZE = 160,
	ART_BIG = 216,       /* carátula grande de la pantalla superior: 240 - 2·e3 */
	ART_BIG_BAR = 200,   /* la misma con la barra de estado (§5.22) */

	BTN_PLAY = 48, BTN_SKIP = 40,
	GLYPH_H = 14,
	PROGRESS_H = 8, VOLUME_H = 6,
	/* §5.16 tesela: la fila de resultados en compacto, de una línea. */
	TILE_H = TOUCH_MIN,
	TILE_COVER = TILE_H - 2 * SP_1,
	GRID_GAP = SP_1,
	/* §5.17 franja de tipos, centrada en la altura junto con la ficha */
	RESULTS_STRIP_H = SP_6,
	RESULTS_BAND_H = 2,
};

/* Movimiento (frames a 60 Hz) */
enum {
	ANIM_PRESS_MIN = 6,
	ANIM_EDGE = 6,
	EDGE_SHIFT = 3,
	LOADER_STEP = 6,
	BUBBLE_SHOW = 60,
};

/* §7.4, §7.7: foco quieto antes de pedir la imagen de una vista previa */
enum { PREVIEW_DELAY = 18 };

/* Escalas de texto */
#define TXT_TITULO 0.75f
#define TXT_CABEZA 0.60f
#define TXT_CUERPO 0.50f
#define TXT_META   0.45f

#endif
```