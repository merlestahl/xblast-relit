/*
 * file sdl2_sprite.c - players, bombs, explosions and icons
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
 * local variables
 */
static XBImage *imgBomb[MAX_BOMBS][MAX_BOMB_ANIME];
static XBImage *imgExplosion[MAX_EXPLOSION];
static XBImage *imgPlayer[MAX_PLAYER][MAX_ANIME_EPM];
static XBImage *imgAnyPlayer[MAX_ANIME_PPM];
static XBImage *imgIcon[MAX_ICON_SPRITES];

static CFGPlayerGraphics gfxPlayer[MAX_PLAYER];

static const XBColor colorIcon[MAX_ICON_SPRITES] = {
	COLOR_SPRING_GREEN, COLOR_SPRING_GREEN, COLOR_SPRING_GREEN, COLOR_SPRING_GREEN,
	COLOR_SPRING_GREEN, COLOR_SPRING_GREEN,
	COLOR_SPRING_GREEN, COLOR_SPRING_GREEN, COLOR_RED, COLOR_SPRING_GREEN,
	COLOR_GRAY_75, COLOR_RED, COLOR_GREEN, COLOR_BLUE,
};

/*
 * load an icon
 */
static void
LoadIcon (int index, XBColor color)
{
	DeleteImage (imgIcon[index]);
	imgIcon[index] =
		ReadCchImage (imgPathMisc, imgFileIcon[index], COLOR_BLACK, color, COLOR_LIGHT_GOLDENROD);
	if (NULL != imgIcon[index]) {
		(void)ReadImageMask (imgIcon[index], imgPathMisc, imgFileIcon[index]);
	}
}								/* LoadIcon */

/*
 * load everything that does not depend on the players
 */
XBBool
InitSprites (void)
{
	int i, j;

	for (i = 0; i < MAX_BOMBS; i++) {
		for (j = 0; j < MAX_BOMB_ANIME; j++) {
			if (NULL == (imgBomb[i][j] = ReadRgbSprite (imgPathExpl, imgFileBomb[i][j]))) {
				return XBFalse;
			}
		}
	}
	for (i = 0; i < MAX_EXPLOSION; i++) {
		if (NULL == (imgExplosion[i] = ReadRgbSprite (imgPathExpl, imgFileExpl[i]))) {
			return XBFalse;
		}
	}
	for (i = 0; i < MAX_ANIME_PPM; i++) {
		if (NULL == (imgAnyPlayer[i] = ReadRgbSprite (imgPathSprite, imgFileSpritePpm[i]))) {
			return XBFalse;
		}
	}
	for (i = 0; i < MAX_ICON_SPRITES; i++) {
		LoadIcon (i, colorIcon[i]);
	}
	for (i = 0; i < MAX_PLAYER; i++) {
		gfxPlayer[i].shape = ATOM_INVALID;
		gfxPlayer[i].helmet = COLOR_INVALID;
		gfxPlayer[i].face = COLOR_INVALID;
		gfxPlayer[i].body = COLOR_INVALID;
		gfxPlayer[i].handsFeet = COLOR_INVALID;
		gfxPlayer[i].armsLegs = COLOR_INVALID;
		gfxPlayer[i].white = COLOR_INVALID;
	}
	return XBTrue;
}								/* InitSprites */

/*
 * load a single player sprite animation
 */
XBBool
GUI_LoadPlayerSprite (int player, int anime, const CFGPlayerGraphics * config)
{
	XBImage **image;
	const char *name;
	int i;

	assert (player < MAX_PLAYER);
	assert (anime < MAX_ANIME_EPM);
	assert (config != NULL);
	/* other colours or shape, forget all old sprites */
	if (!ComparePlayerGraphics (config, gfxPlayer + player)) {
		for (i = 0; i < MAX_ANIME_EPM; i++) {
			DeleteImage (imgPlayer[player][i]);
			imgPlayer[player][i] = NULL;
		}
		gfxPlayer[player] = *config;
	}
	image = &imgPlayer[player][anime];
	if (NULL == *image && ATOM_INVALID != config->shape) {
		name = ImgFileSpriteEpm (config->shape, anime);
		*image = ReadEpmImage (imgPathSprite, name, NUM_PLAYER_COLORS, &config->helmet);
		if (NULL == *image || !ReadImageMask (*image, imgPathSprite, name)) {
			return XBFalse;
		}
	}
	return XBTrue;
}								/* GUI_LoadPlayerSprite */

/*
 * change the colour of an icon
 */
void
GUI_LoadIconSprite (int index, XBColor color)
{
	assert (index >= 0);
	assert (index < MAX_COLOR_SPRITES);
	LoadIcon (index, color);
}								/* GUI_LoadIconSprite */

/*
 * draw a sprite, or only its shape in white
 */
static void
DrawSprite (XBImage * dst, const BMRectangle * rect, const XBImage * image, XBBool masked)
{
	int x0 = MAX (0, -rect->x);
	int x1 = MIN (MIN (rect->w, image->w), dst->w - rect->x);
	int y1 = MIN (MIN (rect->h, image->h), dst->h - rect->y);
	int x, y;
	const uint32_t *src;
	uint32_t *out;

	for (y = MAX (0, -rect->y); y < y1; y++) {
		src = image->pixel + y * image->w;
		out = dst->pixel + (rect->y + y) * dst->w + rect->x;
		for (x = x0; x < x1; x++) {
			if (src[x] & PIXEL_OPAQUE) {
				out[x] = masked ? PIXEL_WHITE : src[x];
			}
		}
	}
}								/* DrawSprite */

/*
 * put an explosion on a tile
 */
void
CopyExplosion (XBImage * dst, int i)
{
	const BMRectangle rect = { 0, 0, dst->w, dst->h };

	DrawSprite (dst, &rect, imgExplosion[i], XBFalse);
}								/* CopyExplosion */

void
GUI_DrawExplosionSprite (int x, int y, int block)
{
	const BMRectangle rect = {
		x * GetBlockWidth (), y * GetBlockHeight (), GetBlockWidth (), GetBlockHeight ()
	};

	assert (block < MAX_EXPLOSION);
	DrawSprite (picture, &rect, imgExplosion[block], XBFalse);
}								/* GUI_DrawExplosionSprite */

void
GUI_DrawBombSprite (const Sprite * ptr)
{
	assert (SpriteAnime (ptr) < MAX_BOMB_ANIME);
	assert (SpriteBomb (ptr) < MAX_BOMBS);
	DrawSprite (picture, SpriteRectangle (ptr), imgBomb[SpriteBomb (ptr)][SpriteAnime (ptr)],
				SpriteIsMasked (ptr));
}								/* GUI_DrawBombSprite */

void
GUI_DrawPlayerSprite (const Sprite * ptr)
{
	const XBImage *image;
	int anime = SpriteAnime (ptr);

	assert (anime < MAX_ANIME);
	assert (SpritePlayer (ptr) < MAX_PLAYER);
	if (anime >= MAX_ANIME_EPM) {
		image = imgAnyPlayer[anime - MAX_ANIME_EPM];
	}
	else {
		image = imgPlayer[SpritePlayer (ptr)][anime];
	}
	assert (NULL != image);
	DrawSprite (picture, SpriteRectangle (ptr), image, SpriteIsMasked (ptr));
}								/* GUI_DrawPlayerSprite */

void
GUI_DrawIconSprite (const Sprite * ptr)
{
	assert (SpriteAnime (ptr) < MAX_ICON_SPRITES);
	if (!SpriteIsMasked (ptr) && NULL != imgIcon[SpriteAnime (ptr)]) {
		DrawSprite (picture, SpriteRectangle (ptr), imgIcon[SpriteAnime (ptr)], XBFalse);
	}
}								/* GUI_DrawIconSprite */

void
GUI_DrawTextSprite (const Sprite * ptr)
{
	GUI_DrawTextbox (SpriteText (ptr), SpriteAnime (ptr), SpriteRectangle (ptr));
}								/* GUI_DrawTextSprite */

/*
 * end of file sdl2_sprite.c
 */
