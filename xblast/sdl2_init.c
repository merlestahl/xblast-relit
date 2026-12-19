/*
 * file sdl2_init.c - the window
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
#define TITLE_BAR_HEIGHT 40		/* a guess, only to choose the size of the window */
#define POINTER_H        16
#define ERROR_MSEC       5000	/* do not show older messages in the menu */

/*
 * local variables
 */
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *texture = NULL;	/* copy of the screen */
static SDL_Texture *enlarged = NULL;	/* the same, every pixel is several pixels wide */
static int enlargedBy = 0;
static XBQuitFunction quitFunc = NULL;
static char errorMessage[128];		/* not yet shown in a menu */
static Uint32 errorTime = 0;

/* mouse pointer, the small space ship of the X11 version (XC_trek) */
static const char *pointerShape[POINTER_H] = {
	"...oXo...",
	"...ooo...",
	"..oXXXo..",
	".oXXXXXo.",
	"oXXXXXXXo",
	"oXXXoXXXo",
	"oXXXXXXXo",
	".oXXXXXo.",
	"..oXXXo..",
	".o.oXo.o.",
	"oXoXXXoXo",
	"oXXoXoXXo",
	"oXooXooXo",
	"oXo.o.oXo",
	"oXo.o.oXo",
	"oXo...oXo",
};

/*
 * Where the picture is in the window: as large as possible, in the middle, with
 * the right proportions.
 */
static void
GetPicturePlace (SDL_Rect * rect)
{
	int w, h;

	SDL_GetRendererOutputSize (renderer, &w, &h);
	if (w * screen->h > h * screen->w) {
		rect->h = h;
		rect->w = h * screen->w / screen->h;
	}
	else {
		rect->w = w;
		rect->h = w * screen->h / screen->w;
	}
	rect->w = MAX (rect->w, 1);
	rect->h = MAX (rect->h, 1);
	rect->x = (w - rect->w) / 2;
	rect->y = (h - rect->h) / 2;
}								/* GetPicturePlace */

/*
 * Show the screen in the window.
 *
 * Enlarged pixels should look sharp but all have the same size. So first every
 * pixel becomes a square of whole pixels, larger than needed, and this is then
 * scaled down smoothly.
 */
void
ShowScreen (void)
{
	SDL_Rect place;
	SDL_Texture *source = texture;
	int factor;

	if (NULL == renderer) {
		return;
	}
	GetPicturePlace (&place);
	SDL_UpdateTexture (texture, NULL, screen->pixel, screen->w * sizeof (uint32_t));
	if (place.w % screen->w == 0 && place.h % screen->h == 0) {
		/* every pixel fits exactly */
		SDL_SetTextureScaleMode (texture, SDL_ScaleModeNearest);
	}
	else {
		SDL_SetTextureScaleMode (texture, SDL_ScaleModeLinear);
		factor = place.w / screen->w + 1;
		if (factor > 1 && factor != enlargedBy) {
			if (NULL != enlarged) {
				SDL_DestroyTexture (enlarged);
			}
			enlarged =
				SDL_CreateTexture (renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET,
								   factor * screen->w, factor * screen->h);
			if (NULL != enlarged) {
				SDL_SetTextureScaleMode (enlarged, SDL_ScaleModeLinear);
			}
			enlargedBy = factor;
		}
		if (factor > 1 && NULL != enlarged && 0 == SDL_SetRenderTarget (renderer, enlarged)) {
			SDL_SetTextureScaleMode (texture, SDL_ScaleModeNearest);
			SDL_RenderCopy (renderer, texture, NULL, NULL);
			SDL_SetRenderTarget (renderer, NULL);
			source = enlarged;
		}
	}
	SDL_RenderClear (renderer);
	SDL_RenderCopy (renderer, source, NULL, &place);
	SDL_RenderPresent (renderer);
}								/* ShowScreen */

/*
 * convert position of mouse
 */
void
WindowToPicture (int *x, int *y)
{
	SDL_Rect place;
	int winW, winH, outW, outH;

	GetPicturePlace (&place);
	SDL_GetWindowSize (window, &winW, &winH);
	SDL_GetRendererOutputSize (renderer, &outW, &outH);
	*x = (*x * outW / MAX (winW, 1) - place.x) * screen->w / place.w;
	*y = (*y * outH / MAX (winH, 1) - place.y) * screen->h / place.h;
	*x = MAX (0, MIN (*x, screen->w - 1));
	*y = MAX (0, MIN (*y, screen->h - 1));
}								/* WindowToPicture */

/*
 * switch to fullscreen or back
 */
void
SetupVideo (CFGVideoSetup * video)
{
	if (NULL != window) {
		SDL_SetWindowFullscreen (window,
								 XBVM_Full == video->mode ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
	}
}								/* SetupVideo */

void
ToggleFullscreen (void)
{
	CFGVideoSetup video;

	video.mode =
		(SDL_GetWindowFlags (window) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? XBVM_Windowed : XBVM_Full;
	StoreVideoSetup (&video);
	SetupVideo (&video);
}								/* ToggleFullscreen */

/*
 * Choose the size of the window: the original size or twice, three times ...
 * that if the display is really large, and smaller if it does not fit.
 */
static void
GetWindowSize (XBBool mini, int *w, int *h)
{
	SDL_Rect area;
	double scale = 1.0;

	if (0 == SDL_GetDisplayUsableBounds (0, &area)) {
		scale = MIN ((double)area.w / screen->w, (double)(area.h - TITLE_BAR_HEIGHT) / screen->h);
		if (scale > 1.0) {
			scale = floor (scale);
		}
	}
	if (mini) {
		scale = MIN (scale, 0.5);
	}
	*w = (int)(scale * screen->w + 0.5);
	*h = (int)(scale * screen->h + 0.5);
}								/* GetWindowSize */

/*
 * icon of the window
 */
static void
SetIcon (void)
{
	SDL_Surface *surface;
	XBImage *image = ReadRgbSprite (imgPathExpl, "expl00");

	if (NULL == image) {
		return;
	}
	surface =
		SDL_CreateRGBSurfaceWithFormatFrom (image->pixel, image->w, image->h, 32,
											image->w * sizeof (uint32_t), SDL_PIXELFORMAT_ARGB8888);
	if (NULL != surface) {
		SDL_SetWindowIcon (window, surface);
		SDL_FreeSurface (surface);
	}
	DeleteImage (image);
}								/* SetIcon */

/*
 * mouse pointer
 */
static void
SetPointer (void)
{
	Uint8 data[2 * POINTER_H] = { 0 };
	Uint8 mask[2 * POINTER_H] = { 0 };
	SDL_Cursor *cursor;
	int x, y;

	for (y = 0; y < POINTER_H; y++) {
		for (x = 0; 0 != pointerShape[y][x]; x++) {
			if ('.' != pointerShape[y][x]) {
				mask[2 * y + x / 8] |= 0x80 >> x % 8;
			}
			if ('X' == pointerShape[y][x]) {
				data[2 * y + x / 8] |= 0x80 >> x % 8;
			}
		}
	}
	if (NULL != (cursor = SDL_CreateCursor (data, mask, 16, POINTER_H, 4, 0))) {
		SDL_SetCursor (cursor);
	}
}								/* SetPointer */

/*
 * open the window
 */
static XBBool
InitWindow (XBBool mini)
{
	CFGVideoSetup video;
	Uint32 flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
	int w, h;

	RetrieveVideoSetup (&video);
	if (XBVM_Full == video.mode) {
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;
	}
	GetWindowSize (mini, &w, &h);
	window =
		SDL_CreateWindow ("XBlast Relit", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
						  flags);
	if (NULL == window) {
		fprintf (stderr, "could not open window: %s\n", SDL_GetError ());
		return XBFalse;
	}
	SDL_SetWindowMinimumSize (window, screen->w / 4, screen->h / 4);
	if (NULL == (renderer = SDL_CreateRenderer (window, -1, SDL_RENDERER_TARGETTEXTURE))
		&& NULL == (renderer = SDL_CreateRenderer (window, -1, 0))) {
		fprintf (stderr, "could not draw into window: %s\n", SDL_GetError ());
		return XBFalse;
	}
	texture =
		SDL_CreateTexture (renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
						   screen->w, screen->h);
	if (NULL == texture) {
		fprintf (stderr, "could not create texture: %s\n", SDL_GetError ());
		return XBFalse;
	}
	SDL_SetTextureBlendMode (texture, SDL_BLENDMODE_NONE);
	SDL_SetRenderDrawColor (renderer, 0, 0, 0, SDL_ALPHA_OPAQUE);
	SetIcon ();
	SetPointer ();
	return XBTrue;
}								/* InitWindow */

/*
 * start the graphics engine
 */
XBBool
GUI_Init (int argc, char *argv[])
{
	XBBool mini = XBFalse;
	int i;

	for (i = 1; i < argc; i++) {
		if (0 == strcmp ("--mini", argv[i])) {
			mini = XBTrue;
		}
	}
	if (0 != SDL_InitSubSystem (SDL_INIT_VIDEO)) {
		fprintf (stderr, "could not start graphics: %s\n", SDL_GetError ());
		return XBFalse;
	}
	if (0 != SDL_InitSubSystem (SDL_INIT_GAMECONTROLLER)) {
		fprintf (stderr, "gamepads cannot be used: %s\n", SDL_GetError ());
	}
	/* images first, so that the window is not empty for long */
	return InitPixmap () && InitFonts () && InitTiles () && InitSprites () && InitWindow (mini)
		&& InitEvent ();
}								/* GUI_Init */

/*
 * shut down the graphics engine
 */
void
GUI_Finish (void)
{
	FinishEvent ();
	if (NULL != renderer) {
		SDL_DestroyRenderer (renderer);
		renderer = NULL;
	}
	if (NULL != window) {
		SDL_DestroyWindow (window);
		window = NULL;
	}
	SDL_Quit ();
}								/* GUI_Finish */

/*
 * the window has been closed
 */
void
GUI_OnQuit (XBQuitFunction _quitFunc)
{
	quitFunc = _quitFunc;
}								/* GUI_OnQuit */

void
QuitGame (void)
{
	if (NULL != quitFunc) {
		(*quitFunc) ();
	}
	GUI_Finish ();
	exit (0);
}								/* QuitGame */

/*
 * show error message: in the terminal at once and in the menu, if there is one
 */
void
GUI_ErrorMessage (const char *fmt, ...)
{
	va_list argList;

	GUI_Bell ();
	va_start (argList, fmt);
	vsnprintf (errorMessage, sizeof (errorMessage), fmt, argList);
	va_end (argList);
	errorMessage[strcspn (errorMessage, "\n")] = '\0';
	errorTime = SDL_GetTicks ();
	fprintf (stderr, "*** %s ***\n", errorMessage);
}								/* GUI_ErrorMessage */

/*
 * get the last error message once, or NULL if there is none or it is outdated
 */
const char *
GUI_NextErrorMessage (void)
{
	static char result[sizeof (errorMessage)];

	if ('\0' == errorMessage[0]) {
		return NULL;
	}
	CopyString (result, sizeof (result), errorMessage);
	errorMessage[0] = '\0';
	return (SDL_GetTicks () - errorTime < ERROR_MSEC) ? result : NULL;
}								/* GUI_NextErrorMessage */

/*
 * end of file sdl2_init.c
 */
