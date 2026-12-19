/*
 * file sdl2_text.c - letters, boxes and the big X of the intro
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
 * local constants
 */
#define NUM_FONTS   3
#define MAX_LETTER  256
#define MAX_POINTS  64

/*
 * local types
 */

/* a letter, the position is given relative to the start of the base line */
typedef struct
{
	int advance;				/* distance to the next letter */
	int left, top;
	int w, h;
	uint32_t *row;				/* one bit per pixel, the highest one is left */
} XBLetter;

typedef struct
{
	int ascent, descent;		/* of the highest and the lowest letter */
	XBLetter letter[MAX_LETTER];
} XBFont;

/*
 * local variables
 */
static const char *fontName[NUM_FONTS] = { "helvB24", "helvB18", "helvB14" };
static XBFont font[NUM_FONTS];
static XBImage *imgDark;
static XBImage *imgLight;

/*
 * Load a font in the Glyph Bitmap Distribution Format (BDF), as used by X11.
 * Letters without an image in the font look like number 0.
 */
static XBBool
LoadFont (XBFont * result, const char *name)
{
	char line[256];
	int code = -1, advance = 0, w = 0, h = 0, left = 0, bottom = 0;
	int i, y, bits;
	XBLetter *letter;
	XBBool found[MAX_LETTER] = { XBFalse };
	FILE *fp;

	if (NULL == (fp = FileOpen ("x11", name, "bdf", "r"))) {
		return XBFalse;
	}
	while (NULL != fgets (line, sizeof (line), fp)) {
		if (1 == sscanf (line, "ENCODING %d", &code)) {
			continue;
		}
		if (1 == sscanf (line, "DWIDTH %d", &advance)) {
			continue;
		}
		if (4 == sscanf (line, "BBX %d %d %d %d", &w, &h, &left, &bottom)) {
			continue;
		}
		if (0 != strncmp (line, "BITMAP", 6) || code < 0 || code >= MAX_LETTER || w < 0 || w > 32
			|| h < 0 || h > 256) {
			continue;
		}
		letter = result->letter + code;
		letter->advance = advance;
		letter->left = left;
		letter->top = -(h + bottom);
		letter->w = w;
		letter->h = h;
		letter->row = calloc (h + 1, sizeof (uint32_t));
		assert (NULL != letter->row);
		found[code] = XBTrue;
		for (y = 0; y < h && NULL != fgets (line, sizeof (line), fp); y++) {
			bits = 4 * strspn (line, "0123456789abcdefABCDEF");
			letter->row[y] = bits > 0 ? strtoul (line, NULL, 16) << (32 - bits) : 0;
		}
		result->ascent = MAX (result->ascent, h + bottom);
		result->descent = MAX (result->descent, -bottom);
	}
	fclose (fp);
	for (i = 1; i < MAX_LETTER; i++) {
		if (!found[i]) {
			result->letter[i] = result->letter[0];
		}
	}
	return result->ascent > 0;
}								/* LoadFont */

/*
 * load fonts and the patterns used to draw text
 */
XBBool
InitFonts (void)
{
	const CFGColor *cfgColor = GetColorConfig ();
	int i;

	assert (cfgColor != NULL);
	imgDark =
		ReadCchImage (imgPathMisc, imgFileTextBg, COLOR_BLACK, cfgColor->darkText1,
					  cfgColor->darkText2);
	imgLight =
		ReadCchImage (imgPathMisc, imgFileTextFg, COLOR_BLACK, cfgColor->lightText1,
					  cfgColor->lightText2);
	if (NULL == imgDark || NULL == imgLight) {
		return XBFalse;
	}
	/* same order as FF_Large, FF_Medium, FF_Small */
	for (i = 0; i < NUM_FONTS; i++) {
		if (!LoadFont (font + i, fontName[i])) {
			fprintf (stderr, "failed to load font %s\n", fontName[i]);
			return XBFalse;
		}
	}
	return XBTrue;
}								/* InitFonts */

/*
 * length of a text in pixels
 */
static int
TextWidth (const XBFont * f, const char *text, int len)
{
	int i, width = 0;

	for (i = 0; i < len; i++) {
		width += f->letter[(unsigned char)text[i]].advance;
	}
	return width;
}								/* TextWidth */

/*
 * draw text inside of a rectangle, y is the base line
 */
static void
DrawString (const XBFont * f, const char *text, int len, int x, int y, const XBImage * tile,
			int tileY, const BMRectangle * clip)
{
	const XBLetter *letter;
	uint32_t row;
	int i, px, py, dy;
	int x0 = MAX (clip->x, 0);
	int y0 = MAX (clip->y, 0);
	int x1 = MIN (clip->x + clip->w, picture->w);
	int y1 = MIN (clip->y + clip->h, picture->h);

	for (i = 0; i < len; i++) {
		letter = f->letter + (unsigned char)text[i];
		for (dy = 0; dy < letter->h; dy++) {
			py = y + letter->top + dy;
			if (py < y0 || py >= y1) {
				continue;
			}
			px = x + letter->left;
			for (row = letter->row[dy]; 0 != row; row <<= 1, px++) {
				if ((row & 0x80000000u) && px >= x0 && px < x1) {
					FillTiled (picture, px, py, 1, 1, tile, 0, tileY);
				}
			}
		}
		x += letter->advance;
	}
}								/* DrawString */

/*
 * draw an outline, half of the line is inside of the rectangle
 */
static void
DrawFrame (const BMRectangle * rect, int lw, const XBImage * tile, int tileY)
{
	int x = rect->x - lw / 2;
	int y = rect->y - lw / 2;
	int w = rect->w + lw;
	int h = rect->h + lw;

	FillTiled (picture, x, y, w, lw, tile, 0, tileY);
	FillTiled (picture, x, y + h - lw, w, lw, tile, 0, tileY);
	FillTiled (picture, x, y, lw, h, tile, 0, tileY);
	FillTiled (picture, x + w - lw, y, lw, h, tile, 0, tileY);
}								/* DrawFrame */

/*
 * draw simple textbox (in game)
 */
void
GUI_DrawSimpleTextbox (const char *text, unsigned flags, const BMRectangle * rect)
{
	const XBFont *f = font + (FM_Size & flags);
	const XBImage *fg = (flags & FM_Color) ? imgLight : imgDark;
	const XBImage *bg = (flags & FM_Color) ? imgDark : imgLight;
	int tileY = rect->y + (rect->h - GetBlockHeight ()) / 2;
	int len;

	if (flags & FM_Boxed) {
		FillTiled (picture, rect->x, rect->y, rect->w, rect->h, bg, 0, tileY);
		DrawFrame (rect, GetBaseX () / 4, fg, tileY);
	}
	if (NULL != text) {
		len = strlen (text);
		DrawString (f, text, len, rect->x + (rect->w - TextWidth (f, text, len)) / 2,
					rect->y + (f->ascent - f->descent + rect->h) / 2, fg, tileY, rect);
	}
}								/* GUI_DrawSimpleTextbox */

/*
 * draw text at the left, in the middle or at the right, cut off what does not
 * fit, and return where it ends
 */
static int
DrawAlignedText (const XBFont * f, const char *text, int len, unsigned flags, int y,
				 const BMRectangle * rect, const XBImage * fg, const XBImage * bg, int tileY)
{
	int x, dx, dy, step;
	int width = TextWidth (f, text, len);

	while (len > 0 && width > rect->w - 2 * GetBaseX ()) {
		len--;
		width = TextWidth (f, text, len);
	}
	switch (flags & FM_Align) {
	case FF_Left:
		x = rect->x + GetBaseX ();
		break;
	case FF_Right:
		x = rect->x + rect->w - width - GetBaseX ();
		break;
	default:
		x = rect->x + (rect->w - width) / 2;
		break;
	}
	if (flags & FM_Outlined) {
		step = (FF_Small == (flags & FM_Size)) ? 1 : GetBaseX () / 4;
		for (dx = -step; dx <= step; dx += step) {
			for (dy = -step; dy <= step; dy += step) {
				if (dx || dy) {
					DrawString (f, text, len, x + dx, y + dy, bg, tileY, rect);
				}
			}
		}
	}
	DrawString (f, text, len, x, y, fg, tileY, rect);
	return x + width - 1;
}								/* DrawAlignedText */

/*
 * draw textbox with all options (menus and intro)
 */
void
GUI_DrawTextbox (const char *text, unsigned flags, const BMRectangle * rect)
{
	const XBFont *f = font + (FM_Size & flags);
	const XBImage *fg = (flags & FM_Color) ? imgLight : imgDark;
	const XBImage *bg = (flags & FM_Color) ? imgDark : imgLight;
	int tileY = rect->y + (rect->h - GetBlockHeight ()) / 2;
	int i, y, len, right, lineHeight, lineWidth;

	if (flags & FM_Boxed) {
		/* a transparent box only has every other line */
		for (y = 0; y < rect->h; y += (flags & FM_Transparent) ? 2 : 1) {
			FillTiled (picture, rect->x, rect->y + y, rect->w, 1, bg, 0, tileY);
		}
		/* titles of the level info are dark on light and have a wider frame */
		lineWidth = (FF_Black | FF_Medium) == (flags & (FM_Color | FM_Size)) ? 3 : GetBaseX () / 4;
		DrawFrame (rect, lineWidth, fg, tileY);
	}
	if (NULL == text) {
		return;
	}
	len = strlen (text);
	y = rect->y + (f->ascent - f->descent + rect->h) / 2;
	if (flags & FF_Vertical) {
		lineHeight = f->ascent + f->descent;
		for (i = 0; i < len; i++) {
			(void)DrawAlignedText (f, text + i, 1, flags, y + (2 * i - len + 1) * lineHeight / 2,
								   rect, fg, bg, tileY);
		}
	}
	else {
		right = DrawAlignedText (f, text, len, flags, y, rect, fg, bg, tileY);
		/* cursor for string editors */
		if ((flags & FF_Cursor) && right + 1 < rect->x + rect->w) {
			FillTiled (picture, right + 1, rect->y + 2, GetBaseX () / 4, rect->h - 5, fg, 0, tileY);
		}
	}
}								/* GUI_DrawTextbox */

/*
 * compare positions on a line
 */
static int
CompareDouble (const void *a, const void *b)
{
	double d = *(const double *)a - *(const double *)b;

	return (d > 0) - (d < 0);
}								/* CompareDouble */

/*
 * fill a polygon
 */
static void
FillPolygon (const BMPoint * p, int num, const XBImage * tile)
{
	double cross[MAX_POINTS];
	double yMin = p[0].y, yMax = p[0].y;
	int i, n, y, x0, x1;

	for (i = 1; i < num; i++) {
		yMin = MIN (yMin, p[i].y);
		yMax = MAX (yMax, p[i].y);
	}
	for (y = (int)ceil (yMin); y <= yMax; y++) {
		n = 0;
		for (i = 0; i < num; i++) {
			const BMPoint *a = p + i;
			const BMPoint *b = p + (i + 1) % num;
			if ((a->y <= y) != (b->y <= y)) {
				cross[n++] = a->x + (b->x - a->x) * (y - a->y) / (b->y - a->y);
			}
		}
		qsort (cross, n, sizeof (double), CompareDouble);
		for (i = 0; i + 1 < n; i += 2) {
			x0 = (int)ceil (cross[i]);
			x1 = (int)ceil (cross[i + 1]);
			FillTiled (picture, x0, y, x1 - x0, 1, tile, 0, 0);
		}
	}
}								/* FillPolygon */

/*
 * draw a filled polygon with an outline
 */
void
GUI_DrawPolygon (int x, int y, int w, int h, int lw, const BMPoint * points, int npoints,
				 XBBool black_white)
{
	BMPoint p[MAX_POINTS], normal[MAX_POINTS], quad[4], corner[4];
	const XBImage *fg = black_white ? imgLight : imgDark;
	const XBImage *bg = black_white ? imgDark : imgLight;
	double length, scale, side;
	int i, j;

	assert (npoints > 0 && npoints <= MAX_POINTS);
	for (i = 0; i < npoints; i++) {
		p[i].x = (int)(x + w * points[i].x);
		p[i].y = (int)(y + h * points[i].y);
	}
	FillPolygon (p, npoints, bg);
	/* half of the line width, at right angles to each side */
	for (i = 0; i < npoints; i++) {
		j = (i + 1) % npoints;
		length = hypot (p[j].x - p[i].x, p[j].y - p[i].y);
		length = MAX (length, 1.0);
		normal[i].x = -(p[j].y - p[i].y) / length * MAX (lw, 1) / 2;
		normal[i].y = (p[j].x - p[i].x) / length * MAX (lw, 1) / 2;
	}
	for (i = 0; i < npoints; i++) {
		/* the side itself */
		j = (i + 1) % npoints;
		quad[0].x = p[i].x + normal[i].x;
		quad[0].y = p[i].y + normal[i].y;
		quad[1].x = p[j].x + normal[i].x;
		quad[1].y = p[j].y + normal[i].y;
		quad[2].x = p[j].x - normal[i].x;
		quad[2].y = p[j].y - normal[i].y;
		quad[3].x = p[i].x - normal[i].x;
		quad[3].y = p[i].y - normal[i].y;
		FillPolygon (quad, 4, fg);
		/* a pointed corner between this side and the next one */
		side = normal[i].x * normal[j].y - normal[i].y * normal[j].x;
		side = side > 0 ? -1 : 1;
		scale = normal[i].x * normal[j].x + normal[i].y * normal[j].y;
		scale = 1 + scale / (normal[i].x * normal[i].x + normal[i].y * normal[i].y + 1e-9);
		if (scale > 0.1) {
			corner[0] = p[j];
			corner[1].x = p[j].x + side * normal[i].x;
			corner[1].y = p[j].y + side * normal[i].y;
			corner[2].x = p[j].x + side * (normal[i].x + normal[j].x) / scale;
			corner[2].y = p[j].y + side * (normal[i].y + normal[j].y) / scale;
			corner[3].x = p[j].x + side * normal[j].x;
			corner[3].y = p[j].y + side * normal[j].y;
			FillPolygon (corner, 4, fg);
		}
	}
}								/* GUI_DrawPolygon */

/*
 * end of file sdl2_text.c
 */
