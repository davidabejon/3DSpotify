#include "icons.h"

#include "image_util.h"
#include "theme.h"

#include <citro3d.h>

#include <string.h>

#define ATLAS_SIZE 128
#define PER_ROW (ATLAS_SIZE / ICON_MASK_SIZE)

/* The 24 px icons go in rows of their own under the 16 px ones. */
#define M_PER_ROW (ATLAS_SIZE / ICON_M_MASK_SIZE)
#define M_TOP (((ICON_COUNT + PER_ROW - 1) / PER_ROW) * ICON_MASK_SIZE)

_Static_assert(ICON_MASK_SIZE == ICON_S && ICON_M_MASK_SIZE == ICON_M,
               "icons are 16 and 24 px (STYLES.md 5.10)");
_Static_assert(M_TOP + (ICON_M_COUNT + M_PER_ROW - 1) / M_PER_ROW *
               ICON_M_MASK_SIZE <= ATLAS_SIZE, "the icon atlas is full");

static C3D_Tex atlas;
static Tex3DS_SubTexture subtex[ICON_COUNT];
static Tex3DS_SubTexture subtex_m[ICON_M_COUNT];
static bool ready;

/* Packs one `size` px mask at (ox, oy) of the atlas and describes it. */
static void pack(u8 *texels, const unsigned char *mask, int size, int ox,
                 int oy, Tex3DS_SubTexture *sub)
{
	for (int y = 0; y < size; y++) {
		for (int x = 0; x < size; x++) {
			size_t at = (size_t)image_morton_offset(
				(uint32_t)(ox + x), (uint32_t)(oy + y), ATLAS_SIZE) * 4;
			/* GPU_RGBA8 bytes are A, B, G, R. */
			texels[at] = mask[y * size + x];
			texels[at + 1] = texels[at + 2] = texels[at + 3] = 0xFF;
		}
	}
	const float atlas_size = ATLAS_SIZE;
	sub->width = size;
	sub->height = size;
	sub->left = ox / atlas_size;
	sub->right = (ox + size) / atlas_size;
	sub->top = 1.0f - oy / atlas_size;
	sub->bottom = 1.0f - (oy + size) / atlas_size;
}

bool icons_init(void)
{
	if (!C3D_TexInit(&atlas, ATLAS_SIZE, ATLAS_SIZE, GPU_RGBA8))
		return false;
	u8 *texels = atlas.data;
	memset(texels, 0, (size_t)ATLAS_SIZE * ATLAS_SIZE * 4);
	for (int i = 0; i < ICON_COUNT; i++)
		pack(texels, icon_masks[i], ICON_MASK_SIZE,
		     (i % PER_ROW) * ICON_MASK_SIZE,
		     (i / PER_ROW) * ICON_MASK_SIZE, &subtex[i]);
	for (int i = 0; i < ICON_M_COUNT; i++)
		pack(texels, icon_m_masks[i], ICON_M_MASK_SIZE,
		     (i % M_PER_ROW) * ICON_M_MASK_SIZE,
		     M_TOP + (i / M_PER_ROW) * ICON_M_MASK_SIZE, &subtex_m[i]);
	C3D_TexFlush(&atlas);
	/* Drawn 1:1 at whole pixels: crisp, no antialiasing (5.10). */
	C3D_TexSetFilter(&atlas, GPU_NEAREST, GPU_NEAREST);
	ready = true;
	return true;
}

void icons_exit(void)
{
	if (ready)
		C3D_TexDelete(&atlas);
	ready = false;
}

C2D_Image icon_image(icon_id id)
{
	C2D_Image image = { NULL, NULL };
	if (ready && (unsigned)id < ICON_COUNT) {
		image.tex = &atlas;
		image.subtex = &subtex[id];
	}
	return image;
}

C2D_Image icon_m_image(icon_m_id id)
{
	C2D_Image image = { NULL, NULL };
	if (ready && (unsigned)id < ICON_M_COUNT) {
		image.tex = &atlas;
		image.subtex = &subtex_m[id];
	}
	return image;
}
