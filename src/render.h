#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>
#include "scene.h"

typedef struct
{
	int Width;
	int Height;
	int Samples;	/* rays per pixel */
	int MaxDepth;	/* bounces per ray */
	int Threads;
	uint64_t Seed;
	int Quiet;	/* no progress output */
} RenderSettings;

/* Render into rgb (Width * Height * 3 bytes, gamma corrected). Returns 0 on success. */
int Render(const World *w, const Camera *c, RenderSettings s, uint8_t *rgb);

#endif
