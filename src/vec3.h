/*
 *	vec3.h: 3-component vector used for points, directions and colors.
 */
#ifndef VEC3_H
#define VEC3_H

#include <math.h>

typedef union
{
	struct { float X, Y, Z; };
	struct { float R, G, B; };
} V3;

static inline V3 Vec3(float x, float y, float z) { return (V3){{x, y, z}}; }
static inline V3 Add(V3 a, V3 b) { return Vec3(a.X + b.X, a.Y + b.Y, a.Z + b.Z); }
static inline V3 Sub(V3 a, V3 b) { return Vec3(a.X - b.X, a.Y - b.Y, a.Z - b.Z); }
static inline V3 Mul(V3 a, V3 b) { return Vec3(a.X * b.X, a.Y * b.Y, a.Z * b.Z); }
static inline V3 Scale(V3 a, float t) { return Vec3(a.X * t, a.Y * t, a.Z * t); }
static inline V3 Negate(V3 a) { return Vec3(-a.X, -a.Y, -a.Z); }
static inline float Dot(V3 a, V3 b) { return a.X * b.X + a.Y * b.Y + a.Z * b.Z; }
static inline float LengthSquared(V3 a) { return Dot(a, a); }
static inline float Length(V3 a) { return sqrtf(LengthSquared(a)); }
static inline V3 Normalize(V3 a) { return Scale(a, 1.0f / Length(a)); }

static inline V3
Cross(V3 a, V3 b)
{
	return Vec3(a.Y * b.Z - a.Z * b.Y,
		    a.Z * b.X - a.X * b.Z,
		    a.X * b.Y - a.Y * b.X);
}

/* True when every component is close to zero, to catch degenerate scatter directions. */
static inline int
NearZero(V3 a)
{
	const float e = 1e-8f;
	return fabsf(a.X) < e && fabsf(a.Y) < e && fabsf(a.Z) < e;
}

/* Mirror v about the surface normal n. */
static inline V3 Reflect(V3 v, V3 n) { return Sub(v, Scale(n, 2.0f * Dot(v, n))); }

/*
 * Bend unit vector uv through a surface with normal n, where etaRatio is
 * (index outside) / (index inside). Snell's law, split into the parts
 * perpendicular and parallel to n.
 */
static inline V3
Refract(V3 uv, V3 n, float etaRatio)
{
	float cosTheta = fminf(Dot(Negate(uv), n), 1.0f);
	V3 perp = Scale(Add(uv, Scale(n, cosTheta)), etaRatio);
	V3 parallel = Scale(n, -sqrtf(fabsf(1.0f - LengthSquared(perp))));
	return Add(perp, parallel);
}

#endif
