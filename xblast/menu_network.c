/*
 * file menu_network.c - user interface for setting up networks games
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
 * shared data for all menus
 */

/*
 * local constants
 */
#define ANIME_LENGTH 4

/*
 * local variables
 */

/* server configuration */
static char serverName[128];
static int serverPort;
static char serverGame[48];
static CFGGameHost cfgServer;
static CFGGameHost cfgServerhis[10];

/* host data */
static char *hostName[MAX_HOSTS];
static unsigned hostComplete[MAX_HOSTS];
static MENU_ID hostItem[MAX_HOSTS];
/* player data */
static const char *playerName[MAX_HOSTS][NUM_LOCAL_PLAYER];
static XBBool playerValid[MAX_HOSTS][NUM_LOCAL_PLAYER];
static CFGPlayerGraphics playerGfx[MAX_HOSTS][NUM_LOCAL_PLAYER];
static const CFGPlayerGraphics *pPlayerGfx[NUM_LOCAL_PLAYER];
static BMSpriteAnimation playerAnime[ANIME_LENGTH] = {
	SpriteStopDown, SpriteWinner3, SpriteWinner2, SpriteWinner,
};

/* team data */
static int teamMode = 0;
static MENU_ID teamItem[MAX_HOSTS][NUM_LOCAL_PLAYER];
/* whether the players of the match are shown, not a single one */
static XBBool showLineup = XBTrue;
/* network games */
static const XBNetworkGame *networkGame[NUM_SEARCH_ROWS];
static XBNetworkGame **networkGamehis = NULL;
static MENU_ID networkItem[NUM_SEARCH_ROWS];
static XBAtom networkAtom;

/****************************************************
 * shared functions for client and server wait menu *
 ****************************************************/

static XBBool ButtonRefreshSearchLan (void *par);

/*
 * free hostnames, only use after ServerInit or ClientInit
 */
static void
ClearHostNames (void)
{
	int i;
	for (i = 0; i < MAX_HOSTS; i++) {
		if (NULL != hostName[i]) {
			free (hostName[i]);
			hostName[i] = NULL;
		}
	}
}								/* ClearHostNames */

/*
 * tell the user that the host in cfgServer cannot be reached
 */
static void
ReportConnectError (void)
{
	GUI_ErrorMessage ("Connection to %s:%hu failed", cfgServer.name, cfgServer.port);
}								/* ReportConnectError */

/*
 * send a host state request, client or server
 */
static void
SendHostStateReq (unsigned id, unsigned state)
{
	switch (Network_GetType ()) {
	case XBNT_Server:
		Server_ReceiveHostStateReq (0, id, state);
		break;
	case XBNT_Client:
		Client_SendHostStateReq (id, state);
		break;
	default:
		Dbg_Out ("failed to queue host state request, unsupported network type\n");
	}
}								/* SendHostStateReq */


/*
 * update display pointer for player sprite
 */
static void
UpdatePlayerDisplay (unsigned id, unsigned player)
{
	switch (Network_GetTeamState (id, player)) {
	case XBTS_Invalid:
	case XBTS_Out:
		pPlayerGfx[player] = NULL;
		break;
	default:
		pPlayerGfx[player] = &playerGfx[id][player];
		break;
	}
}								/* UpdatePlayerDisplay */

/* classic display and request handling */

/*
 * team change handler - handle local changes of team states
 */
static XBBool
TeamChangeLocal (unsigned id, unsigned player, XBTeamState * cur)
{
	assert (id < MAX_HOSTS);
	assert (player < NUM_LOCAL_PLAYER);
	switch (Network_GetType ()) {
	case XBNT_Server:
		/* cycle to next team, invalid sets player out */
		*cur = (*cur == NUM_XBTS - 1) ? XBTS_None : *cur + 1;
		Server_ReceiveTeamStateReq (0, id, player, *cur);
		return XBTrue;
	default:
		/* do not allow team change for clients */
		return XBFalse;
	}
}								/* TeamChangeLocal */

/*
 * team update handler - handle team state receive
 */
static XBBool
TeamStateUpdate (unsigned id, unsigned player, XBTeamState * cur, XBTeamState * req)
{
	XBTeamState newteam;
	assert (id < MAX_HOSTS);
	assert (player < NUM_LOCAL_PLAYER);
	newteam = Network_GetTeamState (id, player);
	/* set correct colors for player if team changed */
	if (*cur != newteam) {
		*cur = newteam;
		switch (newteam) {
		case XBTS_None:
			/* restore original colors */
			playerGfx[id][player].body = playerGfx[id][player].bodySave;
			playerGfx[id][player].handsFeet = playerGfx[id][player].handsFeetSave;
			break;
		default:
			/* team colors */
			playerGfx[id][player].body = teamColors[newteam];
			playerGfx[id][player].handsFeet = teamColors[newteam];
			break;
		}
		return XBTrue;
	}
	return XBFalse;
}								/* TeamStateUpdate */

/*
 * handle host state changes - local changes
 */
static XBBool
HostChangeLocal (unsigned id, XBHostState * cur)
{
	assert (id < MAX_HOSTS);
	switch (Network_GetType ()) {
	case XBNT_Server:
		/* server menu */
		switch (Network_GetHostState (id)) {
		case XBHS_Server:
			/* request for host marked as server */
			assert (id == 0);
			switch (*cur) {
			case XBHS_Ready:
				*cur = XBHS_None;
				break;
			default:
				*cur = XBHS_Ready;
				break;
			}
			break;
		case XBHS_In:
			/* request for host marked in */
			assert (id > 0);
			switch (*cur) {
			case XBHS_Out:
				*cur = XBHS_None;
				break;
			default:
				*cur = XBHS_Out;
				break;
			}
			break;
		case XBHS_Ready:
			/* request for host marked ready */
			switch (*cur) {
			case XBHS_Server:
				*cur = XBHS_None;
				break;
			case XBHS_Out:
				*cur = XBHS_None;
				break;
			default:
				*cur = (id == 0) ? XBHS_Server : XBHS_Out;
				break;
			}
			break;
		case XBHS_Out:
			/* request for host marked out */
			assert (id > 0);
			switch (*cur) {
			case XBHS_In:
				*cur = XBHS_None;
				break;
			default:
				*cur = (hostComplete[id] == 0) ? XBHS_In : XBHS_Wait;
				break;
			}
			break;
		case XBHS_Wait:
			/* request for host marked waiting */
			assert (id > 0);
			switch (*cur) {
			case XBHS_Out:
				*cur = XBHS_None;
				break;
			default:
				*cur = XBHS_Out;
				break;
			}
			break;
		default:
			return XBFalse;
		}
		Server_ReceiveHostStateReq (0, id, *cur);
		return XBTrue;
	case XBNT_Client:
		if (id == Network_LocalHostId ()) {
			/* request for local host item */
			switch (Network_GetHostState (id)) {
			case XBHS_In:
				assert (id > 0);
				switch (*cur) {
				case XBHS_Ready:
					*cur = XBHS_None;
					break;
				default:
					*cur = XBHS_Ready;
					break;
				}
				break;
			case XBHS_Ready:
				switch (*cur) {
				case XBHS_In:
					*cur = XBHS_None;
					break;
				default:
					*cur = XBHS_In;
					break;
				}
				break;
			case XBHS_Out:
				switch (*cur) {
				case XBHS_In:
					*cur = XBHS_Ready;
					break;
				case XBHS_Ready:
					*cur = XBHS_None;
					break;
				default:
					*cur = XBHS_In;
					break;
				}
				break;
			default:
				return XBFalse;
			}
			Client_SendHostStateReq (id, *cur);
			return XBTrue;
		}
		return XBFalse;
	default:
		Dbg_Out ("local host change failed, unsupported network type\n");
		return XBFalse;
	}
}								/* HostChangeLocal */

/*
 * handle host state update requests
 */
static XBBool
HostStateUpdate (unsigned id, XBHostState * cur, XBHostState * req, int *ping)
{
	XBHostState newstate;
	XBHostState *newreq;
	int newping = -1;
	unsigned i;
	XBBool chg = XBFalse;
	assert (id < MAX_HOSTS);
	newping = Network_GetPingTime (id);
	newstate = Network_GetHostState (id);
	newreq = Network_GetHostStateReq (id);
	/* check state change */
	if (*cur != newstate) {
		*cur = newstate;
		chg = XBTrue;
	}
	/* check ping change */
	if (newping != *ping) {
		*ping = newping;
		chg = XBTrue;
	}
	/* check requests change if necessary */
	for (i = 0; i < MAX_HOSTS; i++) {
		if (req[i] != newreq[i]) {
			req[i] = newreq[i];
			chg = XBTrue;
		}
	}
	return chg;
}								/* HostStateUpdate  */


/*
 * count valid players for a specific host
 */
static unsigned
CountHostPlayers (unsigned id)
{
	unsigned p, cnt = 0;
	assert (id < MAX_HOSTS);
	for (p = 0; p < NUM_LOCAL_PLAYER; p++) {
		if (playerValid[id][p]) {
			cnt += 1;
		}
	}
	return cnt;
}								/* CountPlayers */

/*
 * create player graphics in menu for client and server
 */
static void
CreatePlayerItems (void)
{
	int i;
	for (i = 0; i < NUM_LOCAL_PLAYER; i++) {
		MenuAddPlayer (PLAYER_LEFT (i, NUM_LOCAL_PLAYER), PLAYER_TOP, PLAYER_WIDTH, i,
					   pPlayerGfx + i, -ANIME_LENGTH, playerAnime);
	}
}								/* CreatePlayerItems */

/*
 * show the players of the match: real players first, then bots for the free places
 */
static void
ShowLineup (void)
{
	CFGGamePlayers cfg;
	unsigned id, pl, num = 0;
	int bots;

	memset (pPlayerGfx, 0, sizeof (pPlayerGfx));
	for (bots = 0; bots < 2; bots++) {
		for (id = 0; id < MAX_HOSTS; id++) {
			if (!RetrieveGamePlayers (CT_Remote, LOCALGAMECONFIG (id), &cfg)) {
				continue;
			}
			for (pl = 0; pl < cfg.num && pl < NUM_LOCAL_PLAYER; pl++) {
				switch (Network_GetTeamState (id, pl)) {
				case XBTS_Invalid:
				case XBTS_Out:
					continue;
				default:
					break;
				}
				if (playerValid[id][pl] && bots == (XBPC_Bot == cfg.control[pl])
					&& num < NUM_LOCAL_PLAYER && num < (unsigned)GetMaxPlayers ()) {
					pPlayerGfx[num++] = &playerGfx[id][pl];
				}
			}
		}
	}
}								/* ShowLineup */

/*
 * team focus handler - focus changed to id(player)
 */
static void
TeamFocus (unsigned id, unsigned player)
{
	assert (id < MAX_HOSTS);
	assert (player < NUM_LOCAL_PLAYER);
	showLineup = XBFalse;
	memset (pPlayerGfx, 0, sizeof (pPlayerGfx));
	UpdatePlayerDisplay (id, player);
}								/* TeamFocus */


/*
 * create SMPF team items in menu
 */
static void
CreateTeamItems (void)
{
	int x, y;
	int client = 0;
	int c = MENU_TOP;
	int r = MENU_TOP;
	int p;
	
if(GetMaxPlayers()!=6){
	r -= CELL_H;
	for (client = 0; client < MAX_PLAYER; client++) {
		if (client % 3 == 0) {
			c = 5 * CELL_W / 2;
			r += CELL_H;
		}
		else {
			c += 4 * CELL_W;
		}
		for (p = 0; p < 2; p++) {
			teamItem[client][p] =
				MenuAddTeam (c + 1 * CELL_W, r + (2 + p) * CELL_H / 2, 2 * CELL_W, client, p,
							 TeamFocus, TeamChangeLocal, TeamStateUpdate);
			if (!playerValid[client][p]) {
				MenuSetActive (teamItem[client][p], XBFalse);
			}
		}
	}
}else{

	for (y = 0; y < 3; y++) {
		c = 3 * CELL_W / 2;
		for (x = 0; x < 2; x++) {
			/* host */
			for (p = 0; p < 2; p++) {
				teamItem[client][p] =
					MenuAddTeam (c + 2 * CELL_W, r + (2 + p) * CELL_H / 2, 3 * CELL_W, client, p,
								 TeamFocus, TeamChangeLocal, TeamStateUpdate);
				if (!playerValid[client][p]) {
					MenuSetActive (teamItem[client][p], XBFalse);
				}
			}
			client++;
			c += 6 * CELL_W;
		}
		r += 2 * CELL_H;
	}
}
}								/* CreateTeamItems */


/*
 * focus changed to host item, non-SMPF
 */
static void
HostFocus (unsigned id)
{
	assert (id < MAX_HOSTS);
	showLineup = XBTrue;
	ShowLineup ();
}								/* HostFocus */


/*
 * create SMPF host items in menu
 */
static void
CreateHostItems (XBBool server)
{
  int x,y;
	int client = 0;
	int c = MENU_TOP;
	int r = MENU_TOP;
if(GetMaxPlayers()!=6){
	r -= CELL_H;
	for (client = 0; client <  GetMaxPlayers(); client++) {
		if (client % 3 == 0) {
			c = 5 * CELL_W / 2;
			r += CELL_H;
		}
		else {
			c += 4 * CELL_W;
		}
		MenuAddTag (c - 2 * CELL_W / 2, r + 2 * CELL_H / 2, 2 * CELL_W, &playerName[client][0]);
		MenuAddTag (c - 2 * CELL_W / 2, r + 3 * CELL_H / 2, 2 * CELL_W, &playerName[client][1]);
	}
	CreateTeamItems ();
}else{	for (y = 0; y < GetMaxPlayers()  / 2; y++) {
		c = 3 * CELL_W / 2;
		for (x = 0; x < 2; x++) {
			hostItem[client] =
				MenuAddHost (c + 1 * CELL_W, r, 4 * CELL_W, client, (const char **)hostName,
							 HostFocus, HostChangeLocal, HostStateUpdate);
			if (CountHostPlayers (client) == 0) {
				MenuSetActive (hostItem[client], XBFalse);
			}
			MenuAddTag (c, r + 2 * CELL_H / 2, 2 * CELL_W, &playerName[client][0]);
			MenuAddTag (c, r + 3 * CELL_H / 2, 2 * CELL_W, &playerName[client][1]);
			client++;
			c += 6 * CELL_W;
		}
		r += 2 * CELL_H;
	}
	CreateTeamItems ();
}
}								/* CreateHostItems */


/*
 * handle network event "game config", client or server
 */
static void
HandleGameConfig (unsigned clientID)
{
	int i;
	CFGGamePlayers cfgPlayers;
	assert (clientID < MAX_HOSTS);
	Dbg_Out ("host #%u sent game config\n", clientID);
	/* free old host name, if necessary */
	if (NULL != hostName[clientID]) {
		free (hostName[clientID]);
	}
	/* set host name from Remote Database */
	hostName[clientID] = DupString (GetHostName (CT_Remote, LOCALGAMECONFIG (clientID)));
	Dbg_Out ("hostname %u= %s\n", clientID, hostName[clientID]);
	/* retrieve config data */
	if (RetrieveGamePlayers (CT_Remote, LOCALGAMECONFIG (clientID), &cfgPlayers)) {
		Dbg_Out ("expecting %u players at host #%u\n", cfgPlayers.num, clientID);
		/* set up completeness check */
		hostComplete[clientID] = (1 << 0);
		for (i = 0; i < cfgPlayers.num && i < NUM_LOCAL_PLAYER; i++) {
			if (ATOM_INVALID == cfgPlayers.player[i]) {
				break;
			}
			hostComplete[clientID] |= (1 << (i + 1));
		}
		SendHostStateReq (clientID, XBHS_Wait);
		MenuSetActive (hostItem[clientID], XBTrue);
	}
	else {
		Dbg_Out ("game config error for host %u\n", clientID);
		SendHostStateReq (clientID, XBHS_None);
	}
}								/* HandleGameConfig */

/*
 * handle network event "player config", client or server
 */
static void
HandlePlayerConfig (unsigned clientID, int player)
{
	XBAtom playerAtom;
	assert (clientID < MAX_HOSTS);
	assert (player >= 0);
	assert (player < NUM_LOCAL_PLAYER);
	/* get player atom */
	playerAtom = Network_GetPlayer (clientID, player);
	/* host still connected? */
	if (playerAtom == ATOM_INVALID) {
		Dbg_Out ("player config event ignored for host %u\n", clientID);
		return;
	}
	Dbg_Out ("receiving player config for %u(%u)\n", clientID, player);
	/* get player data */
	playerName[clientID][player] = GetPlayerName (CT_Remote, playerAtom);
	playerValid[clientID][player] = XBTrue;
	RetrievePlayerGraphics (CT_Remote, playerAtom, COLOR_INVALID, &playerGfx[clientID][player]);
	MenuSetActive (teamItem[clientID][player], XBTrue);
	/* check completeness and ping */
	hostComplete[clientID] &= ~(1 << (1 + player));
	if (0 == hostComplete[clientID]) {
		SendHostStateReq (clientID, XBHS_In);
	}
}								/* HandlePlayerConfig */

/*
 * handle ping event
 */
static void
HandlePing (unsigned clientID)
{
	if (1 == hostComplete[clientID]) {
		SendHostStateReq (clientID, XBHS_In);
	}
	hostComplete[clientID] &= ~(1 << 0);
}								/* HandlePing */

/*
 * handle network events "disconnected", "error", client or server
 */
static void
HandleShutdown (unsigned clientID)
{
	int j;
	assert (clientID < MAX_HOSTS);
	/* clear host entry */
	if (NULL != hostName[clientID]) {
		free (hostName[clientID]);
		hostName[clientID] = NULL;
	}
	/* clear player data */
	memset (playerValid[clientID], 0, sizeof (playerValid[clientID]));
	memset (playerName[clientID], 0, sizeof (playerName[clientID]));
	/* disable host button */
	MenuSetActive (hostItem[clientID], XBFalse);
	/* disable team button */
	for (j = 0; j < NUM_LOCAL_PLAYER; j++) {
		MenuSetActive (teamItem[clientID][j], XBFalse);
	}
	/* exit menu if server has disconnected */
	if (0 == clientID) {
		GUI_ErrorMessage ("Disconnected by the host");
		MenuExecFunc (CreateMainMenu, NULL);
	}
}								/* HandleShutdown */

/* prototypes for start button handlers */
static XBBool ButtonClientStart (void *par);
static XBBool ButtonServerStart (void *par);

/*
 * Handle network event "start game"
 */
static void
HandleStartGame (unsigned clientID)
{
	assert (clientID < MAX_HOSTS);
	if (Network_GetType () == XBNT_Server) {
		MenuExecFunc (ButtonServerStart, NULL);
	}
	else {
		SetHostType (XBPH_Client1 + clientID - 1);
		MenuExecFunc (ButtonClientStart, NULL);
	}
}								/* HandleStartGame */

/********************
 * server wait menu *
 ********************/

/*
 * polling for server wait
 */
static void
PollServerWaitMenu (void *par)
{
	XBNetworkEvent msg;
	unsigned clientID;
	XBAtom *atom = par;
	assert (atom != NULL);

	/* check network events */
	while (XBNW_None != (msg = Network_GetEvent (&clientID))) {
		switch (msg) {
		case XBNW_Accepted:
			/* client has connected */
			break;
		case XBNW_GameConfig:
			HandleGameConfig (clientID);
			break;
			/* game config received */
		case XBNW_PlayerConfig0:
			HandlePlayerConfig (clientID, 0);
			break;
			/* player data received */
		case XBNW_PlayerConfig1:
			HandlePlayerConfig (clientID, 1);
			break;
			/* player data received */
		case XBNW_PlayerConfig2:
			HandlePlayerConfig (clientID, 2);
			break;
			/* player data received */
		case XBNW_PlayerConfig3:
			HandlePlayerConfig (clientID, 3);
			break;
			/* player data received */
		case XBNW_PlayerConfig4:
			HandlePlayerConfig (clientID, 4);
			break;
			/* player data received */
		case XBNW_PlayerConfig5:
			HandlePlayerConfig (clientID, 5);
			break;
			/* player data received */
		case XBNW_PlayerConfig6:
			HandlePlayerConfig (clientID, 6);
			break;
			/* player data received */
		case XBNW_PlayerConfig7:
			HandlePlayerConfig (clientID, 7);
			break;
			/* player data received */
		case XBNW_PlayerConfig8:
			HandlePlayerConfig (clientID, 8);
			break;
			/* player data received */
		case XBNW_PlayerConfig9:
			HandlePlayerConfig (clientID, 9);
			break;
			/* player data received */
		case XBNW_PlayerConfig10:
			HandlePlayerConfig (clientID, 10);
			break;
			/* player data received */
		case XBNW_PlayerConfig11:
			HandlePlayerConfig (clientID, 11);
			break;
			/* player data received */
		case XBNW_PlayerConfig12:
			HandlePlayerConfig (clientID, 12);
			break;
			/* player data received */
		case XBNW_PlayerConfig13:
			HandlePlayerConfig (clientID, 13);
			break;
			/* player data received */
		case XBNW_PlayerConfig14:
			HandlePlayerConfig (clientID, 14);
			break;
			/* player data received */
		case XBNW_PlayerConfig15:
			HandlePlayerConfig (clientID, 15);
			break;
			/* player data received */
		case XBNW_PingReceived:
			HandlePing (clientID);
			break;
			/* received a ping for client */
		case XBNW_Disconnected:
			HandleShutdown (clientID);
			break;
			/* one host has disconnected */
		case XBNW_Error:
			HandleShutdown (clientID);
			break;
			/* error in connection to host */
		case XBNW_StartGame:
			HandleStartGame (clientID);
			break;
			/* start game has been triggered by requests */
		default:
			/* anything else */
			break;
		}
	}
	/* players may have joined, left or changed */
	if (showLineup) {
		ShowLineup ();
	}
}								/* PollNetwork */

/*
 * init display variables for server
 */
static void
ServerInit (void)
{
	unsigned player;
	CFGGamePlayers cfgGame;
	CFGGameSetup cfgSetup;
	/* clear all data */
	showLineup = XBTrue;
	memset (hostName, 0, sizeof (hostName));
	memset (hostComplete, 0, sizeof (hostComplete));
	memset (playerValid, 0, sizeof (playerValid));
	memset (playerGfx, 0, sizeof (playerGfx));
	memset (playerName, 0, sizeof (playerName));
	/* determine local name for server */
	hostName[0] = DupString ("localhost");
	/* determine local player */
	if (RetrieveGamePlayers (CT_Local, atomServer, &cfgGame)) {
		Dbg_Out ("found %u local players\n", cfgGame.num);
		assert (cfgGame.num <= NUM_LOCAL_PLAYER);
		for (player = 0; player < cfgGame.num; player++) {
			assert (ATOM_INVALID != cfgGame.player[player]);
			RetrievePlayerGraphics (CT_Local, cfgGame.player[player], COLOR_INVALID,
									&playerGfx[0][player]);
			playerValid[0][player] = XBTrue;
			playerName[0][player] = GetPlayerName (CT_Local, cfgGame.player[player]);
		}
	}
	else {
		Dbg_Out ("no local players on server!\n");
	}

	/* determine initial teammode */
	RetrieveGameSetup (CT_Remote, atomLocal, &cfgSetup);
}								/* ServerInit */

/*
 * start button activated
 */
static XBBool
ButtonServerStart (void *par)
{
	CFGGame cfg;
	unsigned id;
	unsigned fail = 0;
	unsigned max;
	/* get previous server game config */
	if (!RetrieveGame (CT_Remote, SERVERGAMECONFIG, &cfg)) {
		GUI_ErrorMessage ("error retrieving server game config, please report\n");
		return XBFalse;
	}
	/* try to update to complete game config */
	switch (Network_CreateGlobalGameConfig (&cfg)) {
	case XBGC_Error:
		GUI_ErrorMessage ("error when creating game config, please report\n");
		return XBFalse;
	case XBGC_SingleTeam:
		GUI_ErrorMessage ("Need at least two teams/players!\n");
		return XBFalse;
	case XBGC_TooManyPlayers:
		GUI_ErrorMessage ("Too many players, kick some!\n");
		return XBFalse;
	case XBGC_Global:
		for (id = 1; id < MAX_HOSTS; id++) {
			if (Network_HostIsIn (id)) {
				max = Network_HostPlayerMax (id);
				if (max < cfg.players.num) {

if(GetMaxPlayers()==6){
					Server_ReceiveHostStateReq (0, id, XBHS_Out);
}
					fprintf (stdout, "host #%u handles at most %u players\n", id, max);
					fail++;
				}
			}
		}
		if (fail > 0) {
			Dbg_Out ("%u hosts fail to handle %u players\n", fail, cfg.players.num);
			GUI_ErrorMessage ("hosts unable to handle all players!\n");
			return XBFalse;
		}
		break;
	default:
		GUI_ErrorMessage ("invalid result of game config, please report\n");
		return XBFalse;
	}
	/* store manually, then receive */
	StoreGamePlayers (CT_Remote, SERVERGAMECONFIG, &cfg.players);
	StoreGameSetup (CT_Remote, SERVERGAMECONFIG, &cfg.setup);
	if (!Server_ReceiveGameConfig (0, NULL)) {
		GUI_ErrorMessage ("error receiving global game config, please report\n");
		return XBFalse;
	}
	/*  success, start */
	Server_SendStart ();
	/* clean up */
	ClearHostNames ();
	MenuClear ();
	return XBTrue;
}								/* ButtonServerStart */

/*
 * disconnect button activated
 */
static XBBool
ButtonServerDisconnect (void *par)
{
	Dbg_Out ("stopping server\n");
	Server_StopListen ();
	Dbg_Out ("disconnecting clients\n");
	Server_SendDisconnectAll ();
	Dbg_Out ("cleaning up\n");
	ClearHostNames ();
	return CreateServerMenu (par);
}								/* ButtonServerDisconnect */

/*
 * kickout button activated
 */
static XBBool
ButtonServerKickOut (void *par)
{
	int i;
	/* disconnect unwanted clients  */
	for (i = 1; i < MAX_HOSTS; i++) {
		if (Server_GetHostState (i) == (unsigned)XBHS_Out) {
			Dbg_Out ("kicking host %u\n", i);
			Server_SendDisconnect (i);
		}
	}
	return XBFalse;
}								/* ButtonServerKickOut */

/*
 * build server wait menu
 */
static XBBool
CreateServerWaitMenu (void *par)
{
	XBAtom *atom = par;

	assert (atom != NULL);
	Dbg_Out ("---- creating server wait menu ---\n");
	/* init server data */
	ServerInit ();
	/* build menu */
	MenuClear ();
	/* poll function */
	MenuAddCyclic (PollServerWaitMenu, par);
	/* build player shapes for menu */
	CreatePlayerItems ();
	/* Title */
	MenuAddLabel (TITLE_LEFT, TITLE_TOP, TITLE_WIDTH, "Waiting for Clients");
	/* build host slots */
	CreateHostItems (XBTrue);
	/* Buttons */
	MenuSetAbort (MenuAddHButton
				  (3 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, _("Disconnect"), ButtonServerDisconnect,
				   par));
	(void)MenuAddHButton (11 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, _("Kick out"), ButtonServerKickOut,
						  par);
	MenuSetDefault (MenuAddHButton
					(19 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, _("Start"), ButtonServerStart, NULL));
	/* directional item linking */
	MenuSetLinks ();
	/* that's all */
	return XBFalse;
}								/* CreateServerWaitMenu */

/********************
 * client wait menu *
 ********************/

/*
 * polling for server wait
 */
static void
PollClientWaitMenu (void *par)
{
	XBNetworkEvent msg;
	unsigned clientID;
	XBAtom *atom = par;
	assert (atom != NULL);

	/* check network events */
	while (XBNW_None != (msg = Network_GetEvent (&clientID))) {
		switch (msg) {
		case XBNW_GameConfig:
			HandleGameConfig (clientID);
			break;
			/* game config received */
		case XBNW_PlayerConfig0:
			HandlePlayerConfig (clientID, 0);
			break;
			/* player data received */
		case XBNW_PlayerConfig1:
			HandlePlayerConfig (clientID, 1);
			break;
			/* player data received */
		case XBNW_PlayerConfig2:
			HandlePlayerConfig (clientID, 2);
			break;
			/* player data received */
		case XBNW_PlayerConfig3:
			HandlePlayerConfig (clientID, 3);
			break;
			/* player data received */
		case XBNW_PlayerConfig4:
			HandlePlayerConfig (clientID, 4);
			break;
			/* player data received */
		case XBNW_PlayerConfig5:
			HandlePlayerConfig (clientID, 5);
			break;
			/* player data received */
		case XBNW_PlayerConfig6:
			HandlePlayerConfig (clientID, 6);
			break;
			/* player data received */
		case XBNW_PlayerConfig7:
			HandlePlayerConfig (clientID, 7);
			break;
			/* player data received */
		case XBNW_PlayerConfig8:
			HandlePlayerConfig (clientID, 8);
			break;
			/* player data received */
		case XBNW_PlayerConfig9:
			HandlePlayerConfig (clientID, 9);
			break;
			/* player data received */
		case XBNW_PlayerConfig10:
			HandlePlayerConfig (clientID, 10);
			break;
			/* player data received */
		case XBNW_PlayerConfig11:
			HandlePlayerConfig (clientID, 11);
			break;
			/* player data received */
		case XBNW_PlayerConfig12:
			HandlePlayerConfig (clientID, 12);
			break;
			/* player data received */
		case XBNW_PlayerConfig13:
			HandlePlayerConfig (clientID, 13);
			break;
			/* player data received */
		case XBNW_PlayerConfig14:
			HandlePlayerConfig (clientID, 14);
			break;
			/* player data received */
		case XBNW_PlayerConfig15:
			HandlePlayerConfig (clientID, 15);
			break;
			/* player data received */
		case XBNW_Disconnected:
			HandleShutdown (clientID);
			break;
			/* one host has disconnected */
		case XBNW_Error:
			HandleShutdown (clientID);
			break;
			/* received start game */
		case XBNW_StartGame:
			HandleStartGame (clientID);
			break;
			/* error in connection to host */
		default:
			/* anything else */
			break;
		}
	}
	/* players may have joined, left or changed */
	if (showLineup) {
		ShowLineup ();
	}
}								/* PollNetwork */

/*
 * init display variables for client
 */
static void
ClientInit (void)
{
	/* clear all data */
	showLineup = XBTrue;
	memset (hostName, 0, sizeof (hostName));
	memset (hostComplete, 0, sizeof (hostComplete));
	memset (playerValid, 0, sizeof (playerValid));
	memset (playerGfx, 0, sizeof (playerGfx));
	memset (playerName, 0, sizeof (playerName));
}								/* ClientInit */

/*
 * start network game as client
 */
static XBBool
ButtonClientStart (void *par)
{
	ClearHostNames ();
	/* clean up */
	MenuClear ();
	return XBTrue;
}								/* ButtonClientStart */

/*
 * disconnect button activated
 */
static XBBool
ButtonClientDisconnect (void *par)
{
	Dbg_Out ("disconnecting from server\n");
	Client_Disconnect ();
	/* back to connection menu */
	return CreateJoinNetGameMenu (par);
}								/* ButtonDisconnect */

/*
 * build client wait menu
 */
static XBBool
CreateClientWaitMenu (void *par)
{
	XBAtom *atom = par;
	assert (atom != NULL);
	/* needed inits */
	ClientInit ();
	/* build menu */
	MenuClear ();
	/* poll function */
	MenuAddCyclic (PollClientWaitMenu, par);
	/* players */
	CreatePlayerItems ();
	/* Title */
	MenuAddLabel (TITLE_LEFT, TITLE_TOP, TITLE_WIDTH, "Game Setup by Server");
	/* hosts */
	teamMode = 0;
	CreateHostItems (XBFalse);
	/* Buttons */
	MenuSetAbort (MenuAddHButton
				  (3 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, _("Disconnect"), ButtonClientDisconnect,
				   par));
	/* --- */
	MenuSetLinks ();
	/* that's all */
	return XBFalse;
}								/* CreateClientWaitMenu */

/*********************
 * server setup menu *
 *********************/

/*
 * start the server
 */
static XBBool
ButtonServerListen (void *par)
{
	XBAtom *atom = par;

	assert (atom != NULL);
	/* set server connection */
	cfgServer.name = NULL;
	cfgServer.port = serverPort;
	cfgServer.game = serverGame;
	/* store in database */
	StoreGameHost (CT_Local, *atom, &cfgServer);
	/* get game setup */
	/* now try connection */
	if (!Server_StartListen (&cfgServer)) {
		/* connection failed */
		GUI_ErrorMessage ("Failed to listen on port %hu", serverPort);
		return CreateServerMenu (par);
	}
	return CreateServerWaitMenu (par);
}								/* ButtonServerListen */

/*
 * back button activated
 */
static XBBool
ButtonServerBack (void *par)
{
	return CreateStartNetGameMenu (par);
}								/* ButtonServerBack */

/*
 * setup xblast server
 */
XBBool
CreateServerMenu (void *par)
{
	XBAtom *atom = par;

	assert (atom != NULL);
	/* get old server from database */
	if (!RetrieveGameHost (CT_Local, *atom, &cfgServer)) {
		serverPort = 16168;
		serverGame[0] = 0;
	}
	else {
		serverPort = cfgServer.port;
		CopyString (serverGame, sizeof (serverGame), cfgServer.game);
	}
	/* build menu */
	MenuClear ();
	/* Title */
	MenuAddLabel (TITLE_LEFT, TITLE_TOP, TITLE_WIDTH, "Setup Server");
	/* parameters */
	MenuAddInteger (DLG_LEFT, MENU_ROW (0), DLG_WIDTH, "TCP-Port:", 2 * CELL_W, &serverPort, 4096,
					65535);
	MenuAddComboBool (DLG_LEFT, MENU_ROW (1), DLG_WIDTH, "Use fixed UDP-ports", 2 * CELL_W,
					  &cfgServer.fixedUdpPort);
	MenuAddComboBool (DLG_LEFT, MENU_ROW (2), DLG_WIDTH, "Allow clients using NAT", 2 * CELL_W,
					  &cfgServer.allowNat);
	MenuAddComboBool (DLG_LEFT, MENU_ROW (3), DLG_WIDTH, "Visible in LAN:", 2 * CELL_W,
					  &cfgServer.browseLan);
	MenuAddString (DLG_LEFT, MENU_ROW (4), DLG_WIDTH, "Name:", 4 * CELL_W, serverGame,
				   sizeof (serverGame));
	MenuAddComboBool (DLG_LEFT, MENU_ROW (5), DLG_WIDTH, "Beep for new clients:", 2 * CELL_W,
					  &cfgServer.beep);
	/* Buttons */
	MenuSetAbort (MenuAddHButton
				  (5 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "Back", ButtonServerBack, par));
	MenuSetDefault (MenuAddHButton
					(17 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "Continue", ButtonServerListen,
					 par));
	/* --- */
	MenuSetLinks ();
	/* that's all */
	return XBFalse;
}								/* CreateServerMenu */

/*******************
 * ip history menu *
 *******************/

XBBool CreateHistoryNetGameMenu (void *par);

/*
 * reset history data
 */
static void
ResetHistoryData (void)
{
	int i;
	/* check if something to do */
	if (networkGamehis == NULL) {
		return;
	}
	/* free network games */
	for (i = 0; i < NUM_SEARCH_ROWS; i++) {
		if (networkGamehis[i] != NULL) {
			free (networkGamehis[i]);
			networkGamehis[i] = NULL;
		}
	}
	/* free pointer list */
	free (networkGamehis);
	networkGamehis = NULL;
}								/* ResetHistoryData */

/*
 * history entry activated
 */
static XBBool
ButtonStartLanGamehis (void *par)
{
	const XBNetworkGame **ptr = par;
	XBBool connect;
	assert (NULL != ptr);
	/* check if entry data is valid */
	if (NULL == *ptr) {
		return XBFalse;
	}
	/* get server connection */
	cfgServer.name = (*ptr)->host;
	cfgServer.port = (*ptr)->port;
	/* store in database */
	StoreGameHost (CT_Local, networkAtom, &cfgServer);
	/* now try connection */
	connect = Client_Connect (&cfgServer);
	if (!connect) {
		/* connection failed */
		ReportConnectError ();
		return CreateHistoryNetGameMenu (&networkAtom);
	}
	/* clean up */
	ResetHistoryData ();
	/* eter client wait menu */
	return CreateClientWaitMenu (&networkAtom);
}								/* ButtonStartLanGamehis */

/*
 * back button activated
 */
static XBBool
ButtonBackLanGamehis (void *par)
{
	/* clean up */
	ResetHistoryData ();
	/* back to join menu */
	return CreateJoinNetGameMenu (par);
}								/* ButtonBackLanGamehis */

/*
 * build history menu
 */
XBBool
CreateHistoryNetGameMenu (void *par)
{
	XBAtom *atom = par;
	int i;
	assert (NULL != atom);
	networkAtom = *atom;
	/* reset network ip data */
	ResetHistoryData ();
	/* get ip history */
	if (RetrieveIpHistory (cfgServerhis, networkAtom) == XBFalse) {
		fprintf (stderr, "failed to find history data!\n");
		return XBFalse;
	}
	/* allocate pointer memory for each row */
	networkGamehis = calloc (NUM_SEARCH_ROWS, sizeof (*networkGame));
	assert (networkGamehis != NULL);
	for (i = 0; i < NUM_SEARCH_ROWS && i < 10 && cfgServerhis[i].name != NULL; i++) {
		/* allocate network game struct for each valid row */
		networkGamehis[i] = calloc (1, sizeof (XBNetworkGame));
		assert (networkGamehis[i] != NULL);
		networkGamehis[i]->port = cfgServerhis[i].port;
		networkGamehis[i]->host = (char *)cfgServerhis[i].name;
		networkGamehis[i]->game = "connect";
		networkGamehis[i]->version = "???";
		networkGamehis[i]->ping = 1;
		networkGamehis[i]->numLives = 1;
		networkGamehis[i]->numWins = 1;
		networkGamehis[i]->frameRate = 1;
	}
	MenuClear ();
	/* Title */
	MenuAddLabel (TITLE_LEFT, TITLE_TOP, TITLE_WIDTH, "History Ips");
	/* list of games */
	MenuSetActive (MenuAddGameHeader (SEARCH_LEFT, SEARCH_TOP, SEARCH_WIDTH), XBFalse);
	for (i = 0; i < 10 && networkGamehis[i] != NULL; i++) {
		networkItem[i] =
			MenuAddGameEntry (SEARCH_LEFT, SEARCH_ROW (i), SEARCH_WIDTH,
							  (const XBNetworkGame **)(networkGamehis) + i, ButtonStartLanGamehis);
		MenuSetActive (networkItem[i], XBTrue);
	}
	/* Buttons */
	MenuSetAbort (MenuAddHButton
				  (5 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "Back", ButtonBackLanGamehis, par));
	MenuSetLinks ();
	/* that's all */
	return XBFalse;
}								/* CreateHistoryNetGameMenu */

/***********************
 * client connect menu *
 ***********************/

/*
 * connect button activated
 */
static XBBool
ButtonClientConnect (void *par)
{
	XBAtom *atom = par;

	assert (atom != NULL);
	/* get server connection */
	cfgServer.name = serverName;
	cfgServer.port = serverPort;
	/* store in database */
	StoreIpHistory (&cfgServer, *atom);
	StoreGameHost (CT_Local, *atom, &cfgServer);
	/* now try connection */
	if (!Client_Connect (&cfgServer)) {
		/* connection failed */
		ReportConnectError ();
		return CreateClientMenu (par);
	}
	return CreateClientWaitMenu (par);
}								/* ButtonClientConnect */

/*
 * history button activated
 */
static XBBool
ButtonClientHistory (void *par)
{
	return CreateHistoryNetGameMenu (par);
}								/* ButtonClientHistory */

/*
 * history button activated
 */
static XBBool
ButtonClientBack (void *par)
{
	return CreateJoinNetGameMenu (par);
}								/* ButtonClientBack */

/*
 * setup connection to server
 */
XBBool
CreateClientMenu (void *par)
{
	XBAtom *atom = par;
	assert (atom != NULL);
	/* get old server from database */
	if (!RetrieveGameHost (CT_Local, *atom, &cfgServer)) {
		serverName[0] = 0;
		serverPort = 16168;
	}
	else {
		CopyString (serverName, sizeof (serverName), cfgServer.name);
		serverPort = cfgServer.port;
		/* the initial value is of no use here, do not make the user delete it */
		if (0 == strcmp (serverName, "localhost")) {
			serverName[0] = 0;
		}
	}
	/* build menu */
	MenuClear ();
	/* Title */
	MenuAddLabel (TITLE_LEFT, TITLE_TOP, TITLE_WIDTH, "Connect to Server");
	/* parameters */
	MenuAddString (DLG_LEFT, MENU_ROW (0), DLG_WIDTH, "Hostname:", 4 * CELL_W, serverName,
				   sizeof (serverName));
	MenuAddInteger (DLG_LEFT, MENU_ROW (1), DLG_WIDTH, "TCP-Port:", 4 * CELL_W, &serverPort, 4096,
					65535);
	/* Buttons */
	MenuSetAbort (MenuAddHButton
				  (3 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "Back", ButtonClientBack, par));
	MenuAddHButton (11 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "History", ButtonClientHistory, par);
	MenuSetDefault (MenuAddHButton
					(19 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "Connect", ButtonClientConnect,
					 par));
	/* --- */
	MenuSetLinks ();
	/* that's all */
	return XBFalse;
}								/* CreateClientMenu */

/****************
 * search menus *
 ****************/

/*
 * poll incoming network games - for all search menus
 */
static void
PollNetworkGame (void *par)
{
	unsigned gameID;
	XBNetworkEvent msg;

	static struct timeval old;
	struct timeval tv;
	gettimeofday (&tv, NULL);
	if (tv.tv_sec - old.tv_sec >= 10) {
		ButtonRefreshSearchLan (NULL);
		old = tv;
	}
	while (XBNW_None != (msg = Network_GetEvent (&gameID))) {
		if (msg == XBNW_NetworkGame) {
			const XBNetworkGame *game = Client_NextNetworkGame ();
			if (gameID < NUM_SEARCH_ROWS) {
				networkGame[gameID] = game;
				MenuSetActive (networkItem[gameID], ((NULL != game) && (game->frameRate != 0)
													 && (game->frameRate != 255)));
			}
		}
	}
}								/* PollNetworkGame */

/*******************
 * search LAN menu *
 *******************/

/*
 * LAN entry activated
 */
static XBBool
ButtonStartLanGame (void *par)
{
	const XBNetworkGame **ptr = par;
	XBBool connect;

	assert (NULL != ptr);
	if (NULL == *ptr) {
		return XBFalse;
	}

	/* get server connection */
	cfgServer.name = (*ptr)->host;
	cfgServer.port = (*ptr)->port;
	/* store in database */
	StoreGameHost (CT_Local, networkAtom, &cfgServer);
	/* now try connection */
	connect = Client_Connect (&cfgServer);
	if (!connect) {
		/* connection failed, host name is still needed here */
		ReportConnectError ();
	}
	/* clean up */
	Client_StopQuery ();
	memset (networkGame, 0, sizeof (networkGame));
	if (!connect) {
		return CreateSearchLanMenu (&networkAtom);
	}

	return CreateClientWaitMenu (&networkAtom);
}								/* ButtonStartLanGame */

/*
 * refresh button activated
 */
static XBBool
ButtonRefreshSearchLan (void *par)
{
	unsigned i;

	/* delete old games */
	teamMode = 0;
	memset (networkGame, 0, sizeof (networkGame));
	for (i = 0; i < NUM_SEARCH_ROWS; i++) {
		MenuSetActive (networkItem[i], XBFalse);
	}
	/* starts new query */
	Client_RestartQuery ();
	return XBFalse;
}								/* ButtonRefreshSearchLam */

/*
 * exit button activated
 */
static XBBool
ButtonExitSearchLan (void *par)
{
	/* stop network search */
	Client_StopQuery ();
	teamMode = 0;
	/* back to client menu */
	return CreateJoinNetGameMenu (par);
}								/* ButtonExitSearchLan */

/*
 * build search LAN menu
 */
XBBool
CreateSearchLanMenu (void *par)
{
	XBAtom *atom = par;
	int i;

	assert (NULL != atom);
	networkAtom = *atom;
	/* setup */
	memset (networkGame, 0, sizeof (networkGame));
	(void)RetrieveGameHost (CT_Local, networkAtom, &cfgServer);
	/* build menu */
	MenuClear ();
	/* Title */
	MenuAddLabel (TITLE_LEFT, TITLE_TOP, TITLE_WIDTH, "Search LAN for Games");
	/* list of games */
	MenuSetActive (MenuAddGameHeader (SEARCH_LEFT, SEARCH_TOP, SEARCH_WIDTH), XBFalse);
	for (i = 0; i < NUM_SEARCH_ROWS; i++) {
		networkItem[i] =
			MenuAddGameEntry (SEARCH_LEFT, SEARCH_ROW (i), SEARCH_WIDTH,
							  (const XBNetworkGame **)networkGame + i, ButtonStartLanGame);
		MenuSetActive (networkItem[i], XBFalse);
	}
	/* Buttons */
	MenuSetAbort (MenuAddHButton
				  (5 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "Back", ButtonExitSearchLan, par));
	MenuSetDefault (MenuAddHButton
					(17 * CELL_W / 2, MENU_BOTTOM, 4 * CELL_W, "Refresh", ButtonRefreshSearchLan,
					 par));
	/* add polling routine */
	MenuAddCyclic (PollNetworkGame, NULL);
	/* query for local games */
	Client_StartQuery ();
	MenuSetLinks ();
	/* that's all */
	return XBFalse;
}								/* CreateSearchLanMenu */

/*
 * end of file menu_network.c
 */
