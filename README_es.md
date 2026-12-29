<h1 align="center">
  <img src="romfs/gfx/logo.png" alt="3DSpotify" width="256">
</h1>

<p align="center">
  Cliente no oficial de Spotify para Nintendo 3DS
</p>

<p align="center">
  <a href="https://github.com/davidabejon/3DSpotify/releases/latest"><img src="https://img.shields.io/github/v/release/davidabejon/3DSpotify?label=Versi%C3%B3n&color=1DB954" alt="Versión"></a>
  <a href="https://github.com/davidabejon/3DSpotify/releases"><img src="https://img.shields.io/github/downloads/davidabejon/3DSpotify/total?label=Descargas&color=007EC6" alt="Descargas"></a>
  <a href="https://db.universal-team.net/3ds/3dspotify"><img src="https://img.shields.io/badge/Universal--DB-Disponible-8A2BE2" alt="Universal-DB"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/davidabejon/3DSpotify?label=Licencia&color=8A8A8A" alt="Licencia"></a>
</p>

<p align="center">
  <a href="https://github.com/davidabejon/3DSpotify/releases/latest"><b>Descargar</b></a> ·
  <a href="#instalación"><b>Instalar</b></a> ·
  <a href="https://davidabejon.github.io/3DSpotify/"><b>Web</b></a> ·
  <a href="README.md"><b>English</b></a>
</p>

<p align="center">
  <img src="assets/playing.png" alt="Reproduciendo" width="350">
  <img src="assets/results.png" alt="Resultados de búsqueda" width="350">
</p>

> [!WARNING]
> **Compatibilidad de cuentas de Spotify**
>
> Algunas cuentas Premium, al parecer las creadas a partir de cierta fecha, ya
> no pueden obtener las claves de audio que necesita 3DSpotify. El inicio de
> sesión y la búsqueda funcionan, pero todas las canciones fallan con
> `Audio key refused (0x0001)`, aunque la cuenta funciona con normalidad en las
> apps oficiales.
>
> Es una restricción de Spotify que afecta a todos los clientes basados en
> librespot ([librespot#1649](https://github.com/librespot-org/librespot/issues/1649)),
> no un problema de la app ni de tu consola. Un futuro modo mando a distancia,
> para controlar Spotify en otro dispositivo, funcionará con todas las cuentas.

## Resumen
Este repositorio contiene:
- El cliente nativo para 3DS, con el punto de entrada en `source/main.c` y los módulos de interfaz en [source/ui](source/ui), que empareja la cuenta desde la consola, busca canciones, artistas, álbumes y playlists, y reproduce audio local con carátula.
- Probes independientes de protocolo y herramientas de build/tests en `source` y `tests`.

## Requisitos
- Cuenta de Spotify **Premium**.
- Una Nintendo 3DS con Homebrew Launcher y conexión Wi-Fi.
- Para compilar desde código: devkitPro con devkitARM, libctru, citro2d, citro3d y 3dsxtool, además de Python 3.12 o posterior.

La preparación de audio intercambia OAuth por credenciales reutilizables del AP
y autentica una nueva conexión antes de pedir la clave, siguiendo el flujo de
librespot. Estas credenciales AP quedan en memoria: no se guardan ni se registran.
El token de biblioteca que se obtiene con ellas dura alrededor de una hora: la
app lo renueva en segundo plano antes de que caduque, o cuando el servidor lo
rechaza (401), así que una sesión larga no requiere volver a conectar.
El rechazo muestra el código del servidor, que por sí solo no demuestra que
falte Premium.

## Instalación

Cada versión incluye `3DSpotify.3dsx` (Homebrew Launcher) y `3DSpotify.cia`
(menú HOME). Elige uno de estos métodos:

### Universal Updater

1. Abre **Universal Updater** en la consola.
2. Busca **3DSpotify** y selecciónalo.
3. Instala el `.cia` o el `.3dsx`.

### Código QR con FBI (`.cia`)

- Abre **FBI** y elige **Remote Install → Scan QR Code**.

<img src="site/assets/qr-cia.svg" alt="Código QR con el enlace de descarga de 3DSpotify.cia" width="180">

El código enlaza al [último `.cia`](https://github.com/davidabejon/3DSpotify/releases/latest/download/3DSpotify.cia).

### Manualmente

- **`.3dsx`:** descarga [`3DSpotify.3dsx`](https://github.com/davidabejon/3DSpotify/releases/latest/download/3DSpotify.3dsx),
  cópialo a `SD:/3ds/3DSpotify/` y ábrelo desde Homebrew Launcher.
- **`.cia`:** descarga [`3DSpotify.cia`](https://github.com/davidabejon/3DSpotify/releases/latest/download/3DSpotify.cia),
  cópialo a la SD, instálalo con FBI y ábrelo desde el menú HOME.

La configuración y las descargas se guardan en `SD:/3ds/3DSpotify/`.

## Uso

### Inicio de sesión

En el primer arranque, la consola muestra un código en la pantalla superior.
Abre `spotify.com/pair` en el móvil o el ordenador, inicia sesión, introduce el
código y acepta, o escanea el código QR de la pantalla inferior. La credencial
se guarda en la SD, así que los siguientes arranques se conectan solos.

Si la sesión no puede iniciarse, la pantalla inferior explica el motivo:
**A** reintenta, **Y** vuelve a emparejar con un código nuevo y **START** sale.
**SELECT** cambia el idioma en cualquier pantalla. Con la sesión iniciada,
**START** pide una segunda pulsación antes de cerrar la app.

### Pestañas

| Pestaña | Qué contiene |
|---|---|
| **Inicio** | Canciones que te gustan, tus descargas y tus seis playlists más recientes (**Mostrar más** lista hasta 24). |
| **Búsqueda** | Canciones, artistas, álbumes y playlists, y tus tres últimas búsquedas. |
| **Reproducción** | La canción actual, sus controles y el volumen. |
| **Ajustes** | Opciones de General, Reproducción, Descargas, Cuenta y Actualizaciones. |

- Toca una pestaña, o usa **L/R** (y **ZL/ZR** en New 3DS), para cambiar. La
  música sigue sonando en todas las pestañas.
- La pantalla superior muestra una barra de estado (hora, Wi-Fi, batería,
  temporizador) y, debajo, el logo, la tarjeta de lo que suena o la del
  elemento resaltado.

### Controles

| Botón | Inicio | Búsqueda | Reproducción | Listas (álbum, artista, playlist) |
|---|---|---|---|---|
| **A** | Abrir playlist | Reproducir canción / abrir resultado | Pausar / reanudar | Reproducir desde esa canción |
| **B** | — | Volver | Volver a la pestaña anterior | Subir un nivel |
| **X** | — | Detalle de la canción | Mostrar/ocultar la letra | Detalle de la canción |
| **Y** | Buscar | Nueva búsqueda | Cola | Aleatorio sí/no |
| **Botón deslizante** | Moverse | Moverse | Desplazar la letra sin sincronizar | Moverse |
| **Cruceta** | Moverse | Arriba/abajo: moverse · izq./der.: tipo de resultado | Izq./der.: canción · arriba/abajo: volumen | Moverse |

En **Búsqueda**, también puedes deslizar en horizontal sobre los resultados
para cambiar de tipo.

En la pestaña **Reproducción**, toca el título, el artista o el álbum para
abrir su detalle, y arrastra la barra de progreso para saltar cuando la canción
esté descargada entera. Desde ese momento, **anterior** vuelve a empezar la
canción pasados sus 3 primeros segundos. Los botones a los lados de los controles
activan el aleatorio y cambian la repetición (no, cola, canción). Toca
«3 de 24», o pulsa **Y**, para ver la cola: reproduce cualquier canción de
ella, o pulsa **X** dos veces para quitarla. Una canción suelta va seguida de una radio
infinita de canciones parecidas; un álbum o una playlist reproduce su propia
lista, en orden o aleatoria.

La canción que suena aparece marcada en álbumes, playlists y resultados de
búsqueda. Puedes saltar mientras una canción carga o si ha fallado; con
conexión, la que falla se salta sola, hasta tres fallos seguidos. Desenchufar
los auriculares pausa la música.

El botón de aleatorio junto al de descargar una playlist activa el modo
aleatorio y reproduce una de sus canciones al azar.

Al cerrar la app se guardan la cola, el punto de la canción, el volumen y la
pestaña: al volver a abrirla los muestra, y **A** sigue desde ahí, en cuanto la descarga llega a ese punto. En **Ajustes
→ General → Pestaña al abrir** puedes fijar otra pestaña.

### Letras

Pulsa **X**
en la pestaña **Reproducción** para cambiar la carátula de la pantalla superior
por la letra. Las sincronizadas siguen la canción; las demás se desplazan con
el botón deslizante. Vienen activadas; se apagan en **Ajustes → Reproducción →
Letras**.

> [!IMPORTANT]
> Las letras vienen de [LRCLIB](https://lrclib.net), un tercero que no es
> Spotify. Con el ajuste activado, la app le envía el título, el artista, el
> álbum y la duración de cada canción que escuchas. Con él apagado, la app
> nunca contacta con lrclib.net.

### Descargas y modo sin conexión

Las canciones, álbumes y playlists (también Canciones que te gustan) se pueden
guardar en la SD desde su detalle, o con el icono de descarga de
la pestaña **Reproducción**. Se descargan en segundo plano, una canción cada vez. Spotify
limita cuántas claves de audio puede pedir una cuenta, así que una playlist
grande tarda un rato.

- Una playlist descargada muestra **Sincronizar (+3 −1)** cuando ha cambiado
  en Spotify; **Sincronizar** descarga las canciones nuevas y borra las que ya
  no están.
- **Ajustes → Descargas → Gestor de descargas** lista todas las descargas por
  estado, con el espacio usado y libre en la SD.
- Las descargas siguen cifradas y solo se reproducen en la consola y con la
  cuenta que las descargó.

Sin Wi-Fi, o si no se puede llegar a Spotify, la app arranca sin conexión y
solo reproduce lo descargado. Lo mismo ocurre si se cae el Wi-Fi con la app
abierta: la música descargada sigue sonando y la descarga en curso espera a que
vuelva la conexión. **Reintentar conexión** (Inicio) o
**Volver a conectar** (Ajustes) vuelven a conectar sin cortar la música.

### Ajustes

| Categoría | Opciones |
|---|---|
| **General** | Idioma, pestaña al abrir, barra de estado, qué hace cerrar la tapa, borrar búsquedas recientes. |
| **Reproducción** | Estéreo o mono, calidad de streaming (96/160/320 kbps; una pista demasiado larga, unos 5 minutos a 320, usa una menor), letras, temporizador. |
| **Descargas** | Gestor de descargas, sincronizar playlists al iniciar, calidad de descarga. |
| **Cuenta** | Volver a conectar, emparejar otra cuenta. |
| **Actualizaciones** | Versión instalada y última, buscar actualizaciones, novedades, comprobar al iniciar. |

## Compilar el cliente nativo

Instala devkitPro con devkitARM, libctru, citro2d, citro3d y 3dsxtool, además
de Python 3.12 o posterior. Desde la raíz del repositorio:

```powershell
python source\build.py --app 3dspotify --fetch-deps --debug
```

El target predeterminado y único cliente completo es `3dspotify`. Omite
`--debug` para generar una versión optimizada. La descarga
fija y verifica mbedTLS 3.6.7, `stb_vorbis` y `qrcodegen` 1.8.0 (el código QR
del emparejamiento); también genera la cabecera de
Vorbis desde esa misma fuente verificada. Tras descargar las dependencias, se
puede compilar sin `--fetch-deps`.

Las pruebas de build e integración se ejecutan desde la raíz con:

```powershell
python -m unittest discover -s tests
```

La prueba C de codificación, cola y cancelación se ejecuta si hay un compilador
C nativo disponible; en caso contrario, unittest la marca como omitida.

GitHub Actions ([ci.yml](.github/workflows/ci.yml)) ejecuta estas pruebas y las
de TLS (`tests/tls3ds_test.c`) en Linux y compila el `.3dsx`, en cada pull
request a `main`.

El artefacto queda en
`source\dist\3ds\3DSpotify\3DSpotify.3dsx`. Cópialo a
`SD:/3ds/3DSpotify/` y ejecútalo desde Homebrew Launcher, o envíalo desde el
PC con:

```powershell
3dslink.exe source\dist\3ds\3DSpotify\3DSpotify.3dsx -a <IP_DE_LA_CONSOLA>
```
`3dslink` forma parte de las herramientas de devkitPro.

Para instalarla en el menú HOME, genera también el CIA (requiere `makerom` y
`bannertool`, incluidos en las herramientas de devkitPro):

```powershell
python source\build.py --cia
```

Se genera `source\dist\3ds\3DSpotify\3DSpotify.cia`; cópialo a la SD e
instálalo con FBI o un instalador de CIA similar (requiere custom firmware).
La app crea `SD:/3ds/3DSpotify/` si hace falta y guarda allí su configuración
y sus datos locales.

Tanto el `.3dsx` como el `.cia` empaquetan el directorio `romfs/` del
repositorio, que la app lee como `romfs:/`; si falta, el build se detiene.
Contiene el logo de la pantalla superior, `romfs/gfx/logo.png`:

- un diseño propio, sin el nombre ni el logo de Spotify;
- un PNG RGBA de 8 bits de 256×128 px como máximo, que se dibuja 1:1 sin
  reescalar (una imagen mayor no se carga); conserva su canal alfa, bordes
  suaves incluidos.

Sin un logo válido, la pantalla superior muestra el nombre de la app como
texto.

## Probes

Los probes son pequeñas aplicaciones independientes que prueban, cada una por
separado, un paso del cliente. Se usaron para construirlo pieza a pieza y
siguen siendo útiles para diagnosticar problemas en una 3DS real. Ejecútalos
uno después de otro en el orden de la tabla: cada paso se apoya en los
anteriores (por ejemplo, los últimos probes usan el token que guarda
`probe_pair`), así que el primero que falle indica dónde está el problema.

| Target | Qué comprueba |
|---|---|
| `probe_tls` | Handshakes TLS 1.2 y una petición HTTPS contra los servidores de Spotify, con tiempos. Escribe `spotify-tls.log` junto al `.3dsx`. |
| `probe_pair` | El emparejamiento de la consola mediante spotify.com/pair y el guardado del token en la SD. |
| `probe_ap` | El inicio de sesión en el access point de Spotify y el mantenimiento de la sesión. |
| `probe_meta` | La cadena completa de inicio de sesión y la lectura de la biblioteca y los metadatos de una canción. |
| `probe_audio` | La decodificación de Ogg Vorbis y su reproducción por NDSP (lee `test.ogg`; sin red). |
| `probe_play` | Una canción de principio a fin: clave de audio, descarga, descifrado y reproducción. |
| `probe_search` | La búsqueda por tipos mediante el servicio del web player de Spotify: cómo encontrar el hash de sus consultas en open.spotify.com, las cabeceras que acepta, la forma y los tiempos de cada tipo de resultado, un hash caducado, y la búsqueda de siempre para comparar. Escribe `probe_search.log` y las respuestas (`probe_search_*.json`, con el nombre de usuario tapado) junto al `.3dsx`. |
| `probe_artist` | Lo que traen los metadatos de un artista para su detalle: tamaño y campos de la respuesta, la biografía, los álbumes, sencillos y recopilatorios con sus nombres, fechas y orden, y dos posibles fuentes de oyentes mensuales con sus tiempos. Lee hasta tres artistas más de `probe_artist.txt` (un id, URI o enlace por línea). Escribe `probe_artist.log` y las respuestas (`probe_artist_*.json`, `probe_artist_1_metadata.bin`, con el nombre de usuario tapado) junto al `.3dsx`. |
| `probe_sync` | Lo que necesita sincronizar una playlist descargada: su revisión y si cambia con el contenido, lo que cuesta su lista de pistas entera en una petición y por páginas, la lista contra el índice de descargas, y borrar un fichero descargado mientras está abierto (sobre una copia). Lee la playlist de `probe_sync.txt` (una URI o enlace, o `liked`); sin él, la primera playlist descargada. Pide editarla en otro dispositivo y vuelve a medir. Escribe `probe_sync.log` junto al `.3dsx`. |
| `probe_status` | Lo que lee la barra de estado, una vez por segundo y con sus tiempos: la hora, el nivel de batería, la carga y el cargador de `ptm`, el porcentaje de batería del MCU (si `mcu::HWC` se abre), la intensidad del Wi-Fi y el estado de AC, y los auriculares. **A** marca el log, **START** sale. Escribe `sdmc:/3ds/3DSpotify/probe_status.log`. |

Compila uno con `--app`, por ejemplo:

```powershell
python source\build.py --app probe_tls --fetch-deps
```

El resultado queda en `source/dist/3ds/<target>/`; copia esa carpeta a
`SD:/3ds/<target>/` y ábrelo desde Homebrew Launcher.

## Licencia y créditos
- Licencia: Apache License 2.0 — ver el archivo `LICENSE` en la raíz del repositorio.
- Autor: David Abejón.
- Basado en [SpotiBacan](https://github.com/ohquebacan/spotibacan), de
  [ohquebacan](https://github.com/ohquebacan). El directorio
  `source/platform3ds/`, los directorios `source/probe_*/` y `source/build.py`
  proceden de ese proyecto y se han modificado para 3DSpotify. Ver `NOTICE`.
- Librerías incluidas: stbi (stb_image) en `include/stb_image.h` y demás dependencias fijadas por el build nativo.