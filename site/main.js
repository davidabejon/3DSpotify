/* 3DSpotify — web del proyecto.
 * Textos en inglés y español (como las tablas de source/lang/), la maqueta
 * interactiva de la app y el estado pulsado de los botones
 * (docs/STYLES.md §6.3). */
(function () {
	"use strict";

	/* ------------------------------------------------------------ */
	/* Textos. Cada clave existe en los dos idiomas; las *_html solo */
	/* llevan marcado propio (strong, code, a). Las m_, s_, o_, d_ y */
	/* a_ son de la maqueta y copian las de source/lang/.            */
	/* ------------------------------------------------------------ */

	var STR = {
		en: {
			page_title: "3DSpotify",
			page_desc: "Unofficial Spotify client for the Nintendo 3DS. Search, play and download music on the console.",
			lang_name: "English",
			skip: "Skip to content",
			issue_title: "Known issue: some Premium accounts can’t play music",
			issue_text: "Some Spotify Premium accounts get <code>Audio key refused (0x0001)</code> on every song. <strong>This is a Spotify problem, not a 3DSpotify bug:</strong> Spotify’s servers refuse the audio key for those accounts, and other unofficial clients hit the same error (<a href=\"https://github.com/librespot-org/librespot/issues/1649\">librespot #1649</a>). <strong>It can’t be fixed from the app</strong>, since it depends on Spotify’s service. In the future, 3DSpotify will also work as a remote control for your Spotify session on another device, and that will work with every account.",
			hero_lema: "Spotify on your Nintendo 3DS.",
			hero_frase: "Search, play and download music on the console itself, with no PC in between.",
			download: "Download",
			repo: "Source code",
			release_note: "Latest release on GitHub: .3dsx and .cia.",

			shots_title: "Screenshots",
			shots_lead: "The app as it really looks on the console.",
			shot_playing: "Playing a song.",
			shot_playing_alt: "3DSpotify playing a song: album art on the top screen, player controls on the bottom screen",
			shot_results: "Search results.",
			shot_results_alt: "3DSpotify search results: the result types and a preview on the top screen, the song list on the bottom screen",

			qr_title: "Installation",
			qr_lead: "Scan this code from the console to install the latest .cia straight from the release.",
			qr_alt: "QR code with the download link of 3DSpotify.cia",
			qr_step1: "Open <strong>FBI</strong> on a console with custom firmware.",
			qr_step2: "Choose <strong>Remote Install</strong> → <strong>Scan QR Code</strong>.",
			qr_step3: "Point the camera at the code and confirm the install.",
			qr_link: "The code links to:",

			console_label: "Interactive mock-up of the app",
			console_hint: "Try it: tap the tabs, the tiles, the rows and the buttons. The hints at the bottom work as the console’s buttons, and with the console focused so do the arrow keys and A, B, X, Y, L and R.",

			features_title: "Features",
			f3_title: "Plays on the console",
			f3_text: "Audio is decoded and played locally. The queue plays on by itself, and a single song carries on into a radio of similar songs. Shuffle any list, drag to seek and to set the volume.",
			f7_title: "Downloads and offline",
			f7_text: "Download songs, albums and playlists in the background and play them with no connection. The app even starts offline.",
			f8_title: "Your playlists",
			f8_text: "Home shows your recently played playlists and your Liked Songs, with a preview of each one on the top screen.",
			f9_title: "Songs, albums and artists",
			f9_text: "Open a page for any song, album or artist. Artists show their popular tracks, discography, monthly listeners and biography (in English only).",
			f5_title: "Sign in without typing passwords",
			f5_text: "Link your account with a short code on spotify.com/pair or by scanning a QR code with your phone.",
			f6_title: "English and Spanish",
			f6_text: "Switch the language at any moment with SELECT, on any screen. Korean and Chinese titles show too.",
			req_title: "You will need",
			req_text: "A Spotify Premium account and a Nintendo 3DS with Wi-Fi and the Homebrew Launcher. Installing the .cia also requires custom firmware.",

			controls_title: "Controls",
			col_button: "Button",
			col_action: "What it does",
			c_a: "Confirm: open the keyboard, play the highlighted song, pause or resume.",
			c_b: "Go back, or cancel a pending search or pairing.",
			c_x: "Open the highlighted song's page; in the player, show or hide the lyrics; in the downloads manager, remove a download.",
			c_y: "New search from Home or the results; shuffle on or off in a list; pause or resume the downloads; pair again after a sign-in error.",
			dpad: "D-Pad",
			c_dpad: "Move the focus; hold up or down to keep moving. In results, left/right switch between songs, artists, albums and playlists; in the player, left/right change track and up/down set the volume.",
			c_lr: "Previous or next tab (ZL/ZR too on New 3DS).",
			c_select: "Switch between English and Spanish.",
			c_start: "Exit the app (press twice).",
			touch: "Touch",
			c_touch: "Tap tabs, buttons and songs; the action runs when you lift the stylus inside. Drag lists to scroll, the progress bar to seek and the volume bar to set it.",

			install_title: "Installation",
			install_lead: "Pick one of the two formats from the latest release.",
			m3dsx_tag: "Homebrew Launcher",
			m3dsx_1: "Download <code>3DSpotify.3dsx</code>.",
			m3dsx_2: "Copy it to <code>SD:/3ds/3DSpotify/</code>.",
			m3dsx_3: "Open it from the <strong>Homebrew Launcher</strong>.",
			get_3dsx: "Download .3dsx",
			mcia_tag: "FBI · HOME Menu",
			mcia_1: "Scan the <a href=\"#qr\">QR code</a> from FBI, or download <code>3DSpotify.cia</code> and copy it to the SD card.",
			mcia_2: "Install it with <strong>FBI</strong> (requires custom firmware).",
			mcia_3: "Open it from the <strong>HOME Menu</strong>. Settings and downloads are kept in <code>SD:/3ds/3DSpotify/</code>.",
			get_cia: "Download .cia",
			first_title: "First launch",
			first_1: "The console shows a code on the top screen. Open <strong>spotify.com/pair</strong> on your phone or computer, sign in, enter the code and accept, or scan the QR code on the bottom screen.",
			first_2: "The credential is saved to the SD card, so later launches connect on their own, and without a connection the app starts offline with your downloads.",

			foot_disclaimer: "<strong>3DSpotify is an unofficial, independent project.</strong> It is not affiliated with, endorsed by or associated with Spotify AB. Spotify is a trademark of Spotify AB, named here only to describe the service the app connects to.",
			foot_license: "Released under the <a href=\"https://github.com/davidabejon/3DSpotify/blob/main/LICENSE\">Apache License 2.0</a>. Based on <a href=\"https://github.com/ohquebacan/spotibacan\">SpotiBacan</a> by ohquebacan.",
			foot_author: "Made by David Abejón · <a href=\"https://github.com/davidabejon/3DSpotify\">GitHub</a>",

			tab_home: "Home",
			tab_search: "Search",
			tab_playing: "Playing",
			tab_settings: "Settings",
			m_recent: "Recent",
			m_show_more: "Show more",
			m_liked: "Liked Songs",
			m_downloads: "Downloads",
			m_open: "Open",
			m_search: "Search",
			m_back: "Back",
			m_play: "Play",
			m_pause: "Pause",
			m_detail: "Detail",
			m_shuffle: "Shuffle",
			m_in_order: "In order",
			m_type: "Type",
			m_choose: "Choose",
			m_change: "Change",
			m_turn_on: "Turn on",
			m_turn_off: "Turn off",
			m_download: "Download",
			m_search_songs: "Search songs",
			m_recent_searches: "Recent searches",
			m_position_fmt: "%d of %d",
			m_prev: "Previous",
			m_next: "Next",
			m_finished: "Track finished",
			m_volume: "Volume",
			m_seek: "Progress",
			m_nothing_playing: "Nothing playing yet.",
			m_artist: "Artist",
			m_album: "Album",
			m_single: "Single",
			m_playlist: "Playlist",
			m_album_fmt: "Album · %s",
			m_playlist_fmt: "Playlist · %s",
			m_release_fmt: "%s · %d",
			m_tracks_fmt: "%d tracks",
			m_last_fmt: "Last played: %s",
			m_listeners_fmt: "%s monthly listeners",
			m_track_fmt: "track %d",
			m_popular: "Popular tracks",
			m_discography: "Discography",
			m_detail_artist_fmt: "Artist: %s",
			m_detail_album_fmt: "Album: %s",
			m_dl_queued: "Queued",
			m_dl_progress_fmt: "Downloading %d%",
			m_dl_remove: "Remove download",
			m_dl_done: "Downloaded",
			m_dl_all_playlist: "Download playlist",
			m_dl_all_album: "Download album",
			m_dl_coll_fmt: "Downloading %d of %d",
			m_dl_synced: "Up to date",
			m_delete: "Delete",
			m_dl_added: "Added to downloads",
			m_dl_already: "Already in downloads",
			m_dl_confirm: "Press A again to remove",
			m_dl_removed: "Download removed",
			m_dlh_summary_fmt: "Songs: %d · Albums and playlists: %d",
			m_dlh_coll_fmt: "%s · Songs: %d",
			m_dlh_progress_fmt: "%s · %d of %d",
			m_dlh_empty: "Nothing downloaded yet",
			m_dlv_running: "Downloading",
			m_shuffle_on: "Shuffle on",
			m_shuffle_off: "Shuffle off",
			m_seek_wait: "Wait until it's 100% downloaded",
			m_demo: "Not available in this demo",

			s_general: "General",
			s_playback: "Playback",
			s_downloads: "Downloads",
			s_account: "Account",
			s_sum_general: "Language, start tab, bar, lid, searches",
			s_sum_playback: "Sound, quality and sleep timer",
			s_queued_fmt: "%d queued",
			s_idle: "Nothing waiting",
			s_language: "Language",
			s_start: "Tab on start",
			s_bar: "Status bar",
			s_lid: "When the lid closes",
			s_clear: "Clear recent searches",
			s_sound: "Sound output",
			s_stream: "Streaming quality",
			s_sleep: "Sleep timer",
			s_manager: "Download manager",
			s_autosync: "Sync playlists on start",
			s_dlq: "Download quality",
			s_reconnect: "Reconnect",
			s_pair: "Pair another account",
			s_on: "On",
			s_off: "Off",
			s_left_fmt: "%d min left",
			o_lid_play: "Keep playing",
			o_lid_sleep: "Sleep",
			o_stereo: "Stereo",
			o_mono: "Mono",
			o_low: "Low (96 kbps)",
			o_normal: "Standard (160 kbps)",
			o_high: "High (320 kbps)",
			o_15: "15 minutes",
			o_30: "30 minutes",
			o_60: "1 hour",
			o_track: "At the end of the track",
			d_language: "The app's language. SELECT switches it from any tab.",
			d_start: "The tab the app shows when it opens.",
			d_bar: "Shows the time, battery and Wi-Fi on the top screen.",
			d_lid: "What closing the console does while music is on.",
			d_lid_play: "With headphones, the screens go dark and the music plays on; without them, the console sleeps.",
			d_lid_sleep: "The console sleeps, as with any game, and the music stops until you open it.",
			d_clear: "Removes the list of searches the Search tab offers again.",
			d_sound: "How the speakers and the headphones sound.",
			d_stereo: "Each speaker plays its own channel.",
			d_mono: "Both speakers play the same. Handy with a single earphone.",
			d_stream: "Higher quality uses more data and takes longer to start.",
			d_sleep: "Pauses the music after that time. With the lid shut, the console then sleeps.",
			d_manager: "What is downloading, what waits, what failed and what is already on the SD card.",
			d_autosync: "On connecting, brings the downloaded playlists that changed up to date.",
			d_dlq: "For new downloads; those already on the SD card stay as they are. Higher quality takes more space.",
			d_reconnect: "Signs in again with the saved account.",
			d_pair: "Links another account with a new code. Downloads belong to the account that made them.",
			s_confirm_clear: "Press A again to clear them",
			s_cleared: "Recent searches cleared",
			s_no_searches: "No recent searches to clear",
			s_confirm_reconnect: "Press A again to reconnect",
			s_confirm_pair: "Press A again to pair",
			s_sleep_done: "Sleep timer: music paused",
			a_dev: "Developed by",
			a_based: "Based on",
			a_qr: "QR codes",
			a_license: "License",
			a_disclaimer: "Unofficial project, not affiliated with or endorsed by Spotify AB. Spotify is a trademark of Spotify AB.",
			a_user_fmt: "User: %s"
		},

		es: {
			page_title: "3DSpotify",
			page_desc: "Cliente no oficial de Spotify para Nintendo 3DS. Busca, escucha y descarga música en la consola.",
			lang_name: "Español",
			skip: "Saltar al contenido",
			issue_title: "Problema conocido: algunas cuentas Premium no pueden reproducir música",
			issue_text: "Algunas cuentas de Spotify Premium reciben <code>Audio key refused (0x0001)</code> en todas las canciones. <strong>Es un problema de Spotify, no un fallo de 3DSpotify:</strong> los servidores de Spotify deniegan la clave de audio a esas cuentas, y otros clientes no oficiales sufren el mismo error (<a href=\"https://github.com/librespot-org/librespot/issues/1649\">librespot #1649</a>). <strong>No se puede solucionar desde la app</strong>, porque depende del servicio de Spotify. En el futuro, 3DSpotify también servirá como mando a distancia de tu sesión de Spotify en otro dispositivo, y eso funcionará con todas las cuentas.",
			hero_lema: "Spotify en tu Nintendo 3DS.",
			hero_frase: "Busca, escucha y descarga música en la propia consola, sin un PC de por medio.",
			download: "Descargar",
			repo: "Código fuente",
			release_note: "Última versión en GitHub: .3dsx y .cia.",

			shots_title: "Capturas",
			shots_lead: "La app tal y como se ve de verdad en la consola.",
			shot_playing: "Escuchando una canción.",
			shot_playing_alt: "3DSpotify reproduciendo una canción: la carátula en la pantalla superior y los controles en la inferior",
			shot_results: "Resultados de una búsqueda.",
			shot_results_alt: "Resultados de búsqueda en 3DSpotify: los tipos y una vista previa en la pantalla superior, la lista de canciones en la inferior",

			qr_title: "Instalación",
			qr_lead: "Escanea este código desde la consola para instalar el último .cia directamente desde la versión publicada.",
			qr_alt: "Código QR con el enlace de descarga de 3DSpotify.cia",
			qr_step1: "Abre <strong>FBI</strong> en una consola con firmware personalizado.",
			qr_step2: "Elige <strong>Remote Install</strong> → <strong>Scan QR Code</strong>.",
			qr_step3: "Apunta la cámara al código y confirma la instalación.",
			qr_link: "El código enlaza a:",

			console_label: "Maqueta interactiva de la app",
			console_hint: "Pruébala: toca las pestañas, las teselas, las filas y los botones. Las ayudas de abajo hacen de botones de la consola y, con la consola enfocada, también las flechas y A, B, X, Y, L y R.",

			features_title: "Características",
			f3_title: "Suena en la consola",
			f3_text: "El audio se decodifica y se reproduce en la propia consola. La cola sigue sola, y una canción suelta continúa en una radio de canciones parecidas. Mezcla cualquier lista y arrastra para avanzar y para ajustar el volumen.",
			f7_title: "Descargas y sin conexión",
			f7_text: "Descarga canciones, álbumes y playlists en segundo plano y escúchalos sin conexión. La app incluso arranca sin conexión.",
			f8_title: "Tus playlists",
			f8_text: "Inicio muestra las playlists que has escuchado últimamente y tus Canciones que te gustan, con una vista previa de cada una en la pantalla superior.",
			f9_title: "Canciones, álbumes y artistas",
			f9_text: "Abre la página de cualquier canción, álbum o artista. Los artistas muestran sus canciones populares, su discografía, sus oyentes mensuales y su biografía (solo en inglés).",
			f5_title: "Inicia sesión sin escribir contraseñas",
			f5_text: "Vincula tu cuenta con un código corto en spotify.com/pair o escaneando un código QR con el móvil.",
			f6_title: "Inglés y español",
			f6_text: "Cambia de idioma cuando quieras con SELECT, en cualquier pantalla. Los títulos en coreano y chino también se ven.",
			req_title: "Necesitarás",
			req_text: "Una cuenta Spotify Premium y una Nintendo 3DS con Wi-Fi y Homebrew Launcher. Para instalar el .cia hace falta además firmware personalizado.",

			controls_title: "Controles",
			col_button: "Botón",
			col_action: "Qué hace",
			c_a: "Confirmar: abre el teclado, reproduce la canción resaltada, pausa o reanuda.",
			c_b: "Volver, o cancelar una búsqueda o un emparejamiento pendiente.",
			c_x: "Abre la página de la canción resaltada; en el reproductor, muestra u oculta la letra; en el gestor de descargas, borra una descarga.",
			c_y: "Nueva búsqueda desde Inicio o los resultados; activa o desactiva el modo aleatorio en una lista; pausa o reanuda las descargas; emparejar de nuevo tras un error de sesión.",
			dpad: "Cruceta",
			c_dpad: "Mueve el foco; mantén arriba o abajo para seguir avanzando. En los resultados, izquierda/derecha cambian entre canciones, artistas, álbumes y playlists; en el reproductor, izquierda/derecha cambian de pista y arriba/abajo ajustan el volumen.",
			c_lr: "Pestaña anterior o siguiente (también ZL/ZR en New 3DS).",
			c_select: "Cambia entre inglés y español.",
			c_start: "Sale de la app (pulsa dos veces).",
			touch: "Táctil",
			c_touch: "Toca pestañas, botones y canciones; la acción se ejecuta al levantar el lápiz dentro. Arrastra las listas para desplazarlas, la barra de progreso para avanzar y la de volumen para ajustarlo.",

			install_title: "Instalación",
			install_lead: "Elige uno de los dos formatos de la última versión.",
			m3dsx_tag: "Homebrew Launcher",
			m3dsx_1: "Descarga <code>3DSpotify.3dsx</code>.",
			m3dsx_2: "Cópialo en <code>SD:/3ds/3DSpotify/</code>.",
			m3dsx_3: "Ábrelo desde el <strong>Homebrew Launcher</strong>.",
			get_3dsx: "Descargar .3dsx",
			mcia_tag: "FBI · Menú HOME",
			mcia_1: "Escanea el <a href=\"#qr\">código QR</a> desde FBI, o descarga <code>3DSpotify.cia</code> y cópialo a la tarjeta SD.",
			mcia_2: "Instálalo con <strong>FBI</strong> (requiere firmware personalizado).",
			mcia_3: "Ábrelo desde el <strong>menú HOME</strong>. Los ajustes y las descargas se guardan en <code>SD:/3ds/3DSpotify/</code>.",
			get_cia: "Descargar .cia",
			first_title: "Primer arranque",
			first_1: "La consola muestra un código en la pantalla superior. Abre <strong>spotify.com/pair</strong> en el móvil o el ordenador, inicia sesión, escribe el código y acepta, o escanea el código QR de la pantalla inferior.",
			first_2: "La credencial se guarda en la tarjeta SD, así que los siguientes arranques se conectan solos y, sin conexión, la app arranca sin ella con tus descargas.",

			foot_disclaimer: "<strong>3DSpotify es un proyecto no oficial e independiente.</strong> No está afiliado, respaldado ni asociado con Spotify AB. Spotify es una marca registrada de Spotify AB y aquí solo se nombra para describir el servicio al que se conecta la app.",
			foot_license: "Publicado bajo la <a href=\"https://github.com/davidabejon/3DSpotify/blob/main/LICENSE\">licencia Apache 2.0</a>. Basado en <a href=\"https://github.com/ohquebacan/spotibacan\">SpotiBacan</a>, de ohquebacan.",
			foot_author: "Hecho por David Abejón · <a href=\"https://github.com/davidabejon/3DSpotify\">GitHub</a>",

			tab_home: "Inicio",
			tab_search: "Búsqueda",
			tab_playing: "Reproducción",
			tab_settings: "Ajustes",
			m_recent: "Recientes",
			m_show_more: "Mostrar más",
			m_liked: "Canciones que te gustan",
			m_downloads: "Descargas",
			m_open: "Abrir",
			m_search: "Buscar",
			m_back: "Volver",
			m_play: "Reproducir",
			m_pause: "Pausa",
			m_detail: "Detalle",
			m_shuffle: "Aleatorio",
			m_in_order: "En orden",
			m_type: "Tipo",
			m_choose: "Elegir",
			m_change: "Cambiar",
			m_turn_on: "Activar",
			m_turn_off: "Desactivar",
			m_download: "Descargar",
			m_search_songs: "Buscar canciones",
			m_recent_searches: "Búsquedas recientes",
			m_position_fmt: "%d de %d",
			m_prev: "Anterior",
			m_next: "Siguiente",
			m_finished: "Pista terminada",
			m_volume: "Volumen",
			m_seek: "Progreso",
			m_nothing_playing: "Todavía no suena nada.",
			m_artist: "Artista",
			m_album: "Álbum",
			m_single: "Sencillo",
			m_playlist: "Playlist",
			m_album_fmt: "Álbum · %s",
			m_playlist_fmt: "Playlist · %s",
			m_release_fmt: "%s · %d",
			m_tracks_fmt: "%d canciones",
			m_last_fmt: "Lo último: %s",
			m_listeners_fmt: "%s oyentes mensuales",
			m_track_fmt: "pista %d",
			m_popular: "Canciones populares",
			m_discography: "Discografía",
			m_detail_artist_fmt: "Artista: %s",
			m_detail_album_fmt: "Álbum: %s",
			m_dl_queued: "En cola",
			m_dl_progress_fmt: "Descargando %d%",
			m_dl_remove: "Borrar descarga",
			m_dl_done: "Descargado",
			m_dl_all_playlist: "Descargar playlist",
			m_dl_all_album: "Descargar álbum",
			m_dl_coll_fmt: "Descargando %d de %d",
			m_dl_synced: "Sincronizada",
			m_delete: "Borrar",
			m_dl_added: "Añadida a descargas",
			m_dl_already: "Ya está en descargas",
			m_dl_confirm: "Pulsa A otra vez para borrar",
			m_dl_removed: "Descarga borrada",
			m_dlh_summary_fmt: "Canciones: %d · Álbumes y playlists: %d",
			m_dlh_coll_fmt: "%s · Canciones: %d",
			m_dlh_progress_fmt: "%s · %d de %d",
			m_dlh_empty: "Todavía no hay nada descargado",
			m_dlv_running: "Descargando",
			m_shuffle_on: "Aleatorio activado",
			m_shuffle_off: "Aleatorio desactivado",
			m_seek_wait: "Espera a que esté descargada al 100 %",
			m_demo: "No disponible en esta demo",

			s_general: "General",
			s_playback: "Reproducción",
			s_downloads: "Descargas",
			s_account: "Cuenta",
			s_sum_general: "Idioma, inicio, barra, tapa y búsquedas",
			s_sum_playback: "Sonido, calidad y temporizador",
			s_queued_fmt: "%d en cola",
			s_idle: "Nada pendiente",
			s_language: "Idioma",
			s_start: "Pestaña al abrir",
			s_bar: "Barra de estado",
			s_lid: "Al cerrar la tapa",
			s_clear: "Borrar búsquedas recientes",
			s_sound: "Salida de sonido",
			s_stream: "Calidad del streaming",
			s_sleep: "Temporizador de apagado",
			s_manager: "Gestor de descargas",
			s_autosync: "Sincronizar al iniciar",
			s_dlq: "Calidad de las descargas",
			s_reconnect: "Volver a conectar",
			s_pair: "Emparejar otra cuenta",
			s_on: "Sí",
			s_off: "No",
			s_left_fmt: "Quedan %d min",
			o_lid_play: "Seguir sonando",
			o_lid_sleep: "Reposo",
			o_stereo: "Estéreo",
			o_mono: "Mono",
			o_low: "Baja (96 kbps)",
			o_normal: "Normal (160 kbps)",
			o_high: "Alta (320 kbps)",
			o_15: "15 minutos",
			o_30: "30 minutos",
			o_60: "1 hora",
			o_track: "Al acabar la canción",
			d_language: "Idioma de la aplicación. SELECT lo cambia desde cualquier pestaña.",
			d_start: "La pestaña que muestra la app al abrirse.",
			d_bar: "Muestra la hora, la batería y el Wi-Fi en la pantalla superior.",
			d_lid: "Qué pasa al cerrar la consola mientras suena música.",
			d_lid_play: "Con auriculares, las pantallas se apagan y la música sigue; sin ellos, la consola entra en reposo.",
			d_lid_sleep: "La consola entra en reposo, como con cualquier juego, y la música se para hasta abrirla.",
			d_clear: "Borra la lista de búsquedas que ofrece de nuevo la pestaña Búsqueda.",
			d_sound: "Cómo suena por los altavoces y los auriculares.",
			d_stereo: "Cada altavoz suena por separado.",
			d_mono: "Los dos altavoces suenan igual. Útil con un solo auricular.",
			d_stream: "Más calidad gasta más datos y tarda más en empezar.",
			d_sleep: "Pausa la música pasado ese tiempo. Con la tapa cerrada, la consola entra en reposo.",
			d_manager: "Lo que se está descargando, lo que espera, lo que falló y lo que ya está en la SD.",
			d_autosync: "Al conectar, pone al día las playlists descargadas que hayan cambiado.",
			d_dlq: "Para las descargas nuevas; las que ya están en la SD no cambian. Más calidad ocupa más.",
			d_reconnect: "Vuelve a iniciar la sesión con la cuenta guardada.",
			d_pair: "Vincula otra cuenta con un código nuevo. Las descargas son de la cuenta que las hizo.",
			s_confirm_clear: "Pulsa A otra vez para borrarlas",
			s_cleared: "Búsquedas recientes borradas",
			s_no_searches: "No hay búsquedas recientes que borrar",
			s_confirm_reconnect: "Pulsa A otra vez para volver a conectar",
			s_confirm_pair: "Pulsa A otra vez para emparejar",
			s_sleep_done: "Temporizador: música en pausa",
			a_dev: "Desarrollo",
			a_based: "Basado en",
			a_qr: "Códigos QR",
			a_license: "Licencia",
			a_disclaimer: "Proyecto no oficial, sin relación con Spotify AB ni respaldado por ella. Spotify es una marca de Spotify AB.",
			a_user_fmt: "Usuario: %s"
		}
	};

	var LANGS = ["en", "es"];
	var STORAGE_KEY = "3dspotify-lang";

	function tr(lang, key) {
		var s = STR[lang][key];
		return s === undefined ? STR.en[key] : s;
	}

	function each(sel, fn) {
		Array.prototype.forEach.call(document.querySelectorAll(sel), fn);
	}

	function apply(lang) {
		document.documentElement.lang = lang;
		document.title = tr(lang, "page_title");
		var desc = document.querySelector('meta[name="description"]');
		if (desc) desc.setAttribute("content", tr(lang, "page_desc"));

		each("[data-i18n]", function (el) {
			el.textContent = tr(lang, el.getAttribute("data-i18n"));
		});
		each("[data-i18n-html]", function (el) {
			el.innerHTML = tr(lang, el.getAttribute("data-i18n-html"));
		});
		each("[data-i18n-alt]", function (el) {
			el.setAttribute("alt", tr(lang, el.getAttribute("data-i18n-alt")));
		});
		each("[data-i18n-aria]", function (el) {
			el.setAttribute("aria-label", tr(lang, el.getAttribute("data-i18n-aria")));
		});

		/* El botón ofrece el otro idioma, escrito en ese idioma. */
		var other = lang === "en" ? "es" : "en";
		var btn = document.getElementById("idioma");
		var name = document.getElementById("idioma-nombre");
		if (btn && name) {
			name.textContent = tr(other, "lang_name");
			btn.setAttribute("lang", other);
		}
	}

	function stored() {
		try {
			var v = window.localStorage.getItem(STORAGE_KEY);
			return LANGS.indexOf(v) >= 0 ? v : null;
		} catch (e) {
			return null;
		}
	}

	function store(lang) {
		try {
			window.localStorage.setItem(STORAGE_KEY, lang);
		} catch (e) {
			/* Sin almacenamiento: el idioma dura lo que la página. */
		}
	}

	function initial() {
		/* Inglés por defecto; solo cambia si el visitante eligió otro idioma. */
		return stored() || "en";
	}

	var current = initial();

	function setLang(lang) {
		current = lang;
		apply(current);
		store(current);
		mock.render();
	}

	function toggleLang() {
		setLang(current === "en" ? "es" : "en");
	}

	/* ------------------------------------------------------------ */
	/* Maqueta interactiva de la app (docs/STYLES.md §5, §7).        */
	/* Se dibuja entera en píxeles de consola (--u). Los cambios de   */
	/* estado van en un solo frame, sin transiciones (§8).            */
	/* ------------------------------------------------------------ */

	/* Música de ejemplo, inventada. Las carátulas son colores planos del
	 * tema: fondo, franja, bloque oscuro, bloque claro. */
	var ARTISTS = [
		{ n: "The Velvet Hours", l: 1284503, c: ["menta", "tinta", "ambar", "coral"],
			bio: "The Velvet Hours are a four-piece from the coast who write long songs for short summer nights. Their third album, Late Summer, was recorded live in a single week in an empty dance hall." },
		{ n: "Ivy Lane", l: 642118, c: ["coral", "tinta", "menta", "lima"],
			bio: "Ivy Lane writes and produces every record at home with a window open, so the street gets on every take. Open Windows was the first one made with a band." },
		{ n: "North Harbor", l: 2091377, c: ["btn-x", "sombra", "texto", "ambar"],
			bio: "North Harbor started as a duo busking at a ferry terminal and never quite left the water: every record is named after a stretch of the coast." },
		{ n: "Static Bloom", l: 318940, c: ["lima", "tinta", "coral", "clorofila"],
			bio: "Static Bloom play synth pop for the last train home, with drum machines bought second-hand and choruses made for singing along." }
	];
	var ALBUMS = [
		{ n: "Late Summer", a: 0, y: 2023, c: ["ambar", "coral", "tinta", "clorofila"], s: [0, 1, 2] },
		{ n: "Open Windows", a: 1, y: 2021, c: ["btn-x", "tinta", "lima", "coral"], s: [3, 4, 5] },
		{ n: "Harbor Lights", a: 2, y: 2024, c: ["coral", "ambar", "tinta", "menta"], s: [6, 7, 8] },
		{ n: "City Lights", a: 3, y: 2022, c: ["lima", "musgo", "tinta", "texto"], s: [9, 10, 11] },
		{ n: "Sunday Light", a: 0, y: 2021, single: true, c: ["texto-2", "ambar", "tinta", "coral"], s: [2] },
		{ n: "Golden Fields", a: 1, y: 2020, single: true, c: ["ambar", "lima", "tinta", "btn-x"], s: [3] },
		{ n: "Low Tide", a: 2, y: 2022, single: true, c: ["menta", "btn-x", "tinta", "texto"], s: [8] },
		{ n: "Neon Rain", a: 3, y: 2020, single: true, c: ["coral", "lima", "tinta", "musgo"], s: [9] }
	];
	var SONGS = [
		{ t: "Midnight Drive", al: 0, n: 1, d: 222 },
		{ t: "Late Summer", al: 0, n: 2, d: 198 },
		{ t: "Sunday Light", al: 0, n: 3, d: 204 },
		{ t: "Golden Fields", al: 1, n: 1, d: 185 },
		{ t: "Open Windows", al: 1, n: 2, d: 215 },
		{ t: "Slow Motion", al: 1, n: 3, d: 230 },
		{ t: "Paper Boats", al: 2, n: 1, d: 251 },
		{ t: "Back Home", al: 2, n: 2, d: 207 },
		{ t: "Low Tide", al: 2, n: 3, d: 189 },
		{ t: "Neon Rain", al: 3, n: 1, d: 178 },
		{ t: "Summer Static", al: 3, n: 2, d: 241 },
		{ t: "Afterglow", al: 3, n: 3, d: 236 }
	];
	var PLAYLISTS = [
		{ n: "Summer Hits", o: "3DSpotify", s: [1, 10, 0, 3, 6, 9, 2, 7], c: ["clorofila", "ambar", "tinta", "coral"], last: 0 },
		{ n: "Road Trip", o: "sam", s: [0, 6, 9, 5, 8, 7, 4], c: ["coral", "btn-x", "tinta", "lima"], last: 6 },
		{ n: "Focus Flow", o: "sam", s: [5, 4, 8, 11, 2], c: ["texto-2", "musgo", "tinta", "menta"], last: 11 },
		{ n: "Evening Chill", o: "sam", s: [7, 2, 8, 11], c: ["musgo", "tinta", "menta", "ambar"], last: 2 },
		{ n: "Late Summer Drive", o: "ivy.fan", s: [1, 0, 10, 6, 3], c: ["ambar", "tinta", "coral", "lima"], last: 10 },
		{ n: "Morning Run", o: "sam", s: [9, 10, 3, 0], c: ["lima", "coral", "tinta", "texto"], last: 9 },
		{ n: "Indie Mix", o: "sam", s: [3, 4, 6, 9, 11], c: ["btn-x", "lima", "tinta", "coral"], last: 4 },
		{ n: "Rainy Days", o: "sam", s: [8, 5, 2, 7], c: ["sombra", "btn-x", "texto-2", "tinta"], last: 8 }
	];
	var LIKED = [10, 3, 6, 11, 0];
	/* Teselas de «Inicio»: las dos fijas y las playlists. */
	var TILES = ["liked", "downloads", 0, 1, 2, 3, 4, 5, 6, 7];
	/* Resultados de «summer»: un tipo cada vez (§7.4). */
	var KINDS = ["song", "artist", "album", "playlist"];
	var KIND_ICON = { song: "note", artist: "user", album: "album", playlist: "playlist" };
	var RESULTS = { song: [1, 10, 0, 2, 3, 6], artist: [0, 3, 1], album: [0, 3], playlist: [0, 4] };
	var ACCOUNT = { name: "Sam", user: "sam.listens" };

	var TABS = ["home", "search", "playing", "settings"];
	var LIST_H = 184;       /* entre la barra de pestañas y la de botones */
	var PRESS_MIN_MS = 100; /* 6 frames a 60 Hz */
	var BUBBLE_MS = 1500;
	var CONFIRM_MS = 2000;

	var reduceMotion = window.matchMedia &&
		window.matchMedia("(prefers-reduced-motion: reduce)").matches;

	var st = {
		tab: "home",
		queue: PLAYLISTS[0].s.slice(),
		qi: 2,
		pos: 84,
		playing: !reduceMotion,
		finished: false,
		vol: 70,
		shuffle: false,
		bar: true,
		dl: {},          /* id de canción → { s: queued|run|done, p } */
		dlOrder: [],     /* cola de descarga, en orden */
		loose: {},       /* canciones descargadas sueltas */
		colls: {},       /* "pl:3", "al:2", "liked" → descargada entera */
		home: { f: 2, more: false, mf: 0, ms: 0, stack: [] },
		search: { state: "results", kind: 0, lists: [{ f: 0, s: 0 }, { f: 0, s: 0 }, { f: 0, s: 0 }, { f: 0, s: 0 }],
			idle: 0, recents: ["summer", "north harbor", "city lights"], stack: [] },
		pctx: { stack: [] },  /* detalles abiertos en «Reproducción» */
		settings:{ stack: [{ p: "root", f: 0, s: 0 }] },
		set: { start: 0, lid: 0, sound: 0, stream: 1, sleep: 0, sleepLeft: 0, autosync: false, dlq: 1 },
		bubble: null,
		confirm: null
	};

	/* Una playlist descargada y una canción suelta, para que «Descargas»
	 * tenga algo que enseñar. */
	(function seedDownloads() {
		st.colls["pl:3"] = true;
		PLAYLISTS[3].s.concat([3]).forEach(function (id) { st.dl[id] = { s: "done", p: 100 }; });
		st.loose[3] = true;
	})();

	/* ---------------- utilidades ---------------- */

	function T(key) { return tr(current, key); }

	function fmt(s) {
		var args = Array.prototype.slice.call(arguments, 1), i = 0;
		return s.replace(/%[ds]/g, function () { return String(args[i++]); });
	}

	function esc(s) {
		return String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;")
			.replace(/>/g, "&gt;").replace(/"/g, "&quot;");
	}

	function u(n) { return "calc(" + n + " * var(--u))"; }

	function at(x, y, w, h) {
		var s = "left:" + u(x) + ";top:" + u(y);
		if (w != null) s += ";width:" + u(w);
		if (h != null) s += ";height:" + u(h);
		return s;
	}

	function mmss(sec) {
		var m = Math.floor(sec / 60), s = sec % 60;
		return m + ":" + (s < 10 ? "0" : "") + s;
	}

	function thousands(n) {
		return String(n).replace(/\B(?=(\d{3})+(?!\d))/g, current === "es" ? "." : ",");
	}

	function icon(name, cls) {
		return '<svg class="icon' + (cls ? " " + cls : "") + '" aria-hidden="true"><use href="#i-' + name + '"/></svg>';
	}

	function clamp(v, lo, hi) { return Math.max(lo, Math.min(hi, v)); }

	/* ---------------- datos derivados ---------------- */

	function songArtist(id) { return ARTISTS[ALBUMS[SONGS[id].al].a]; }
	function songCover(id) { return ALBUMS[SONGS[id].al].c; }

	function playlist(id) {
		if (id === "liked") return { n: T("m_liked"), s: LIKED, icon: "heart", o: ACCOUNT.user };
		return PLAYLISTS[id];
	}

	function collKey(kind, id) { return kind === "album" ? "al:" + id : (id === "liked" ? "liked" : "pl:" + id); }

	function collSongs(kind, id) { return kind === "album" ? ALBUMS[id].s : playlist(id).s; }

	function nowId() { return st.queue.length ? st.queue[st.qi] : null; }

	function dlState(id) { return st.dl[id] ? st.dl[id].s : null; }

	function inSomeColl(id, except) {
		return Object.keys(st.colls).some(function (k) {
			if (k === except) return false;
			var p = k.split(":");
			var ids = k === "liked" ? LIKED : (p[0] === "al" ? ALBUMS[+p[1]].s : PLAYLISTS[+p[1]].s);
			return ids.indexOf(id) >= 0;
		});
	}

	function pending() {
		return st.dlOrder.filter(function (id) { return st.dl[id] && st.dl[id].s !== "done"; }).length;
	}

	function queueSong(id) {
		if (st.dl[id]) return false;
		st.dl[id] = { s: "queued", p: 0 };
		st.dlOrder.push(id);
		return true;
	}

	function removeSong(id) {
		delete st.dl[id];
		var i = st.dlOrder.indexOf(id);
		if (i >= 0) st.dlOrder.splice(i, 1);
	}

	function downloadColl(kind, id) {
		st.colls[collKey(kind, id)] = true;
		collSongs(kind, id).forEach(queueSong);
		bubble(T("m_dl_added"), "download");
	}

	function deleteColl(kind, id) {
		var key = collKey(kind, id);
		delete st.colls[key];
		collSongs(kind, id).forEach(function (s) {
			if (!st.loose[s] && !inSomeColl(s, key)) removeSong(s);
		});
		bubble(T("m_dl_removed"), "delete");
	}

	function collDone(kind, id) {
		return collSongs(kind, id).filter(function (s) { return dlState(s) === "done"; }).length;
	}

	/* ---------------- burbuja y confirmación (§5.9) ---------------- */

	var bubbleTimer = null;

	function bubble(text, ic) {
		st.bubble = { text: text, icon: ic || null };
		clearTimeout(bubbleTimer);
		bubbleTimer = setTimeout(function () { st.bubble = null; mock.render(); }, BUBBLE_MS);
	}

	/* Segunda A sobre lo mismo en 2 s: confirma. */
	function confirmed(id, text) {
		var now = Date.now();
		if (st.confirm && st.confirm.id === id && now < st.confirm.until) {
			st.confirm = null;
			return true;
		}
		st.confirm = { id: id, until: now + CONFIRM_MS };
		bubble(text, "error");
		return false;
	}

	/* ---------------- reproducción ---------------- */

	function startQueue(q, i) {
		st.queue = q;
		st.qi = i;
		st.pos = 0;
		st.playing = true;
		st.finished = false;
	}

	/* Una lista desde la elegida, en orden o en aleatorio (§7.11). */
	function playList(list, i) {
		if (!st.shuffle) return startQueue(list.slice(), i);
		var rest = list.filter(function (_, j) { return j !== i; });
		for (var k = rest.length - 1; k > 0; k--) {
			var r = Math.floor(Math.random() * (k + 1)), t = rest[k];
			rest[k] = rest[r];
			rest[r] = t;
		}
		startQueue([list[i]].concat(rest), 0);
	}

	/* Una canción suelta: ella y una radio de parecidas (§7.5). */
	function playRadio(id) {
		var others = [];
		for (var k = 1; k < SONGS.length; k++) others.push((id + k * 5) % SONGS.length);
		startQueue([id].concat(others.filter(function (s, j) { return others.indexOf(s) === j && s !== id; })), 0);
	}

	function skipTo(i) {
		if (i < 0 || i >= st.queue.length) return;
		st.qi = i;
		st.pos = 0;
		st.playing = true;
		st.finished = false;
	}

	function trackReady(id) {
		/* Capa de descarga de la barra: entera si la pista está en la SD. */
		if (dlState(id) === "done") return 1;
		return Math.min(1, (st.pos + 75) / SONGS[id].d);
	}

	function goPlaying() {
		st.tab = "playing";
		st.pctx.stack = [];
	}

	function togglePlay() {
		if (nowId() == null) return;
		if (st.finished) {
			st.pos = 0;
			st.finished = false;
			st.playing = true;
		} else {
			st.playing = !st.playing;
		}
	}

	function toggleShuffle() {
		st.shuffle = !st.shuffle;
		bubble(T(st.shuffle ? "m_shuffle_on" : "m_shuffle_off"), "shuffle");
	}

	function downloadNow() {
		var id = nowId();
		if (id == null) return;
		if (queueSong(id)) {
			st.loose[id] = true;
			bubble(T("m_dl_added"), "download");
		} else {
			bubble(T("m_dl_already"), "downloaded");
		}
	}

	function runSearch() {
		st.tab = "search";
		st.search.stack = [];
		st.search.state = "results";
		st.search.kind = 0;
		st.search.lists.forEach(function (l) { l.f = 0; l.s = 0; });
	}

	/* ---------------- piezas comunes ---------------- */

	function cover(c, cls, style) {
		return '<span class="m-cover ' + cls + '" aria-hidden="true" style="' + (style ? style + ";" : "") +
			"--c1:var(--" + c[0] + ");--c2:var(--" + c[1] + ");--c3:var(--" + c[2] + ");--c4:var(--" + c[3] + ')">' +
			"<i></i><i></i><i></i></span>";
	}

	/* Sin imagen: cuadrado capa_alta con un icono (nota, corazón, flecha…). */
	function iconCover(name, cls, style) {
		return '<span class="m-cover m-cover--icono ' + cls + '" aria-hidden="true"' +
			(style ? ' style="' + style + '"' : "") + ">" + icon(name) + "</span>";
	}

	function tileCover(t, cls) {
		if (t === "liked") return iconCover("heart", cls);
		if (t === "downloads") return iconCover("download", cls);
		return cover(PLAYLISTS[t].c, cls);
	}

	function tileName(t) {
		if (t === "liked") return T("m_liked");
		if (t === "downloads") return T("m_downloads");
		return PLAYLISTS[t].n;
	}

	function hintBar(list, right) {
		function one(h) {
			var g = h[0];
			var glyph = g === "LR"
				? '<span class="m-glifo m-glifo--sys">' + icon("dpad-lr") + "</span>"
				: '<span class="m-glifo m-glifo--' + g.toLowerCase() + '">' + g + "</span>";
			return '<button type="button" class="m-accion" data-ctl="key:' + (g === "LR" ? "lr" : g.toLowerCase()) +
				'" aria-label="' + esc(g === "LR" ? h[1] : g + ": " + h[1]) + '">' + glyph +
				'<span class="m-meta">' + esc(h[1]) + "</span></button>";
		}
		return '<div class="m-abs m-barra-botones">' + list.map(one).join("") +
			(right ? '<span class="m-derecha">' + one(right) + "</span>" : "") + "</div>";
	}

	function progressBar(id, cls, style) {
		return '<div class="m-abs ' + cls + '"' + (style ? ' style="' + style + '"' : "") + ">" +
			'<div class="m-tiempos m-meta" data-p="tiempos"></div>' +
			'<div class="m-barra">' +
			'<span class="m-barra__descarga" data-p="dl"></span>' +
			'<span class="m-barra__progreso" data-p="pr"></span>' +
			'<span class="m-barra__tirador" data-p="th"></span>' +
			"</div></div>";
	}

	/* ---------------- listas (§5.3, §6.6, §6.9) ---------------- */

	/* Una lista entre las barras: elementos de alto h separados 4 px, el
	 * primero a 4 px de la barra de pestañas. ls es su estado: foco (f) y
	 * desplazamiento en píxeles (s). */
	function layoutList(items) {
		var y = 4;
		items.forEach(function (it) { it.y = y; y += it.h + 4; });
		return y;
	}

	function firstFocusable(items) {
		for (var i = 0; i < items.length; i++) if (items[i].focus) return i;
		return -1;
	}

	function keepVisible(items, ls, content) {
		var it = items[ls.f];
		if (it) {
			if (it.y - 4 < ls.s) ls.s = it.y - 4;
			if (it.y + it.h + 4 > ls.s + LIST_H) ls.s = it.y + it.h + 4 - LIST_H;
		}
		ls.s = clamp(ls.s, 0, Math.max(0, content - LIST_H));
	}

	function listView(items, ls, opts) {
		opts = opts || {};
		var content = layoutList(items);
		if (!items[ls.f] || !items[ls.f].focus) ls.f = firstFocusable(items);
		ls.s = clamp(ls.s, 0, Math.max(0, content - LIST_H));

		var html = '<div class="m-abs m-lista" data-lista>' + items.map(function (it, i) {
			if (it.y + it.h < ls.s || it.y > ls.s + LIST_H) return "";
			return it.draw(it.y - ls.s, i === ls.f, "item:" + i);
		}).join("") + "</div>";

		if (content > LIST_H) {
			var max = content - LIST_H;
			var h = Math.max(16, Math.round(LIST_H * LIST_H / content));
			var top = Math.round((LIST_H - h) * ls.s / max);
			html += '<div class="m-abs m-scroll" aria-hidden="true"><i style="top:' + u(top) +
				";height:" + u(h) + '"></i></div>';
		}

		function move(d) {
			for (var i = ls.f + d; i >= 0 && i < items.length; i += d) {
				if (items[i].focus) { ls.f = i; keepVisible(items, ls, content); return true; }
			}
			return true;
		}

		return {
			html: html,
			list: { ls: ls, max: Math.max(0, content - LIST_H) },
			focused: items[ls.f],
			focusCtl: ls.f >= 0 ? "item:" + ls.f : null,
			key: function (k) {
				var it = items[ls.f];
				if (k === "up") return move(-1);
				if (k === "down") return move(1);
				if (k === "a") { if (it && it.act) it.act(); return true; }
				if (it && it.key && it.key(k)) return true;
				return opts.key ? opts.key(k, it) : false;
			},
			ctl: function (id) {
				var p = id.split(":");
				if (p[0] !== "item") return false;
				var i = +p[1], it = items[i];
				if (!it || !it.focus) return true;
				if (it.direct || ls.f === i) {
					ls.f = i;
					if (it.act) it.act();
				} else {
					ls.f = i;
					keepVisible(items, ls, content);
				}
				return true;
			}
		};
	}

	/* Fila de lista de 41 px: miniatura, dos líneas y lo de la derecha. */
	function rowItem(o) {
		return {
			h: 41,
			focus: !o.disabled,
			act: o.act,
			key: o.key,
			hints: o.hints,
			card: o.card,
			draw: function (y, foc, ctl) {
				return '<button type="button" class="m-item m-fila-res' + (foc ? " m-item--foco" : "") +
					(o.disabled ? " m-item--off" : "") + '" style="top:' + u(y) + '" data-ctl="' + ctl + '"' +
					(foc ? ' aria-current="true"' : "") + ' aria-label="' + esc(o.title + ", " + o.sub) + '">' +
					o.thumb +
					'<span class="m-fila-res__titulo m-cabeza m-linea">' + esc(o.title) + "</span>" +
					'<span class="m-fila-res__artista m-cuerpo m-linea">' + esc(o.sub) + "</span>" +
					'<span class="m-fila-res__dur m-meta">' + (o.right || "") + "</span>" +
					"</button>";
			}
		};
	}

	function songRow(id, o) {
		o = o || {};
		var s = SONGS[id];
		var state = dlState(id);
		return rowItem({
			title: s.t,
			sub: songArtist(id).n,
			thumb: o.number ? '<span class="m-num m-meta">' + o.number + "</span>" : cover(songCover(id), "m-cover--mini"),
			right: o.right != null ? o.right : mmss(s.d),
			act: o.act, key: o.key, hints: o.hints, card: o.card,
			disabled: o.dim && state !== "done"
		});
	}

	function headerItem(text) {
		return {
			h: 41, focus: false,
			draw: function (y) {
				return '<div class="m-seccion m-cabeza" style="top:' + u(y) + '"><span>' + esc(text) + "</span></div>";
			}
		};
	}

	/* Botón de 32 px a todo el ancho, en el hueco de una fila (§7.10, §7.11). */
	function buttonItem(o) {
		return {
			h: o.h || 32, focus: !o.disabled || !!o.right, direct: true, act: o.act, hints: o.hints, card: o.card,
			draw: function (y, foc, ctl) {
				var top = y + (o.h === 41 ? 4 : 0);
				if (o.right) {
					/* Ya descargada: estado a la izquierda (no responde) y «Borrar». */
					return '<span class="m-abs m-boton m-cuerpo" aria-disabled="true" style="' + at(8, top, 200, 32) + '">' +
						icon(o.icon) + "<span class=\"m-linea\">" + esc(o.label) + "</span></span>" +
						'<button type="button" class="m-abs m-boton m-cuerpo' + (foc ? " m-boton--foco" : "") +
						'" data-ctl="' + ctl + '" style="' + at(216, top, 96, 32) + '">' +
						icon("delete") + "<span>" + esc(o.right) + "</span></button>";
				}
				return '<button type="button" class="m-abs m-boton m-ancho m-cuerpo' + (foc ? " m-boton--foco" : "") + '"' +
					(o.disabled ? ' aria-disabled="true"' : "") +
					' data-ctl="' + ctl + '" style="top:' + u(top) + '">' +
					(o.icon ? icon(o.icon) : "") + '<span class="m-linea">' + esc(o.label) + "</span></button>";
			}
		};
	}

	/* ---------------- pantalla superior ---------------- */

	function statusBar() {
		if (!st.bar) return "";
		var d = new Date();
		var hh = (d.getHours() < 10 ? "0" : "") + d.getHours();
		var mm = (d.getMinutes() < 10 ? "0" : "") + d.getMinutes();
		var center = "";
		if (st.set.sleep) {
			center += '<span class="m-estado__par">' + icon("sleep") +
				(st.set.sleep === 4 ? "" : '<span class="m-meta">' + Math.ceil(st.set.sleepLeft / 60) + " min</span>") + "</span>";
		}
		var n = pending();
		if (n) center += '<span class="m-estado__par">' + icon("bar-download") + '<span class="m-meta">' + n + "</span></span>";
		return '<div class="m-abs m-estado" aria-hidden="true">' +
			'<span class="m-estado__izq"><span class="m-cuerpo" data-p="reloj">' + hh + ":" + mm + "</span>" + icon("wifi-3") + "</span>" +
			'<span class="m-estado__centro">' + center + "</span>" +
			'<span class="m-estado__der"><span class="m-pila">' + icon("battery") + "<i></i></span>" +
			'<span class="m-meta">' + (current === "es" ? "81 %" : "81%") + "</span></span>" +
			"</div>";
	}

	/* Mini reproductor (§5.18): lo que suena, en la esquina inferior derecha. */
	function mini(x, y) {
		var id = nowId();
		if (id == null) return "";
		var s = SONGS[id];
		var ic = st.finished ? "" : icon(st.playing ? "playing" : "pause");
		return '<div class="m-abs m-mini" style="' + at(x, y, 200, 40) + '">' +
			cover(songCover(id), "m-cover--mini2") +
			'<span class="m-mini__titulo m-cuerpo m-linea">' + esc(s.t) + "</span>" +
			'<span class="m-mini__artista m-meta m-linea">' + esc(st.finished ? T("m_finished") : songArtist(id).n) + "</span>" +
			'<span class="m-mini__icono">' + ic + "</span>" +
			'<span class="m-mini__banda"><i data-p="mini"></i></span></div>';
	}

	/* Ficha de detalle o de vista previa (§7.12), con o sin la franja de
	 * tipos (§5.17) encima. */
	function card(o) {
		var y = o.strip ? 56 : 40;
		var hasMini = nowId() != null && !o.noMini;
		var lines = (o.lines || []).map(function (l) {
			return '<span class="m-cuerpo m-linea">' + esc(l) + "</span>";
		}).join("");
		if (o.bio) lines += '<span class="m-meta m-bio' + (hasMini ? " m-bio--corta" : "") + '">' + esc(o.bio) + "</span>";
		return (o.strip || "") +
			'<div class="m-abs m-caja-card" style="' + at(12, y, 160, 160) + '">' +
			(o.cover || iconCover("note", "m-cover--card")) + "</div>" +
			'<div class="m-abs m-ficha' + (hasMini ? "" : " m-ficha--centro") + '" style="' + at(188, y, 200, hasMini ? 112 : 160) + '">' +
			'<span class="m-titulo m-linea">' + esc(o.title) + "</span>" + lines + "</div>" +
			(hasMini ? mini(188, y + 120) : "");
	}

	function songCard(id, strip) {
		var s = SONGS[id], al = ALBUMS[s.al];
		return card({
			strip: strip, cover: cover(al.c, "m-cover--card"), title: s.t,
			lines: [ARTISTS[al.a].n, al.n, mmss(s.d) + " - " + fmt(T("m_track_fmt"), s.n), String(al.y)]
		});
	}

	function playlistCard(id, extra) {
		var p = playlist(id);
		return card({
			cover: p.icon ? iconCover(p.icon, "m-cover--card") : cover(p.c, "m-cover--card"),
			title: p.n,
			lines: extra || [T("m_playlist"), fmt(T("m_tracks_fmt"), p.s.length)]
		});
	}

	function albumCard(id) {
		var al = ALBUMS[id];
		return card({
			cover: cover(al.c, "m-cover--card"), title: al.n,
			lines: [ARTISTS[al.a].n, T(al.single ? "m_single" : "m_album") + " - " + al.y, fmt(T("m_tracks_fmt"), al.s.length)]
		});
	}

	function artistCard(id, strip) {
		var a = ARTISTS[id];
		return card({
			strip: strip, cover: cover(a.c, "m-cover--card"), title: a.n,
			lines: strip ? [T("m_artist")] : [fmt(T("m_listeners_fmt"), thousands(a.l))],
			bio: strip ? null : a.bio
		});
	}

	function downloadsCard() {
		var songs = Object.keys(st.dl).filter(function (k) { return st.dl[k].s === "done"; }).length;
		return card({
			cover: iconCover("download", "m-cover--card"), title: T("m_downloads"),
			lines: [fmt(T("m_dlh_summary_fmt"), songs, Object.keys(st.colls).length)]
		});
	}

	/* Lo que suena: la ficha en «Inicio», «Búsqueda» y «Ajustes» (§7.5). */
	function nowTop() {
		var id = nowId();
		if (id == null) return '<img class="m-abs m-logo" src="assets/logo.png" alt="">';
		var s = SONGS[id], al = ALBUMS[s.al];
		var off = st.bar ? 12 : 0;
		return cover(al.c, "m-cover--ficha", "top:" + u(12 + off)) +
			'<div class="m-abs m-ficha" style="' + at(188, 16 + off, 200) + '">' +
			'<span class="m-titulo m-linea">' + esc(s.t) + "</span>" +
			'<span class="m-cuerpo m-linea">' + esc(ARTISTS[al.a].n) + "</span>" +
			'<span class="m-cuerpo m-linea">' + esc(al.n) + "</span>" +
			"</div>" + progressBar(id, "m-progreso-sup", "top:" + u(188 + off));
	}

	function bigCover() {
		var id = nowId();
		if (id == null) return '<img class="m-abs m-logo" src="assets/logo.png" alt="">';
		return st.bar
			? cover(songCover(id), "m-cover--grande", at(100, 28, 200, 200))
			: cover(songCover(id), "m-cover--grande", at(92, 12, 216, 216));
	}

	/* ---------------- Inicio (§7.7) ---------------- */

	function tileHtml(t, x, y, w, foc, ctl) {
		return '<button type="button" class="m-item m-tesela' + (foc ? " m-item--foco" : "") + '" style="' + at(x, y, w, 32) +
			'" data-ctl="' + ctl + '"' + (foc ? ' aria-current="true"' : "") + ">" +
			tileCover(t, "m-cover--tesela") + '<span class="m-cuerpo m-linea">' + esc(tileName(t)) + "</span></button>";
	}

	function openTile(t) {
		if (t === "downloads") st.home.stack.push({ k: "downloads", f: 0, s: 0 });
		else st.home.stack.push({ k: "playlist", id: t, f: 0, s: 0 });
	}

	function tileTop(t) {
		if (t === "downloads") return downloadsCard();
		var p = playlist(t);
		var lines = [fmt(T("m_tracks_fmt"), p.s.length)];
		if (p.last != null) lines.push(fmt(T("m_last_fmt"), SONGS[p.last].t + " - " + songArtist(p.last).n));
		return playlistCard(t, lines);
	}

	function homeView() {
		var h = st.home;
		if (h.more) {
			/* «Mostrar más»: todas, en 5 filas de teselas que se desplazan. */
			var rows = Math.ceil(TILES.length / 2), content = 4 + rows * 36;
			var max = Math.max(0, content - LIST_H);
			var keep = function () {
				var y = 4 + Math.floor(h.mf / 2) * 36;
				if (y - 4 < h.ms) h.ms = y - 4;
				if (y + 36 > h.ms + LIST_H) h.ms = y + 36 - LIST_H;
				h.ms = clamp(h.ms, 0, max);
			};
			h.ms = clamp(h.ms, 0, max);
			var html = '<div class="m-abs m-lista" data-lista>' + TILES.map(function (t, i) {
				return tileHtml(t, (i % 2) ? 162 : 8,4 + Math.floor(i / 2) * 36 - h.ms, 150, i === h.mf, "tile:" + i);
			}).join("") + "</div>";
			var bh = Math.max(16, Math.round(LIST_H * LIST_H / content));
			html += '<div class="m-abs m-scroll" aria-hidden="true"><i style="top:' + u(Math.round((LIST_H - bh) * h.ms / max)) +
				";height:" + u(bh) + '"></i></div>';
			return {
				html: html + hintBar([["A", T("m_open")], ["Y", T("m_search")], ["B", T("m_back")]]),
				list: { ls: { get s() { return h.ms; }, set s(v) { h.ms = v; } }, max: max },
				focusCtl: "tile:" + h.mf,
				top: function () { return tileTop(TILES[h.mf]); },
				key: function (k) {
					if (k === "up" && h.mf >= 2) h.mf -= 2;
					else if (k === "down" && h.mf + 2 < TILES.length) h.mf += 2;
					else if (k === "left" && h.mf % 2) h.mf -= 1;
					else if (k === "right" && !(h.mf % 2) && h.mf + 1 < TILES.length) h.mf += 1;
					else if (k === "a") openTile(TILES[h.mf]);
					else if (k === "b") { h.more = false; h.f = 6; }
					else if (k === "y") runSearch();
					else return false;
					keep();
					return true;
				},
				ctl: function (id) {
					var p = id.split(":");
					if (p[0] !== "tile") return false;
					var i = +p[1];
					if (h.mf === i) openTile(TILES[i]); else { h.mf = i; keep(); }
					return true;
				}
			};
		}

		var html6 = '<span class="m-abs m-meta" style="' + at(8, 37) + '">' + T("m_recent") + "</span>";
		for (var i = 0; i < 6; i++) {
			html6 += tileHtml(TILES[i], (i % 2) ? 162 : 8, 56 + Math.floor(i / 2) * 36, 150, h.f === i, "tile:" + i);
		}
		html6 += '<button type="button" class="m-abs m-boton m-ancho m-boton--centro m-cuerpo' + (h.f === 6 ? " m-boton--foco" : "") +
			'" style="top:' + u(176) + '" data-ctl="more">' + T("m_show_more") + "</button>";
		return {
			html: html6 + hintBar([["A", T("m_open")], ["Y", T("m_search")]]),
			focusCtl: h.f === 6 ? "more" : "tile:" + h.f,
			top: function () { return h.f < 6 ? tileTop(TILES[h.f]) : nowTop(); },
			key: function (k) {
				if (k === "up") h.f = h.f === 6 ? 4 : Math.max(h.f - 2, h.f % 2);
				else if (k === "down") h.f = h.f >= 4 ? 6 : h.f + 2;
				else if (k === "left" && h.f < 6 && h.f % 2) h.f -= 1;
				else if (k === "right" && h.f < 6 && !(h.f % 2)) h.f += 1;
				else if (k === "a") { if (h.f === 6) { h.more = true; h.mf = 6; h.ms = 0; } else openTile(TILES[h.f]); }
				else if (k === "y") runSearch();
				else return false;
				return true;
			},
			ctl: function (id) {
				if (id === "more") { h.f = 6; h.more = true; h.mf = 6; h.ms = 0; return true; }
				var p = id.split(":");
				if (p[0] !== "tile") return false;
				var i = +p[1];
				if (h.f === i) openTile(TILES[i]); else h.f = i;
				return true;
			}
		};
	}

	/* ---------------- Búsqueda (§7.4) ---------------- */

	function strip() {
		var html = "";
		KINDS.forEach(function (k, i) {
			var on = i === st.search.kind;
			html += '<span class="m-abs m-franja' + (on ? " m-franja--activa" : "") + '" style="' + at(12 + i * 95, 24, 91, 24) + '">' +
				icon(KIND_ICON[k]) + '<span class="m-meta">' + RESULTS[k].length + "</span></span>";
		});
		return html;
	}

	function searchView() {
		var sr = st.search;
		if (sr.state === "idle") {
			var items = [buttonItem({ label: T("m_search_songs"), icon: "search", act: runSearch })];
			items[0].primary = true;
			if (sr.recents.length) {
				items.push({ h: 12, focus: false, draw: function (y) {
					return '<span class="m-abs m-meta" style="' + at(8, y) + '">' + T("m_recent_searches") + "</span>";
				} });
				sr.recents.forEach(function (q) {
					items.push({
						h: 32, focus: true, act: runSearch,
						draw: function (y, foc, ctl) {
							return '<button type="button" class="m-item m-ajuste' + (foc ? " m-item--foco" : "") + '" style="top:' + u(y) +
								'" data-ctl="' + ctl + '">' + icon("search") + '<span class="m-cuerpo m-linea">' + esc(q) + "</span></button>";
						}
					});
				});
			}
			var ls = { f: sr.idle, s: 0 };
			var v = listView(items, ls, { key: function (k) {
				if (k === "b") { st.tab = "home"; return true; }
				if (k === "y") { runSearch(); return true; }
				return false;
			} });
			sr.idle = ls.f;
			v.html = v.html.replace("m-boton m-ancho", "m-boton m-boton--primario m-ancho") +
				hintBar([["A", T("m_search")], ["B", T("m_back")]]);
			return v;
		}

		var kind = KINDS[sr.kind], ls2 = sr.lists[sr.kind], ids = RESULTS[kind];
		var rows = ids.map(function (id) {
			if (kind === "song") {
				return songRow(id, {
					act: function () { playRadio(id); goPlaying(); },
					card: function () { return songCard(id, strip()); }
				});
			}
			var o;
			if (kind === "artist") {
				o = { title: ARTISTS[id].n, sub: T("m_artist"), thumb: cover(ARTISTS[id].c, "m-cover--mini"),
					card: function () { return artistCard(id, strip()); } };
			} else if (kind === "album") {
				var al = ALBUMS[id];
				o = { title: al.n, sub: fmt(T("m_album_fmt"), ARTISTS[al.a].n), thumb: cover(al.c, "m-cover--mini"),
					card: function () {
						return card({ strip: strip(), cover: cover(al.c, "m-cover--card"), title: al.n, lines: [fmt(T("m_album_fmt"), ARTISTS[al.a].n)] });
					} };
			} else {
				var p = PLAYLISTS[id];
				o = { title: p.n, sub: fmt(T("m_playlist_fmt"), p.o), thumb: cover(p.c, "m-cover--mini"),
					card: function () {
						return card({ strip: strip(), cover: cover(p.c, "m-cover--card"), title: p.n, lines: [fmt(T("m_playlist_fmt"), p.o)] });
					} };
			}
			o.right = "&gt;";
			o.act = function () { sr.stack.push({ k: kind, id: id, f: 0, s: 0 }); };
			return rowItem(o);
		});
		var view = listView(rows, ls2, { key: function (k) {
			if (k === "left" && sr.kind > 0) { sr.kind--; return true; }
			if (k === "right" && sr.kind < KINDS.length - 1) { sr.kind++; return true; }
			if (k === "b") { sr.state = "idle"; return true; }
			if (k === "y") { runSearch(); return true; }
			if (k === "x" && kind === "song") { sr.stack.push({ k: "song", id: ids[ls2.f], list: null, f: 0, s: 0 }); return true; }
			return false;
		} });
		view.html += kind === "song"
			? hintBar([["A", T("m_play")], ["X", T("m_detail")], ["Y", T("m_search")]], ["LR", T("m_type")])
			: hintBar([["A", T("m_open")], ["Y", T("m_search")], ["B", T("m_back")]], ["LR", T("m_type")]);
		var foc = view.focused;
		view.top = function () { return foc && foc.card ? foc.card() : nowTop(); };
		return view;
	}

	/* ---------------- Reproducción (§7.5) ---------------- */

	function playingView() {
		var id = nowId();
		if (id == null) {
			return {
				html: '<span class="m-abs m-mensaje m-cuerpo">' + T("m_nothing_playing") + "</span>" + hintBar([["B", T("m_back")]]),
				top: bigCover(),
				key: function (k) { if (k === "b") { st.tab = "search"; return true; } return false; }
			};
		}
		var s = SONGS[id], al = ALBUMS[s.al];
		var first = st.qi === 0, last = st.qi === st.queue.length - 1;
		var showPause = st.playing;
		var state = dlState(id);
		var dlIcon = state === "done" ? icon("downloaded", "m-lima")
			: state === "queued" ? icon("queued")
			: state === "run" ? '<span class="m-meta">' + st.dl[id].p + "%</span>"
			: icon("download");
		function skip(ctl, ic, label, off) {
			return '<button type="button" class="m-boton m-sq40" data-ctl="' + ctl + '" aria-label="' + T(label) + '"' +
				(off ? ' aria-disabled="true"' : "") + ">" + icon(ic) + "</button>";
		}
		var html =
			'<button type="button" class="m-abs m-enlace m-cabeza m-linea" style="' + at(8, 36, 236, 32) + '" data-ctl="pl-title">' + esc(s.t) + "</button>" +
			'<span class="m-abs m-meta m-pos" style="' + at(244, 36, 68, 32) + '">' + fmt(T("m_position_fmt"), st.qi + 1, st.queue.length) + "</span>" +
			'<button type="button" class="m-abs m-enlace m-cuerpo m-linea m-texto-2" style="' + at(8, 72, 132, 32) + '" data-ctl="pl-artist">' + esc(ARTISTS[al.a].n) + "</button>" +
			'<button type="button" class="m-abs m-enlace m-cuerpo m-linea m-texto-2" style="' + at(144, 72, 132, 32) + '" data-ctl="pl-album">' + esc(al.n) + "</button>" +
			'<button type="button" class="m-abs m-icono-dl" style="' + at(280, 72, 32, 32) + '" data-ctl="pl-dl" aria-label="' + T("m_download") + '"' +
			(state ? ' aria-disabled="true"' : "") + ">" + dlIcon + "</button>" +
			'<div class="m-abs m-controles">' +
			skip("prev", "prev", "m_prev", first) +
			'<button type="button" class="m-boton m-boton--primario m-sq48" data-ctl="play" aria-label="' +
			T(showPause ? "m_pause" : "m_play") + '">' + icon(showPause ? "pause" : "play") + "</button>" +
			skip("next", "next", "m_next", last) +
			"</div>" +
			progressBar(id, "m-progreso-inf") +
			'<button type="button" class="m-abs m-zona-barra" data-ctl="seek" aria-label="' + T("m_seek") + '" style="' + at(8, 172, 304, 24) + '"></button>' +
			'<div class="m-abs m-volumen"><span class="m-meta">' + T("m_volume") + "</span>" +
			'<div class="m-barra m-barra--vol"><span class="m-barra__progreso" style="width:' + st.vol + '%"></span></div></div>' +
			'<button type="button" class="m-abs m-zona-barra" data-ctl="vol" aria-label="' + T("m_volume") + '" style="' + at(60, 196, 252, 16) + '"></button>';
		var hints = [["A", T(showPause ? "m_pause" : "m_play")]];
		if (!state) hints.push(["X", T("m_download")]);
		hints.push(["B", T("m_back")]);
		return {
			html: html + hintBar(hints),
			top: bigCover(),
			key: function (k) {
				if (k === "a") { togglePlay(); return true; }
				if (k === "left") { skipTo(st.qi - 1); return true; }
				if (k === "right") { skipTo(st.qi + 1); return true; }
				if (k === "up") { st.vol = clamp(st.vol + 10, 0, 100); return true; }
				if (k === "down") { st.vol = clamp(st.vol - 10, 0, 100); return true; }
				if (k === "x") { downloadNow(); return true; }
				if (k === "b") { st.tab = "search"; return true; }
				return false;
			},
			ctl: function (cid, e) {
				var stack = st.pctx.stack;
				switch (cid) {
				case "pl-title": stack.push({ k: "song", id: id, list: st.queue, f: 0, s: 0 }); return true;
				case "pl-artist": stack.push({ k: "artist", id: al.a, f: 0, s: 0 }); return true;
				case "pl-album": stack.push({ k: "album", id: s.al, f: 0, s: 0 }); return true;
				case "pl-dl": if (!state) downloadNow(); return true;
				case "prev": skipTo(st.qi - 1); return true;
				case "next": skipTo(st.qi + 1); return true;
				case "play": togglePlay(); return true;
				case "seek":
					if (trackReady(id) < 1) { bubble(T("m_seek_wait"), "queued"); return true; }
					st.pos = Math.round(frac(e) * s.d);
					st.finished = false;
					return true;
				case "vol":
					st.vol = Math.round(frac(e) * 100);
					return true;
				}
				return false;
			}
		};
	}

	function frac(e) {
		if (!e || !e.target || !e.target.getBoundingClientRect) return 0.5;
		var r = e.target.getBoundingClientRect();
		return clamp((e.clientX - r.left) / r.width, 0, 1);
	}

	/* ---------------- Detalles (§7.9–§7.14) ---------------- */

	function listHints(it, songHints) {
		if (it && it.hints) return it.hints;
		var y = ["Y", T(st.shuffle ? "m_shuffle" : "m_in_order")];
		return songHints
			? [["A", T("m_play")], ["X", T("m_detail")], y, ["B", T("m_back")]]
			: [["A", T("m_open")], y, ["B", T("m_back")]];
	}

	/* Botón de descarga de un álbum o una playlist entera (§7.11). */
	function collButton(kind, id, top) {
		var key = collKey(kind, id), ids = collSongs(kind, id);
		var hints = [["A", T("m_choose")], ["Y", T(st.shuffle ? "m_shuffle" : "m_in_order")], ["B", T("m_back")]];
		if (!st.colls[key]) {
			return buttonItem({
				h: 41, icon: "download", label: T(kind === "album" ? "m_dl_all_album" : "m_dl_all_playlist"),
				act: function () { downloadColl(kind, id); }, hints: hints, card: top
			});
		}
		var done = collDone(kind, id);
		var busy = done < ids.length;
		return buttonItem({
			h: 41,
			icon: busy ? "queued" : "downloaded",
			label: busy ? fmt(T("m_dl_coll_fmt"), done, ids.length) : T(kind === "album" ? "m_dl_done" : "m_dl_synced"),
			right: T("m_delete"),
			act: function () { if (confirmed("del:" + key, T("m_dl_confirm"))) deleteColl(kind, id); },
			hints: hints, card: top
		});
	}

	function songListRows(ids, ctx, numbered) {
		return ids.map(function (sid, i) {
			return songRow(sid, {
				number: numbered ? i + 1 : null,
				act: function () { playList(ids, i); goPlaying(); },
				key: function (k) {
					if (k === "x") { ctx.stack.push({ k: "song", id: sid, list: ids, f: 0, s: 0 }); return true; }
					return false;
				},
				card: null
			});
		});
	}

	function detailView(e, ctx) {
		var items, top, songHints = true;
		if (e.k === "playlist" || e.k === "album") {
			var ids = collSongs(e.k, e.id);
			top = function () { return e.k === "album" ? albumCard(e.id) : playlistCard(e.id); };
			items = [collButton(e.k, e.id, top)].concat(songListRows(ids, ctx, e.k === "album"));
			if (e.f === 0 && !e.touched) { e.f = 1; e.touched = true; }
		} else if (e.k === "artist") {
			top = function () { return artistCard(e.id); };
			var pop = [];
			ALBUMS.forEach(function (al) { if (al.a === e.id && !al.single) pop = pop.concat(al.s); });
			items = [headerItem(T("m_popular"))].concat(songListRows(pop, ctx, false));
			items.push(headerItem(T("m_discography")));
			ALBUMS.forEach(function (al, ai) {
				if (al.a !== e.id) return;
				items.push(rowItem({
					title: al.n, sub: fmt(T("m_release_fmt"), T(al.single ? "m_single" : "m_album"), al.y),
					thumb: cover(al.c, "m-cover--mini"), right: "&gt;",
					act: function () { ctx.stack.push({ k: "album", id: ai, f: 0, s: 0 }); },
					hints: [["A", T("m_open")], ["Y", T(st.shuffle ? "m_shuffle" : "m_in_order")], ["B", T("m_back")]]
				}));
			});
		} else if (e.k === "song") {
			var s = SONGS[e.id], al2 = ALBUMS[s.al], state = dlState(e.id);
			top = function () { return songCard(e.id); };
			var dlLabel, dlAct = null, dlOff = false;
			if (state === "queued") { dlLabel = T("m_dl_queued"); dlOff = true; }
			else if (state === "run") { dlLabel = fmt(T("m_dl_progress_fmt"), st.dl[e.id].p); dlOff = true; }
			else if (state === "done" && !st.loose[e.id]) { dlLabel = T("m_dl_done"); dlOff = true; }
			else if (state === "done") {
				dlLabel = T("m_dl_remove");
				dlAct = function () {
					if (!confirmed("rm:" + e.id, T("m_dl_confirm"))) return;
					delete st.loose[e.id];
					if (!inSomeColl(e.id)) removeSong(e.id);
					bubble(T("m_dl_removed"), "delete");
				};
			} else {
				dlLabel = T("m_download");
				dlAct = function () { queueSong(e.id); st.loose[e.id] = true; bubble(T("m_dl_added"), "download"); };
			}
			var hb = [["A", T("m_choose")], ["B", T("m_back")]];
			items = [
				buttonItem({ icon: "play", label: T("m_play"), hints: hb, act: function () {
					if (e.list) playList(e.list, e.list.indexOf(e.id)); else playRadio(e.id);
					goPlaying();
				} }),
				buttonItem({ icon: state === "done" ? "downloaded" : state ? "queued" : "download", label: dlLabel, act: dlAct, disabled: dlOff, hints: hb }),
				buttonItem({ icon: "user", label: fmt(T("m_detail_artist_fmt"), ARTISTS[al2.a].n), hints: hb,
					act: function () { ctx.stack.push({ k: "artist", id: al2.a, f: 0, s: 0 }); } }),
				buttonItem({ icon: "album", label: fmt(T("m_detail_album_fmt"), al2.n), hints: hb,
					act: function () { ctx.stack.push({ k: "album", id: s.al, f: 0, s: 0 }); } })
			];
		} else {
			/* «Descargas» (§7.14): colecciones, después las canciones sueltas. */
			top = downloadsCard;
			items = [];
			Object.keys(st.colls).forEach(function (k) {
				var p = k.split(":"), isAl = p[0] === "al";
				var cid = k === "liked" ? "liked" : +p[1];
				var kind = isAl ? "album" : "playlist";
				var ids2 = collSongs(kind, cid), done = collDone(kind, cid);
				var name = isAl ? ALBUMS[cid].n : playlist(cid).n;
				var what = T(isAl ? "m_album" : "m_playlist");
				items.push(rowItem({
					title: name,
					sub: done < ids2.length ? fmt(T("m_dlh_progress_fmt"), what, done, ids2.length) : fmt(T("m_dlh_coll_fmt"), what, ids2.length),
					thumb: cid === "liked" ? iconCover("heart", "m-cover--mini") : cover(isAl ? ALBUMS[cid].c : PLAYLISTS[cid].c, "m-cover--mini"),
					right: "&gt;",
					act: function () { ctx.stack.push({ k: kind, id: cid, f: 0, s: 0 }); },
					hints: [["A", T("m_open")], ["B", T("m_back")]]
				}));
			});
			var loose = Object.keys(st.loose).map(Number);
			loose.forEach(function (sid, i) {
				items.push(songRow(sid, {
					act: function () { playList(loose, i); goPlaying(); },
					hints: [["A", T("m_play")], ["B", T("m_back")]],
					right: dlState(sid) === "done" ? null : icon("queued")
				}));
			});
			if (!items.length) {
				return {
					html: '<span class="m-abs m-mensaje m-cuerpo">' + T("m_dlh_empty") + "</span>" + hintBar([["B", T("m_back")]]),
					top: top,
					key: function (k) { if (k === "b") { ctx.stack.pop(); return true; } return false; }
				};
			}
			songHints = false;
		}
		var v = listView(items, e, { key: function (k, it) {
			if (k === "b") { ctx.stack.pop(); return true; }
			if (k === "y" && e.k !== "song" && e.k !== "downloads") { toggleShuffle(); return true; }
			return false;
		} });
		var foc = v.focused;
		var isSong = foc && foc.h === 41 && !foc.hints && foc.act && e.k !== "downloads";
		v.html += hintBar(foc && foc.hints ? foc.hints : listHints(foc, isSong && songHints));
		v.top = function () { return top(); };
		return v;
	}

	/* ---------------- Ajustes (§7.8) ---------------- */

	var QUALITY = ["o_low", "o_normal", "o_high"];
	var SLEEP = ["s_off", "o_15", "o_30", "o_60", "o_track"];
	var SLEEP_MIN = [0, 15, 30, 60, 0];

	var PAGES = {
		general: { title: "s_general", rows: [
			{ id: "lang", type: "choice", label: "s_language", desc: "d_language" },
			{ id: "start", type: "choice", label: "s_start", desc: "d_start", opts: ["tab_home", "tab_search", "tab_playing"] },
			{ id: "bar", type: "switch", label: "s_bar", desc: "d_bar" },
			{ id: "lid", type: "choice", label: "s_lid", desc: "d_lid", opts: ["o_lid_play", "o_lid_sleep"], optDesc: ["d_lid_play", "d_lid_sleep"] },
			{ id: "clear", type: "action", label: "s_clear", desc: "d_clear" }
		] },
		playback: { title: "s_playback", rows: [
			{ id: "sound", type: "choice", label: "s_sound", desc: "d_sound", opts: ["o_stereo", "o_mono"], optDesc: ["d_stereo", "d_mono"] },
			{ id: "stream", type: "choice", label: "s_stream", desc: "d_stream", opts: QUALITY },
			{ id: "sleep", type: "choice", label: "s_sleep", desc: "d_sleep", opts: SLEEP }
		] },
		downloads: { title: "s_downloads", rows: [
			{ id: "manager", type: "nav", label: "s_manager", desc: "d_manager" },
			{ id: "autosync", type: "switch", label: "s_autosync", desc: "d_autosync" },
			{ id: "dlq", type: "choice", label: "s_dlq", desc: "d_dlq", opts: QUALITY }
		] },
		account: { title: "s_account", rows: [
			{ id: "reconnect", type: "action", label: "s_reconnect", desc: "d_reconnect" },
			{ id: "pair", type: "action", label: "s_pair", desc: "d_pair" }
		] }
	};
	var ROOT = [
		{ p: "general", icon: "sliders" },
		{ p: "playback", icon: "speaker" },
		{ p: "downloads", icon: "download" },
		{ p: "account", icon: "user" }
	];

	function rowById(id) {
		for (var p in PAGES) {
			var r = PAGES[p].rows.filter(function (x) { return x.id === id; })[0];
			if (r) return r;
		}
		return null;
	}

	function choiceOpts(row) {
		if (row.id === "lang") return LANGS.map(function (l) { return { label: tr(l, "lang_name") }; });
		return row.opts.map(function (o, i) { return { label: T(o), desc: row.optDesc ? T(row.optDesc[i]) : null }; });
	}

	function getValue(id) {
		if (id === "lang") return LANGS.indexOf(current);
		if (id === "bar") return st.bar;
		return st.set[id];
	}

	function setValue(id, v) {
		switch (id) {
		case "lang": setLang(LANGS[v]); break;
		case "bar": st.bar = v; break;
		case "sleep":
			st.set.sleep = v;
			st.set.sleepLeft = SLEEP_MIN[v] * 60;
			break;
		default: st.set[id] = v;
		}
	}

	function valueText(row) {
		if (row.type === "switch") return T(getValue(row.id) ? "s_on" : "s_off");
		if (row.type !== "choice") return "";
		if (row.id === "sleep" && st.set.sleep && st.set.sleep !== 4) {
			return fmt(T("s_left_fmt"), Math.ceil(st.set.sleepLeft / 60));
		}
		return choiceOpts(row)[getValue(row.id)].label;
	}

	function summary(p) {
		if (p === "general") return T("s_sum_general");
		if (p === "playback") return T("s_sum_playback");
		if (p === "downloads") { var n = pending(); return n ? fmt(T("s_queued_fmt"), n) : T("s_idle"); }
		return ACCOUNT.name;
	}

	function settingsAct(row) {
		var stack = st.settings.stack;
		if (row.type === "switch") { setValue(row.id, !getValue(row.id)); return; }
		if (row.type === "choice") { stack.push({ p: "pick:" + row.id, f: 1 + getValue(row.id), s: 0 }); return; }
		if (row.id === "manager") { stack.push({ p: "manager", f: 1, s: 0 }); return; }
		if (row.id === "clear") {
			if (!st.search.recents.length) { bubble(T("s_no_searches"), "search"); return; }
			if (confirmed("clear", T("s_confirm_clear"))) {
				st.search.recents = [];
				bubble(T("s_cleared"), "search");
			}
			return;
		}
		/* Volver a conectar y emparejar paran la música: segunda A. */
		if (nowId() != null && st.playing && !confirmed(row.id, T(row.id === "pair" ? "s_confirm_pair" : "s_confirm_reconnect"))) return;
		bubble(T("m_demo"), "error");
	}

	function settingsHeader(title) {
		return {
			h: 32, focus: true, direct: true,
			act: function () { st.settings.stack.pop(); },
			hints: [["A", T("m_back")], ["B", T("m_back")]],
			isHeader: true,
			draw: function (y, foc, ctl) {
				return '<button type="button" class="m-abs m-boton m-atras' + (foc ? " m-boton--foco" : "") + '" style="' + at(8, y + 4, 24, 24) +
					'" data-ctl="' + ctl + '" aria-label="' + T("m_back") + '">' + icon("back") + "</button>" +
					'<span class="m-abs m-titulo m-linea" style="' + at(44, y, 268, 32) + ';line-height:' + u(32) + '">' + esc(title) + "</span>" +
					'<span class="m-abs m-regla" style="' + at(8, y + 34, 304, 1) + '"></span>';
			}
		};
	}

	function settingRow(o) {
		return {
			h: 32, focus: true, direct: true, act: o.act, key: o.key, hints: o.hints, row: o.row, opt: o.opt,
			draw: function (y, foc, ctl) {
				return '<button type="button" class="m-item m-ajuste' + (foc ? " m-item--foco" : "") + '" style="top:' + u(y) +
					'" data-ctl="' + ctl + '"' + (foc ? ' aria-current="true"' : "") + ">" +
					'<span class="m-cuerpo m-ajuste__etiqueta">' + esc(o.label) + "</span>" +
					'<span class="m-ajuste__der">' + (o.right || "") + "</span></button>";
			}
		};
	}

	function settingsView() {
		var stack = st.settings.stack, e = stack[stack.length - 1];
		var items, v, topFn;
		var back = function (k) {
			if (k === "b") { if (stack.length > 1) stack.pop(); else st.tab = "home"; return true; }
			return false;
		};

		if (e.p === "root") {
			items = ROOT.map(function (c) {
				var it = rowItem({
					title: T(PAGES[c.p].title), sub: summary(c.p), thumb: '<span class="m-icobox">' + icon(c.icon) + "</span>",
					right: "&gt;", act: function () { stack.push({ p: c.p, f: 1, s: 0 }); }
				});
				it.direct = true;
				return it;
			});
			v = listView(items, e, { key: back });
			v.html += hintBar([["A", T("m_open")], ["B", T("m_back")]]);
			v.top = aboutTop;
			return v;
		}

		if (e.p === "manager") {
			items = [settingsHeader(T("s_manager"))];
			var order = st.dlOrder.filter(function (id) { return st.dl[id] && st.dl[id].s !== "done"; })
				.concat(Object.keys(st.dl).map(Number).filter(function (id) { return st.dl[id].s === "done"; }));
			order.forEach(function (id) {
				var d = st.dl[id];
				items.push(songRow(id, {
					right: d.s === "run" ? d.p + "%" : d.s === "queued" ? icon("queued") : icon("downloaded"),
					act: function () {}, hints: [["B", T("m_back")]]
				}));
			});
			v = listView(items, e, { key: back });
			v.html += hintBar(v.focused && v.focused.hints ? v.focused.hints : [["B", T("m_back")]]);
			v.top = function () {
				var n = pending();
				return panelTop(T("s_manager"), n ? T("m_dlv_running") : T("s_idle"),
					n ? fmt(T("s_queued_fmt"), n) : null,
					fmt(T("m_dlh_summary_fmt"), Object.keys(st.dl).filter(function (k) { return st.dl[k].s === "done"; }).length, Object.keys(st.colls).length));
			};
			return v;
		}

		if (e.p.indexOf("pick:") === 0) {
			var row = rowById(e.p.slice(5)), opts = choiceOpts(row), cur = getValue(row.id);
			items = [settingsHeader(T(row.label))].concat(opts.map(function (o, i) {
				return settingRow({
					label: o.label, opt: o,
					right: i === cur ? icon("downloaded") : "",
					act: function () { stack.pop(); setValue(row.id, i); },
					hints: [["A", T("m_choose")], ["B", T("m_back")]]
				});
			}));
			v = listView(items, e, { key: back });
			topFn = function () {
				var it = v.focused;
				if (!it || it.isHeader) return panelTop(T(row.label), T("m_back"), null, null);
				return panelTop(T(row.label), it.opt.label, null, it.opt.desc || T(row.desc));
			};
		} else {
			var page = PAGES[e.p];
			items = [settingsHeader(T(page.title))].concat(page.rows.map(function (r) {
				var right = "";
				if (r.type === "switch") right = '<span class="m-interruptor' + (getValue(r.id) ? " m-interruptor--on" : "") + '"><i></i></span>';
				else if (r.type === "choice") right = '<span class="m-cuerpo m-linea m-valor">' + esc(valueText(r)) + '</span><span class="m-meta">&gt;</span>';
				else if (r.type === "nav") {
					var n = pending();
					right = (n ? '<span class="m-cuerpo m-valor">' + n + "</span>" : "") + '<span class="m-meta">&gt;</span>';
				}
				var hints = r.type === "switch" ? [["A", T(getValue(r.id) ? "m_turn_off" : "m_turn_on")], ["B", T("m_back")]]
					: r.type === "choice" ? [["A", T("m_choose")], ["B", T("m_back")], ["LR", T("m_change")]]
					: r.type === "nav" ? [["A", T("m_open")], ["B", T("m_back")]]
					: [["A", T("m_choose")], ["B", T("m_back")]];
				return settingRow({
					label: T(r.label), right: right, row: r, hints: hints,
					act: function () { settingsAct(r); },
					key: function (k) {
						if (r.type !== "choice" || (k !== "left" && k !== "right")) return false;
						var n2 = choiceOpts(r).length, val = getValue(r.id) + (k === "left" ? -1 : 1);
						if (val >= 0 && val < n2) setValue(r.id, val);
						return true;
					}
				});
			}));
			v = listView(items, e, { key: back });
			topFn = function () {
				var it = v.focused;
				if (!it || it.isHeader) return panelTop(T(page.title), T("m_back"), null, null);
				var r = it.row;
				return panelTop(T(page.title), T(r.label), valueText(r) || null, T(r.desc));
			};
		}
		var f = v.focused;
		v.html += hintBar(f && f.hints ? f.hints.filter(function (h) { return h[0] !== "LR"; }) : [["B", T("m_back")]],
			f && f.hints ? f.hints.filter(function (h) { return h[0] === "LR"; })[0] : null);
		v.top = topFn;
		return v;
	}

	/* Superior de una página de Ajustes: dónde se está y qué hace la fila
	 * en foco, con el mini reproductor en la esquina (§7.8). */
	function panelTop(page, label, value, desc) {
		var hasMini = nowId() != null;
		var y0 = st.bar ? 36 : 16;
		return '<div class="m-abs m-panel-sup" style="' + at(16, y0, 368, (hasMini ? 176 : 224) - y0) + '">' +
			'<span class="m-titulo m-linea">' + esc(page) + "</span>" +
			'<span class="m-regla"></span>' +
			'<span class="m-cabeza m-linea">' + esc(label) + "</span>" +
			(value ? '<span class="m-cuerpo m-linea m-clorofila">' + esc(value) + "</span>" : "") +
			(desc ? '<span class="m-cuerpo m-desc' + (hasMini ? " m-desc--corta" : "") + '">' + esc(desc) + "</span>" : "") +
			"</div>" + (hasMini ? mini(184, 184) : "");
	}

	/* Superior de la raíz de Ajustes: la cuenta y los créditos sobre el
	 * logotipo oscurecido (§7.8). */
	function aboutTop() {
		var bar = st.bar;
		var credits = [
			["a_dev", "David Abejón"],
			["a_based", "SpotiBacan (ohquebacan)"],
			["a_qr", "QR Code generator, Project Nayuki (MIT)"],
			["a_license", "Apache License 2.0"]
		];
		var y = bar ? 104 : 96, pitch = bar ? 18 : 20;
		return '<img class="m-abs m-logo" src="assets/logo.png" alt=""><span class="m-abs m-velo"></span>' +
			'<div class="m-abs m-cuenta" style="' + at(16, bar ? 24 : 16, 368, 64) + '">' +
			'<span class="m-icobox m-icobox--48">' + icon("user", "icon--2x") + "</span>" +
			'<span class="m-cuenta__txt"><span class="m-cabeza m-linea">' + ACCOUNT.name + "</span>" +
			'<span class="m-cuerpo m-texto-2">Premium - ES</span>' +
			'<span class="m-meta">' + esc(fmt(T("a_user_fmt"), ACCOUNT.user)) + "</span></span></div>" +
			credits.map(function (c, i) {
				return '<span class="m-abs m-credito" style="' + at(20, y + i * pitch, 360, pitch) + '">' +
					'<span class="m-meta m-clorofila">' + T(c[0]) + '</span><span class="m-cuerpo m-linea">' + esc(c[1]) + "</span></span>";
			}).join("") +
			'<span class="m-abs m-regla" style="' + at(16, 180, 368, 1) + '"></span>' +
			'<span class="m-abs m-meta m-aviso-marca" style="' + at(16, 188, 368) + '">' + T("a_disclaimer") + "</span>";
	}

	/* ---------------- vista actual ---------------- */

	function currentView() {
		if (st.tab === "settings") return settingsView();
		var ctx = st.tab === "playing" ? st.pctx : st[st.tab];
		if (ctx.stack.length) return detailView(ctx.stack[ctx.stack.length - 1], ctx);
		if (st.tab === "home") return homeView();
		if (st.tab === "search") return searchView();
		return playingView();
	}

	function renderTabs() {
		return '<div class="m-abs m-pestanas">' + TABS.map(function (tab) {
			var on = st.tab === tab;
			return '<button type="button" class="m-pestana' + (on ? " m-pestana--activa" : "") +
				'" data-ctl="tab:' + tab + '" aria-label="' + T("tab_" + tab) + '"' +
				(on ? ' aria-current="page"' : "") + ">" + icon(tab) + "</button>";
		}).join("") + "</div>";
	}

	function renderBubble() {
		if (!st.bubble) return "";
		return '<div class="m-abs m-burbuja m-cuerpo" role="status">' +
			(st.bubble.icon ? icon(st.bubble.icon) : "") + "<span>" + esc(st.bubble.text) + "</span></div>";
	}

	function updateProgress() {
		var id = nowId();
		if (id == null) return;
		var t = SONGS[id];
		var p = Math.min(1, st.pos / t.d);
		var dl = trackReady(id);
		var pct = function (v) { return (v * 100).toFixed(2) + "%"; };
		each("#consola [data-p]", function (el) {
			switch (el.getAttribute("data-p")) {
			case "tiempos":
				el.innerHTML = st.finished
					? "<span>" + T("m_finished") + "</span><span>" + mmss(t.d) + "</span>"
					: "<span>" + mmss(st.pos) + "</span><span>" + mmss(t.d) + "</span>";
				break;
			case "dl": el.style.width = pct(dl); break;
			case "pr": el.style.width = pct(p); break;
			case "th": el.style.left = pct(p); break;
			case "mini": el.style.width = pct(p); break;
			case "reloj":
				var d = new Date();
				el.textContent = (d.getHours() < 10 ? "0" : "") + d.getHours() + ":" + (d.getMinutes() < 10 ? "0" : "") + d.getMinutes();
				break;
			}
		});
	}

	/* ---------------- pulsado (§6.3) ---------------- */

	/* Dura lo que la pulsación y, como mínimo, 100 ms. Sobrevive al
	 * redibujo porque se guarda por control. */
	var pressed = { id: null, start: 0, until: 0 };
	var pressTimer = null;

	function ctlEl(id) {
		return document.querySelector('#consola [data-ctl="' + id + '"]');
	}

	function applyPressed() {
		if (!pressed.id) return;
		var el = ctlEl(pressed.id);
		if (el) el.classList.add("is-pressed");
	}

	function clearPressed() {
		if (!pressed.id) return;
		var el = ctlEl(pressed.id);
		if (el) el.classList.remove("is-pressed");
		pressed.id = null;
	}

	function schedulePressEnd() {
		clearTimeout(pressTimer);
		if (!pressed.id || pressed.until === Infinity) return;
		pressTimer = setTimeout(clearPressed, Math.max(0, pressed.until - Date.now()));
	}

	function flash(id) {
		clearPressed();
		pressed = { id: id, start: Date.now(), until: Date.now() + PRESS_MIN_MS };
	}

	/* ---------------- dibujo ---------------- */

	var sup = document.getElementById("m-sup");
	var inf = document.getElementById("m-inf");
	var cons = document.getElementById("consola");
	var view = null;
	var pointerDown = false;
	var needRender = false;
	var moveFocus = false;

	var mock = {
		render: function () {
			if (!sup || !inf) return;
			/* Con el lápiz apoyado no se cambia el DOM: el clic se perdería. */
			if (pointerDown) { needRender = true; return; }
			needRender = false;
			var active = document.activeElement;
			var hadFocus = cons.contains(active);
			var focusId = hadFocus && active.getAttribute ? active.getAttribute("data-ctl") : null;

			view = currentView();
			var top = typeof view.top === "function" ? view.top() : (view.top || nowTop());
			/* La barra de estado va encima de lo que dibuje la vista (§5.22). */
			sup.innerHTML = top + statusBar();
			inf.innerHTML = renderTabs() + view.html + renderBubble();
			updateProgress();
			applyPressed();

			if (hadFocus) {
				var want = moveFocus && view.focusCtl ? view.focusCtl : focusId;
				var el = (want && ctlEl(want)) || ctlEl(focusId) || ctlEl("tab:" + st.tab);
				if (el) el.focus({ preventScroll: true });
			}
			moveFocus = false;
		}
	};

	function key(k) {
		var i = TABS.indexOf(st.tab);
		if (k === "l" || k === "r") {
			st.tab = TABS[clamp(i + (k === "l" ? -1 : 1), 0, TABS.length - 1)];
			return mock.render();
		}
		if (view && view.key) view.key(k);
		moveFocus = true;
		mock.render();
	}

	function act(id, e) {
		var parts = id.split(":");
		if (parts[0] === "tab") {
			if (st.tab === parts[1]) {
				/* Tocar la pestaña activa no hace nada; cerrar detalles es cosa de B. */
			}
			st.tab = parts[1];
		} else if (parts[0] === "key") {
			if (parts[1] === "lr") {
				var r = e && e.currentTarget && e.currentTarget.getBoundingClientRect ? e.currentTarget.getBoundingClientRect() : null;
				var glyph = e && e.target && e.target.closest ? e.target.closest(".m-glifo") : null;
				var gr = glyph ? glyph.getBoundingClientRect() : r;
				var left = gr && e.clientX < gr.left + gr.width / 2;
				return key(left ? "left" : "right");
			}
			return key(parts[1]);
		} else if (view && view.ctl) {
			view.ctl(id, e);
		}
		mock.render();
	}

	/* ---------------- entrada ---------------- */

	function ctlFrom(e) {
		var el = e.target.closest && e.target.closest("[data-ctl]");
		if (!el || !cons.contains(el) || el.getAttribute("aria-disabled") === "true") return null;
		return el;
	}

	/* Arrastre de listas (§6.9): más de 8 px desde el inicio desplaza y
	 * cancela el toque. */
	var drag = null;
	var swallowClick = false;

	function scale() { return inf.getBoundingClientRect().height / 240; }

	if (cons && sup && inf) {
		cons.addEventListener("pointerdown", function (e) {
			if (e.button !== 0) return;
			var el = ctlFrom(e);
			pointerDown = true;
			if (view && view.list && e.target.closest && e.target.closest("[data-lista]")) {
				drag = { y0: e.clientY, s0: view.list.ls.s, active: false, list: view.list };
			}
			if (!el) return;
			clearPressed();
			clearTimeout(pressTimer);
			pressed = { id: el.getAttribute("data-ctl"), start: Date.now(), until: Infinity };
			el.classList.add("is-pressed");
		});
		document.addEventListener("pointermove", function (e) {
			if (!drag) return;
			var dy = (e.clientY - drag.y0) / scale();
			if (!drag.active && Math.abs(dy) > 8) {
				drag.active = true;
				clearPressed();
			}
			if (drag.active) {
				drag.list.ls.s = clamp(Math.round(drag.s0 - dy), 0, drag.list.max);
				pointerDown = false;
				mock.render();
				pointerDown = true;
			}
		});
		document.addEventListener("pointerup", function () {
			if (drag && drag.active) swallowClick = true;
			drag = null;
			pointerDown = false;
			if (pressed.id && pressed.until === Infinity) {
				pressed.until = Math.max(pressed.start + PRESS_MIN_MS, Date.now());
				schedulePressEnd();
			}
			if (needRender) setTimeout(mock.render, 0);
		});
		document.addEventListener("pointercancel", function () {
			drag = null;
			pointerDown = false;
			clearPressed();
			if (needRender) mock.render();
		});
		cons.addEventListener("pointerout", function (e) {
			/* El lápiz sale del control antes de levantarse: reposo y sin acción (§6.4). */
			var el = ctlFrom(e);
			if (!el || pressed.until !== Infinity || pressed.id !== el.getAttribute("data-ctl")) return;
			if (e.relatedTarget && el.contains(e.relatedTarget)) return;
			clearPressed();
		});
		cons.addEventListener("click", function (e) {
			if (swallowClick) { swallowClick = false; return; }
			var el = ctlFrom(e);
			if (!el) return;
			var id = el.getAttribute("data-ctl");
			if (pressed.id !== id) {
				/* Teclado (Intro/Espacio): el mismo pulsado mínimo. */
				flash(id);
			}
			act(id, { target: e.target, currentTarget: el, clientX: e.clientX });
			applyPressed();
			schedulePressEnd();
		});
		cons.addEventListener("wheel", function (e) {
			if (!view || !view.list || !(e.target.closest && e.target.closest("[data-lista]"))) return;
			if (!view.list.max) return;
			e.preventDefault();
			view.list.ls.s = clamp(view.list.ls.s + e.deltaY / scale() * 0.5, 0, view.list.max);
			mock.render();
		}, { passive: false });

		/* Teclado, con el foco dentro de la consola: los botones de la consola. */
		var KEYS = {
			ArrowUp: "up", ArrowDown: "down", ArrowLeft: "left", ArrowRight: "right",
			a: "a", b: "b", x: "x", y: "y", l: "l", r: "r", Escape: "b", Backspace: "b"
		};
		cons.addEventListener("keydown", function (e) {
			if (e.ctrlKey || e.metaKey || e.altKey) return;
			var k = KEYS[e.key] || KEYS[e.key.toLowerCase && e.key.toLowerCase()];
			if (!k) return;
			e.preventDefault();
			if (["a", "b", "x", "y"].indexOf(k) >= 0) flash("key:" + k);
			key(k);
			applyPressed();
			schedulePressEnd();
		});

		/* Reloj: una vez por segundo (§5.4, §5.22). */
		setInterval(function () {
			var changed = false;

			/* Descargas: una canción cada vez, 4 s por canción. */
			var id = null;
			for (var i = 0; i < st.dlOrder.length; i++) {
				var d = st.dl[st.dlOrder[i]];
				if (d && d.s !== "done") { id = st.dlOrder[i]; break; }
			}
			if (id != null) {
				var dd = st.dl[id];
				dd.s = "run";
				dd.p = Math.min(100, dd.p + 25);
				if (dd.p >= 100) {
					dd.s = "done";
					st.dlOrder.splice(st.dlOrder.indexOf(id), 1);
				}
				changed = true;
			}

			/* Temporizador de apagado. */
			if (st.set.sleep && st.set.sleep !== 4) {
				var before = Math.ceil(st.set.sleepLeft / 60);
				st.set.sleepLeft -= 1;
				if (st.set.sleepLeft <= 0) {
					st.set.sleep = 0;
					st.playing = false;
					bubble(T("s_sleep_done"), "sleep");
					changed = true;
				} else if (Math.ceil(st.set.sleepLeft / 60) !== before) {
					changed = true;
				}
			}

			if (st.playing) {
				var t = SONGS[nowId()];
				st.pos += 1;
				if (st.pos >= t.d) {
					if (st.set.sleep === 4) {
						st.set.sleep = 0;
						st.pos = t.d;
						st.playing = false;
						st.finished = true;
						bubble(T("s_sleep_done"), "sleep");
					} else if (st.qi < st.queue.length - 1) {
						skipTo(st.qi + 1);
					} else {
						/* Fin de la cola: la cola no da la vuelta. */
						st.pos = t.d;
						st.playing = false;
						st.finished = true;
					}
					changed = true;
				}
			}

			if (changed) mock.render(); else updateProgress();
		}, 1000);

		var hint = document.getElementById("consola-pista");
		if (hint) hint.hidden = false;
	}

	apply(current);
	mock.render();

	var langBtn = document.getElementById("idioma");
	if (langBtn) {
		langBtn.addEventListener("click", toggleLang);
	}

	/* ------------------------------------------------------------ */
	/* Estado pulsado de los botones de la página (§6.3): dura        */
	/* mientras se pulsa y, como mínimo, 100 ms.                      */
	/* ------------------------------------------------------------ */

	function press(el) {
		clearTimeout(el._pressTimer);
		el._pressStart = Date.now();
		el.classList.add("is-pressed");
	}

	function release(el) {
		if (!el.classList.contains("is-pressed")) return;
		var left = PRESS_MIN_MS - (Date.now() - (el._pressStart || 0));
		clearTimeout(el._pressTimer);
		el._pressTimer = setTimeout(function () {
			el.classList.remove("is-pressed");
		}, Math.max(0, left));
	}

	function cancel(el) {
		/* El puntero salió del control: vuelve a reposo (§6.4). */
		clearTimeout(el._pressTimer);
		el.classList.remove("is-pressed");
	}

	each(".btn", function (el) {
		el.addEventListener("pointerdown", function (e) {
			if (e.button === 0) press(el);
		});
		el.addEventListener("pointerup", function () { release(el); });
		el.addEventListener("pointerleave", function () { cancel(el); });
		el.addEventListener("pointercancel", function () { cancel(el); });

		/* Teclado: Intro en enlaces y botones, Espacio en botones. */
		el.addEventListener("keydown", function (e) {
			if (e.repeat) return;
			if (e.key === "Enter" || (e.key === " " && el.tagName === "BUTTON")) {
				press(el);
				if (e.key === "Enter") release(el);
			}
		});
		el.addEventListener("keyup", function (e) {
			if (e.key === " ") release(el);
		});
		el.addEventListener("blur", function () { release(el); });
	});
})();
