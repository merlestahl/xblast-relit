/*
 * file level.c - Setting up level given in database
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
 * 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */
#include "level.h"
#include "atom.h"
#include "bomb.h"
#include "func.h"
#include "info.h"
#include "map.h"
#include "scramble.h"
#include "shrink.h"

/*
 * Configure new level
 */
XBBool
ConfigLevel (const DBRoot *level)
{
  unsigned gameMode;
#ifdef DEBUG
  Dbg_StartClock ();
#endif
  Dbg_Level("+++LEVEL+++ start parsing\n");
  /* sanity check */
  assert (level != NULL);
  /* TODO: disallow random positions in some levels */

  /* setup info */
  Dbg_Level("+++LEVEL+++ parsing section [%s]\n", GUI_AtomToString(atomInfo));
  if (! ParseLevelInfo (DB_GetSection (level, atomInfo), &gameMode) ) {
    Dbg_Level("+++LEVEL+++ section invalid!\n");
    return XBFalse;
  }

  /* setup players */
  Dbg_Level("+++LEVEL+++ parsing section [%s]\n", GUI_AtomToString(atomPlayer));
  if (! ParseLevelPlayers (DB_GetSection (level, atomPlayer), gameMode) ) {
    Dbg_Level("+++LEVEL+++ section invalid!\n");
    return XBFalse;
  }
  ConfigLevelPlayers (DB_GetSection (level, atomPlayer), XBTrue, gameMode);

  /* setup shrink pattern */
  Dbg_Level("+++LEVEL+++ parsing section [%s]\n", GUI_AtomToString(atomShrink));
  if (! ParseLevelShrink (DB_GetSection (level, atomShrink) ) ) {
    Dbg_Level("+++LEVEL+++ section invalid!\n");
    return XBFalse;
  }
  ConfigLevelShrink (DB_GetSection (level, atomShrink));

  /* setup scrambling blocks */
  Dbg_Level("+++LEVEL+++ parsing sections [%s] and [%s]\n",
	  GUI_AtomToString(atomScrambleDraw),
	  GUI_AtomToString(atomScrambleDel) );
  if (! ParseLevelScramble (DB_GetSection (level, atomScrambleDraw),
			     DB_GetSection (level, atomScrambleDel) ) ) {
    Dbg_Level("+++LEVEL+++ sections invalid!\n");
    return XBFalse;
  }

  /* setup function pointers */
  Dbg_Level("+++LEVEL+++ parsing section [%s]\n", GUI_AtomToString(atomFunc));
  if (! ParseLevelFunc (DB_GetSection (level, atomFunc) ) ) {
    Dbg_Level("+++LEVEL+++ sectionn invalid!\n");
    return XBFalse;
  }
  ConfigLevelFunc (DB_GetSection (level, atomFunc) );

  /* setup bombs */
  Dbg_Level("+++LEVEL+++ parsing section [%s]\n", GUI_AtomToString(atomBombs));
  if (! ParseLevelBombs (DB_GetSection (level, atomBombs) ) ) {
    Dbg_Level("+++LEVEL+++ section invalid!\n");
    return XBFalse;
  }
  ConfigLevelBombs (DB_GetSection (level, atomBombs) );

  /* setup graphics */
  Dbg_Level("+++LEVEL+++ parsing section [%s]\n", GUI_AtomToString(atomGraphics));
  if (! ParseLevelGraphics (DB_GetSection (level, atomGraphics) ) ) {
    Dbg_Level("+++LEVEL+++ section invalid!\n");
    return XBFalse;
  }
  ConfigLevelGraphics (DB_GetSection (level, atomGraphics) );

  /* setup map layout */
  Dbg_Level("+++LEVEL+++ parsing section [%s]\n", GUI_AtomToString(atomMap));
  if (! ParseLevelMap (DB_GetSection (level, atomMap) ) ) {
    Dbg_Level("+++LEVEL+++ section invalid!\n");
    return XBFalse;
  }
  ConfigLevelMap(DB_GetSection (level, atomMap) );
  Dbg_Level("+++LEVEL+++ parsed in %lu msec\n", Dbg_FinishClock ());
  return XBTrue;
} /* ConfigLevel */

/*
 * clean up after level
 */
void
FinishLevel (void)
{
  /* shrinking */
  FinishLevelShrink ();
  /* graphics */
  FinishLevelGraphics ();
  /* explosions */
  DeleteAllExplosions();
} /* FinishLevel */

/*
 * get string of level
 */
static const char *
GetLevelString (const DBRoot *level, XBAtom atom)
{
  const char      *s;
  const DBSection *section;

  assert (level != NULL);
  section = DB_GetSection (level, atomInfo);
  if (NULL == section) {
    return NULL;
  }
  if (! DB_GetEntryString (section, atom, &s) ) {
    return NULL;
  }
  return s;
} /* GetLevelString */

/*
 * get name of level
 */
const char *
GetLevelName (const DBRoot *level)
{
  return GetLevelString (level, atomName);
} /* GetLevelName */

/*
 * get author of level
 */
const char *
GetLevelAuthor (const DBRoot *level)
{
  return GetLevelString (level, atomAuthor);
} /* GetLevelAuthor */

/*
 * get hint for level
 */
const char *
GetLevelHint (const DBRoot *level)
{
  return GetLevelString (level, atomHint);
} /* GetLevelHint */

/*
 * end of file level.c
 */
