#ifndef IMAGE_H
#define IMAGE_H

#include <stdint.h>

/* Write 8-bit RGB pixels. The format follows the file extension: .png or .ppm. Returns 0 on success. */
int WriteImage(const char *path, const uint8_t *rgb, int width, int height);

#endif
