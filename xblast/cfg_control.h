/*
 * cfg_control.h - keyboard and joystick configuration data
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
#ifndef _CFG_CONTROL_H
#define _CFG_CONTROL_H

#include "xblast.h"
#include "event.h"

/*
 * type definitions
 */

/* ingame controls for editing*/
typedef struct {
  XBAtom keyUp;
  XBAtom keyDown;
  XBAtom keyLeft;
  XBAtom keyRight;
  XBAtom keyStop;
  XBAtom keyBomb;
  XBAtom keySpecial;
  XBAtom keyPause;
  XBAtom keyAbort;
  XBAtom keyAbortCancel;
    /* Skywalker */
  XBAtom keyLaola;
  XBAtom keyLooser;
  XBAtom keyBot;
    /* */
} CFGControlKeyboard;

/* key tables for GUI */
typedef struct {
  const char  *keysym;
  XBEventCode  eventCode;
  int          eventData;
} CFGKeyTable;

/*
 * global prototypes
 */
extern void LoadControlConfig (void);
extern void SaveControlConfig (void);
extern void FinishControlConfig (void);
extern void StoreControlKeyboard (XBEventCode type, const CFGControlKeyboard *ctrl);
extern XBBool RetrieveControlKeyboard (XBEventCode type, CFGControlKeyboard *ctrl);
extern const CFGKeyTable *GetGameKeyPressTable (void);
extern const CFGKeyTable *GetGameKeyReleaseTable (void);
extern const CFGKeyTable *GetMenuKeyTable (void);

#endif
/*
 * end cfg_control.h
 */
