/*
 *	image.c: PPM and dependency-free PNG output.
 *
 *	The PNG writer uses uncompressed ("stored") deflate blocks, so files are
 *	about the size of the raw pixels, but any viewer can open them.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"

static uint32_t CrcTable[256];

static void
CrcInit(void)
{
	for (uint32_t n = 0; n < 256; n++)
	{
		uint32_t c = n;
		for (int k = 0; k < 8; k++)
			c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
		CrcTable[n] = c;
	}
}

static uint32_t
Crc(uint32_t crc, const uint8_t *buf, size_t len)
{
	crc = ~crc;
	for (size_t i = 0; i < len; i++)
		crc = CrcTable[(crc ^ buf[i]) & 0xFF] ^ (crc >> 8);
	return ~crc;
}

static void
Put32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24);
	p[1] = (uint8_t)(v >> 16);
	p[2] = (uint8_t)(v >> 8);
	p[3] = (uint8_t)v;
}

static int
WriteChunk(FILE *f, const char *type, const uint8_t *data, size_t len)
{
	uint8_t head[8];
	Put32(head, (uint32_t)len);
	memcpy(head + 4, type, 4);
	uint32_t crc = Crc(Crc(0, head + 4, 4), data, len);
	uint8_t tail[4];
	Put32(tail, crc);
	return fwrite(head, 1, 8, f) == 8 && (len == 0 || fwrite(data, 1, len, f) == len) &&
	       fwrite(tail, 1, 4, f) == 4 ? 0 : -1;
}

static int
WritePng(FILE *f, const uint8_t *rgb, int width, int height)
{
	CrcInit();
	static const uint8_t signature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
	if (fwrite(signature, 1, 8, f) != 8)
		return -1;

	uint8_t ihdr[13];
	Put32(ihdr, (uint32_t)width);
	Put32(ihdr + 4, (uint32_t)height);
	ihdr[8] = 8;	/* bit depth */
	ihdr[9] = 2;	/* color type: RGB */
	ihdr[10] = ihdr[11] = ihdr[12] = 0;
	if (WriteChunk(f, "IHDR", ihdr, sizeof ihdr))
		return -1;

	/* Raw scanlines: a filter byte (0 = none) then the row's pixels. */
	size_t rowLen = (size_t)width * 3 + 1;
	size_t rawLen = rowLen * (size_t)height;
	uint8_t *raw = malloc(rawLen);
	if (!raw)
		return -1;
	for (int y = 0; y < height; y++)
	{
		raw[y * rowLen] = 0;
		memcpy(raw + y * rowLen + 1, rgb + (size_t)y * width * 3, (size_t)width * 3);
	}

	/* zlib stream of stored blocks (max 65535 bytes each), then Adler-32. */
	size_t blocks = (rawLen + 65534) / 65535;
	size_t zLen = 2 + rawLen + blocks * 5 + 4;
	uint8_t *z = malloc(zLen);
	if (!z)
	{
		free(raw);
		return -1;
	}
	size_t o = 0;
	z[o++] = 0x78;
	z[o++] = 0x01;
	uint32_t a = 1, b = 0;
	for (size_t i = 0; i < rawLen; i += 65535)
	{
		size_t n = rawLen - i < 65535 ? rawLen - i : 65535;
		z[o++] = (i + n == rawLen) ? 1 : 0;	/* BFINAL on the last block */
		z[o++] = (uint8_t)n;
		z[o++] = (uint8_t)(n >> 8);
		z[o++] = (uint8_t)~n;
		z[o++] = (uint8_t)(~n >> 8);
		memcpy(z + o, raw + i, n);
		o += n;
		for (size_t k = 0; k < n; k++)
		{
			a = (a + raw[i + k]) % 65521;
			b = (b + a) % 65521;
		}
	}
	Put32(z + o, (b << 16) | a);
	o += 4;

	int err = WriteChunk(f, "IDAT", z, o) || WriteChunk(f, "IEND", NULL, 0);
	free(z);
	free(raw);
	return err ? -1 : 0;
}

static int
WritePpm(FILE *f, const uint8_t *rgb, int width, int height)
{
	size_t n = (size_t)width * height * 3;
	return fprintf(f, "P6\n%d %d\n255\n", width, height) > 0 && fwrite(rgb, 1, n, f) == n ? 0 : -1;
}

int
WriteImage(const char *path, const uint8_t *rgb, int width, int height)
{
	size_t len = strlen(path);
	int png = len >= 4 && strcmp(path + len - 4, ".png") == 0;
	int ppm = len >= 4 && strcmp(path + len - 4, ".ppm") == 0;
	if (!png && !ppm)
	{
		fprintf(stderr, "output must end in .png or .ppm: %s\n", path);
		return -1;
	}
	FILE *f = fopen(path, "wb");
	if (!f)
	{
		perror(path);
		return -1;
	}
	int err = png ? WritePng(f, rgb, width, height) : WritePpm(f, rgb, width, height);
	if (fclose(f) != 0)
		err = -1;
	if (err)
		fprintf(stderr, "failed to write %s\n", path);
	return err;
}
