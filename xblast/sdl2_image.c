/*
 * file sdl2_image.c - load images and colours
 *
 * XBlast Relit, after the X11 version by Oliver Vogel
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published
 * by the Free Software Foundation; either version 2; or (at your option)
 * any later version
 *
 * This program is distributed in the hope that it will be entertaining,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILTY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
 * Public License for more details.
 */
#include "xblast.h"
#include "sdl2_common.h"

/*
 * all colours are slightly lighter than in the files, black becomes #101010
 */
#define COLOR_BASE 0x1000

/*
 * create an empty image
 */
XBImage *
CreateImage (int w, int h)
{
	XBImage *image = malloc (sizeof (XBImage));

	assert (NULL != image);
	assert (w > 0 && h > 0);
	image->w = w;
	image->h = h;
	image->pixel = calloc ((size_t) w * h, sizeof (image->pixel[0]));
	assert (NULL != image->pixel);
	return image;
}								/* CreateImage */

/*
 * free image, if there is one
 */
void
DeleteImage (XBImage * image)
{
	if (NULL != image) {
		free (image->pixel);
		free (image);
	}
}								/* DeleteImage */

/*
 * convert rgb data as read from file, and free it
 */
static XBImage *
PpmToImage (unsigned char *ppm, int w, int h)
{
	XBImage *image = CreateImage (w, h);
	const unsigned char *src = ppm;
	uint32_t pixel;
	int i, j;

	for (i = 0; i < w * h; i++) {
		pixel = 0xFF;
		for (j = 0; j < 3; j++) {
			pixel = pixel << 8 | (((65535 - COLOR_BASE) * *src++) / 255 + COLOR_BASE) >> 8;
		}
		image->pixel[i] = pixel;
	}
	free (ppm);
	return image;
}								/* PpmToImage */

/*
 * load image with its own colours
 */
XBImage *
ReadRgbImage (const char *path, const char *filename)
{
	unsigned char *ppm;
	int w, h;

	if (NULL == (ppm = ReadPpmFile (path, filename, &w, &h))) {
		fprintf (stderr, "failed to load image %s\n", filename);
		return NULL;
	}
	return PpmToImage (ppm, w, h);
}								/* ReadRgbImage */

/*
 * load image with three replaceable colours
 */
XBImage *
ReadCchImage (const char *path, const char *filename, XBColor fg, XBColor bg, XBColor add)
{
	unsigned char *ppm;
	int w, h;

	if (NULL == (ppm = ReadPpmFile (path, filename, &w, &h))) {
		fprintf (stderr, "failed to load image %s\n", filename);
		return NULL;
	}
	CchToPpm (ppm, w, h, fg, bg, add);
	return PpmToImage (ppm, w, h);
}								/* ReadCchImage */

/*
 * load image with any number of replaceable colours
 */
XBImage *
ReadEpmImage (const char *path, const char *filename, int numColors, const XBColor * color)
{
	unsigned char *epm, *ppm;
	int w, h, depth;

	if (NULL == (epm = ReadEpmFile (path, filename, &w, &h, &depth))) {
		fprintf (stderr, "failed to load image %s\n", filename);
		return NULL;
	}
	ppm = malloc ((size_t) 3 * w * h);
	assert (NULL != ppm);
	EpmToPpm (epm, ppm, w, h, MIN (numColors, depth), color);
	free (epm);
	return PpmToImage (ppm, w, h);
}								/* ReadEpmImage */

/*
 * load the shape that belongs to a sprite
 */
XBBool
ReadImageMask (XBImage * image, const char *path, const char *filename)
{
	unsigned char *pbm;
	int w, h, x, y;

	if (NULL == (pbm = ReadPbmFile (path, filename, &w, &h))) {
		fprintf (stderr, "failed to load mask %s\n", filename);
		return XBFalse;
	}
	for (y = 0; y < image->h; y++) {
		for (x = 0; x < image->w; x++) {
			if (x >= w || y >= h || !(pbm[y * ((w + 7) / 8) + x / 8] & 1 << x % 8)) {
				image->pixel[y * image->w + x] &= ~PIXEL_OPAQUE;
			}
		}
	}
	free (pbm);
	return XBTrue;
}								/* ReadImageMask */

/*
 * load sprite with its own colours
 */
XBImage *
ReadRgbSprite (const char *path, const char *filename)
{
	XBImage *image = ReadRgbImage (path, filename);

	if (NULL != image && !ReadImageMask (image, path, filename)) {
		DeleteImage (image);
		image = NULL;
	}
	return image;
}								/* ReadRgbSprite */

/*
 * compare colour names, capital letters and spaces do not matter
 */
static XBBool
IsSameColorName (const char *a, const char *b)
{
	while (XBTrue) {
		while (isspace ((unsigned char)*a)) {
			a++;
		}
		while (isspace ((unsigned char)*b)) {
			b++;
		}
		if (tolower ((unsigned char)*a) != tolower ((unsigned char)*b)) {
			return XBFalse;
		}
		if (0 == *a) {
			return XBTrue;
		}
		a++;
		b++;
	}
}								/* IsSameColorName */

/*
 * convert colour name to value
 */
XBColor
GUI_ParseColor (const char *name)
{
	XBColor color = StringToColor (name);
	char line[128], entry[64];
	int r, g, b;
	FILE *fp;

	if (COLOR_INVALID != color || NULL == (fp = FileOpen ("x11", "rgb", "txt", "r"))) {
		return color;
	}
	while (COLOR_INVALID == color && NULL != fgets (line, sizeof (line), fp)) {
		if (4 == sscanf (line, "%d %d %d %63[^\n]", &r, &g, &b, entry)
			&& IsSameColorName (name, entry)) {
			color = SET_COLOR (r >> 3, g >> 3, b >> 3);
		}
	}
	fclose (fp);
	return color;
}								/* GUI_ParseColor */

/*
 * end of file sdl2_image.c
 */
