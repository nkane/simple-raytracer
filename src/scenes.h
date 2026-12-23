#ifndef SCENES_H
#define SCENES_H

#include <stdint.h>
#include "scene.h"

typedef struct
{
	const char *Name;
	const char *Description;
	void (*Build)(World *w, CameraSettings *cam, uint64_t seed);
} SceneInfo;

extern const SceneInfo Scenes[];
extern const int SceneCount;

const SceneInfo *FindScene(const char *name);

#endif
