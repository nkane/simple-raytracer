# simple-raytracer

[![ci](https://github.com/nkane/simple-raytracer/actions/workflows/ci.yml/badge.svg)](https://github.com/nkane/simple-raytracer/actions/workflows/ci.yml)

A path tracer in portable C11, following Peter Shirley's [*Ray Tracing in One Weekend*](https://raytracing.github.io/books/RayTracingInOneWeekend.html). No dependencies beyond libc and pthreads.

![The final scene: hundreds of small diffuse, metal and glass spheres around three large ones](images/final.png)

*`-scene final`: 1200×675, 200 samples per pixel, about 50 seconds on an Apple M-series Mac with 10 threads.*

## Features

- **Materials:** diffuse (Lambertian), metal with adjustable fuzz, and glass with refraction, total internal reflection and Schlick reflectance
- **Camera:** positionable, with field of view and depth of field (defocus blur)
- **Antialiasing:** jittered samples within each pixel
- **Multithreaded:** rows are handed out to a thread pool
- **Deterministic:** each pixel has its own random-number stream seeded from `(seed, x, y)`, so an image is bit-identical no matter how many threads render it
- **Output:** PNG or PPM, with a small built-in PNG writer

![Glass, diffuse and metal spheres with depth of field](images/spheres.png)

*`-scene spheres`: a hollow glass sphere, made of a sphere with an air bubble inside, sits out of focus on the left.*

## Usage

Requires a C11 compiler and `make`.

```sh
make build
./raytracer -o out.png                          # final scene, 800 px wide
./raytracer -scene spheres -w 400 -s 50 -o quick.png
./raytracer -help
```

| Option | Default | |
|---|---|---|
| `-o FILE` | `out.png` | Output image, `.png` or `.ppm` |
| `-scene NAME` | `final` | `final`, `spheres` or `diffuse` |
| `-w N`, `-h N` | `800`, width × 9/16 | Image size |
| `-s N` | `100` | Samples per pixel. More samples means less noise. |
| `-d N` | `50` | Maximum bounces per ray |
| `-t N` | all cores | Threads |
| `-seed N` | `1` | Random seed, for both the scene layout and the sampling |

## Tests

```sh
make test
```

The tests cover vector math, ray-sphere intersection (including from inside a sphere), closest-hit selection, each material, sky shading, PNG output, and determinism: every scene must render identically on 1, 3 and 8 threads, and differently with another seed. CI also runs them under AddressSanitizer, UndefinedBehaviorSanitizer and ThreadSanitizer, on Linux and macOS.

## Layout

```
src/vec3.h      vector math, reflection and refraction
src/rng.h       PCG32 random numbers and sampling helpers
src/scene.c     intersection, materials, path tracing, camera
src/scenes.c    the built-in scenes
src/render.c    thread pool and gamma correction
src/image.c     PNG and PPM output
src/main.c      command-line options
tests/test.c    unit tests
```

## History

This started in 2017 as a Windows-only C program that followed the book up to antialiasing, with a 2020 Win32 version that drew into a window. This version merges the two, finishes the book, and fixes bugs in the original:

- `CrossProductV3` computed the Y component wrong.
- Non-`static` `inline` functions only linked when optimizations inlined them, so the original `/Od` debug build failed to link.
- It was Windows-only (`build.bat`); it now builds anywhere with a C11 compiler.
