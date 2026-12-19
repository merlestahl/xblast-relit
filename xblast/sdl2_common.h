/*
 * file sdl2_common.h - shared by all parts of the SDL2 front end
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
#ifndef XBLAST_SDL2_COMMON_H
#define XBLAST_SDL2_COMMON_H

#include <SDL.h>
#include "geom.h"
#include "gui_config.h"
#include "posix_socket.h"

/*
 * An image in memory, 0xAARRGGBB per pixel. Only sprites use AA: it is 0xFF for
 * pixels that belong to the sprite and 0 for all others.
 */
typedef struct
{
	int w, h;
	uint32_t *pixel;
} XBImage;

#define PIXEL_OPAQUE 0xFF000000u
#define PIXEL_BLACK  0xFF000000u
#define PIXEL_WHITE  0xFFFFFFFFu

/* sdl2_init.c */
extern void ShowScreen (void);
extern void ToggleFullscreen (void);
extern void WindowToPicture (int *x, int *y);
extern void QuitGame (void);

/* sdl2_image.c */
extern XBImage *CreateImage (int w, int h);
extern void DeleteImage (XBImage * image);
extern XBImage *ReadRgbImage (const char *path, const char *filename);
extern XBImage *ReadCchImage (const char *path, const char *filename, XBColor fg, XBColor bg,
							  XBColor add);
extern XBImage *ReadEpmImage (const char *path, const char *filename, int numColors,
							  const XBColor * color);
extern XBBool ReadImageMask (XBImage * image, const char *path, const char *filename);
extern XBImage *ReadRgbSprite (const char *path, const char *filename);

/* sdl2_pixmap.c */
extern XBImage *picture;		/* the game draws here ... */
extern XBImage *screen;			/* ... and copies finished parts here */
extern XBBool InitPixmap (void);
extern void FillTiled (XBImage * dst, int x, int y, int w, int h, const XBImage * tile, int tileX,
					   int tileY);
extern void ClearRectangle (int x, int y, int w, int h);

/* sdl2_sprite.c */
extern XBBool InitSprites (void);
extern void CopyExplosion (XBImage * dst, int i);

/* sdl2_tile.c */
extern XBBool InitTiles (void);

/* sdl2_text.c */
extern XBBool InitFonts (void);

/* sdl2_event.c */
extern XBBool InitEvent (void);
extern void FinishEvent (void);

/* sdl2_keyname.c */
extern SDL_Keycode NameToKey (const char *name);
extern const char *KeyToName (SDL_Keycode key);

/* sdl2_gamepad.c */
extern void HandleGamepadEvent (const SDL_Event * event, XBKeyboardMode mode);

#endif
/*
 * end of file sdl2_common.h
 */
