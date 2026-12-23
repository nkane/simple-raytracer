/*
 *	main.c: command-line entry point.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "image.h"
#include "render.h"
#include "scenes.h"

static void
Usage(FILE *f)
{
	fprintf(f,
		"usage: raytracer [options]\n"
		"  -o FILE      output image, .png or .ppm (default: out.png)\n"
		"  -scene NAME  scene to render (default: final)\n"
		"  -w N         width in pixels (default: 800)\n"
		"  -h N         height in pixels (default: width * 9/16)\n"
		"  -s N         samples per pixel (default: 100)\n"
		"  -d N         max bounces per ray (default: 50)\n"
		"  -t N         threads (default: all cores)\n"
		"  -seed N      random seed (default: 1)\n"
		"  -q           no progress output\n"
		"scenes:\n");
	for (int i = 0; i < SceneCount; i++)
		fprintf(f, "  %-12s %s\n", Scenes[i].Name, Scenes[i].Description);
}

static int
ParsePositive(const char *flag, const char *value, int *out)
{
	char *end;
	long v = value ? strtol(value, &end, 10) : 0;
	if (!value || *end != '\0' || v <= 0 || v > 1000000)
	{
		fprintf(stderr, "%s needs a positive integer\n", flag);
		return -1;
	}
	*out = (int)v;
	return 0;
}

int
main(int argc, char **argv)
{
	const char *out = "out.png";
	const char *sceneName = "final";
	RenderSettings s = {.Width = 800, .Height = 0, .Samples = 100, .MaxDepth = 50, .Seed = 1};
	long cores = sysconf(_SC_NPROCESSORS_ONLN);
	s.Threads = cores > 0 ? (int)cores : 1;

	for (int i = 1; i < argc; i++)
	{
		const char *a = argv[i];
		const char *v = i + 1 < argc ? argv[i + 1] : NULL;
		int err = 0;
		if (strcmp(a, "-o") == 0 && v) { out = v; i++; }
		else if (strcmp(a, "-scene") == 0 && v) { sceneName = v; i++; }
		else if (strcmp(a, "-w") == 0) { err = ParsePositive(a, v, &s.Width); i++; }
		else if (strcmp(a, "-h") == 0) { err = ParsePositive(a, v, &s.Height); i++; }
		else if (strcmp(a, "-s") == 0) { err = ParsePositive(a, v, &s.Samples); i++; }
		else if (strcmp(a, "-d") == 0) { err = ParsePositive(a, v, &s.MaxDepth); i++; }
		else if (strcmp(a, "-t") == 0) { err = ParsePositive(a, v, &s.Threads); i++; }
		else if (strcmp(a, "-seed") == 0) { int seed; err = ParsePositive(a, v, &seed); s.Seed = (uint64_t)seed; i++; }
		else if (strcmp(a, "-q") == 0) { s.Quiet = 1; }
		else if (strcmp(a, "-help") == 0 || strcmp(a, "--help") == 0) { Usage(stdout); return 0; }
		else { fprintf(stderr, "unknown or incomplete option: %s\n", a); Usage(stderr); return 2; }
		if (err)
			return 2;
	}
	if (s.Height == 0)
		s.Height = s.Width * 9 / 16 > 0 ? s.Width * 9 / 16 : 1;

	size_t outLen = strlen(out);
	if (outLen < 4 || (strcmp(out + outLen - 4, ".png") != 0 && strcmp(out + outLen - 4, ".ppm") != 0))
	{
		fprintf(stderr, "output must end in .png or .ppm: %s\n", out);
		return 2;
	}

	const SceneInfo *scene = FindScene(sceneName);
	if (!scene)
	{
		fprintf(stderr, "unknown scene: %s\n", sceneName);
		Usage(stderr);
		return 2;
	}

	World world = {0};
	CameraSettings cs;
	scene->Build(&world, &cs, s.Seed);
	Camera cam = CameraCreate(cs, s.Width, s.Height);

	uint8_t *rgb = malloc((size_t)s.Width * s.Height * 3);
	if (!rgb)
	{
		fprintf(stderr, "out of memory\n");
		return 1;
	}
	if (!s.Quiet)
		fprintf(stderr, "%s: %dx%d, %d samples, %d bounces, %d threads, %d spheres\n",
			scene->Name, s.Width, s.Height, s.Samples, s.MaxDepth, s.Threads, world.Count);

	struct timespec t0, t1;
	clock_gettime(CLOCK_MONOTONIC, &t0);
	int err = Render(&world, &cam, s, rgb);
	clock_gettime(CLOCK_MONOTONIC, &t1);
	if (!err)
		err = WriteImage(out, rgb, s.Width, s.Height);
	if (!err && !s.Quiet)
		fprintf(stderr, "wrote %s in %.2fs\n", out, (t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);

	free(rgb);
	WorldFree(&world);
	return err ? 1 : 0;
}
