/*
 * file w32_common.h -  global variables for Win32 engine
 *
 * $Id$
 *
 * Program XBLAST 
 * (C) by Oliver Vogel (e-mail: m.vogel@ndh.net)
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
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.
 * 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#ifndef XBLAST_W32_COMMON_H
#define XBLAST_W32_COMMON_H

#include <windows.h>

/*
 * global constants
 */
#define NUM_FONTS 3

/*
 * global variables
 */
extern HANDLE      instance;
extern HWND        window;
extern HBITMAP     pix;
extern HPALETTE    palette;
extern const char *xblastClass;

#endif
/*
 * end of file w32_common.h
 */
