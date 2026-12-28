/* A soft copy of a cover, to read text over (STYLES.md 7.5): averaged down,
 * smoothed and scaled back up a little, so that stretched over the screen
 * it keeps the cover's colours and none of its detail. Made once per cover.
 * Pure C with no 3DS headers, tested in tests/native_logic_test.c. */
#ifndef ART_BLUR_H
#define ART_BLUR_H

#include "image_util.h"

#include <stdint.h>

#define ART_BLUR_SIZE 128       /* the soft copy's side */
#define ART_BLUR_CELLS 128      /* what it is averaged down to */
#define ART_BLUR_PASSES 1

/* `tex`: a tiled GPU_RGBA8 texture `tex_size` wide (bytes A, B, G, R), the
 * image in its top-left `w` x `h`. `out`: RGBA, ART_BLUR_SIZE square, the
 * image stretched over all of it. Main thread only: its buffers are
 * static. */
static inline void art_blur(const uint8_t *tex, int tex_size, int w, int h,
                            uint8_t *out)
{
	static uint8_t cells[2][ART_BLUR_CELLS][ART_BLUR_CELLS][4];
	const int n = ART_BLUR_CELLS;
	if (!tex || !out || w <= 0 || h <= 0 || w > tex_size || h > tex_size)
		return;
	/* Each cell, the average of its share of the image. */
	for (int cy = 0; cy < n; cy++) {
		int y0 = cy * h / n, y1 = (cy + 1) * h / n;
		if (y1 <= y0)
			y1 = y0 + 1;
		for (int cx = 0; cx < n; cx++) {
			int x0 = cx * w / n, x1 = (cx + 1) * w / n;
			if (x1 <= x0)
				x1 = x0 + 1;
			uint32_t sum[4] = { 0 }, count = 0;
			for (int y = y0; y < y1; y++)
				for (int x = x0; x < x1; x++, count++) {
					const uint8_t *p = tex + (size_t)
						image_morton_offset((uint32_t)x,
						                    (uint32_t)y,
						                    (uint32_t)tex_size) * 4;
					for (int c = 0; c < 4; c++)
						sum[c] += p[c];
				}
			/* A, B, G, R in the texture; R, G, B, A here. */
			for (int c = 0; c < 4; c++)
				cells[0][cy][cx][c] = (uint8_t)(sum[3 - c] / count);
		}
	}
	/* A 3x3 average, the edges repeating themselves. */
	int from = 0;
	for (int pass = 0; pass < ART_BLUR_PASSES; pass++, from = !from)
		for (int y = 0; y < n; y++)
			for (int x = 0; x < n; x++)
				for (int c = 0; c < 4; c++) {
					uint32_t sum = 0;
					for (int dy = -1; dy <= 1; dy++)
						for (int dx = -1; dx <= 1; dx++) {
							int sy = y + dy, sx = x + dx;
							sy = sy < 0 ? 0 : sy >= n ? n - 1 : sy;
							sx = sx < 0 ? 0 : sx >= n ? n - 1 : sx;
							sum += cells[from][sy][sx][c];
						}
					cells[!from][y][x][c] = (uint8_t)(sum / 9);
				}
	/* Back up, between neighbouring cells. */
	for (int y = 0; y < ART_BLUR_SIZE; y++) {
		float fy = (float)y * (n - 1) / (ART_BLUR_SIZE - 1);
		int y0 = (int)fy, y1 = y0 < n - 1 ? y0 + 1 : y0;
		for (int x = 0; x < ART_BLUR_SIZE; x++) {
			float fx = (float)x * (n - 1) / (ART_BLUR_SIZE - 1);
			int x0 = (int)fx, x1 = x0 < n - 1 ? x0 + 1 : x0;
			float tx = fx - x0, ty = fy - y0;
			for (int c = 0; c < 4; c++) {
				float top = cells[from][y0][x0][c] * (1 - tx) +
				            cells[from][y0][x1][c] * tx;
				float low = cells[from][y1][x0][c] * (1 - tx) +
				            cells[from][y1][x1][c] * tx;
				out[((size_t)y * ART_BLUR_SIZE + x) * 4 + c] =
					(uint8_t)(top * (1 - ty) + low * ty + 0.5f);
			}
		}
	}
}

#endif
