/*
 * file sdl2_pixmap.c - the picture in memory and how it gets to the screen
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
#define FADE_STEP 16
#define MAX_RECTANGLES 512

/*
 * global variables
 */
XBImage *picture = NULL;
XBImage *screen = NULL;

/*
 * local variables
 */
static XBImage *background = NULL;
/* changed parts of the picture */
static BMRectangle changed[MAX_RECTANGLES];
static int numChanged = 0;
/* fading */
static XBFadeMode fadeMode;
static int fadeMax;				/* maximum y coordinate */
static int fadeStep;			/* step width between lines */

/*
 * set up picture and screen
 */
XBBool
InitPixmap (void)
{
	const CFGColor *cfgColor = GetColorConfig ();

	assert (cfgColor != NULL);
	picture = CreateImage (GetPixW (), GetPixH () + GetScoreH ());
	screen = CreateImage (picture->w, picture->h);
	background =
		ReadCchImage (imgPathMisc, imgFileTitle, COLOR_BLACK, cfgColor->titleFg,
					  cfgColor->titleBg);
	return NULL != background;
}								/* InitPixmap */

/*
 * repeat a tile over a rectangle, starting at tileX, tileY
 */
void
FillTiled (XBImage * dst, int x, int y, int w, int h, const XBImage * tile, int tileX, int tileY)
{
	const uint32_t *src;
	uint32_t *out;
	int x1 = MIN (x + w, dst->w);
	int y1 = MIN (y + h, dst->h);
	int i, sx, sy;

	x = MAX (x, 0);
	for (y = MAX (y, 0); y < y1; y++) {
		sx = (x - tileX) % tile->w;
		sy = (y - tileY) % tile->h;
		sx += (sx < 0) ? tile->w : 0;
		sy += (sy < 0) ? tile->h : 0;
		src = tile->pixel + sy * tile->w;
		out = dst->pixel + y * dst->w;
		for (i = x; i < x1; i++) {
			out[i] = src[sx];
			if (++sx == tile->w) {
				sx = 0;
			}
		}
	}
}								/* FillTiled */

/*
 * show the background in a part of the picture
 */
void
ClearRectangle (int x, int y, int w, int h)
{
	FillTiled (picture, x, y, w, h, background, 0, 0);
}								/* ClearRectangle */

/*
 * show the background everywhere
 */
void
GUI_ClearPixmap (void)
{
	ClearRectangle (0, 0, picture->w, picture->h);
}								/* GUI_ClearPixmap */

/*
 * remember a changed part of the picture
 */
static void
AddRectangle (int x, int y, int w, int h)
{
	BMRectangle *prev = changed + MAX (numChanged - 1, 0);

	if (numChanged > 0 && prev->y == y && prev->h == h && prev->x + prev->w == x) {
		prev->w += w;
		return;
	}
	if (MAX_RECTANGLES == numChanged) {
		/* too many, use the whole picture */
		x = y = numChanged = 0;
		w = picture->w;
		h = picture->h;
	}
	changed[numChanged].x = x;
	changed[numChanged].y = y;
	changed[numChanged].w = w;
	changed[numChanged].h = h;
	numChanged++;
}								/* AddRectangle */

void
GUI_AddMazeRectangle (int x, int y)
{
	AddRectangle (x * GetBlockWidth (), y * GetBlockHeight (), GetBlockWidth (), GetBlockHeight ());
}								/* GUI_AddMazeRectangle */

void
GUI_AddStatRectangle (int x, int y)
{
	int rowLed = (GetMaxPlayers () != 6) ? 2 : 1;

	AddRectangle (x * GetStatWidth (), MAZE_H * GetBlockHeight () + y * GetStatHeight (),
				  GetStatWidth (), (y != rowLed) ? GetStatHeight () : GetLedHeight ());
}								/* GUI_AddStatRectangle */

void
GUI_AddChatRectangle (int x, int y)
{
	int rows = (GetMaxPlayers () != 6) ? 2 : 1;

	AddRectangle (x * GetStatWidth (), (MAZE_H + rows) * GetBlockHeight (), GetStatWidth (),
				  rows * GetStatHeight () + GetBlockHeight () + 8);
}								/* GUI_AddChatRectangle */

void
GUI_AddTilesRectangle (int x, int y)
{
	/* these never had any height */
}								/* GUI_AddTilesRectangle */

/*
 * copy part of the picture to the screen
 */
static void
CopyToScreen (int x, int y, int w, int h)
{
	int x1 = MIN (x + w, picture->w);
	int y1 = MIN (y + h, picture->h);

	x = MAX (x, 0);
	for (y = MAX (y, 0); y < y1 && x < x1; y++) {
		memcpy (screen->pixel + y * screen->w + x, picture->pixel + y * picture->w + x,
				(x1 - x) * sizeof (uint32_t));
	}
}								/* CopyToScreen */

/*
 * show the picture, all of it or only what has changed
 */
void
GUI_FlushPixmap (XBBool onlyChanged)
{
	int i;

	if (!onlyChanged) {
		CopyToScreen (0, 0, picture->w, picture->h);
	}
	else {
		for (i = 0; i < numChanged; i++) {
			CopyToScreen (changed[i].x, changed[i].y, changed[i].w, changed[i].h);
		}
		numChanged = 0;
	}
	ShowScreen ();
}								/* GUI_FlushPixmap */

void
GUI_FlushScoreBoard (void)
{
	CopyToScreen (0, GetPixH (), GetPixW (), GetScoreH ());
	ShowScreen ();
}								/* GUI_FlushScoreBoard */

/*
 * start to fade in or out
 */
void
GUI_InitFade (XBFadeMode mode, int maxLines)
{
	assert (maxLines <= GetPixH () + GetScoreH ());
	fadeMode = mode;
	fadeMax = maxLines;
	fadeStep = FADE_STEP;
}								/* GUI_InitFade */

/*
 * next step of fading, XBFalse if there was nothing left to do
 */
XBBool
GUI_DoFade (void)
{
	int x, y;
	uint32_t color = (XBFM_WHITE_OUT == fadeMode) ? PIXEL_WHITE : PIXEL_BLACK;

	if (fadeStep <= 0) {
		return XBFalse;
	}
	for (y = (FADE_STEP == fadeStep) ? 0 : fadeStep; y < fadeMax;
		 y += (FADE_STEP == fadeStep) ? fadeStep : 2 * fadeStep) {
		if (XBFM_IN == fadeMode) {
			CopyToScreen (0, y, screen->w, 1);
		}
		else {
			for (x = 0; x < screen->w; x++) {
				screen->pixel[y * screen->w + x] = color;
			}
		}
	}
	ShowScreen ();
	fadeStep /= 2;
	return XBTrue;
}								/* GUI_DoFade */

/*
 * end of file sdl2_pixmap.c
 */
