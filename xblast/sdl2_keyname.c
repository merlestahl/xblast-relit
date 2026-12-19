/*
 * file sdl2_keyname.c - names of keys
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
 * The settings use the key names of X11, as they always did. If a key has more
 * than one name, the first one is used for new settings.
 */
static const struct
{
	SDL_Keycode key;
	const char *name;
} keyTable[] = {
	{SDLK_BACKSPACE, "BackSpace"},
	{SDLK_TAB, "Tab"},
	{SDLK_RETURN, "Return"},
	{SDLK_ESCAPE, "Escape"},
	{SDLK_SPACE, "space"},
	{SDLK_DELETE, "Delete"},
	{SDLK_INSERT, "Insert"},
	{SDLK_HOME, "Home"},
	{SDLK_END, "End"},
	{SDLK_PAGEUP, "Prior"},
	{SDLK_PAGEUP, "Page_Up"},
	{SDLK_PAGEDOWN, "Next"},
	{SDLK_PAGEDOWN, "Page_Down"},
	{SDLK_LEFT, "Left"},
	{SDLK_UP, "Up"},
	{SDLK_RIGHT, "Right"},
	{SDLK_DOWN, "Down"},
	{SDLK_LSHIFT, "Shift_L"},
	{SDLK_RSHIFT, "Shift_R"},
	{SDLK_LCTRL, "Control_L"},
	{SDLK_RCTRL, "Control_R"},
	{SDLK_LALT, "Alt_L"},
	{SDLK_RALT, "Alt_R"},
	{SDLK_RALT, "ISO_Level3_Shift"},
	{SDLK_LGUI, "Super_L"},
	{SDLK_RGUI, "Super_R"},
	{SDLK_MODE, "Mode_switch"},
	{SDLK_APPLICATION, "Menu"},
	{SDLK_CAPSLOCK, "Caps_Lock"},
	{SDLK_NUMLOCKCLEAR, "Num_Lock"},
	{SDLK_SCROLLLOCK, "Scroll_Lock"},
	{SDLK_PRINTSCREEN, "Print"},
	{SDLK_PAUSE, "Pause"},
	{SDLK_KP_0, "KP_0"},
	{SDLK_KP_0, "KP_Insert"},
	{SDLK_KP_1, "KP_1"},
	{SDLK_KP_1, "KP_End"},
	{SDLK_KP_2, "KP_2"},
	{SDLK_KP_2, "KP_Down"},
	{SDLK_KP_3, "KP_3"},
	{SDLK_KP_3, "KP_Next"},
	{SDLK_KP_4, "KP_4"},
	{SDLK_KP_4, "KP_Left"},
	{SDLK_KP_5, "KP_5"},
	{SDLK_KP_5, "KP_Begin"},
	{SDLK_KP_6, "KP_6"},
	{SDLK_KP_6, "KP_Right"},
	{SDLK_KP_7, "KP_7"},
	{SDLK_KP_7, "KP_Home"},
	{SDLK_KP_8, "KP_8"},
	{SDLK_KP_8, "KP_Up"},
	{SDLK_KP_9, "KP_9"},
	{SDLK_KP_9, "KP_Prior"},
	{SDLK_KP_ENTER, "KP_Enter"},
	{SDLK_KP_PLUS, "KP_Add"},
	{SDLK_KP_MINUS, "KP_Subtract"},
	{SDLK_KP_MULTIPLY, "KP_Multiply"},
	{SDLK_KP_DIVIDE, "KP_Divide"},
	{SDLK_KP_PERIOD, "KP_Decimal"},
	{SDLK_KP_PERIOD, "KP_Delete"},
	{SDLK_KP_COMMA, "KP_Separator"},
	/* Latin-1, letters and digits are handled below */
	{0x21, "exclam"},
	{0x22, "quotedbl"},
	{0x23, "numbersign"},
	{0x24, "dollar"},
	{0x25, "percent"},
	{0x26, "ampersand"},
	{0x27, "apostrophe"},
	{0x28, "parenleft"},
	{0x29, "parenright"},
	{0x2a, "asterisk"},
	{0x2b, "plus"},
	{0x2c, "comma"},
	{0x2d, "minus"},
	{0x2e, "period"},
	{0x2f, "slash"},
	{0x3a, "colon"},
	{0x3b, "semicolon"},
	{0x3c, "less"},
	{0x3d, "equal"},
	{0x3e, "greater"},
	{0x3f, "question"},
	{0x40, "at"},
	{0x5b, "bracketleft"},
	{0x5c, "backslash"},
	{0x5d, "bracketright"},
	{0x5e, "asciicircum"},
	{0x5f, "underscore"},
	{0x60, "grave"},
	{0x7b, "braceleft"},
	{0x7c, "bar"},
	{0x7d, "braceright"},
	{0x7e, "asciitilde"},
	{0xa0, "nobreakspace"},
	{0xa1, "exclamdown"},
	{0xa2, "cent"},
	{0xa3, "sterling"},
	{0xa4, "currency"},
	{0xa5, "yen"},
	{0xa6, "brokenbar"},
	{0xa7, "section"},
	{0xa8, "diaeresis"},
	{0xa9, "copyright"},
	{0xaa, "ordfeminine"},
	{0xab, "guillemetleft"},
	{0xac, "notsign"},
	{0xad, "hyphen"},
	{0xae, "registered"},
	{0xaf, "macron"},
	{0xb0, "degree"},
	{0xb1, "plusminus"},
	{0xb4, "acute"},
	{0xb5, "mu"},
	{0xb6, "paragraph"},
	{0xb7, "periodcentered"},
	{0xb8, "cedilla"},
	{0xba, "ordmasculine"},
	{0xbb, "guillemetright"},
	{0xbc, "onequarter"},
	{0xbd, "onehalf"},
	{0xbe, "threequarters"},
	{0xbf, "questiondown"},
	{0xd7, "multiply"},
	{0xdf, "ssharp"},
	{0xe0, "agrave"},
	{0xe1, "aacute"},
	{0xe2, "acircumflex"},
	{0xe3, "atilde"},
	{0xe4, "adiaeresis"},
	{0xe5, "aring"},
	{0xe6, "ae"},
	{0xe7, "ccedilla"},
	{0xe8, "egrave"},
	{0xe9, "eacute"},
	{0xea, "ecircumflex"},
	{0xeb, "ediaeresis"},
	{0xec, "igrave"},
	{0xed, "iacute"},
	{0xee, "icircumflex"},
	{0xef, "idiaeresis"},
	{0xf0, "eth"},
	{0xf1, "ntilde"},
	{0xf2, "ograve"},
	{0xf3, "oacute"},
	{0xf4, "ocircumflex"},
	{0xf5, "otilde"},
	{0xf6, "odiaeresis"},
	{0xf7, "division"},
	{0xf8, "oslash"},
	{0xf9, "ugrave"},
	{0xfa, "uacute"},
	{0xfb, "ucircumflex"},
	{0xfc, "udiaeresis"},
	{0xfd, "yacute"},
	{0xfe, "thorn"},
	{0xff, "ydiaeresis"},
};

/*
 * find key by name, SDLK_UNKNOWN if there is none
 */
SDL_Keycode
NameToKey (const char *name)
{
	char tmp[64];
	char *ptr;
	size_t i;

	if (isalnum ((unsigned char)name[0]) && 0 == name[1]) {
		return tolower ((unsigned char)name[0]);
	}
	for (i = 0; i < sizeof (keyTable) / sizeof (keyTable[0]); i++) {
		if (0 == strcmp (name, keyTable[i].name)) {
			return keyTable[i].key;
		}
	}
	/* function keys and whatever else SDL knows */
	snprintf (tmp, sizeof (tmp), "%s", name);
	for (ptr = tmp; 0 != *ptr; ptr++) {
		if ('_' == *ptr) {
			*ptr = ' ';
		}
	}
	return SDL_GetKeyFromName (tmp);
}								/* NameToKey */

/*
 * get name of key, NULL if it has none
 */
const char *
KeyToName (SDL_Keycode key)
{
	static char tmp[64];
	char *ptr;
	size_t i;

	if (key < 0x80 && isalnum (key)) {
		tmp[0] = key;
		tmp[1] = 0;
		return tmp;
	}
	for (i = 0; i < sizeof (keyTable) / sizeof (keyTable[0]); i++) {
		if (key == keyTable[i].key) {
			return keyTable[i].name;
		}
	}
	snprintf (tmp, sizeof (tmp), "%s", SDL_GetKeyName (key));
	for (ptr = tmp; 0 != *ptr; ptr++) {
		if (' ' == *ptr) {
			*ptr = '_';
		}
	}
	return 0 != tmp[0] ? tmp : NULL;
}								/* KeyToName */

/*
 * end of file sdl2_keyname.c
 */
