/*
 * cfg_player.c - player configuration data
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

#include "xblast.h"

/*
 * global variables
 */
static const char *defaultShape[NUM_DEFAULT_PLAYERS] = {
	"mecha", "wusel", "felix", "jedi", "kenny", "girl",
	"normal", "normal", "normal", "fat", "girl", "tall", "mecha"
};
static CFGPlayerGraphics defaultPlayerGraphics[NUM_DEFAULT_PLAYERS] = {
	{
	 ATOM_INVALID,
	 COLOR_ORANGE_RED, COLOR_LIGHT_SALMON, SET_COLOR (24, 8, 0), COLOR_BLACK,
	 COLOR_ORANGE_RED, SET_COLOR (0, 6, 10), COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 SET_COLOR (0, 31, 31), COLOR_LIGHT_SALMON, SET_COLOR (0, 15, 15), SET_COLOR (15, 0, 15),
	 SET_COLOR (15, 15, 0), SET_COLOR (0, 15, 31), COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 SET_COLOR (17, 0, 0), COLOR_LIGHT_SALMON, SET_COLOR (17, 0, 0), SET_COLOR (17, 0, 0),
	 SET_COLOR (27, 2, 7), SET_COLOR (15, 15, 15), COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 SET_COLOR (6, 6, 6), COLOR_LIGHT_SALMON, COLOR_BLACK, COLOR_BLACK,
	 SET_COLOR (7, 5, 3), SET_COLOR (14, 8, 3), COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 SET_COLOR (6, 25, 6), COLOR_LIGHT_SALMON, SET_COLOR (15, 0, 0), SET_COLOR (0, 0, 15),
	 SET_COLOR (31, 15, 15), COLOR_RED, COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 SET_COLOR (31, 13, 22), COLOR_LIGHT_SALMON, SET_COLOR (31, 0, 16), COLOR_DEEP_PINK,
	 SET_COLOR (27, 14, 18), SET_COLOR (31, 0, 16), COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 COLOR_TURQUOISE, COLOR_LIGHT_SALMON, COLOR_WHITE, COLOR_GRAY_75,
	 COLOR_GRAY_25, COLOR_ROYAL_BLUE, COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 COLOR_MIDNIGHT_BLUE, COLOR_LIGHT_SALMON, COLOR_NAVY_BLUE, COLOR_RED,
	 COLOR_ROYAL_BLUE, COLOR_GOLD, COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 COLOR_RED, COLOR_LIGHT_SALMON, COLOR_RED, COLOR_FOREST_GREEN,
	 COLOR_INDIAN_RED, COLOR_DARK_SEA_GREEN, COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 COLOR_YELLOW, COLOR_LIGHT_SALMON, COLOR_SPRING_GREEN, COLOR_ORANGE_RED,
	 COLOR_LIGHT_YELLOW, COLOR_ROYAL_BLUE, COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 COLOR_DEEP_PINK, COLOR_LIGHT_SALMON, COLOR_ORCHID, COLOR_SPRING_GREEN,
	 COLOR_ROYAL_BLUE, COLOR_DEEP_PINK, COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 COLOR_BLACK, COLOR_TAN, COLOR_BLACK, COLOR_ORANGE,
	 COLOR_BLACK, COLOR_ORANGE, COLOR_WHITE,
	 },
	{
	 ATOM_INVALID,
	 COLOR_DEEP_PINK, COLOR_LIGHT_SALMON, COLOR_BLACK, COLOR_GRAY_75,
	 COLOR_ROYAL_BLUE, COLOR_RED, COLOR_WHITE,
	 },
};


/*
 * local variables
 */
static DBRoot *dbLocal = NULL;
static DBRoot *dbRemote = NULL;


/* default values for new or empty configs */
static CFGPlayerGraphics newGfx = {
	ATOM_INVALID,
	COLOR_WHITE, COLOR_LIGHT_SALMON, COLOR_WHITE,
	COLOR_WHITE, COLOR_WHITE, COLOR_WHITE, COLOR_WHITE,
};
static CFGPlayerMessages newMsg = {
	NULL, NULL, NULL, NULL, NULL, NULL,
};
static CFGPlayerMisc newMisc = {
	XBFalse, 0, 4,
};
static CFGPlayerID newID = {
	-1, NULL
};

/* messages for default players */
static const CFGPlayerMessages defaultMessages[NUM_DEFAULT_PLAYERS] = {
	{
	 .msgWelcome = "Moin Moin",
	 .msgWinLevel = "*leans forward in concentration*",
	 .msgWinGame = "*takes picture*",
	 .msgLoseLevel = "Hrmpf",
	 },
	{
	 .msgWelcome = "HAAALLOO MUCKIS",
	 .msgWinGame = "Huch, schon gewonnen",
	 .msgLoseLife = "Och Schaaatz",
	 .msgLoseLevel = "Papa ist am gewinnen",
	 .msgLaola = "WUUUUUUUH",
	 },
	{
	 .msgWelcome = "Naaa",
	 .msgWinLevel = "wupp wupp",
	 .msgWinGame = "wupp wupp wupp",
	 .msgLoseLevel = "*raises eyebrow*",
	 },
	{
	 .msgWelcome = "Moin",
	 .msgWinLevel = "wichtig!",
	 .msgWinGame = "never in doubt",
	 .msgLoseLevel = "RNG carried",
	 .msgLoser = "unverdient",
	 },
	{
	 .msgWelcome = "Servus",
	 .msgWinLevel = "Das ist doch top.",
	 .msgWinGame = "GG EZ",
	 .msgLoseLevel = "Och Mensch.",
	 },
	{
	 .msgWelcome = "Halli Halloooo",
	 },
};

/* names for default players */
static const char *defaultName[NUM_DEFAULT_PLAYERS] = {
	"Karsten",
	"Tanja",
	"Merle",
	"Yannik",
	"Konni",
	"Rosalinda",
	"Olli",
	"Norbert",
	"Rodi",
	"Harald",
	"Alex",
	"Olaf",
	"StupidBot",
};

/* the default player who plays all bots */
#define DEFAULT_BOT 5


/*
 * convert type to database
 */
static DBRoot *
GetDB (CFGType cfgType)
{
	switch (cfgType) {
	case CT_Local:
		return dbLocal;
	case CT_Remote:
		return dbRemote;
	case CT_Demo:
		return dbDemo;
	default:
		return NULL;
	}
}								/* GetDB */

/*
 *
 */
const CFGPlayerGraphics *
DefaultPlayerGraphics (size_t i)
{
	assert (i < NUM_DEFAULT_PLAYERS);
	if (ATOM_INVALID == defaultPlayerGraphics[i].shape) {
		defaultPlayerGraphics[i].shape = GUI_StringToAtom (defaultShape[i]);
	}
	return defaultPlayerGraphics + i;
}								/* DefaultPlayerGraphics */

/*
 *
 */
static void
StoreAnyPlayerName (DBRoot * db, XBAtom atom, const char *name)
{
	DBSection *section;

	assert (name != NULL);
	assert (ATOM_INVALID != atom);

	section = DB_CreateSection (db, atom);
	assert (section != NULL);
	/* graphics */
	DB_CreateEntryString (section, atomName, name);
}								/* StorePlayerName */

/*
 *
 */
static void
StorePlayerName (CFGType cfgType, XBAtom atom, const char *name)
{
	StoreAnyPlayerName (GetDB (cfgType), atom, name);
}								/* StoreLocalPlayerName */

/*
 *
 */
static void
StoreAnyPlayerGraphics (DBRoot * db, XBAtom atom, const CFGPlayerGraphics * gfx)
{
	DBSection *section;

	assert (db != NULL);
	assert (gfx != NULL);
	assert (ATOM_INVALID != atom);

	section = DB_CreateSection (db, atom);
	assert (section != NULL);
	/* graphics */
	(void)DB_CreateEntryAtom (section, atomShape, gfx->shape);
	(void)DB_CreateEntryColor (section, atomHelmet, gfx->helmet);
	(void)DB_CreateEntryColor (section, atomFace, gfx->face);
	(void)DB_CreateEntryColor (section, atomBody, gfx->body);
	(void)DB_CreateEntryColor (section, atomArmsLegs, gfx->armsLegs);
	(void)DB_CreateEntryColor (section, atomHandsFeet, gfx->handsFeet);
	(void)DB_CreateEntryColor (section, atomBackpack, gfx->backpack);
}								/* StorePlayerGraphics */

/*
 *
 */
void
StorePlayerGraphics (CFGType cfgType, XBAtom atom, const CFGPlayerGraphics * gfx)
{
	StoreAnyPlayerGraphics (GetDB (cfgType), atom, gfx);
}								/* StoreLocalPlayerGraphics */

/*
 *
 */
static XBBool
RetrieveAnyPlayerGraphics (const DBRoot * db, XBAtom atom, XBColor teamColor,
						   CFGPlayerGraphics * gfx)
{
	const DBSection *section;

	assert (db != NULL);
	assert (gfx != NULL);
	/* set to defaults */
	*gfx = newGfx;
	/* find section for player */
	section = DB_GetSection (db, atom);
	if (NULL == section) {
		return XBFalse;
	}
	(void)DB_GetEntryAtom (section, atomShape, &gfx->shape);
	(void)DB_GetEntryColor (section, atomHelmet, &gfx->helmet);
	(void)DB_GetEntryColor (section, atomFace, &gfx->face);
	(void)DB_GetEntryColor (section, atomBody, &gfx->body);
	(void)DB_GetEntryColor (section, atomArmsLegs, &gfx->armsLegs);
	(void)DB_GetEntryColor (section, atomHandsFeet, &gfx->handsFeet);
	(void)DB_GetEntryColor (section, atomBackpack, &gfx->backpack);
	/* set white color */
	gfx->white = COLOR_WHITE;
	/* save original colors */
	gfx->bodySave = gfx->body;
	gfx->handsFeetSave = gfx->handsFeet;
	/* set team colors */
	if (teamColor != COLOR_INVALID) {
		/* KOEN */
		gfx->body = teamColor;
		gfx->handsFeet = teamColor;
	}
	/* that's all */
	return XBTrue;
}								/* RetrievePlayerGraphics */

/*
 * retrieve indexed player graphics
 */
XBBool
RetrievePlayerGraphics (CFGType cfgType, XBAtom atom, XBColor teamColor, CFGPlayerGraphics * gfx)
{
	return RetrieveAnyPlayerGraphics (GetDB (cfgType), atom, teamColor, gfx);
}								/* RetrievePlayerGraphics */

/*
 * store a signle message
 */
static void
StoreMessage (DBSection * section, XBAtom atom, const char *text)
{
	if (NULL != text) {
		DB_CreateEntryString (section, atom, text);
	}
	else {
		DB_DeleteEntry (section, atom);
	}
}								/* StoreMessage */

/*
 *
 */
static void
StoreAnyPlayerMessages (DBRoot * db, XBAtom atom, const CFGPlayerMessages * msg)
{
	DBSection *section;

	assert (db != NULL);
	assert (ATOM_INVALID != atom);
	assert (msg != NULL);

	section = DB_CreateSection (db, atom);
	assert (section != NULL);
	/* messages */
	StoreMessage (section, atomMsgWinLevel, msg->msgWinLevel);
	StoreMessage (section, atomMsgWinGame, msg->msgWinGame);
	StoreMessage (section, atomMsgLoseLife, msg->msgLoseLife);
	StoreMessage (section, atomMsgLoseLevel, msg->msgLoseLevel);
	StoreMessage (section, atomMsgGloat, msg->msgGloat);
	StoreMessage (section, atomMsgLaola, msg->msgLaola);
	StoreMessage (section, atomMsgLoser, msg->msgLoser);
	StoreMessage (section, atomMsgWelcome, msg->msgWelcome);
}								/* StorePlayerMessages */

/*
 *
 */
void
StorePlayerMessages (CFGType cfgType, XBAtom atom, const CFGPlayerMessages * msg)
{
	StoreAnyPlayerMessages (GetDB (cfgType), atom, msg);
}								/* StoreLocalPlayerMessages */

/*
 *
 */
static XBBool
RetrieveAnyPlayerMessages (const DBRoot * db, XBAtom atom, CFGPlayerMessages * msg)
{
	const DBSection *section;

	assert (db != NULL);
	assert (msg != NULL);
	/* set to defaults */
	*msg = newMsg;
	/* find section for player */
	section = DB_GetSection (db, atom);
	if (NULL == section) {
		return XBFalse;
	}
	(void)DB_GetEntryString (section, atomMsgWinLevel, &msg->msgWinLevel);
	(void)DB_GetEntryString (section, atomMsgWinGame, &msg->msgWinGame);
	(void)DB_GetEntryString (section, atomMsgLoseLife, &msg->msgLoseLife);
	(void)DB_GetEntryString (section, atomMsgLoseLevel, &msg->msgLoseLevel);
	(void)DB_GetEntryString (section, atomMsgGloat, &msg->msgGloat);
	(void)DB_GetEntryString (section, atomMsgLaola, &msg->msgLaola);
	(void)DB_GetEntryString (section, atomMsgLoser, &msg->msgLoser);
	(void)DB_GetEntryString (section, atomMsgWelcome, &msg->msgWelcome);
	/* that's all */
	return XBTrue;
}								/* RetrievePlayerMessages */

/*
 * retrieve messages for local players
 */
XBBool
RetrievePlayerMessages (CFGType cfgType, XBAtom atom, CFGPlayerMessages * msg)
{
	return RetrieveAnyPlayerMessages (GetDB (cfgType), atom, msg);
}								/* RetrievePlayerMessages */

/*
 * store misc player options
 */
static void
StoreAnyPlayerMisc (DBRoot * db, XBAtom atom, const CFGPlayerMisc * misc)
{
	DBSection *section;

	assert (db != NULL);
	assert (misc != NULL);
	assert (ATOM_INVALID != atom);
	section = DB_CreateSection (db, atom);
	assert (section != NULL);
	/* store data */
	DB_CreateEntryBool (section, atomUseStopKey, misc->useStopKey);
	DB_CreateEntryInt (section, atomTurnStepKeyboard, misc->turnStepKeyboard);
	DB_CreateEntryInt (section, atomTurnStepJoystick, misc->turnStepJoystick);
}								/* StorePlayerMisc */

/*
 * store misc player options
 */
void
StorePlayerMisc (CFGType cfgType, XBAtom atom, const CFGPlayerMisc * misc)
{
	StoreAnyPlayerMisc (GetDB (cfgType), atom, misc);
}								/* StoreLocalPlayerMisc */

/*
 * retrive misc player data
 */
static XBBool
RetrieveAnyPlayerMisc (const DBRoot * db, XBAtom atom, CFGPlayerMisc * misc)
{
	const DBSection *section;

	assert (db != NULL);
	assert (misc != NULL);
	/* set default values */
	*misc = newMisc;
	/* find section for player */
	section = DB_GetSection (db, atom);
	if (NULL == section) {
		return XBFalse;
	}
	/* store data */
	(void)DB_GetEntryBool (section, atomUseStopKey, &misc->useStopKey);
	(void)DB_GetEntryInt (section, atomTurnStepKeyboard, &misc->turnStepKeyboard);
	(void)DB_GetEntryInt (section, atomTurnStepJoystick, &misc->turnStepJoystick);
	return XBTrue;
}								/* RetrievePlayerMisc */

/*
 * retrieve misc player data
 */
XBBool
RetrievePlayerMisc (CFGType cfgType, XBAtom atom, CFGPlayerMisc * misc)
{
	return RetrieveAnyPlayerMisc (GetDB (cfgType), atom, misc);
}								/* RetrieveLocalPlayerMisc */

/*
 * save player config at once
 */
void
StorePlayer (CFGType cfgType, XBAtom atom, const CFGPlayer * cfg)
{
	assert (NULL != cfg);

	StorePlayerGraphics (cfgType, atom, &cfg->graphics);
	StorePlayerMessages (cfgType, atom, &cfg->messages);
	StorePlayerMisc (cfgType, atom, &cfg->misc);
	StorePlayerID (cfgType, atom, &cfg->id);
	StorePlayerName (cfgType, atom, cfg->name);
}								/* StorePlayer */

/*
 * load player config at once
 */
XBBool
RetrievePlayer (CFGType cfgType, XBAtom atom, XBColor color, CFGPlayer * cfg)
{
	XBBool result = XBTrue;

	assert (NULL != cfg);

	if (!RetrievePlayerGraphics (cfgType, atom, color, &cfg->graphics)) {
		result = XBFalse;
	}
	if (!RetrievePlayerMessages (cfgType, atom, &cfg->messages)) {
		result = XBFalse;
	}
	if (!RetrievePlayerMisc (cfgType, atom, &cfg->misc)) {
		result = XBFalse;
	}
	if (!RetrievePlayerID (cfgType, atom, &cfg->id)) {
		result = XBFalse;
	}
	cfg->name = GetPlayerName (cfgType, atom);
	return result;
}								/* RetrievePlayer */

/*
 * store one of the default players
 */
static void
StoreDefaultPlayer (int i)
{
	XBAtom atom = GUI_StringToAtom (defaultName[i]);

	StorePlayerName (CT_Local, atom, defaultName[i]);
	StorePlayerGraphics (CT_Local, atom, DefaultPlayerGraphics (i));
	StorePlayerMisc (CT_Local, atom, &newMisc);
	StorePlayerMessages (CT_Local, atom, defaultMessages + i);
	StorePlayerID (CT_Local, atom, &newID);
}								/* StoreDefaultPlayer */

/*
 * name of the player who plays all bots
 */
const char *
GetBotName (void)
{
	return defaultName[DEFAULT_BOT];
}								/* GetBotName */

/*
 * init and load player config
 */
void
LoadPlayerConfig (void)
{
	int i;

	/* set default values */
	newGfx.shape = GUI_StringToAtom ("normal");
	/* initialize remote databse */
	dbRemote = DB_Create (DT_Config, atomRemotePlayer);
	assert (dbRemote != NULL);
	/* initialiaze config database */
	dbLocal = DB_Create (DT_Config, atomPlayer);
	assert (dbLocal != NULL);
	Dbg_Config ("loading local player configs\n");
	if (DB_Load (dbLocal)) {
		/* games with bots need their player, also in older configs */
		if (NULL == DB_GetSection (dbLocal, GUI_StringToAtom (GetBotName ()))) {
			StoreDefaultPlayer (DEFAULT_BOT);
			DB_Store (dbLocal);
		}
		return;
	}
	Dbg_Config ("failed to load player config, setting defaults\n");
	/* set some useful default values */
	for (i = 0; i < NUM_DEFAULT_PLAYERS; i++) {
		StoreDefaultPlayer (i);
	}
	DB_Store (dbLocal);
}								/* InitPlayerConfig */

/*
 * finish player config
 */
void
SavePlayerConfig (void)
{
	assert (dbLocal != NULL);
	if (DB_Changed (dbLocal)) {
		Dbg_Config ("saving local player configs\n");
		DB_Store (dbLocal);
	}
#ifdef DEBUG
	assert (dbRemote != NULL);
	if (DB_Changed (dbRemote)) {
		Dbg_Config ("saving remote player configs\n");
		DB_Store (dbRemote);
	}
#endif
}								/* SavePlayerConfig */

/*
 *
 */
void
FinishPlayerConfig (void)
{
	if (NULL != dbLocal) {
		DB_Delete (dbLocal);
		dbLocal = NULL;
	}
	if (NULL != dbRemote) {
		DB_Delete (dbRemote);
		dbRemote = NULL;
	}
	Dbg_Config ("player configs cleared\n");
}								/* FinishPlayerConfig */

/*
 * get number of configs stored
 */
int
GetNumPlayerConfigs (CFGType cfgType)
{
	return DB_NumSections (GetDB (cfgType));
}								/* GetNumPlayerConfigs */

/*
 * index atoms for player config
 */
XBAtom
GetPlayerAtom (CFGType cfgType, int i)
{
	return DB_IndexSection (GetDB (cfgType), i);
}								/* GetPlayerConfigName */

/*
 * get name of player
 */
static const char *
GetAnyPlayerName (DBRoot * db, XBAtom atom)
{
	const DBSection *section;
	const char *s;

	assert (NULL != db);
  /*---*/
	section = DB_GetSection (db, atom);
	if (NULL == section) {
		return NULL;
	}
	while (!DB_GetEntryString (section, atomName, &s)) {
		const char *name = GUI_AtomToString (atom);
		DB_CreateEntryString (DB_CreateSection (db, atom), atomName, name);
	}
	return s;
}								/* GetPlayerName */

/*
 * get name of player
 */
const char *
GetPlayerName (CFGType cfgType, XBAtom atom)
{
	return GetAnyPlayerName (GetDB (cfgType), atom);
}								/* GetLocalPlayerName */

/*
 * XBCC
 */
static void
StoreAnyPlayerID (DBRoot * db, XBAtom atom, const CFGPlayerID * id)
{
	DBSection *section;

	assert (db != NULL);
	assert (id != NULL);
	assert (ATOM_INVALID != atom);

	section = DB_CreateSection (db, atom);
	assert (section != NULL);
	/* graphics */
	StoreMessage (section, atomPass, id->pass);
	(void)DB_CreateEntryInt (section, atomPID, id->PID);
}								/* StorePlayerGraphics */

/*
 *
 */
void
StorePlayerID (CFGType cfgType, XBAtom atom, const CFGPlayerID * id)
{
	StoreAnyPlayerID (GetDB (cfgType), atom, id);
}								/* StoreLocalPlayerGraphics */

/*
 *
 */
static XBBool
RetrieveAnyPlayerID (const DBRoot * db, XBAtom atom, CFGPlayerID * id)
{
	const DBSection *section;

	assert (db != NULL);
	assert (id != NULL);
	/* set to defaults */
	*id = newID;
	/* find section for player */
	section = DB_GetSection (db, atom);
	if (NULL == section) {
		return XBFalse;
	}
	/* set default PID to invalid */
	id->PID = -1;
	(void)DB_GetEntryString (section, atomPass, &id->pass);
	(void)DB_GetEntryInt (section, atomPID, &id->PID);
	/* that's all */
	return XBTrue;
}								/* RetrievePlayerMessages */

/*
 * retrieve messages for local players
 */
XBBool
RetrievePlayerID (CFGType cfgType, XBAtom atom, CFGPlayerID * id)
{
	return RetrieveAnyPlayerID (GetDB (cfgType), atom, id);
}								/* RetrievePlayerMessages */

/* XBCC */

/*
 * delete a new player
 */
void
DeletePlayerConfig (CFGType cfgType, XBAtom atom)
{
	DB_DeleteSection (GetDB (cfgType), atom);
}								/* DeletePlayerConfig */

/*
 * create new player config
 */
static XBAtom
CreatePlayerConfig (CFGType cfgType, const char *name, const CFGPlayerGraphics * cfgGfx,
					const CFGPlayerMessages * cfgMsg, const CFGPlayerMisc * cfgMisc,
					const CFGPlayerID * cfgID)
{
	XBAtom atom;

	/* sanity checks */
	assert (NULL != name);
	assert (NULL != cfgGfx);
	assert (NULL != cfgMsg);
	assert (NULL != cfgMisc);
	assert (NULL != cfgID);
	/* convert name to atom */
	atom = GUI_StringToAtom (name);
	assert (ATOM_INVALID != atom);
	/* look for config with the same name */
	if (NULL != GetPlayerName (cfgType, atom) || strlen (name) == 0) {
		return ATOM_INVALID;
	}
	/* create new dataset */
	StorePlayerName (cfgType, atom, name);
	StorePlayerGraphics (cfgType, atom, cfgGfx);
	StorePlayerMessages (cfgType, atom, cfgMsg);
	StorePlayerMisc (cfgType, atom, cfgMisc);
	StorePlayerID (cfgType, atom, cfgID);
	/* that's all */
	return atom;
}								/* CopyPlayerConfig */

/*
 * create a new player
 */
XBAtom
CreateNewPlayerConfig (CFGType cfgType, const char *name)
{
	CFGPlayerGraphics cfgGfx = newGfx;

	/* use random colors */
	cfgGfx.helmet = RandomColor ();
	cfgGfx.body = RandomColor ();
	cfgGfx.handsFeet = RandomColor ();
	cfgGfx.armsLegs = RandomColor ();
	cfgGfx.backpack = RandomColor ();

	return CreatePlayerConfig (cfgType, name, &cfgGfx, &newMsg, &newMisc, &newID);
}								/* CreatePlayerConfig */

/*
 * rename existing player
 */
XBAtom
RenamePlayerConfig (CFGType cfgType, XBAtom atom, const char *name)
{
	CFGPlayer cfgPlayer;
	XBAtom newAtom;

	/* sanity check */
	assert (atom != ATOM_INVALID);
	assert (name != NULL);
	/* retrieve existing player configs */
	(void)RetrievePlayer (cfgType, atom, COLOR_INVALID, &cfgPlayer);
	/* create new player with it */
	newAtom =
		CreatePlayerConfig (cfgType, name, &cfgPlayer.graphics, &cfgPlayer.messages,
							&cfgPlayer.misc, &cfgPlayer.id);
	if (newAtom != atom) {
		if (newAtom != ATOM_INVALID) {
			/* if successful, delete old entry */
			DB_DeleteSection (dbLocal, atom);
		}
		return newAtom;
	}
	return atom;
}								/* RenameLocalPlayerConfig */

/*
 * compare to graphics sets
 */
XBBool
ComparePlayerGraphics (const CFGPlayerGraphics * a, const CFGPlayerGraphics * b)
{
	assert (a != NULL);
	assert (b != NULL);
	return (a->shape == b->shape &&
			a->helmet == b->helmet &&
			a->face == b->face &&
			a->body == b->body &&
			a->handsFeet == b->handsFeet &&
			a->armsLegs == b->armsLegs && a->backpack == b->backpack);
}								/* ComparePlayerGraphics */

/*
 * put player config into telegram send queue
 */
static XBBool
SendAnyPlayerConfig (const DBRoot * db, XBSndQueue * queue, XBTeleCOT cot, XBTeleIOB iob,
					 XBAtom atom, XBBool toCentral)
{
	const DBSection *section;
	int i, k, l;
	size_t len;
	XBTelegram *tele;
	char tmp[TELEGRAM_TEXT_SIZE];
	const char *pass;

	assert (db != NULL);
	assert (queue != NULL);
	/* get section with player data */
	section = DB_GetSection (db, atom);
	if (NULL == section) {
		return XBFalse;
	}
	/* now print and send data */
	i = 0;
	pass = GUI_AtomToString (atomPass);	// XBCC
	l = strlen (pass);
	while (0 < (len = DB_PrintEntry (tmp, sizeof (tmp), section, i))) {
		k = strncmp (pass, tmp, l) == 0;
		if ((k && toCentral) || !k) {	// XBCC only send password to central
			tele = Net_CreateTelegram (cot, XBT_ID_PlayerConfig, iob, tmp, len + 1);
			assert (tele != NULL);
			Net_SendTelegram (queue, tele);
		}
		i++;
	}
	/* no data means end of section */
	tele = Net_CreateTelegram (cot, XBT_ID_PlayerConfig, iob, NULL, 0);
	assert (tele != NULL);
	Net_SendTelegram (queue, tele);
	return XBTrue;
}								/* SendAnyPlayerConfig */

/*
 * put player config into telegram send queue
 */
XBBool
SendPlayerConfig (CFGType cfgType, XBSndQueue * queue, XBTeleCOT cot, XBTeleIOB iob, XBAtom atom,
				  XBBool toCentral)
{
	return SendAnyPlayerConfig (GetDB (cfgType), queue, cot, iob, atom, toCentral);
}								/* SendLocalPlayerConfig */

/*
 * add entry line to player config
 */
void
AddToPlayerConfig (CFGType cfgType, XBAtom atom, const char *line)
{
	DBRoot *db;
	DBSection *section;

	/* sanity check */
	assert (ATOM_INVALID != atom);
	/* get database */
	db = GetDB (cfgType);
	assert (NULL != db);
	/* create new player section */
	section = DB_CreateSection (db, atom);
	assert (NULL != section);
	/* add line */
	(void)DB_ParseEntry (section, line);
}								/* AddToPlayerConfig */

/*
 * end of file cfg_player.c
 */
