/*
 * file map.c - handling the level tile map
 *
 * Program XBLAST
 * (C) by Oliver Vogel (e-mail: m.vogel@ndh.net)
 *
 * $Id$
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

#include "xblast.h"

/*
 * local types
 */

/* extra distribution */
enum BMExtraDistribution
{
	DEnone = 0,
	DEsingle,
	DEall,
	DEspecial,
	DEget,
	DEdouble
};
/* one maze column */
typedef unsigned short col[MAZE_H];
/* extra probabilities */
typedef struct
{
	int bomb;
	int range;
	int ill;
	int invinc;
	int evil;
} BMExtraProb;

/*
 * local variables
 */
static col em1[MAZE_W];
static col em2[MAZE_W];

static int baseX=3;
static int baseY=4;

static col *explMaze = em1;
static col *oldExplMaze = em2;

static unsigned explDirty;
static unsigned explOldDirty;

static unsigned redrawMaze[MAZE_H];
static unsigned redrawStat[STAT_H + 1];

static BMMapTile maze[MAZE_W + 1][MAZE_H + 1];
static BMMapTile extra[MAZE_W][MAZE_H];
static Sprite *bombSprite[MAZE_W][MAZE_H];

static XBBool tilesInitialized = XBFalse;
static BMBlockTile tile[MAX_BLOCK];

static unsigned redrawChat;
static unsigned redrawTiles;
static XBBool mapMode = XBFalse;

static int distribExtras;

static BMExtraProb extraProb;

/* conversion table for level parsing */
static DBToInt distribExtraTable[] = {
	{"all", (int)DEall},
	{"double", (int)DEdouble},
	{"get", (int)DEget},
	{"none", (int)DEnone},
	{"single", (int)DEsingle},
	{"special", (int)DEspecial},
	{NULL, -1},
};

/*
 * compare to tile graphics
 */
static XBBool
CompareTile (const BMBlockTile * a, const BMBlockTile * b)
{
	return (0 == strcmp (a->name, b->name) && a->fg == b->fg && a->bg == b->bg && a->add == b->add);
}								/* CompareTile */


void SetBaseX(int i){
   baseX=i;
}
void SetBaseY(int i){
  baseY=i;
}

int GetBaseX(void){
  return baseX;
}
int GetBaseY(void){
  return baseY;
}

int GetBlockWidth(void){
  return baseX*8;
}
int GetBlockHeight(void){
  return baseY*8;
}
/* size of elements in status */
int GetStatWidth(void){
  return baseX*6;
}
int GetStatHeight(void){
  return baseY*8;
}
/* size of leds in status displays */
int GetLedWidth(void){
  return baseX*2;
}
int GetLedHeight(void){
  return (8*baseY/3);
}
/* some window dimensions */
int GetPixW(void){
  return MAZE_W*GetBlockWidth();
}
int GetPixH(void)
{
  return MAZE_H*GetBlockHeight();
}
int GetScoreH(void)
 {

if(GetMaxPlayers()!=6){
  return (GetStatHeight()*3+GetLedHeight());
}else{
return (GetStatHeight()*2+GetLedHeight());
}
}
void
SetXBMapMode (XBBool mode)
{
	mapMode = mode;
}

XBBool
GetXBMapMode (void)
{
	return mapMode;
}

/*
 * parse level data for graphics
 */
XBBool
ParseLevelGraphics (const DBSection * section, DBSection * warn)
{
	int i;
	const char *s;
	char **argv[MAX_BLOCK];
	int argc;

	/* check if section exists */
	if (NULL == section) {
		Dbg_Out ("LEVEL: graphics section is missing!\n");
		DB_CreateEntryString (warn, atomMissing, "true");
		return XBFalse;
	}
	/* set tile names to NULL if called for first time */
	if (!tilesInitialized) {
		for (i = 0; i < MAX_BLOCK; i++) {
			tile[i].name = NULL;
		}
		tilesInitialized = XBTrue;
	}
	/* parse each entry */
	for (i = 0; i < MAX_BLOCK; i++) {
		if (!DB_GetEntryString (section, atomArrayBlock00[i], &s)) {
			Dbg_Out ("LEVEL: critical failure, %s is missing\n",
					 GUI_AtomToString (atomArrayBlock00[i]));
			DB_CreateEntryString (warn, atomArrayBlock00[i], "missing");
			return XBFalse;
		}
		argv[i] = SplitString (s, &argc);
		assert (NULL != argv[i]);
		if (NULL != tile[i].name) {
			free ((void *)(tile[i].name));
			tile[i].name = NULL;
		}
		/* check block type */
		if (1 == argc) {
			/* simple rgb pixmap */
			tile[i].name = DupString (argv[i][0]);
			tile[i].fg = COLOR_INVALID;
			tile[i].bg = COLOR_INVALID;
			tile[i].add = COLOR_INVALID;
		}
		else if (4 == argc) {
			/* layered ppm pixmap */
			tile[i].name = DupString (argv[i][0]);
			if (COLOR_INVALID == (tile[i].fg = StringToColor (argv[i][1])) ||
				COLOR_INVALID == (tile[i].bg = StringToColor (argv[i][2])) ||
				COLOR_INVALID == (tile[i].add = StringToColor (argv[i][3]))) {
				free ((char *)argv[i]);
				Dbg_Out ("LEVEL: critical failure, invalid value for %s\n",
						 GUI_AtomToString (atomArrayBlock00[i]));
				DB_CreateEntryString (warn, atomArrayBlock00[i], "invalid");
				return XBFalse;
			}
		}
		else {
			free ((char *)argv[i]);
			Dbg_Out ("LEVEL: critical failure, invalid value for %s\n",
					 GUI_AtomToString (atomArrayBlock00[i]));
			DB_CreateEntryString (warn, atomArrayBlock00[i], "invalid");
			return XBFalse;
		}
		free ((char *)argv[i]);
	}
	return XBTrue;
}

/*
 * configure after parsing
 */
void
ConfigLevelGraphics (const DBSection * section)
{
	int i;
	assert (section != NULL);
	/* load blocks */
	Dbg_Out ("checking graphics\n");
	for (i = 0; i < MAX_BLOCK; i++) {
		if (tile[i].fg != COLOR_INVALID) {
			GUI_LoadBlockCch (i, tile[i].name, tile[i].fg, tile[i].bg, tile[i].add);
		}
		else {
			GUI_LoadBlockRgb (i, tile[i].name);
		}
	}
	GUI_InitExplosionBlocks ();
	/* set level info */
	if (CompareTile (tile + BTFree, tile + BTBlock)) {
		AddLevelInfo (N_("Walls are invisible"));
	}
	if (CompareTile (tile + BTBomb, tile + BTRange) &&
		CompareTile (tile + BTBomb, tile + BTSick) &&
		CompareTile (tile + BTBomb, tile + BTSpecial)) {
		AddLevelInfo (N_("Extras all look the same"));
	}
	if (CompareTile (tile + BTExtra, tile + BTBlock)) {
		AddLevelInfo (N_("Some walls are blastable"));
	}
	Dbg_Out ("checked graphics\n");
	/* that's all */
}								/* ConfigLevelGraphics */

/*
 * string for extra prob
 */
static const char *
ExtraProbString (int val)
{
	if (val <= 0) {
		return NULL;
	}
	else if (val <= 4) {
		return N_("scarce");
	}
	else if (val <= 8) {
		return N_("rare");
	}
	else if (val <= 16) {
		return N_("uncommon");
	}
	else if (val <= 32) {
		return N_("common");
	}
	else {
		return N_("plentiful");
	}
}								/* ExtraProbName */

/*
 * clean up graphics allocated by level
 */
void
FinishLevelGraphics (void)
{
	int i;
	for (i = 0; i < MAX_BLOCK; i++) {
		if (NULL != tile[i].name) {
			free ((void *)tile[i].name);
			tile[i].name = NULL;
		}
	}
	for (i = 0; i < MAX_TILE; i++) {
		GUI_FreeBlock (i);
	}
	GUI_FreeExplosionBlocks ();
}								/* UnloadBlocks */

/*
 * parse level data
 */
XBBool
ParseLevelMap (const DBSection * section, DBSection * warn)
{
	int prob, slowFlame;
	int x, y;
	const char *s;

	/* check if section exists */
	if (NULL == section) {
		Dbg_Out ("LEVEL: map section is missing!\n");
		DB_CreateEntryString (warn, atomMissing, "true");
		return XBFalse;
	}
	/* ExtraDistribution has default */
	switch (DB_ConvertEntryInt
			(section, atomExtraDistribution, &distribExtras, distribExtraTable)) {
	case DCR_NoSuchEntry:
		Dbg_Level ("default for %s\n", DB_SectionEntryString (section, atomExtraDistribution));
		distribExtras = DEnone;
		break;
	case DCR_Failure:
		Dbg_Out ("LEVEL: warning for %s\n", DB_SectionEntryString (section, atomExtraDistribution));
		distribExtras = DEnone;
		DB_CreateEntryString (warn, atomExtraDistribution,
							  DB_IntToString (distribExtraTable, distribExtras));
		break;
	default:
		break;
	}
	/* ProbBomb has default */
	if (DB_GetEntryInt (section, atomProbBomb, &prob)) {
		extraProb.bomb = 64 * prob / 100;
	}
	else {
		Dbg_Level ("default for %s\n", DB_SectionEntryString (section, atomProbBomb));
		extraProb.bomb = 0;
	}
	/* ProbRange has default */
	if (DB_GetEntryInt (section, atomProbRange, &prob)) {
		extraProb.range = extraProb.bomb + 64 * prob / 100;
	}
	else {
		Dbg_Level ("default for %s\n", DB_SectionEntryString (section, atomProbRange));
		extraProb.range = extraProb.bomb;
	}
	/* ProbVirus has default */
	if (DB_GetEntryInt (section, atomProbVirus, &prob)) {
		extraProb.ill = extraProb.range + 64 * prob / 100;
	}
	else {
		Dbg_Level ("default for %s\n", DB_SectionEntryString (section, atomProbVirus));
		extraProb.ill = extraProb.range;
	}
	/* ProbSpecial has default */
	if (DB_GetEntryInt (section, atomProbSpecial, &prob)) {
		extraProb.invinc = extraProb.ill + 64 * prob / 100;
	}
	else {
		Dbg_Level ("default for %s\n", DB_SectionEntryString (section, atomProbSpecial));
		extraProb.invinc = extraProb.ill;
	}
	/* ProbHidden has default */
	if (DB_GetEntryInt (section, atomProbHidden, &prob)) {
		extraProb.evil = extraProb.invinc + 64 * prob / 100;
	}
	else {
		Dbg_Level ("default for %s\n", DB_SectionEntryString (section, atomProbHidden));
		extraProb.evil = extraProb.invinc;
	}
	if (Version_AtLeast (VERSION_JOINT, &Ver_2_10_1)) {
		/* SlowMotionBurst has default, since 2.10.1 */
		if (DB_GetEntryInt (section, atomSlowFlame, &prob)) {
			slowFlame = prob;
		}
		else {
			Dbg_Level ("default for %s\n", DB_SectionEntryString (section, atomSlowFlame));
			slowFlame = 1;
		}
		SetSlowMotionBurst (slowFlame);
	}
	/* the layout */
	for (y = 0; y < MAZE_H; y++) {
		if (!DB_GetEntryString (section, atomArrayRow00[y], &s)) {
			Dbg_Out ("LEVEL: critical failure, missing %s!\n",
					 DB_SectionEntryString (section, atomArrayRow00[y]));
			DB_CreateEntryString (warn, atomArrayRow00[y], "missing");
			return XBFalse;
		}
		for (x = 0; x < MAZE_W; x++) {
			switch (s[x]) {
			case '_':
			case 'B':
			case 'R':
			case 'X':
			case 'b':
			case 'r':
			case 's':
			case 'q':
			case 'v':
			case 'e':
			case 'V':
				break;
			default:
				Dbg_Out ("LEVEL: critical failure, invalid entry %s!\n",
						 DB_SectionEntryString (section, atomArrayRow00[y]));
				DB_CreateEntryString (warn, atomArrayRow00[y], "invalid");
				return XBFalse;
			}
		}
	}
	return XBTrue;
}

/*
 * configure level map layout
 */
void
ConfigLevelMap (const DBSection * section)
{
	int x, y;
	const char *s;
	XBBool okay;
	assert (section != NULL);
	/* set level info */
	if (NULL != (s = ExtraProbString (extraProb.bomb))) {
		AddExtraInfo (N_("Bomb extras are %s"), gettext(s));
	}
	if (NULL != (s = ExtraProbString (extraProb.range - extraProb.bomb))) {
		AddExtraInfo (N_("Rang extras are %s"), gettext(s));
	}
	if (NULL != (s = ExtraProbString (extraProb.ill - extraProb.range))) {
		AddExtraInfo (N_("Infections are %s"), gettext(s));
	}
	if (NULL != (s = ExtraProbString (extraProb.invinc - extraProb.ill))) {
		AddExtraInfo (N_("Special extras are %s"), gettext(s));
	}
	if (NULL != (s = ExtraProbString (extraProb.evil - extraProb.invinc))) {
		AddExtraInfo (N_("Hidden bombs are %s"), gettext(s));
	}
	/*
	 * Hidden bombs are placed while the maze is being filled, and start moving
	 * depending on the blocks next to them, old or new. Always start from the
	 * score board, which is shown before every level but the first, so that all
	 * computers calculate the same.
	 */
	for (x = 0; x < MAZE_W; x++) {
		for (y = 0; y < MAZE_H; y++) {
			maze[x][y] = mapScoreBoard[x][y];
		}
	}
	/* the layout */
	for (y = 0; y < MAZE_H; y++) {
		okay = DB_GetEntryString (section, atomArrayRow00[y], &s);
		assert (okay);
		for (x = 0; x < MAZE_W; x++) {
			switch (s[x]) {
			case '_':
				SetMazeBlock (x, y, BTFree);
				break;
			case 'B':
				SetMazeBlock (x, y, BTBlock);
				break;
			case 'R':
				SetMazeBlock (x, y, BTBlockRise);
				break;
			case 'X':
				SetMazeBlock (x, y, BTExtra);
				break;
			case 'b':
				SetMazeBlock (x, y, BTBomb);
				break;
			case 'r':
				SetMazeBlock (x, y, BTRange);
				break;
			case 's':
				SetMazeBlock (x, y, BTSick);
				break;
			case 'q':
				SetMazeBlock (x, y, BTSpecial);
				break;
			case 'v':
				SetMazeBlock (x, y, BTVoid);
				break;
			case 'e':
				SetMazeBlock (x, y, BTEvil);
				break;
			case 'V':
				SetMazeBlock (x, y, BTBackground);
				break;
			default:
				break;
			}
			explMaze[x][y] = 0;
			oldExplMaze[x][y] = 0;
			redrawMaze[y] &= ~(1 << x);
		}
	}
	/* that's all */
}								/* ConfigLevelMap */

/*
 * public function: setup_graphics
 */
void
ConfigScoreGraphics (const XBScoreGraphics data)
{
	int i;

	for (i = 0; i < MAX_BLOCK; i++) {
		if (NULL != data[i].name) {
			if (data[i].fg == COLOR_INVALID) {
				GUI_LoadBlockRgb (i, data[i].name);
			}
			else {
				GUI_LoadBlockCch (i, data[i].name, data[i].fg, data[i].bg, data[i].add);
			}
		}
		else {
			GUI_FreeBlock (i);
		}
	}
	GUI_InitExplosionBlocks ();
}								/* ConfigScoreGraphics */

/*
 * public function setup_map
 */
void
ConfigScoreMap (const XBScoreMap data)
{
	int x, y;

	for (x = 0; x < MAZE_W; x++) {
		for (y = 0; y < MAZE_H; y++) {
			explMaze[x][y] = 0;
			oldExplMaze[x][y] = 0;
			redrawMaze[y] &= ~(1 << x);
			SetMazeBlock (x, y, data[x][y]);
		}
	}
}								/* ConfigScoreMap */

/*
 *
 */
void
DrawMaze (void)
{
	int x, y;

	ClearRedrawMap ();
	for (x = 0; x < MAZE_W; x++) {
		for (y = 0; y < MAZE_H; y++) {
			GUI_DrawBlock (x, y, maze[x][y]);
		}
	}
	/* if(mapMode){
	   for (x = 0; x < MAZE_W; x ++) {
	   GUI_DrawBlock (x, MAZE_H, maze[x][MAZE_H]);

	   }

	   } */
	GUI_FlushBlocks ();
}								/* DrawMaze */

/*
 * create list of rectangles to be redrawn
 */
void
SetRedrawRectangles (void)
{
	int x, y;

	for (y = 0; y < MAZE_H; y++) {
		if ((explDirty | explOldDirty) & (1 << y)) {
			for (x = 0; x < MAZE_W; x++) {
				if (redrawMaze[y] & (1 << x)) {
					GUI_AddMazeRectangle (x, y);
				}
				else if (explMaze[x][y] != oldExplMaze[x][y]) {
					GUI_AddMazeRectangle (x, y);
					redrawMaze[y] |= (1 << x);
				}
			}
		}
		else if (redrawMaze[y]) {
			for (x = 0; x < MAZE_W; x++) {
				if (redrawMaze[y] & (1 << x)) {
					GUI_AddMazeRectangle (x, y);
				}
			}
		}
	}

	for (y = 0; y < STAT_H + (GetMaxPlayers()!=6?1:0); y++) {
		if (redrawStat[y]) {
			for (x = 0; x < STAT_W; x++) {
				if (redrawStat[y] & (1 << x)) {
					GUI_AddStatRectangle (x, y);
				}
			}
		}
	}
	/*
	if (redrawTiles) {
		for (x = 0; x < STAT_W; x++) {
			if (redrawTiles & (1 << x)) {
				GUI_AddTilesRectangle (x, 0);
			}
		}
	}
	*/
	if (redrawTiles) {
		for (x = 0; x < STAT_W; x++) {
			if (redrawTiles & (1 << x)) {
				GUI_AddTilesRectangle (x, 0);
			}
		}
	}
	if (redrawChat) {
		for (x = 0; x < STAT_W; x++) {
			if (redrawChat & (1 << x)) {
				GUI_AddChatRectangle (x, STAT_H);
			}
		}
	}
}								/* SetRedrawRectangles */

/*
 * mark region of tiles as to be redrawn
 */
void
MarkMaze (int x1, int y1, int x2, int y2)
{
	int x, y;
	int max = 2;

	if(GetMaxPlayers()!=6){
		max++;
	}

	for (y = MAX (y1, 0); y <= MIN (y2, MAZE_H +max); y++) {
	
		if (y < MAZE_H) {
			for (x = MAX (x1, 0); x <= MIN (x2, MAZE_W - 1); x++) {
				redrawMaze[y] |= (1 << x);
			}
		}
		else if (y == MAZE_H + max) {
			for (x = MAX (x1, 0); x <= MIN (x2, STAT_W - 1); x++) {
				redrawChat |= (1 << x);
				//  redrawStat[y-MAZE_H] |= (1<<x);
			}
			if (MAZE_H == y) {
				for (x = MAX (x1, 0); x <= MIN (x2, STAT_W - 1); x++) {
					redrawTiles |= (1 << x);
				}
			}
		}
		else {					/*
								   if(mapMode){
								   if (y==MAZE_H) {
								   fprintf(stderr,"mariking map mode \n");
								   for (x = MAX (x1, 0); x <= MIN (x2, STAT_W - 1); x++) {
								   redrawTiles |= (1<<x);
								   }
								   }
								   }
								   else{ */
			for (x = MAX (x1, 0); x <= MIN (x2, STAT_W - 1); x++) {
				redrawStat[y - MAZE_H] |= (1 << x);
			}
			//}
		}
	}
}								/* MarkMaze */

/*
 * mark single tile to be redrawn
 */
void
MarkMazeTile (int x, int y)
{
	if (-1 < y && y < MAZE_H) {
		redrawMaze[y] |= (1 << x);
	}
	else {
		redrawStat[y - MAZE_H] |= (1 << x);
	}
}								/* MarkMazeTile */

/*
 * mark rectangle (in pixel coordinates) to be redrawn
 */
void
MarkMazeRect (int x, int y, int w, int h)
{
  if (y + h < GetPixH()) {
    MarkMaze (x/GetBlockWidth(), y/GetBlockHeight(), (x+w-1)/GetBlockWidth(), (y+h-1)/GetBlockHeight());
  } else if (y >GetPixH()) {
    MarkMaze (x/GetStatWidth(), y/GetBlockHeight(), (x+w-1)/GetStatWidth(), (y+h-1)/GetBlockHeight());
	}
	else {
		MarkMaze (x/GetBlockWidth(), y/GetBlockHeight(), (x+w-1)/GetBlockWidth(), MAZE_H - 1);
		MarkMaze (x/GetStatWidth(), MAZE_H, (x+w-1)/GetStatWidth(), (y+h-1)/GetBlockHeight());
	}
}								/* MarkMazeRect */

/*
 *
 */
XBBool
SpriteMarked (const Sprite * spr)
{
	int left, right, top, bottom;
	const BMRectangle *r;
	int x, y;
	unsigned mask;

	/* get sprite drawing rectangle */
	r = SpriteRectangle (spr);
	/* get borders of rectangle */
	left   = (r->x)            / GetBlockWidth();
	right  = (r->x + r->w - 1) / GetBlockWidth();
	top    = (r->y)            / GetBlockHeight();
	bottom = (r->y + r->h - 1) / GetBlockHeight();
	/* sprites may stick out of the maze */
	left   = MAX (left, 0);
	right  = MIN (right, MAZE_W - 1);
	top    = MAX (top, 0);
	bottom = MIN (bottom, MAZE_H - 1);

	/* set redraw x test-mask */
	mask = 0;
	for (x = left; x <= right; x++) {
		mask |= (1 << x);
	}
	/* check if any rectangle under sprite must be redrawn */
	for (y = top; y <= bottom; y++) {
		/* check for blocks under sprite to be redrawn */
		if (redrawMaze[y] & mask) {
			return XBTrue;
		}
	}
	return XBFalse;
}								/* SpriteMarked */

/*
 *
 */
void
ClearRedrawMap (void)
{
	col *swap;

	swap = oldExplMaze;
	oldExplMaze = explMaze;
	explMaze = swap;

	explOldDirty = explDirty;
	explDirty = 0;

	redrawChat = 0;
	redrawTiles = 0;

	memset (explMaze, 0, MAZE_W * sizeof (col));
	memset (redrawMaze, 0, sizeof (redrawMaze));
	memset (redrawStat, 0, sizeof (redrawStat));
}								/* ClearRedrawMap */

/*
 *
 */
void
UpdateMaze (void)
{
	int x, y;
	/*if(mapMode){
	   height=MAZE_H+1;
	   }
	   else{
	   height=MAZE_H;
	   } */

	for (y = 0; y < MAZE_H; y++) {
		if (redrawMaze[y]) {
			/* check if explosions are needed in this row */
			if (explDirty & (1 << y)) {
				for (x = 0; x < MAZE_W; x++) {
					if (redrawMaze[y] & (1 << x)) {
						if (explMaze[x][y] & 0x10) {
							GUI_DrawExplosion (x, y, explMaze[x][y] & 0xf);
						}
						else {
							GUI_DrawBlock (x, y, (int)maze[x][y]);
						}
					}
				}
			}
			else {
				/* only blocks are needed */
				for (x = 0; x < MAZE_W; x++) {
					if (redrawMaze[y] & (1 << x)) {
						GUI_DrawBlock (x, y, (int)maze[x][y]);
					}
				}
			}
		}
	}
	GUI_FlushBlocks ();
}								/* UpdateMaze */

/*
 *
 */
void
UpdateExpl (void)
{
	int x, y;
	for (y = 0; y < MAZE_H; y++) {
		if (redrawMaze[y]) {
			for (x = 0; x < MAZE_W; x++) {
				if ((redrawMaze[y] & (1 << x)) && (explMaze[x][y] & 0x10)) {
					GUI_DrawExplosionSprite (x, y, explMaze[x][y] & 0xf);
				}
			}
		}
	}
}								/* UpdateExpl */

/*
 * is this position inside the maze?
 */
XBBool
InsideMaze (int x, int y)
{
	return (x >= 0 && x < MAZE_W && y >= 0 && y < MAZE_H);
}								/* InsideMaze */

/*
 * get block, everything outside the maze is free
 */
static BMMapTile
MazeTile (int x, int y)
{
	return InsideMaze (x, y) ? maze[x][y] : BTFree;
}								/* MazeTile */

/*
 *
 */
XBBool
CheckMaze (int x, int y)
{
	return (MazeTile (x, y) == BTBlock ||
			MazeTile (x, y) == BTBlockRise ||
			MazeTile (x, y) == BTExtra ||
			MazeTile (x, y) == BTExtraOpen || MazeTile (x, y) == BTVoid || MazeTile (x, y) < 0);

}								/* CheckMaze */

/*
 *
 */
XBBool
CheckMazeFree (int x, int y)
{
	return (MazeTile (x, y) == BTFree || MazeTile (x, y) == BTBurned);
}								/* CheckMazeFree */

/*
 *
 */
XBBool
CheckMazeFree2 (int x, int y)
{
	return (MazeTile (x, y) == BTFree || MazeTile (x, y) == BTVoid ||	// koen
			MazeTile (x, y) == BTBurned);
}								/* CheckMazeFree */

/*
 *
 */
XBBool
CheckMazeWall (int x, int y)
{
	return (MazeTile (x, y) == BTBlock || MazeTile (x, y) == BTBlockRise);
}								/* CheckMazeWall */

int
CheckMazePhantomWall (int x,
					  int y)
{
	return ((MazeTile (x, y) == BTBlock) || 
			(MazeTile (x, y) == BTBlockRise)	||
			(MazeTile (x, y) == BTVoid));
}

/* Skywalker go through walls*/
int
CheckMazeGhost (int ghost, int x, int y)
{
	if (!ghost) {
		return CheckMaze (x, y);
	}
	return ((MazeTile (x, y) == BTVoid)
			|| (MazeTile (x, y) < 0)
			|| (x <= 0)
			|| (y <= 0)
			|| (x > MAZE_H)
			|| (y > MAZE_W - 4)
		);
}

XBBool
CheckMazeSolid (int x, int y)
{
	return (MazeTile (x, y) == BTBlock ||
			MazeTile (x, y) == BTBlockRise || MazeTile (x, y) == BTExtra || MazeTile (x, y) == BTExtraOpen);
}								/* CheckMazeSolid */

/*
 *
 */
XBBool
CheckMazeOpen (int x, int y)
{
	return (MazeTile (x, y) == BTFree || MazeTile (x, y) == BTBurned || MazeTile (x, y) == BTVoid);
}								/* CheckMazeOpen */

/*
 *
 */
XBBool
CheckMazeExtra (int x, int y)
{
	return (MazeTile (x, y) == BTExtra);
}								/* CheckMazeExtra */

/*
 *
 */
XBBool
CheckExplosion (int x, int y)
{
	return (InsideMaze (x, y) && 0 != explMaze[x][y]);
}								/* CheckExplosion */

/*
 *
 */
void
SetExplBlock (int x, int y, int value)
{
	if (InsideMaze (x, y)) {
		explMaze[x][y] |= value;
		explDirty |= (1 << y);
	}
}								/* SetExplBlock */

/*
 *
 */
void
SetBlockExtra (int x, int y, BMMapTile value)
{
	if (InsideMaze (x, y)) {
		extra[x][y] = value;
	}
}								/* SetBlockExtra */

/*
 *
 */
BMMapTile
GetBlockExtra (int x, int y)
{
	return InsideMaze (x, y) ? extra[x][y] : BTFree;
}								/* SetBlockExtra */

BMMapTile
CheckBonuses (int x, int y)
{
	return ((MazeTile (x, y) == BTBomb)
			|| (MazeTile (x, y) == BTRange)
			|| (MazeTile (x, y) == BTSpecial)
			//  || (maze[x][y]==BTExtra)
		);
}

BMMapTile
CheckBonuses2 (int x, int y)
{
	return ((MazeTile (x, y) == BTSpecial)
			//  || (maze[x][y]==BTExtra)
		);
}

void
DeleteAllMapBombSprites (void)
{
	int x, y;
	for (x = 0; x < MAZE_W; x++) {
		for (y = 0; y < MAZE_H; y++) {
			if (bombSprite[x][y]) {
				DeleteAllBombSprites ();
				bombSprite[x][y] = NULL;
			}
		}
	}

}

/*
 *
 */
void
SetMazeBlock (int x, int y, BMMapTile block)
{
	int rnd;

#ifdef DEBUG_MAP
	Dbg_Out ("SetMazeBlock (%2d,%2d,%2d)\n", x, y, block);
#endif

	if (!InsideMaze (x, y)) {
		return;
	}
	MarkMazeTile (x, y);

	switch (block) {
	case BTExtra:
		if (mapMode) {
			if (bombSprite[x][y] != NULL) {
				DeleteSprite (bombSprite[x][y]);
				bombSprite[x][y] = NULL;
			}
		}
		rnd = GameRandomNumber (64);
		if (rnd < extraProb.bomb) {
			extra[x][y] = BTBomb;
		}
		else if (rnd < extraProb.range) {
			extra[x][y] = BTRange;
		}
		else if (rnd < extraProb.ill) {
			extra[x][y] = BTSick;
		}
		else if (rnd < extraProb.invinc) {
			extra[x][y] = BTSpecial;
		}
		else if (rnd < extraProb.evil) {
			extra[x][y] = BTEvil;
		}
		else {
			extra[x][y] = BTFree;
		}
		maze[x][y] = block;
		break;
	case BTEvil:

		if (mapMode) {
			if (x == 1 && y == 13) {
				maze[x][y] = BTBlock;
			}
			else {

				maze[x][y] = BTFree;

			}
			if (bombSprite[x][y] == NULL) {
				bombSprite[x][y] = CreateBombSprite (BB_NORMAL,
													 x*GetBlockWidth(), y*GetBlockHeight(),
													 0, SPM_MAPPED);
				fprintf (stderr, " creating sprite \n");
				GUI_FlushBlocks ();
			}

		}
		else {
			maze[x][y] = BTFree;
			extra[x][y] = BTFree;
			NewEvilBomb (x, y);
		}
		break;
	case BTExtraOpen:
		if (mapMode) {
			if (bombSprite[x][y] != NULL) {
				DeleteSprite (bombSprite[x][y]);
				bombSprite[x][y] = NULL;
			}
		}
		maze[x][y] = block;
		break;
	default:
		if (mapMode) {
			if (bombSprite[x][y]) {
				DeleteSprite (bombSprite[x][y]);
				bombSprite[x][y] = NULL;
			}
		}
		maze[x][y] = block;
		extra[x][y] = BTFree;
		break;
	}
}								/* SetMazeBlock */

/*
 *
 */
BMMapTile
GetMazeBlock (int x, int y)
{

	return MazeTile (x, y);

}

/*
 * get extra on position (x,y)
 */
int
GetExtra (int invincible, int x, int y)
{
	int extraBlock;

	extraBlock = (MazeTile (x, y) <= BTExtraOpen) ? 0 : MazeTile (x, y);
	if ((invincible > 0) && (extraBlock == BTSick)) {
		extraBlock = 0;
	}

	//  if((x==1) && (y==4)) { Dbg_Out(" +++++++++++ %i %i \n", maze[x][y], extraBlock);}
	if (extraBlock != 0) {
		if (MazeTile (x, y) != BTVoid) {
			SetMazeBlock (x, y, BTFree);
		}
	}

	/* check if special extras is distributed immediately */
	if ((extraBlock == BTSpecial) && ((distribExtras == DEget) || (distribExtras == DEdouble))) {
		DistributeExtras (0, 0, -1, 0);
	}

	return extraBlock;
}								/* GetExtra */

/*
 * check if special extra are distributed
 */
XBBool
DistribSpecial (void)
{
	return (distribExtras == DEspecial);
}								/* DistribSpecial */

/*
 *
 */
static int
PutExtras (int freeBlocks, BMPosition * distPos, BMMapTile tile, int numExtras)
{
	int i, where;
	BMPosition swap;

	for (i = 0; (freeBlocks > 0) && (i < numExtras); i++) {
		where = GameRandomNumber (freeBlocks);
		SetMazeBlock (distPos[where].x, distPos[where].y, tile);
		freeBlocks--;
		/* this position is used */
		if (where != freeBlocks) {
			swap = distPos[where];
			distPos[where] = distPos[freeBlocks];
			distPos[freeBlocks] = swap;
		}
	}
	return freeBlocks;
}								/* PutExtras */

/*
 *
 */
void
DistributeExtras (int bombs, int range, int extras, int specials)
{
	int x, y;
	int i;
	int freeBlocks = 0;
	int numExtras = 0;
	static unsigned distExtra[MAZE_H];
	static BMPosition distPos[MAZE_W * MAZE_H];

	/* are there extras to distribute */
	if (bombs + range + extras + specials == 0) {
		return;
	}
	/* Create Extra Distribution Map */
	memset (distExtra, 0, sizeof (distExtra));
	/* First check for free Blocks */
	for (x = 0; x < MAZE_W; x++) {
		for (y = 0; y < MAZE_H; y++) {
			if (MazeTile (x, y) == BTBurned || MazeTile (x, y) == BTFree) {
				distExtra[y] |= (1 << x);
				freeBlocks++;
			}
		}
	}
	freeBlocks = CheckDistribExpl (distExtra, freeBlocks);
	if (freeBlocks <= 0) {
		return;
	}
	/* fill dist_koord array */
	i = 0;
	for (x = 0; x < MAZE_W; x++) {
		for (y = 0; y < MAZE_H; y++) {
			if (distExtra[y] & (1 << x)) {
				distPos[i].x = x;
				distPos[i].y = y;
				i++;
			}
		}
	}

	/* Distribute special extras */
	/* use -1 for direct distribution on get extra */
	switch (distribExtras) {
	case DEnone:
		numExtras = 0;
		break;
	case DEsingle:
		numExtras = (extras > 0) ? 1 : 0;
		break;
	case DEall:
		numExtras = (extras > 0) ? extras : 0;
		break;
	case DEspecial:
		numExtras = (specials + 2) / 3;
		break;
	case DEget:
		numExtras = (extras < 0) ? 1 : 0;
		break;
	case DEdouble:
		numExtras = (extras < 0) ? 2 : 0;
		break;
	}
	freeBlocks = PutExtras (freeBlocks, distPos, BTSpecial, numExtras);
	if (freeBlocks <= 0) {
		return;
	}
	/* distribute range extras */
	freeBlocks = PutExtras (freeBlocks, distPos, BTRange, range);
	if (freeBlocks <= 0) {
		return;
	}
	/* distribute bombs */
	freeBlocks = PutExtras (freeBlocks, distPos, BTBomb, bombs);
	if (freeBlocks <= 0) {
		return;
	}
}								/* DistributeExtras */

/*
 *
 */
void
BlastExtraBlock (int x, int y)
{
	switch (MazeTile (x, y)) {
		/* open extra block */
	case BTExtraOpen:
		SetMazeBlock (x, y, extra[x][y]);
		break;
		/* special extras are redistributed in DEget mode */
	case BTSpecial:
		if (DEget == distribExtras || DEdouble == distribExtras) {
			DistributeExtras (0, 0, -1, 0);
		}
		/* blast away extra and correct shadow */
	case BTSick:
	case BTBomb:
	case BTRange:
		SetMazeBlock (x, y, BTFree);
		break;
	default:
		break;
	}
}								/* BlastExtraBlock */

/*
 *
 */
void
CopyExplBlock (int x, int y, const int block[CHARH][CHARW])
{
	int xp, yp;

	for (xp = x; xp < x + CHARW; xp++) {
		for (yp = y; yp < y + CHARH; yp++) {
			explMaze[xp][yp] = block[yp - y][xp - x];
			explDirty |= (1 << yp);
			redrawMaze[yp] |= (1 << xp);
		}
	}
}								/* CopyExplBlock */

/*
 * end of file map.c
 */
