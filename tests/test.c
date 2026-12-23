/*
 *	test.c: unit tests for the math, intersection, materials, determinism
 *	and image output.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/image.h"
#include "../src/render.h"
#include "../src/scenes.h"

static int Failures;
static int Checks;

#define CHECK(cond) do { Checks++; if (!(cond)) { Failures++; fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #cond); } } while (0)

static int Near(float a, float b) { return fabsf(a - b) < 1e-4f; }
static int NearV(V3 a, V3 b) { return Near(a.X, b.X) && Near(a.Y, b.Y) && Near(a.Z, b.Z); }

static void
TestVectors(void)
{
	V3 x = Vec3(1, 0, 0), y = Vec3(0, 1, 0), z = Vec3(0, 0, 1);
	/* The 2017 version got the Y component of the cross product wrong. */
	CHECK(NearV(Cross(x, y), z));
	CHECK(NearV(Cross(y, z), x));
	CHECK(NearV(Cross(z, x), y));
	CHECK(NearV(Cross(Vec3(1, 2, 3), Vec3(4, 5, 6)), Vec3(-3, 6, -3)));
	CHECK(Near(Dot(Vec3(1, 2, 3), Vec3(4, 5, 6)), 32));
	CHECK(Near(Length(Normalize(Vec3(3, 4, 12))), 1));
	CHECK(NearV(Reflect(Vec3(1, -1, 0), y), Vec3(1, 1, 0)));
}

static void
TestRefract(void)
{
	V3 n = Vec3(0, 1, 0);
	/* Straight on: no bending, whatever the index. */
	CHECK(NearV(Refract(Vec3(0, -1, 0), n, 1.0f / 1.5f), Vec3(0, -1, 0)));
	/* Snell: sin(out) = ratio * sin(in). 45 degrees into glass. */
	float s = sqrtf(0.5f);
	V3 out = Refract(Vec3(s, -s, 0), n, 1.0f / 1.5f);
	CHECK(Near(out.X, s / 1.5f));
	CHECK(Near(Length(out), 1));
	CHECK(out.Y < 0);
}

static void
TestSphereHit(void)
{
	Sphere s = {Vec3(0, 0, -5), 1, Lambertian(Vec3(1, 1, 1))};
	Hit h;
	Ray toward = {Vec3(0, 0, 0), Vec3(0, 0, -1)};
	CHECK(HitSphere(&s, toward, 0.001f, 1e9f, &h));
	CHECK(Near(h.T, 4));
	CHECK(NearV(h.Normal, Vec3(0, 0, 1)));
	CHECK(h.FrontFace);

	Ray away = {Vec3(0, 0, 0), Vec3(0, 0, 1)};
	CHECK(!HitSphere(&s, away, 0.001f, 1e9f, &h));

	Ray miss = {Vec3(0, 2, 0), Vec3(0, 0, -1)};
	CHECK(!HitSphere(&s, miss, 0.001f, 1e9f, &h));

	/* From inside: hits the far side, and the normal faces the ray. */
	Ray inside = {Vec3(0, 0, -5), Vec3(0, 0, -1)};
	CHECK(HitSphere(&s, inside, 0.001f, 1e9f, &h));
	CHECK(Near(h.T, 1));
	CHECK(!h.FrontFace);
	CHECK(NearV(h.Normal, Vec3(0, 0, 1)));

	/* tMax cuts off hits beyond it. */
	CHECK(!HitSphere(&s, toward, 0.001f, 3.9f, &h));
}

static void
TestWorldPicksClosest(void)
{
	World w = {0};
	WorldAdd(&w, Vec3(0, 0, -10), 1, Lambertian(Vec3(1, 0, 0)));
	WorldAdd(&w, Vec3(0, 0, -5), 1, Lambertian(Vec3(0, 1, 0)));
	Hit h;
	CHECK(HitWorld(&w, (Ray){Vec3(0, 0, 0), Vec3(0, 0, -1)}, 0.001f, 1e9f, &h));
	CHECK(Near(h.T, 4));
	CHECK(NearV(h.Mat->Albedo, Vec3(0, 1, 0)));
	WorldFree(&w);
}

static void
TestMaterials(void)
{
	Rng rng = RngSeed(42, 1);
	Hit h = {.T = 1, .Point = Vec3(0, 0, 0), .Normal = Vec3(0, 1, 0), .FrontFace = true};
	Ray in = {Vec3(-1, 1, 0), Vec3(1, -1, 0)};
	V3 att;
	Ray out;

	/* A perfect mirror reflects exactly. */
	Material mirror = Metal(Vec3(0.9f, 0.9f, 0.9f), 0);
	CHECK(Scatter(&mirror, in, &h, &rng, &att, &out));
	CHECK(NearV(Normalize(out.Direction), Normalize(Vec3(1, 1, 0))));
	CHECK(NearV(att, Vec3(0.9f, 0.9f, 0.9f)));

	/* Diffuse bounces always leave the surface. */
	Material diffuse = Lambertian(Vec3(0.5f, 0.5f, 0.5f));
	for (int i = 0; i < 1000; i++)
	{
		CHECK(Scatter(&diffuse, in, &h, &rng, &att, &out));
		CHECK(Dot(out.Direction, h.Normal) >= 0);
	}

	/* Glass never absorbs light. */
	Material glass = Dielectric(1.5f);
	CHECK(Scatter(&glass, in, &h, &rng, &att, &out));
	CHECK(NearV(att, Vec3(1, 1, 1)));

	/* Total internal reflection: leaving glass at a grazing angle must reflect. */
	Hit inside = h;
	inside.FrontFace = false;
	Ray grazing = {Vec3(-1, 0.1f, 0), Vec3(1, -0.1f, 0)};
	for (int i = 0; i < 100; i++)
	{
		CHECK(Scatter(&glass, grazing, &inside, &rng, &att, &out));
		CHECK(out.Direction.Y > 0);
	}
}

static void
TestSkyColor(void)
{
	World empty = {0};
	Rng rng = RngSeed(1, 1);
	CHECK(NearV(RayColor(&empty, (Ray){Vec3(0, 0, 0), Vec3(0, 1, 0)}, 10, &rng), Vec3(0.5f, 0.7f, 1.0f)));
	CHECK(NearV(RayColor(&empty, (Ray){Vec3(0, 0, 0), Vec3(0, -1, 0)}, 10, &rng), Vec3(1, 1, 1)));
}

static uint64_t
Hash(const uint8_t *p, size_t n)
{
	uint64_t h = 1469598103934665603ULL;
	for (size_t i = 0; i < n; i++)
		h = (h ^ p[i]) * 1099511628211ULL;
	return h;
}

static uint64_t
RenderHash(const char *scene, int threads, uint64_t seed)
{
	RenderSettings s = {.Width = 64, .Height = 36, .Samples = 4, .MaxDepth = 10, .Threads = threads, .Seed = seed, .Quiet = 1};
	World w = {0};
	CameraSettings cs;
	FindScene(scene)->Build(&w, &cs, seed);
	Camera c = CameraCreate(cs, s.Width, s.Height);
	size_t n = (size_t)s.Width * s.Height * 3;
	uint8_t *rgb = malloc(n);
	Render(&w, &c, s, rgb);
	uint64_t h = Hash(rgb, n);
	free(rgb);
	WorldFree(&w);
	return h;
}

static void
TestDeterminism(void)
{
	for (int i = 0; i < SceneCount; i++)
	{
		const char *name = Scenes[i].Name;
		uint64_t one = RenderHash(name, 1, 7);
		CHECK(one == RenderHash(name, 8, 7));	/* thread count doesn't matter */
		CHECK(one == RenderHash(name, 3, 7));
		CHECK(one != RenderHash(name, 1, 8));	/* the seed does */
	}
	CHECK(FindScene("nope") == NULL);
}

static void
TestPng(void)
{
	const char *path = "test_out.png";
	uint8_t rgb[2 * 2 * 3] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
	CHECK(WriteImage(path, rgb, 2, 2) == 0);
	FILE *f = fopen(path, "rb");
	uint8_t head[24] = {0};
	CHECK(f && fread(head, 1, sizeof head, f) == sizeof head);
	if (f)
		fclose(f);
	CHECK(memcmp(head, "\x89PNG\r\n\x1a\n", 8) == 0);
	CHECK(memcmp(head + 12, "IHDR", 4) == 0);
	CHECK(head[19] == 2 && head[23] == 2);	/* width 2, height 2 */
	remove(path);
	CHECK(WriteImage("test_out.jpg", rgb, 2, 2) != 0);	/* unsupported extension */
}

int
main(void)
{
	TestVectors();
	TestRefract();
	TestSphereHit();
	TestWorldPicksClosest();
	TestMaterials();
	TestSkyColor();
	TestDeterminism();
	TestPng();
	printf("%d checks, %d failed\n", Checks, Failures);
	return Failures ? 1 : 0;
}
