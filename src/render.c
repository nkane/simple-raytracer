/*
 *	render.c: split the image into rows and trace them on a pool of threads.
 */
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "render.h"

typedef struct
{
	const World *W;
	const Camera *C;
	RenderSettings S;
	uint8_t *Rgb;
	atomic_int NextRow;
	atomic_int RowsDone;
} Job;

static uint8_t
ToByte(float linear)
{
	/* Gamma 2 approximates sRGB well enough here. */
	float g = linear > 0 ? sqrtf(linear) : 0;
	if (g > 0.999f)
		g = 0.999f;
	return (uint8_t)(256.0f * g);
}

static void *
Worker(void *arg)
{
	Job *job = arg;
	const RenderSettings *s = &job->S;
	int y;
	while ((y = atomic_fetch_add(&job->NextRow, 1)) < s->Height)
	{
		for (int x = 0; x < s->Width; x++)
		{
			/* Per-pixel stream: same image regardless of thread count. */
			Rng rng = RngSeed(s->Seed, (uint64_t)y * (uint64_t)s->Width + (uint64_t)x);
			V3 sum = Vec3(0, 0, 0);
			for (int i = 0; i < s->Samples; i++)
				sum = Add(sum, RayColor(job->W, CameraRay(job->C, x, y, &rng), s->MaxDepth, &rng));
			V3 color = Scale(sum, 1.0f / s->Samples);
			uint8_t *p = job->Rgb + ((size_t)y * s->Width + x) * 3;
			p[0] = ToByte(color.R);
			p[1] = ToByte(color.G);
			p[2] = ToByte(color.B);
		}
		int done = atomic_fetch_add(&job->RowsDone, 1) + 1;
		if (!s->Quiet && (done % 16 == 0 || done == s->Height))
			fprintf(stderr, "\rrendering: %3d%%", done * 100 / s->Height);
	}
	return NULL;
}

int
Render(const World *w, const Camera *c, RenderSettings s, uint8_t *rgb)
{
	Job job = {.W = w, .C = c, .S = s, .Rgb = rgb};
	atomic_init(&job.NextRow, 0);
	atomic_init(&job.RowsDone, 0);

	int n = s.Threads > 0 ? s.Threads : 1;
	pthread_t *threads = calloc((size_t)n, sizeof(pthread_t));
	if (!threads)
		return -1;
	int started = 0;
	for (; started < n; started++)
		if (pthread_create(&threads[started], NULL, Worker, &job) != 0)
			break;
	if (started == 0)
		Worker(&job);
	for (int i = 0; i < started; i++)
		pthread_join(threads[i], NULL);
	free(threads);
	if (!s.Quiet)
		fprintf(stderr, "\n");
	return 0;
}
