/*
 * file sdl2_tile.c - blocks of the maze and the score board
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
#define MAX_LEDS 5
#define MAX_PLACES (MAZE_W * (MAZE_H + 4))

/*
 * Blocks are collected here and drawn all at once: first the empty places, then
 * by type of block, then the explosions.
 */
typedef struct
{
	int num;
	BMPosition place[MAX_PLACES];
} XBPlaceList;

/*
 * local variables
 */
static XBImage *imgBlock[MAX_TILE];
static XBImage *imgExplosion[MAX_EXPLOSION];
static XBImage *imgLed[MAX_LEDS];
static XBImage *imgScore[MAX_SCORE_TILES];

static XBPlaceList listVoid;
static XBPlaceList listBlock[MAX_TILE];
static XBPlaceList listExplosion[MAX_EXPLOSION];

/*
 * load score board
 */
XBBool
InitTiles (void)
{
	const CFGColor *cfgColor = GetColorConfig ();
	const XBColor ledColor[MAX_LEDS] = {
		cfgColor->statusLed, cfgColor->statusLed, COLOR_RED, COLOR_ORANGE, COLOR_BLUE
	};
	int i;

	for (i = 0; i < MAX_LEDS; i++) {
		imgLed[i] =
			ReadCchImage (imgPathScore, imgFileScoreLed[i > 0], COLOR_BLACK, cfgColor->statusFg,
						  ledColor[i]);
		if (NULL == imgLed[i]) {
			return XBFalse;
		}
	}
	for (i = 0; i < SBDead; i++) {
		imgScore[i] =
			ReadCchImage (imgPathScore, imgFileScoreTile[i], COLOR_BLACK, cfgColor->statusFg,
						  cfgColor->statusBg);
		if (NULL == imgScore[i]) {
			return XBFalse;
		}
	}
	return XBTrue;
}								/* InitTiles */

/*
 * remember where to draw something
 */
static void
AddPlace (XBPlaceList * list, int x, int y)
{
	assert (x >= 0 && x < MAZE_W);
	assert (y >= 0);
	if (list->num < MAX_PLACES) {
		list->place[list->num].x = x;
		list->place[list->num].y = y;
		list->num++;
	}
}								/* AddPlace */

void
GUI_DrawBlock (int x, int y, int block)
{
	assert (block >= -1);
	assert (block < MAX_TILE);
	AddPlace (block >= 0 ? listBlock + block : &listVoid, x, y);
}								/* GUI_DrawBlock */

void
GUI_DrawExplosion (int x, int y, int block)
{
	assert (block >= 0);
	assert (block < MAX_EXPLOSION);
	AddPlace (listExplosion + block, x, y);
}								/* GUI_DrawExplosion */

/*
 * draw one kind of block
 */
static void
DrawPlaces (XBPlaceList * list, const XBImage * image)
{
	int i, x, y;

	for (i = 0; i < list->num && NULL != image; i++) {
		x = list->place[i].x * GetBlockWidth ();
		y = list->place[i].y * GetBlockHeight ();
		FillTiled (picture, x, y, GetBlockWidth (), GetBlockHeight (), image, 0, 0);
	}
	list->num = 0;
}								/* DrawPlaces */

/*
 * draw everything collected so far
 */
void
GUI_FlushBlocks (void)
{
	int i;

	for (i = 0; i < listVoid.num; i++) {
		ClearRectangle (listVoid.place[i].x * GetBlockWidth (),
						listVoid.place[i].y * GetBlockHeight (), GetBlockWidth (),
						GetBlockHeight ());
	}
	listVoid.num = 0;
	for (i = 0; i < MAX_TILE; i++) {
		DrawPlaces (listBlock + i, imgBlock[i]);
	}
	for (i = 0; i < MAX_EXPLOSION; i++) {
		/* keep them until their images are there */
		if (NULL != imgExplosion[i]) {
			DrawPlaces (listExplosion + i, imgExplosion[i]);
		}
	}
}								/* GUI_FlushBlocks */

/*
 * load blocks
 */
void
GUI_LoadBlockRgb (int id, const char *name)
{
	assert (id >= 0);
	assert (id < MAX_TILE);
	assert (NULL == imgBlock[id]);
	if (NULL == (imgBlock[id] = ReadRgbImage (imgPathBlock, name))) {
		imgBlock[id] = ReadRgbImage (imgPathBlock, "unknown-file");
	}
}								/* GUI_LoadBlockRgb */

void
GUI_LoadBlockCch (int id, const char *name, XBColor fg, XBColor bg, XBColor add)
{
	assert (id >= 0);
	assert (id < MAX_TILE);
	assert (NULL == imgBlock[id]);
	if (NULL == (imgBlock[id] = ReadCchImage (imgPathBlock, name, fg, bg, add))) {
		imgBlock[id] = ReadCchImage (imgPathBlock, "unknown-file", fg, bg, add);
	}
}								/* GUI_LoadBlockCch */

/*
 * prepare explosions on the floor of the level
 */
void
GUI_InitExplosionBlocks (void)
{
	int i;

	for (i = 0; i < MAX_EXPLOSION; i++) {
		DeleteImage (imgExplosion[i]);
		imgExplosion[i] = CreateImage (GetBlockWidth (), GetBlockHeight ());
		if (NULL != imgBlock[0]) {
			FillTiled (imgExplosion[i], 0, 0, GetBlockWidth (), GetBlockHeight (), imgBlock[0], 0,
					   0);
		}
		CopyExplosion (imgExplosion[i], i);
	}
}								/* GUI_InitExplosionBlocks */

void
GUI_FreeBlock (int block)
{
	assert (block >= 0);
	assert (block < MAX_TILE);
	DeleteImage (imgBlock[block]);
	imgBlock[block] = NULL;
}								/* GUI_FreeBlock */

void
GUI_FreeExplosionBlocks (void)
{
	int i;

	for (i = 0; i < MAX_EXPLOSION; i++) {
		DeleteImage (imgExplosion[i]);
		imgExplosion[i] = NULL;
	}
}								/* GUI_FreeExplosionBlocks */

/*
 * load the heads of a player for the score board
 */
void
GUI_LoadPlayerScoreTiles (int player, const CFGPlayerGraphics * config)
{
	static const int firstTile[] = { SBDead, SBSick, SBPlayer, SBAbort, SBSickAbort };
	const CFGColor *cfgColor = GetColorConfig ();
	const XBColor scoreColors[NUM_PLAYER_COLORS] = {
		config->helmet, config->face, config->handsFeet, config->armsLegs,
		cfgColor->statusFg, cfgColor->statusBg, COLOR_WHITE
	};
	int i;

	assert (player < MAX_PLAYER);
	for (i = 0; i < 5; i++) {
		DeleteImage (imgScore[firstTile[i] + player]);
		imgScore[firstTile[i] + player] =
			ReadEpmImage (imgPathScore, imgFileScorePlayer[i], NUM_PLAYER_COLORS, scoreColors);
	}
}								/* GUI_LoadPlayerScoreTiles */

void
GUI_DrawScoreBlock (int x, int y, int block)
{
	assert (block < MAX_SCORE_TILES);
	assert (NULL != imgScore[block]);
	FillTiled (picture, x * GetStatWidth (), MAZE_H * GetBlockHeight () + y * GetStatHeight (),
			   GetStatWidth (), GetStatHeight (), imgScore[block], 0, 0);
}								/* GUI_DrawScoreBlock */

void
GUI_DrawTimeLed (int x, int block)
{
	int rows = (GetMaxPlayers () != 6) ? 2 : 1;

	assert (block < MAX_LEDS);
	FillTiled (picture, x * GetLedWidth (), MAZE_H * GetBlockHeight () + rows * GetStatHeight (),
			   GetLedWidth (), GetLedHeight (), imgLed[block], 0, 0);
}								/* GUI_DrawTimeLed */

/*
 * end of file sdl2_tile.c
 */
