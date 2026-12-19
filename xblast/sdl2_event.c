/*
 * file sdl2_event.c - keyboard, mouse, timer and network events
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
#define MAX_KEYS         64
#define SOCKET_INTERVAL   4		/* how often to look for network data (in ms) */
#define POLL_INTERVAL  1000
#define MAX_DELAY      1000		/* do not try to catch up more than this */

/*
 * local types
 */
typedef struct
{
	int num;
	struct
	{
		SDL_Keycode key;
		XBEventCode code;
		int value;
	} entry[MAX_KEYS];
} XBKeyList;

typedef struct _poll_func_list
{
	XBPollFunction func;
	struct _poll_func_list *next;
} PollFuncList;

/*
 * local variables
 */
/* timer, all times are in ms since the start */
static long timerStep = 0;		/* 0 means that the timer is off */
static XBBool timerPeriodic = XBFalse;
static Uint64 nextTimer;
/* polling */
static PollFuncList *pollList = NULL;
static Uint64 nextPoll;
/* keyboard and mouse */
static XBKeyboardMode keyboardMode = KB_NONE;
static XBBool mouseEnabled = XBFalse;
static XBBool ignoreText = XBFalse;
static XBKeyList menuKeys;
static XBKeyList pressKeys;
static XBKeyList releaseKeys;
static XBKeyList chatKeys;

/************
 * settings *
 ************/

void
GUI_SetKeyboardMode (XBKeyboardMode mode)
{
	keyboardMode = mode;
}								/* GUI_SetKeyboardMode */

void
GUI_SetMouseMode (XBBool enable)
{
	mouseEnabled = enable;
}								/* GUI_SetMouseMode */

void
GUI_ShowCursor (XBBool enable)
{
	SDL_ShowCursor (enable ? SDL_ENABLE : SDL_DISABLE);
}								/* GUI_ShowCursor */

/*
 * convert key names to keys
 */
static void
SetKeyList (XBKeyList * list, const CFGKeyTable * init)
{
	SDL_Keycode key;
	int i;

	list->num = 0;
	for (; NULL != init->keysym && list->num < MAX_KEYS; init++) {
		if (SDLK_UNKNOWN == (key = NameToKey (init->keysym))) {
			fprintf (stderr, "unknown key \"%s\" in settings\n", init->keysym);
			continue;
		}
		for (i = 0; i < list->num && key != list->entry[i].key; i++) {
			continue;
		}
		if (i < list->num) {
			GUI_ErrorMessage ("Multiple bindings for key \"%s\".", init->keysym);
			continue;
		}
		list->entry[i].key = key;
		list->entry[i].code = init->eventCode;
		list->entry[i].value = init->eventData;
		list->num++;
	}
}								/* SetKeyList */

void
GUI_UpdateKeyTables (void)
{
	SetKeyList (&pressKeys, GetGameKeyPressTable ());
	SetKeyList (&releaseKeys, GetGameKeyReleaseTable ());
	SetKeyList (&menuKeys, GetMenuKeyTable ());
	SetKeyList (&chatKeys, GetChatKeyTable ());
}								/* GUI_UpdateKeyTables */

XBBool
InitEvent (void)
{
	GUI_UpdateKeyTables ();
	/* characters are always wanted, see HandleText */
	SDL_StartTextInput ();
	return XBTrue;
}								/* InitEvent */

void
FinishEvent (void)
{
	PollFuncList *next;

	while (NULL != pollList) {
		next = pollList->next;
		free (pollList);
		pollList = next;
	}
}								/* FinishEvent */

/*********************
 * timer and polling *
 *********************/

void
GUI_SetTimer (long msec, XBBool periodic)
{
	timerStep = msec;
	timerPeriodic = periodic;
	nextTimer = SDL_GetTicks64 () + msec;
}								/* GUI_SetTimer */

void
GUI_AddPollFunction (XBPollFunction func)
{
	PollFuncList *ptr = calloc (1, sizeof (*ptr));

	assert (NULL != ptr);
	if (NULL == pollList) {
		nextPoll = SDL_GetTicks64 () + POLL_INTERVAL;
	}
	ptr->func = func;
	ptr->next = pollList;
	pollList = ptr;
}								/* GUI_AddPollFunction */

void
GUI_SubtractPollFunction (XBPollFunction func)
{
	PollFuncList **link = &pollList;
	PollFuncList *ptr;

	while (NULL != (ptr = *link)) {
		if (func == ptr->func) {
			*link = ptr->next;
			free (ptr);
		}
		else {
			link = &ptr->next;
		}
	}
}								/* GUI_SubtractPollFunction */

/*
 * create timer event and call poll functions if it is time, and return how long
 * to wait for the next one (in ms, -1 for ever)
 */
static int
HandleTimers (void)
{
	Uint64 now = SDL_GetTicks64 ();
	int wait = -1;
	struct timeval tv;
	PollFuncList *ptr, *next;

	if (0 != timerStep) {
		if (now >= nextTimer) {
			QueueEventVoid (XBE_TIMER);
			if (!timerPeriodic) {
				timerStep = 0;
			}
			else if (now - nextTimer > MAX_DELAY) {
				/* the computer was asleep or the window was not responding */
				nextTimer = now + timerStep;
			}
			else {
				nextTimer += timerStep;
			}
			wait = 0;
		}
		else {
			wait = (int)(nextTimer - now);
		}
	}
	if (NULL != pollList) {
		if (now >= nextPoll) {
			nextPoll = now + POLL_INTERVAL;
			gettimeofday (&tv, NULL);
			for (ptr = pollList; NULL != ptr; ptr = next) {
				/* the function may remove itself */
				next = ptr->next;
				(*ptr->func) (&tv);
			}
			wait = 0;
		}
		else if (wait < 0 || nextPoll - now < (Uint64) wait) {
			wait = (int)(nextPoll - now);
		}
	}
	return wait;
}								/* HandleTimers */

/************
 * keyboard *
 ************/

/*
 * Queue the event for a key, XBFalse if the key is not in the list
 */
static XBBool
QueueKey (const XBKeyList * list, SDL_Keycode key)
{
	int i;

	for (i = 0; i < list->num; i++) {
		if (key == list->entry[i].key) {
			QueueEventValue (list->entry[i].code, list->entry[i].value);
			return XBTrue;
		}
	}
	return XBFalse;
}								/* QueueKey */

/*
 * A key while text is entered. Characters arrive as separate text events.
 */
static void
HandleEditKey (SDL_Keycode key)
{
	ignoreText = XBFalse;
	switch (key) {
	case SDLK_BACKSPACE:
		QueueEventValue (XBE_CTRL, XBCK_BACKSPACE);
		break;
	case SDLK_ESCAPE:
		QueueEventValue (XBE_CTRL, XBCK_ESCAPE);
		break;
	case SDLK_RETURN:
	case SDLK_KP_ENTER:
		QueueEventValue (XBE_CTRL, XBCK_RETURN);
		break;
	case SDLK_DELETE:
		QueueEventValue (XBE_CTRL, XBCK_DELETE);
		break;
	case SDLK_INSERT:
		QueueEventValue (XBE_CTRL, XBCK_INSERT);
		break;
	case SDLK_HOME:
		QueueEventValue (XBE_CTRL, XBCK_HOME);
		break;
	case SDLK_END:
		QueueEventValue (XBE_CTRL, XBCK_END);
		break;
	default:
		break;
	}
}								/* HandleEditKey */

/*
 * keys for the chat, XBFalse if the key has nothing to do with it
 */
static XBBool
HandleChatKey (SDL_Keycode key)
{
	int i;

	for (i = 0; i < chatKeys.num && Chat_isListening (); i++) {
		if (key != chatKeys.entry[i].key) {
			continue;
		}
		switch (chatKeys.entry[i].value) {
		case XBCE_ESCAPE:
		case XBCE_BACK:
		case XBCE_ENTER:
			/* these have another meaning until a line is being written */
			if (XBE_NONE == Chat_GetCurrentCode ()) {
				return XBFalse;
			}
			break;
		default:
			break;
		}
		QueueEventValue (chatKeys.entry[i].code, chatKeys.entry[i].value + 1000);
		return XBTrue;
	}
	if (XBE_NONE != Chat_GetCurrentCode ()) {
		HandleEditKey (key);
		return XBTrue;
	}
	return XBFalse;
}								/* HandleChatKey */

static void
HandleKeyPress (const SDL_KeyboardEvent * event)
{
	SDL_Keycode key = event->keysym.sym;
	const char *name;

	/* only HandleEditKey wants the character that belongs to this key */
	ignoreText = XBTrue;
	if ((SDLK_RETURN == key || SDLK_KP_ENTER == key) && (event->keysym.mod & KMOD_ALT)) {
		if (!event->repeat) {
			ToggleFullscreen ();
		}
		return;
	}
	switch (keyboardMode) {
	case KB_CHAT:
		(void)HandleChatKey (key);
		break;
	case KB_MENU:
		if (!HandleChatKey (key)) {
			(void)QueueKey (&menuKeys, key);
		}
		break;
	case KB_XBLAST:
		if (!HandleChatKey (key)) {
			(void)QueueKey (&pressKeys, key);
		}
		break;
	case KB_ASCII:
		HandleEditKey (key);
		break;
	case KB_KEYSYM:
		if (SDLK_ESCAPE == key) {
			QueueEventAtom (XBE_KEYSYM, ATOM_INVALID);
		}
		else if (NULL != (name = KeyToName (key))) {
			QueueEventAtom (XBE_KEYSYM, GUI_StringToAtom (name));
		}
		break;
	default:
		break;
	}
}								/* HandleKeyPress */

/*
 * characters, the game only knows ASCII
 */
static void
HandleText (const char *text)
{
	for (; 0 != *text && !ignoreText; text++) {
		if (*text >= 32 && *text < 127) {
			QueueEventValue (XBE_ASCII, *text);
		}
	}
}								/* HandleText */

/*********
 * mouse *
 *********/

static void
QueueMouse (XBEventCode code, int x, int y)
{
	if (mouseEnabled && XBE_NONE != code) {
		WindowToPicture (&x, &y);
		QueueEventPos (code, x / GetBaseX (), y / GetBaseY ());
	}
}								/* QueueMouse */

static XBEventCode
ButtonToCode (int button, XBBool pressed)
{
	switch (button) {
	case SDL_BUTTON_LEFT:
		return pressed ? XBE_MOUSE_1 : XBE_RMOUSE_1;
	case SDL_BUTTON_RIGHT:
		return pressed ? XBE_MOUSE_2 : XBE_RMOUSE_2;
	case SDL_BUTTON_MIDDLE:
		return pressed ? XBE_MOUSE_3 : XBE_RMOUSE_3;
	default:
		return XBE_NONE;
	}
}								/* ButtonToCode */

/**********
 * events *
 **********/

static void
HandleEvent (const SDL_Event * event)
{
	switch (event->type) {
	case SDL_QUIT:
		QuitGame ();
		break;
	case SDL_WINDOWEVENT:
		if (SDL_WINDOWEVENT_EXPOSED == event->window.event
			|| SDL_WINDOWEVENT_SIZE_CHANGED == event->window.event) {
			ShowScreen ();
		}
		break;
	case SDL_RENDER_TARGETS_RESET:
		ShowScreen ();
		break;
	case SDL_KEYDOWN:
		HandleKeyPress (&event->key);
		break;
	case SDL_KEYUP:
		if (KB_XBLAST == keyboardMode) {
			(void)QueueKey (&releaseKeys, event->key.keysym.sym);
		}
		break;
	case SDL_TEXTINPUT:
		HandleText (event->text.text);
		break;
	case SDL_MOUSEBUTTONDOWN:
		QueueMouse (ButtonToCode (event->button.button, XBTrue), event->button.x, event->button.y);
		break;
	case SDL_MOUSEBUTTONUP:
		QueueMouse (ButtonToCode (event->button.button, XBFalse), event->button.x,
					event->button.y);
		break;
	case SDL_MOUSEMOTION:
		QueueMouse (XBE_MOUSE_MOVE, event->motion.x, event->motion.y);
		break;
	default:
		HandleGamepadEvent (event, keyboardMode);
		break;
	}
}								/* HandleEvent */

/*
 * handle everything that has happened, after waiting if there was nothing
 */
static void
HandleAll (XBBool mayWait)
{
	SDL_Event event;
	int wait = HandleTimers ();

	if (!mayWait) {
		wait = 0;
	}
	else if (Socket_IsAnyRegistered () && (wait < 0 || wait > SOCKET_INTERVAL)) {
		wait = SOCKET_INTERVAL;
	}
	if (0 != wait) {
		(void)SDL_WaitEventTimeout (NULL, wait);
	}
	while (SDL_PollEvent (&event)) {
		HandleEvent (&event);
	}
	Socket_HandleAll ();
}								/* HandleAll */

/*
 * wait for the next event
 */
XBEventCode
GUI_WaitEvent (XBEventData * data)
{
	XBEventCode code;

	while (XBE_NONE == (code = NextEvent (data))) {
		HandleAll (XBTrue);
	}
	return code;
}								/* GUI_WaitEvent */

/*
 * get the next event if there is one
 */
XBEventCode
GUI_PeekEvent (XBEventData * data)
{
	XBEventCode code = NextEvent (data);

	if (XBE_NONE == code) {
		HandleAll (XBFalse);
		code = NextEvent (data);
	}
	return code;
}								/* GUI_PeekEvent */

void
GUI_SendEventValue (XBEventCode code, int value)
{
	QueueEventValue (code, value);
}								/* GUI_SendEventValue */

void
GUI_Sync (void)
{
	/* nothing is delayed */
}								/* GUI_Sync */

void
GUI_Bell (void)
{
	SND_Beep ();
}								/* GUI_Bell */

/*
 * end of file sdl2_event.c
 */
