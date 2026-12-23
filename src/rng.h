/*
 *	rng.h: small, fast, seedable random numbers (PCG32).
 *
 *	Each pixel gets its own generator seeded from (scene seed, x, y), so an
 *	image is identical no matter how many threads render it.
 */
#ifndef RNG_H
#define RNG_H

#include <stdint.h>
#include "vec3.h"

typedef struct { uint64_t State; uint64_t Inc; } Rng;

static inline uint32_t
RngNext(Rng *r)
{
	uint64_t old = r->State;
	r->State = old * 6364136223846793005ULL + r->Inc;
	uint32_t xorshifted = (uint32_t)(((old >> 18u) ^ old) >> 27u);
	uint32_t rot = (uint32_t)(old >> 59u);
	return (xorshifted >> rot) | (xorshifted << ((-rot) & 31));
}

static inline Rng
RngSeed(uint64_t seed, uint64_t stream)
{
	Rng r = {0, (stream << 1u) | 1u};
	RngNext(&r);
	r.State += seed;
	RngNext(&r);
	return r;
}

/* Uniform float in [0, 1). */
static inline float RandomFloat(Rng *r) { return (RngNext(r) >> 8) * (1.0f / 16777216.0f); }

/* Uniform float in [lo, hi). */
static inline float RandomRange(Rng *r, float lo, float hi) { return lo + (hi - lo) * RandomFloat(r); }

static inline V3
RandomUnitVector(Rng *r)
{
	for (;;)
	{
		V3 p = Vec3(RandomRange(r, -1, 1), RandomRange(r, -1, 1), RandomRange(r, -1, 1));
		float lenSq = LengthSquared(p);
		if (lenSq > 1e-12f && lenSq <= 1.0f)
			return Scale(p, 1.0f / sqrtf(lenSq));
	}
}

static inline V3
RandomInUnitDisk(Rng *r)
{
	for (;;)
	{
		V3 p = Vec3(RandomRange(r, -1, 1), RandomRange(r, -1, 1), 0);
		if (LengthSquared(p) < 1.0f)
			return p;
	}
}

#endif
