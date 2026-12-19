/*
 * file sdl2_gamepad.c - gamepads and joysticks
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
#define NUM_GAMEPADS 4			/* XBE_JOYST_1 to XBE_JOYST_4 */
#define THRESHOLD    12000		/* of 32767 */

/*
 * local types
 */
typedef enum
{
	PD_NONE, PD_UP, PD_LEFT, PD_DOWN, PD_RIGHT
} PadDirection;

typedef struct
{
	/* usually SDL knows where the buttons are, else it is a plain joystick */
	SDL_GameController *controller;
	SDL_Joystick *joystick;
	SDL_JoystickID id;
	/* directions pressed on the cross, the newest one comes first */
	PadDirection cross[4];
	int numCross;
	int x, y;					/* position of the stick */
	PadDirection dir;			/* last direction sent to the game */
} Gamepad;

/*
 * local variables
 */
static Gamepad gamepad[NUM_GAMEPADS];

/*
 * number of connected gamepads
 */
int
GUI_NumJoysticks (void)
{
	int i, num = 0;

	/* the menus offer the first ones, so count up to the last used place */
	for (i = 0; i < NUM_GAMEPADS; i++) {
		if (NULL != gamepad[i].joystick) {
			num = i + 1;
		}
	}
	return num;
}								/* GUI_NumJoysticks */

static Gamepad *
FindGamepad (SDL_JoystickID id)
{
	int i;

	for (i = 0; i < NUM_GAMEPADS; i++) {
		if (NULL != gamepad[i].joystick && id == gamepad[i].id) {
			return gamepad + i;
		}
	}
	return NULL;
}								/* FindGamepad */

/*
 * a gamepad has been plugged in
 */
static void
ConnectGamepad (int index)
{
	Gamepad *pad;
	int i;

	if (NULL != FindGamepad (SDL_JoystickGetDeviceInstanceID (index))) {
		return;
	}
	for (i = 0; i < NUM_GAMEPADS && NULL != gamepad[i].joystick; i++) {
		continue;
	}
	if (NUM_GAMEPADS == i) {
		return;
	}
	pad = gamepad + i;
	memset (pad, 0, sizeof (*pad));
	if (SDL_IsGameController (index)
		&& NULL != (pad->controller = SDL_GameControllerOpen (index))) {
		pad->joystick = SDL_GameControllerGetJoystick (pad->controller);
	}
	else {
		pad->joystick = SDL_JoystickOpen (index);
	}
	if (NULL != pad->joystick) {
		pad->id = SDL_JoystickInstanceID (pad->joystick);
		printf ("Gamepad %d: %s\n", i + 1, SDL_JoystickName (pad->joystick));
	}
}								/* ConnectGamepad */

/*
 * send changed direction to the game
 */
static void
SendDirection (Gamepad * pad, PadDirection dir, XBKeyboardMode mode)
{
	static const XBGameKey gameKey[] = {
		XBGK_STOP_ALL, XBGK_GO_UP, XBGK_GO_LEFT, XBGK_GO_DOWN, XBGK_GO_RIGHT
	};
	static const XBMenuKey menuKey[] = {
		XBMK_NONE, XBMK_UP, XBMK_LEFT, XBMK_DOWN, XBMK_RIGHT
	};

	if (dir == pad->dir) {
		return;
	}
	pad->dir = dir;
	if (KB_XBLAST == mode) {
		QueueEventValue (XBE_JOYST_1 + (pad - gamepad), gameKey[dir]);
	}
	else if (KB_MENU == mode && PD_NONE != dir) {
		QueueEventValue (XBE_MENU, menuKey[dir]);
	}
}								/* SendDirection */

/*
 * a gamepad has been unplugged
 */
static void
DisconnectGamepad (SDL_JoystickID id, XBKeyboardMode mode)
{
	Gamepad *pad = FindGamepad (id);

	if (NULL == pad) {
		return;
	}
	/* the player must not keep walking */
	SendDirection (pad, PD_NONE, mode);
	if (NULL != pad->controller) {
		SDL_GameControllerClose (pad->controller);
	}
	else {
		SDL_JoystickClose (pad->joystick);
	}
	memset (pad, 0, sizeof (*pad));
}								/* DisconnectGamepad */

/*
 * Find out where to go. The cross is more important than the stick. On the cross
 * the newest direction counts, as on the keyboard.
 */
static PadDirection
CurrentDirection (const Gamepad * pad)
{
	int x = abs (pad->x);
	int y = abs (pad->y);

	if (pad->numCross > 0) {
		return pad->cross[0];
	}
	if (MAX (x, y) < THRESHOLD) {
		return PD_NONE;
	}
	/* do not flicker between two directions if the stick points between them */
	if (PD_LEFT == pad->dir || PD_RIGHT == pad->dir) {
		x += x / 4;
	}
	else if (PD_UP == pad->dir || PD_DOWN == pad->dir) {
		y += y / 4;
	}
	if (x >= y) {
		return pad->x < 0 ? PD_LEFT : PD_RIGHT;
	}
	return pad->y < 0 ? PD_UP : PD_DOWN;
}								/* CurrentDirection */

/*
 * direction on the cross has been pressed or released
 */
static void
SetCross (Gamepad * pad, PadDirection dir, XBBool pressed)
{
	int i, num = 0;
	PadDirection old[4];
	int numOld = pad->numCross;

	memcpy (old, pad->cross, sizeof (old));
	if (pressed) {
		pad->cross[num++] = dir;
	}
	for (i = 0; i < numOld; i++) {
		if (dir != old[i]) {
			pad->cross[num++] = old[i];
		}
	}
	pad->numCross = num;
}								/* SetCross */

static void
HandleAxis (Gamepad * pad, int axis, int value, XBKeyboardMode mode)
{
	if (0 == axis) {
		pad->x = value;
	}
	else if (1 == axis) {
		pad->y = value;
	}
	SendDirection (pad, CurrentDirection (pad), mode);
}								/* HandleAxis */

static void
HandleButton (Gamepad * pad, XBGameKey gameKey, XBMenuKey menuKey, XBKeyboardMode mode)
{
	if (KB_XBLAST == mode && XBGK_NONE != gameKey) {
		QueueEventValue (XBE_JOYST_1 + (pad - gamepad), gameKey);
	}
	else if (KB_MENU == mode && XBMK_NONE != menuKey) {
		QueueEventValue (XBE_MENU, menuKey);
	}
}								/* HandleButton */

/*
 * button of a gamepad
 */
static void
HandleControllerButton (Gamepad * pad, int button, XBBool pressed, XBKeyboardMode mode)
{
	PadDirection dir = PD_NONE;

	switch (button) {
	case SDL_CONTROLLER_BUTTON_DPAD_UP:
		dir = PD_UP;
		break;
	case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
		dir = PD_LEFT;
		break;
	case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
		dir = PD_DOWN;
		break;
	case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
		dir = PD_RIGHT;
		break;
	default:
		break;
	}
	if (PD_NONE != dir) {
		SetCross (pad, dir, pressed);
		SendDirection (pad, CurrentDirection (pad), mode);
		return;
	}
	if (!pressed) {
		return;
	}
	switch (button) {
	case SDL_CONTROLLER_BUTTON_A:
		HandleButton (pad, XBGK_BOMB, XBMK_SELECT, mode);
		break;
	case SDL_CONTROLLER_BUTTON_B:
		HandleButton (pad, XBGK_SPECIAL, XBMK_ABORT, mode);
		break;
	case SDL_CONTROLLER_BUTTON_X:
	case SDL_CONTROLLER_BUTTON_Y:
		HandleButton (pad, XBGK_SPECIAL, XBMK_NONE, mode);
		break;
	case SDL_CONTROLLER_BUTTON_START:
		HandleButton (pad, XBGK_PAUSE, XBMK_SELECT, mode);
		break;
	default:
		break;
	}
}								/* HandleControllerButton */

/*
 * direction switch of a plain joystick
 */
static void
HandleHat (Gamepad * pad, int value, XBKeyboardMode mode)
{
	static const struct
	{
		int bit;
		PadDirection dir;
	} table[] = {
		{SDL_HAT_UP, PD_UP}, {SDL_HAT_LEFT, PD_LEFT},
		{SDL_HAT_DOWN, PD_DOWN}, {SDL_HAT_RIGHT, PD_RIGHT},
	};
	int i, j;
	XBBool before;

	for (i = 0; i < 4; i++) {
		before = XBFalse;
		for (j = 0; j < pad->numCross; j++) {
			before = before || table[i].dir == pad->cross[j];
		}
		if (before != (0 != (value & table[i].bit))) {
			SetCross (pad, table[i].dir, !before);
		}
	}
	SendDirection (pad, CurrentDirection (pad), mode);
}								/* HandleHat */

/*
 * handle all events that have to do with gamepads
 */
void
HandleGamepadEvent (const SDL_Event * event, XBKeyboardMode mode)
{
	Gamepad *pad;

	switch (event->type) {
	case SDL_JOYDEVICEADDED:
		ConnectGamepad (event->jdevice.which);
		break;
	case SDL_JOYDEVICEREMOVED:
		DisconnectGamepad (event->jdevice.which, mode);
		break;
	case SDL_CONTROLLERAXISMOTION:
		if (NULL != (pad = FindGamepad (event->caxis.which))) {
			HandleAxis (pad, event->caxis.axis, event->caxis.value, mode);
		}
		break;
	case SDL_CONTROLLERBUTTONDOWN:
	case SDL_CONTROLLERBUTTONUP:
		if (NULL != (pad = FindGamepad (event->cbutton.which))) {
			HandleControllerButton (pad, event->cbutton.button,
									SDL_PRESSED == event->cbutton.state, mode);
		}
		break;
		/* gamepads send these as well, but they have already been handled */
	case SDL_JOYAXISMOTION:
		pad = FindGamepad (event->jaxis.which);
		if (NULL != pad && NULL == pad->controller) {
			HandleAxis (pad, event->jaxis.axis, event->jaxis.value, mode);
		}
		break;
	case SDL_JOYHATMOTION:
		pad = FindGamepad (event->jhat.which);
		if (NULL != pad && NULL == pad->controller) {
			HandleHat (pad, event->jhat.value, mode);
		}
		break;
	case SDL_JOYBUTTONDOWN:
		pad = FindGamepad (event->jbutton.which);
		if (NULL != pad && NULL == pad->controller) {
			HandleButton (pad, 0 == event->jbutton.button ? XBGK_BOMB :
						  1 == event->jbutton.button ? XBGK_SPECIAL : XBGK_NONE, XBMK_SELECT, mode);
		}
		break;
	default:
		break;
	}
}								/* HandleGamepadEvent */

/*
 * end of file sdl2_gamepad.c
 */
