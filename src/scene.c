/*
 *	scene.c: intersection, materials, shading and the camera.
 */
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include "scene.h"

#define PI 3.14159265358979f

bool
HitSphere(const Sphere *s, Ray r, float tMin, float tMax, Hit *hit)
{
	/* Solve |origin + t*dir - center|^2 = radius^2 with the half-b form. */
	V3 oc = Sub(r.Origin, s->Center);
	float a = LengthSquared(r.Direction);
	float halfB = Dot(oc, r.Direction);
	float c = LengthSquared(oc) - s->Radius * s->Radius;
	float discriminant = halfB * halfB - a * c;
	if (discriminant < 0)
		return false;

	float sqrtD = sqrtf(discriminant);
	float t = (-halfB - sqrtD) / a;
	if (t <= tMin || t >= tMax)
	{
		t = (-halfB + sqrtD) / a;
		if (t <= tMin || t >= tMax)
			return false;
	}

	hit->T = t;
	hit->Point = RayAt(r, t);
	V3 outward = Scale(Sub(hit->Point, s->Center), 1.0f / s->Radius);
	hit->FrontFace = Dot(r.Direction, outward) < 0;
	hit->Normal = hit->FrontFace ? outward : Negate(outward);
	hit->Mat = &s->Mat;
	return true;
}

bool
HitWorld(const World *w, Ray r, float tMin, float tMax, Hit *hit)
{
	bool any = false;
	float closest = tMax;
	for (int i = 0; i < w->Count; i++)
	{
		if (HitSphere(&w->Spheres[i], r, tMin, closest, hit))
		{
			any = true;
			closest = hit->T;
		}
	}
	return any;
}

/* Schlick's approximation of how much light glass reflects at an angle. */
static float
Reflectance(float cosine, float index)
{
	float r0 = (1 - index) / (1 + index);
	r0 = r0 * r0;
	return r0 + (1 - r0) * powf(1 - cosine, 5);
}

bool
Scatter(const Material *m, Ray in, const Hit *hit, Rng *rng, V3 *attenuation, Ray *scattered)
{
	switch (m->Kind)
	{
	case MaterialLambertian:
	{
		V3 dir = Add(hit->Normal, RandomUnitVector(rng));
		if (NearZero(dir))
			dir = hit->Normal;
		*scattered = (Ray){hit->Point, dir};
		*attenuation = m->Albedo;
		return true;
	}
	case MaterialMetal:
	{
		V3 reflected = Reflect(Normalize(in.Direction), hit->Normal);
		reflected = Add(reflected, Scale(RandomUnitVector(rng), m->Fuzz));
		*scattered = (Ray){hit->Point, reflected};
		*attenuation = m->Albedo;
		/* Fuzz can push the ray below the surface; absorb it. */
		return Dot(reflected, hit->Normal) > 0;
	}
	case MaterialDielectric:
	{
		float ratio = hit->FrontFace ? 1.0f / m->Index : m->Index;
		V3 unit = Normalize(in.Direction);
		float cosTheta = fminf(Dot(Negate(unit), hit->Normal), 1.0f);
		float sinTheta = sqrtf(1.0f - cosTheta * cosTheta);
		bool cannotRefract = ratio * sinTheta > 1.0f;
		V3 dir = (cannotRefract || Reflectance(cosTheta, ratio) > RandomFloat(rng))
			? Reflect(unit, hit->Normal)
			: Refract(unit, hit->Normal, ratio);
		*scattered = (Ray){hit->Point, dir};
		*attenuation = Vec3(1, 1, 1);
		return true;
	}
	}
	return false;
}

V3
RayColor(const World *w, Ray r, int depth, Rng *rng)
{
	/* Iterative path tracing: multiply in each bounce's attenuation. */
	V3 throughput = Vec3(1, 1, 1);
	for (int bounce = 0; bounce < depth; bounce++)
	{
		Hit hit;
		/* tMin > 0 stops a ray re-hitting the surface it just left ("shadow acne"). */
		if (!HitWorld(w, r, 0.001f, FLT_MAX, &hit))
		{
			V3 unit = Normalize(r.Direction);
			float a = 0.5f * (unit.Y + 1.0f);
			V3 sky = Add(Scale(Vec3(1, 1, 1), 1.0f - a), Scale(Vec3(0.5f, 0.7f, 1.0f), a));
			return Mul(throughput, sky);
		}
		V3 attenuation;
		Ray scattered;
		if (!Scatter(hit.Mat, r, &hit, rng, &attenuation, &scattered))
			return Vec3(0, 0, 0);
		throughput = Mul(throughput, attenuation);
		r = scattered;
	}
	return Vec3(0, 0, 0);
}

void
WorldAdd(World *w, V3 center, float radius, Material m)
{
	if (w->Count == w->Capacity)
	{
		w->Capacity = w->Capacity ? w->Capacity * 2 : 16;
		w->Spheres = realloc(w->Spheres, (size_t)w->Capacity * sizeof(Sphere));
		if (!w->Spheres)
		{
			fprintf(stderr, "out of memory\n");
			exit(1);
		}
	}
	w->Spheres[w->Count++] = (Sphere){center, radius, m};
}

void
WorldFree(World *w)
{
	free(w->Spheres);
	*w = (World){0};
}

Camera
CameraCreate(CameraSettings s, int width, int height)
{
	float theta = s.VerticalFov * PI / 180.0f;
	float viewportHeight = 2.0f * tanf(theta / 2) * s.FocusDistance;
	float viewportWidth = viewportHeight * ((float)width / (float)height);

	/* Orthonormal basis: w points backwards, u right, v up. */
	V3 w = Normalize(Sub(s.LookFrom, s.LookAt));
	V3 u = Normalize(Cross(s.Up, w));
	V3 v = Cross(w, u);

	V3 viewportU = Scale(u, viewportWidth);
	V3 viewportV = Scale(Negate(v), viewportHeight);

	Camera c;
	c.Origin = s.LookFrom;
	c.PixelDeltaU = Scale(viewportU, 1.0f / width);
	c.PixelDeltaV = Scale(viewportV, 1.0f / height);
	V3 upperLeft = Sub(Sub(Sub(s.LookFrom, Scale(w, s.FocusDistance)), Scale(viewportU, 0.5f)), Scale(viewportV, 0.5f));
	c.PixelOrigin = Add(upperLeft, Scale(Add(c.PixelDeltaU, c.PixelDeltaV), 0.5f));

	float defocusRadius = s.FocusDistance * tanf(s.DefocusAngle * PI / 360.0f);
	c.DefocusDiskU = Scale(u, defocusRadius);
	c.DefocusDiskV = Scale(v, defocusRadius);
	c.DefocusAngle = s.DefocusAngle;
	return c;
}

Ray
CameraRay(const Camera *c, int x, int y, Rng *rng)
{
	/* Jitter within the pixel for antialiasing. */
	float dx = RandomFloat(rng) - 0.5f;
	float dy = RandomFloat(rng) - 0.5f;
	V3 sample = Add(c->PixelOrigin, Add(Scale(c->PixelDeltaU, x + dx), Scale(c->PixelDeltaV, y + dy)));

	/* Start rays on a disk around the camera for depth of field. */
	V3 origin = c->Origin;
	if (c->DefocusAngle > 0)
	{
		V3 p = RandomInUnitDisk(rng);
		origin = Add(origin, Add(Scale(c->DefocusDiskU, p.X), Scale(c->DefocusDiskV, p.Y)));
	}
	return (Ray){origin, Sub(sample, origin)};
}
