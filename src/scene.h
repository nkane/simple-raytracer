/*
 *	scene.h: rays, materials, spheres and the camera.
 */
#ifndef SCENE_H
#define SCENE_H

#include <stdbool.h>
#include "rng.h"
#include "vec3.h"

typedef struct { V3 Origin; V3 Direction; } Ray;

static inline V3 RayAt(Ray r, float t) { return Add(r.Origin, Scale(r.Direction, t)); }

typedef enum { MaterialLambertian, MaterialMetal, MaterialDielectric } MaterialKind;

typedef struct
{
	MaterialKind Kind;
	V3 Albedo;	/* lambertian, metal */
	float Fuzz;	/* metal: 0 is a perfect mirror */
	float Index;	/* dielectric: refractive index */
} Material;

typedef struct
{
	V3 Center;
	float Radius;
	Material Mat;
} Sphere;

typedef struct
{
	float T;
	V3 Point;
	V3 Normal;	/* always points against the incoming ray */
	bool FrontFace;
	const Material *Mat;
} Hit;

typedef struct
{
	Sphere *Spheres;
	int Count;
	int Capacity;
} World;

typedef struct
{
	V3 Origin;
	V3 PixelOrigin;	/* center of pixel (0, 0) */
	V3 PixelDeltaU;
	V3 PixelDeltaV;
	V3 DefocusDiskU;
	V3 DefocusDiskV;
	float DefocusAngle;
} Camera;

typedef struct
{
	V3 LookFrom;
	V3 LookAt;
	V3 Up;
	float VerticalFov;	/* degrees */
	float DefocusAngle;	/* degrees; 0 disables depth of field */
	float FocusDistance;
} CameraSettings;

bool HitSphere(const Sphere *s, Ray r, float tMin, float tMax, Hit *hit);
bool HitWorld(const World *w, Ray r, float tMin, float tMax, Hit *hit);
bool Scatter(const Material *m, Ray in, const Hit *hit, Rng *rng, V3 *attenuation, Ray *scattered);
V3 RayColor(const World *w, Ray r, int depth, Rng *rng);

void WorldAdd(World *w, V3 center, float radius, Material m);
void WorldFree(World *w);

Camera CameraCreate(CameraSettings s, int width, int height);
Ray CameraRay(const Camera *c, int x, int y, Rng *rng);

static inline Material Lambertian(V3 albedo) { return (Material){MaterialLambertian, albedo, 0, 0}; }
static inline Material Metal(V3 albedo, float fuzz) { return (Material){MaterialMetal, albedo, fuzz < 1 ? fuzz : 1, 0}; }
static inline Material Dielectric(float index) { return (Material){MaterialDielectric, Vec3(1, 1, 1), 0, index}; }

#endif
