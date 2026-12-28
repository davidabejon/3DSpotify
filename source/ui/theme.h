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

/* La primera transparencia (excepción de §2.7): el velo gris tras el spinner
 * de descarga, que deja ver ligeramente lo de detrás. No es un COL_: los
 * colores del tema siguen siendo opacos. */
#define SCRIM_RGB   THEME_RGB(0x40, 0x40, 0x40)
#define SCRIM_ALPHA 0xB0u
#define SCRIM_COLOR (((uint32_t)SCRIM_RGB & 0x00FFFFFFu) | (SCRIM_ALPHA << 24))

/* La segunda: el velo `sombra` al 80 % sobre el fondo y el logo de la
 * pantalla superior de Ajustes (§7.8). Deja el fondo más oscuro que `capa`,
 * así que encima valen las combinaciones de texto de `capa` (§2.6). */
#define ABOUT_VEIL_ALPHA 0xCCu
#define ABOUT_VEIL_COLOR (((uint32_t)COL_SOMBRA & 0x00FFFFFFu) | (ABOUT_VEIL_ALPHA << 24))

/* La tercera: la carátula desenfocada tras la letra (§7.5) va bajo un velo
 * `tinta` al 50 %: deja ver la carátula. Sobre una blanca, `lima` y
 * `texto_2` quedan a unos 3 : 1, y el contorno de las letras las separa. */
#define LYRICS_VEIL_ALPHA 0.50f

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
	BTN_PLAY = 48, BTN_SKIP = 40,
	GLYPH_H = 14,
	PROGRESS_H = 8, VOLUME_H = 6,
	/* §5.16 tesela: la fila de resultados en compacto, de una línea. */
	TILE_H = TOUCH_MIN,
	TILE_COVER = TILE_H - 2 * SP_1,
	GRID_GAP = SP_1,
};

/* Movimiento (frames a 60 Hz) */
enum {
	ANIM_PRESS_MIN = 6,
	ANIM_EDGE = 6,
	EDGE_SHIFT = 3,
	LOADER_STEP = 6,
	BUBBLE_SHOW = 60,
	/* An announcement (5.9, announce.h): long enough to be read. */
	BUBBLE_SHOW_LONG = 240,
};

/* Escalas de texto */
#define TXT_TITULO 0.75f
#define TXT_CABEZA 0.60f
#define TXT_CUERPO 0.50f
#define TXT_META   0.45f

/* Derivados: medidas que la guía fija en el texto (§4, §5, §6) y no en la
 * tabla de §10.1. Aquí para que no haya números sueltos en el dibujo. */
enum {
	SCREEN_H = 240,
	SCREEN_TOP_W = 400,
	SCREEN_BOTTOM_W = 320,
	ICON_S = 16,          /* §5.10 iconos de barras y listas */
	ICON_M = 24,          /* §5.10 iconos del reproductor */
	BUBBLE_H = 28,        /* §5.9 icono de 16 px + 6 px arriba y abajo */
	GLYPH_SHIFT = 1,      /* §6.5 glifo invertido, 1 px abajo */
	LOADER_BAR_W = 4,     /* §5.7 barras de 4×12 px */
	LOADER_BAR_H = 12,
	LOADER_STEP_PX = 2,   /* §5.7 pasos de 2 px */
	SCROLL_W = 4,         /* §5.11 indicador de desplazamiento (e1) */
	SCROLL_MIN_H = 16,    /* §5.11 alto mínimo del tirador (e4) */
	DRAG_START = 8,       /* §6.9 un toque pasa a arrastre (e2) */
	HANDLE_W = 6,         /* §5.4 tirador de 6×14 px */
	HANDLE_H = 14,
	ART_BIG = 216,        /* carátula grande de la pantalla superior: 240 - 2·e3 */
	ART_BIG_BAR = 200,    /* la misma con la barra de estado (§5.22): e2 bajo ella, e3 abajo */
	SPINNER_CELL = 12,    /* spinner: bloques de 12 px (como la barra de §5.7) */
	SPINNER_GAP = 4,      /* spinner: separación e1; anillo de 3·12 + 2·4 = 44 px */
	SPINNER_PAD = 8,      /* spinner: velo e2 alrededor; 44 + 2·8 = 60 px */
	SPINNER_MINI_CELL = 4, /* §5.18 spinner del mini: bloques de e1 */
	SPINNER_MINI_GAP = 2,  /* §5.18 separación 2 px; 3·4 + 2·2 = 16 px = ICON_S */
	TAB_LIFT_ACTIVE = 2,  /* §5.12 pestaña activa: el borde inferior sube 2 px */
	TAB_LIFT_PRESSED = 4, /* §5.12 pestaña pulsada: sube 4 px */
	/* §5.17 franja de tipos, con la portada de la ficha a e2 debajo
	 * (results_strip_y, now_layout.h). */
	RESULTS_STRIP_H = SP_6,
	RESULTS_BAND_H = 2,   /* §5.17 banda inferior del segmento activo */
};

/* Frames que el foco debe quedarse quieto antes de pedir la imagen grande
 * de una vista previa (§7.4, §7.7): recorrer la lista no descarga nada. */
enum { PREVIEW_DELAY = 18 };

#endif
