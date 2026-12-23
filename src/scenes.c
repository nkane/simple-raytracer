/*
 *	scenes.c: the scenes the renderer can draw.
 */
#include <string.h>
#include "scenes.h"

/* Three spheres on a ground plane: glass (with an air bubble), diffuse and metal. */
static void
BuildSpheres(World *w, CameraSettings *cam, uint64_t seed)
{
	(void)seed;
	WorldAdd(w, Vec3(0, -100.5f, -1), 100, Lambertian(Vec3(0.8f, 0.8f, 0.0f)));
	WorldAdd(w, Vec3(0, 0, -1.2f), 0.5f, Lambertian(Vec3(0.1f, 0.2f, 0.5f)));
	WorldAdd(w, Vec3(-1, 0, -1), 0.5f, Dielectric(1.5f));
	WorldAdd(w, Vec3(-1, 0, -1), 0.4f, Dielectric(1.0f / 1.5f));
	WorldAdd(w, Vec3(1, 0, -1), 0.5f, Metal(Vec3(0.8f, 0.6f, 0.2f), 0.1f));
	*cam = (CameraSettings){
		.LookFrom = Vec3(-2, 2, 1), .LookAt = Vec3(0, 0, -1), .Up = Vec3(0, 1, 0),
		.VerticalFov = 30, .DefocusAngle = 4, .FocusDistance = 3.4f,
	};
}

/* The book's cover: a field of small random spheres around three large ones. */
static void
BuildFinal(World *w, CameraSettings *cam, uint64_t seed)
{
	Rng rng = RngSeed(seed, 0x5CE4E);
	WorldAdd(w, Vec3(0, -1000, 0), 1000, Lambertian(Vec3(0.5f, 0.5f, 0.5f)));
	for (int a = -11; a < 11; a++)
	{
		for (int b = -11; b < 11; b++)
		{
			float choose = RandomFloat(&rng);
			V3 center = Vec3(a + 0.9f * RandomFloat(&rng), 0.2f, b + 0.9f * RandomFloat(&rng));
			if (Length(Sub(center, Vec3(4, 0.2f, 0))) <= 0.9f)
				continue;
			Material m;
			if (choose < 0.8f)
			{
				V3 c1 = Vec3(RandomFloat(&rng), RandomFloat(&rng), RandomFloat(&rng));
				V3 c2 = Vec3(RandomFloat(&rng), RandomFloat(&rng), RandomFloat(&rng));
				m = Lambertian(Mul(c1, c2));
			}
			else if (choose < 0.95f)
			{
				V3 albedo = Vec3(RandomRange(&rng, 0.5f, 1), RandomRange(&rng, 0.5f, 1), RandomRange(&rng, 0.5f, 1));
				m = Metal(albedo, RandomRange(&rng, 0, 0.5f));
			}
			else
			{
				m = Dielectric(1.5f);
			}
			WorldAdd(w, center, 0.2f, m);
		}
	}
	WorldAdd(w, Vec3(0, 1, 0), 1.0f, Dielectric(1.5f));
	WorldAdd(w, Vec3(-4, 1, 0), 1.0f, Lambertian(Vec3(0.4f, 0.2f, 0.1f)));
	WorldAdd(w, Vec3(4, 1, 0), 1.0f, Metal(Vec3(0.7f, 0.6f, 0.5f), 0.0f));
	*cam = (CameraSettings){
		.LookFrom = Vec3(13, 2, 3), .LookAt = Vec3(0, 0, 0), .Up = Vec3(0, 1, 0),
		.VerticalFov = 20, .DefocusAngle = 0.6f, .FocusDistance = 10,
	};
}

/* Surface normals as colors, with no bounces: the 2017 version's first image. */
static void
BuildNormals(World *w, CameraSettings *cam, uint64_t seed)
{
	(void)seed;
	WorldAdd(w, Vec3(0, 0, -1), 0.5f, Lambertian(Vec3(0.5f, 0.5f, 0.5f)));
	WorldAdd(w, Vec3(0, -100.5f, -1), 100, Lambertian(Vec3(0.5f, 0.5f, 0.5f)));
	*cam = (CameraSettings){
		.LookFrom = Vec3(0, 0, 0), .LookAt = Vec3(0, 0, -1), .Up = Vec3(0, 1, 0),
		.VerticalFov = 90, .DefocusAngle = 0, .FocusDistance = 1,
	};
}

const SceneInfo Scenes[] = {
	{"final", "random spheres from the book's cover (default)", BuildFinal},
	{"spheres", "glass, diffuse and metal spheres with depth of field", BuildSpheres},
	{"diffuse", "a gray diffuse sphere on a gray ground", BuildNormals},
};
const int SceneCount = sizeof Scenes / sizeof Scenes[0];

const SceneInfo *
FindScene(const char *name)
{
	for (int i = 0; i < SceneCount; i++)
		if (strcmp(Scenes[i].Name, name) == 0)
			return &Scenes[i];
	return NULL;
}
