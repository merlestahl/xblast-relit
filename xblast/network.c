/*
 * file network.c - shared functions for server and clients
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
#include "network.h"

/* AddToPlayerConfig */
#include "cfg_player.h"

/*
 * local types
 */
typedef struct _network_event {
  struct _network_event *next;
  XBNetworkEvent         msg;
  unsigned                id;
} XBNetworkEventQueue;

/*
 * local variables
 */

/* events */
static XBNetworkEventQueue *queueFirst = NULL;
static XBNetworkEventQueue *queueLast  = NULL;

/* network type */
static XBNetworkType nettype = XBNT_None;
static unsigned char localId = MAX_HOSTS;

/* player atoms and player count */
static unsigned players = 0;
static XBAtom hostPlayer[MAX_HOSTS][MAX_PLAYER];
static XBAtom hostPlayer2[MAX_HOSTS][MAX_PLAYER];

/* local player counts */
static unsigned localPlayers[MAX_HOSTS];

/* ping times */
static unsigned   hostPing[MAX_HOSTS];

/* host/team states per host */
static XBHostState   hostState[MAX_HOSTS];
static XBTeamState   teamState[MAX_HOSTS][NUM_LOCAL_PLAYER];

/* default team states */
static XBTeamState defTeam[MAX_HOSTS][NUM_LOCAL_PLAYER];

/* requested raw host/team states received for each host */
static XBHostState   hostStateReq[MAX_HOSTS][MAX_HOSTS];
static XBTeamState   teamStateReq[MAX_HOSTS][NUM_LOCAL_PLAYER][MAX_HOSTS];

/***************
 * local stuff *
 ***************/

/*
 * reset host data
 */
static void
ClearHostLocalData(unsigned id)
{
  unsigned host;
  unsigned pl;
  /* update total player count first */
  players -= localPlayers[id];
  /* clear data for host id */
  hostPing[id] = -1;
  hostState[id] = XBHS_None;
  localPlayers[id] = 0;
  for (pl=0; pl<NUM_LOCAL_PLAYER; pl++) {
    hostPlayer[id][pl] = ATOM_INVALID;
    hostPlayer2[id][pl] = ATOM_INVALID;
    teamState[id][pl] = XBTS_Invalid;
  }
  for (host = 0; host<MAX_HOSTS; host++) {
    hostStateReq[id][host] = XBHS_None;
    hostStateReq[host][id] = XBHS_None;
    for (pl=0; pl<NUM_LOCAL_PLAYER; pl++) {
      defTeam[id][pl] = XBTS_Red;
      teamStateReq[id][pl][host] = XBTS_Invalid;
      teamStateReq[host][pl][id] = XBTS_Invalid;
    }
  }
} /* ClearHostLocalData */

/******************
 * initialization *
 ******************/

/*
 * clear all host data
 */
void
Network_ClearHost(unsigned id)
{
  ClearHostLocalData(id);
  Version_Remove(id);
  DeleteGameConfig (CT_Remote, Network_GetGameConfig(id));
  Dbg_Network("cleared host data #%u\n",id);
} /* Network_ClearHost */

/*
 * clear all host, event, chat and version data
 */
void
Network_Clear()
{
  unsigned id, pl;
  /* clear data */
  localId = MAX_HOSTS;
  players = 0;
  memset(hostPlayer, 0, sizeof(hostPlayer));
  memset(hostPlayer2, 0, sizeof(hostPlayer2));
  memset(localPlayers, 0, sizeof(localPlayers));
  memset(hostPing, -1, sizeof(hostPing));
  memset(hostState, 0, sizeof(hostState));
  memset(hostStateReq, 0, sizeof(hostStateReq));
  memset(teamState, 0, sizeof(teamState));
  memset(teamStateReq, 0, sizeof(teamStateReq));
  /* clear remote game configs and versions in database */
  for (id = 0; id < MAX_HOSTS; id++) {
    DeleteGameConfig (CT_Remote, Network_GetGameConfig(id));
    for (pl=0; pl<NUM_LOCAL_PLAYER; pl++) {
      defTeam[id][pl] = XBTS_Red;
    }
  }
  Version_Reset();
  Network_SetType(XBNT_None);
#ifdef DEBUG_NETWORK
  Dbg_Network("cleared all host data\n");
#endif
} /* Network_Clear */

/************************************
 * network events for client/server *
 ************************************/

#ifdef DEBUG_NETWORK
/*
 * network event to string
 */
static const char *
NWEventName (XBNetworkEvent msg)
{
  switch (msg) {
  case XBNW_None:              return "None";
  case XBNW_Accepted:          return "Accepted";
  case XBNW_GameConfig:        return "GameConfig";
  case XBNW_RightPlayerConfig: return "RightPlayerConfig";
  case XBNW_LeftPlayerConfig:  return "LeftPlayerConfig";
  case XBNW_Joy1PlayerConfig:  return "Joy1PlayerConfig";
  case XBNW_Joy2PlayerConfig:  return "Joy2PlayerConfig";
  case XBNW_Disconnected:      return "Disconnected";
  case XBNW_StartGame:	       return "StartGame";
  case XBNW_EndOfInit:	       return "EndOfInit";
  case XBNW_LevelConfig:       return "LevelConfig";
  case XBNW_SyncEndOfInit:     return "SyncEndOfInit";
  case XBNW_SyncLevelIntro:    return "SyncLevelIntro";
  case XBNW_SyncLevelResult:   return "SyncLevelResult";
  case XBNW_SyncLevelEnd:      return "SyncLevelEnd";
  case XBNW_SyncScoreboard:    return "SyncScoreboard";
  case XBNW_HostIsIn:          return "HostIsIn";
  case XBNW_HostIsOut:         return "HostIsOut";
  case XBNW_Error:             return "Error";
  case XBNW_PingReceived:      return "PingReceived";
  case XBNW_NetworkGame:       return "NetworkGame";
  case XBNW_TeamChange:        return "TeamChange";
  case XBNW_TeamChangeData:    return "TeamChangeData";
  case XBNW_HostChange:        return "HostChange";
  default:                     return "unknown";
  }
} /* EventName */
#endif

/*
 * clear event queue
 */
void
Network_ClearEvents()
{
  unsigned id;
  while (NULL != queueFirst) {
    (void) Network_GetEvent(&id);
  }
#ifdef DEBUG_NETWORK
  Dbg_Network("clearing all network events\n");
#endif
} /* Network_ClearEvents */

/*
 * add event to queue
 */
void
Network_QueueEvent (XBNetworkEvent msg, unsigned id)
{
  /* alloc data */
  XBNetworkEventQueue *ptr = calloc (1, sizeof (*ptr) );
  assert (ptr != NULL);
  /* set values */
  ptr->msg = msg;
  ptr->id  = id;
  /* put in queue */
  if (queueLast != NULL) {
    queueLast->next = ptr;
  } else {
    queueFirst = ptr;
  }
  queueLast = ptr;
#ifdef DEBUG_NETWORK
  Dbg_Network ("queue network event %s %u\n", NWEventName (msg), id);
#endif
} /* QueueEvent */

/*
 * check for event in queue
 */
XBNetworkEvent
Network_GetEvent (unsigned *pId)
{
  XBNetworkEventQueue *ptr;
  XBNetworkEvent       msg;

  assert (NULL != pId);
  if (NULL == queueFirst) {
    return XBNW_None;
  }
  /* take element from list */
  ptr        = queueFirst;
  queueFirst = queueFirst->next;
  if (NULL == queueFirst) {
    queueLast = NULL;
  }
  /* set results */
  msg  = ptr->msg;
  *pId = ptr->id;
#ifdef DEBUG_NETWORK
  Dbg_Network ("get network event %s %u\n", NWEventName (msg), *pId);
#endif
  /* free element */
  free (ptr);
  /* that's all */
  return msg;
} /* Network_GetEvent */

/*******************
 * type of network *
 *******************/

/*
 * get network type
 */
XBNetworkType
Network_GetType ()
{
  return nettype;
} /* Network_GetType */

/*
 * set network type
 */
void
Network_SetType (XBNetworkType type)
{
  nettype = type;
#ifdef DEBUG_NETWORK
  Dbg_Network("setting type to %u\n", type);
#endif
} /* Network_SetType */

/************
 * local id *
 ************/

/*
 * receive local host id
 */
void
Network_ReceiveLocalHostId(unsigned id)
{
  Dbg_Network("receiving local host id = %u\n", id);
  localId = id & 0xFF;
} /* Network_ReceiveLocalHostId*/

/*
 * get local host id
 */
unsigned char
Network_LocalHostId()
{
  return localId;
} /* Network_LocalHostId*/

/**************
 * ping times *
 **************/

/*
 * get ping time of host
 */
int
Network_GetPingTime (unsigned id)
{
  assert (id < MAX_HOSTS);
  return hostPing[id];
} /* Network_GetPingTime */

/*
 * ping received
 */
void
Network_ReceivePing (unsigned id, int ping)
{
  assert (id < MAX_HOSTS);
  if (hostPing[id] != ping) {
    Network_QueueEvent (XBNW_PingReceived, id);
  }
  hostPing[id] = ping;
} /* Network_ReceivePing */

/****************
 * player atoms *
 ****************/

/*
 * get player atom
 */
XBAtom
Network_GetPlayer (unsigned id, int player)
{
  assert (id < MAX_HOSTS);
  assert (player < MAX_PLAYER);
  return hostPlayer[id][player];
} /* Network_GetPlayer */

/*
 * get player atom
 */
XBAtom
Network_GetPlayer2 (unsigned id, int player)
{
  assert (id < MAX_HOSTS);
  assert (player < MAX_PLAYER);
  return hostPlayer2[id][player];
} /* Network_GetPlayer2 */

/*
 * set player atom
 */
void
Network_SetPlayer (unsigned id, int player, XBAtom atom)
{
  assert (id < MAX_HOSTS);
  assert (player < MAX_PLAYER);
  hostPlayer[id][player] = atom;
  if (atom != ATOM_INVALID) {
    players += 1;
    localPlayers[id] += 1;
  }
} /* Network_SetPlayer */

/*
 * set player atom
 */
void
Network_SetPlayer2 (unsigned id, int player, XBAtom atom)
{
  assert (id < MAX_HOSTS);
  assert (player < MAX_PLAYER);
  hostPlayer2[id][player] = atom;
} /* Network_SetPlayer2 */

/*
 * get first player different from given one
 */
XBBool Network_GetFirstOtherPlayer(unsigned char id, unsigned char pl, unsigned char *h, unsigned char *p)
{
  *h = 0;
  *p = 0;
  if (hostPlayer2[0][0] != ATOM_INVALID) {
    if (id != 0 || pl < NUM_LOCAL_PLAYER) {
      return XBTrue;
    }
  }
  return Network_GetNextOtherPlayer(id, pl, h, p);
} /* Network_GetFirstOtherPlayer */

/*
 * get next player different from given one
 */
XBBool
Network_GetNextOtherPlayer(unsigned char id, unsigned char pl, unsigned char *h, unsigned char *p)
{
  *p += 1;
  while (*h < MAX_HOSTS) {
    if (id != *h || pl < NUM_LOCAL_PLAYER) {
      while (*p < NUM_LOCAL_PLAYER) {
	if ((hostPlayer2[*h][*p] != ATOM_INVALID) && (*h != id || *p != pl)) {
	  Dbg_Chat("next = %s (%u,%u)\n", GUI_AtomToString(hostPlayer2[*h][*p]), *h, *p);
	  return XBTrue;
	}
	*p += 1;
      }
    }
    *h += 1;
    *p = 0;
  }
  return XBFalse;
} /* Network_GetNextOtherPlayer */

/***************
 * game config *
 ***************/

/*
 * default game config atom
 */
XBAtom
Network_GetGameConfig (unsigned id)
{
  assert(id < MAX_HOSTS);
  return atomArrayHost0[id];
} /* Network_GetGameConfig */

/*
 * store game config from server or client in database
 */
XBGameConfigResult
Network_ReceiveGameConfig (unsigned id, const char *data)
{
  XBAtom         atom;
  CFGGamePlayers cfg;
  XBVersion      ver;
  XBBool         loc;
  unsigned char  p;
  assert (id < MAX_HOSTS);
  /* set section atom to write to */
  atom = Network_GetGameConfig(id);
  if (NULL != data) {
    /* write data and return */
    AddToGameConfig (CT_Remote, atom, data);
    return XBGC_Unfinished;
  }
  /* game config complete */
  Dbg_Network ("received game config from host #%u\n", id);
  /* extract data in struct, shouldn't fail */
  if (!RetrieveGamePlayers (CT_Remote, atom, &cfg)) {
    Dbg_Network("error in game config\n");
    return XBGC_Error;
  }
  /* check if empty */
  if (cfg.num == 0) {
    Dbg_Network("no players found\n");
    return XBGC_Empty;
  }
  Dbg_Network("game config contains %u players\n", cfg.num);
  /* check for version */
  if (! RetrieveGameVersion(CT_Remote, atom, &ver ) ) {
    Dbg_Network("no version found\n");
    return XBGC_NoVersion;
  }
  /* register version */
  if (Version_Join(id & 0xFF, &ver)) {
    Version_Get(VERSION_JOINT, &ver);
    Dbg_Network("joint version updated to %s\n", Version_ToString(&ver));
  }
  /* check type, at least one player has been sent */
  loc = (cfg.host[0] == XBPH_Local);
  for (p = 0; p < cfg.num; p++) {
    if (ATOM_INVALID == cfg.player[p]) {
      Dbg_Network("player #%u has no name, error\n", p);
      return XBGC_Error;
    }
    if (loc != (cfg.host[p] == XBPH_Local)) {
      Dbg_Network("error in game config\n");
      return XBGC_Error;
    }
  }
  Dbg_Network("game config type = %s\n", loc ? "local" : "global");
  return loc ? XBGC_Local : XBGC_Global;
} /* Network_ReceiveGameConfig */

/*
 * create local players from game config id
 */
unsigned
Network_CreateLocalPlayers(unsigned id)
{
  CFGGamePlayers cfg;
  unsigned p;
  char           name[256];
  assert(id < MAX_HOSTS);
  /* extract data in struct, shouldn't fail */
  if (!RetrieveGamePlayers (CT_Remote, Network_GetGameConfig(id), &cfg)) {
    Dbg_Network("error in game config!?\n");
    return NUM_LOCAL_PLAYER;
  }
  /* check local player max */
  if (cfg.num > NUM_LOCAL_PLAYER) {
    Dbg_Network("create failed, too many local players\n");
    return NUM_LOCAL_PLAYER;
  }
  /* check max player */
  if (players + cfg.num > MAX_PLAYER + localPlayers[id]) {
    Dbg_Network("create failed, too many global players\n");
    return NUM_LOCAL_PLAYER;
  }
  /* clear local data */
  ClearHostLocalData(id);
  /* add players from game config */
  for (p = 0; p < cfg.num; p ++) {
    /* first add name atom, must be valid */
    assert (ATOM_INVALID != cfg.player[p]);
    Network_SetPlayer2(id, p, cfg.player[p]);
    /* now create unique string as section name */
    sprintf(name, "%s@%s", GUI_AtomToString(cfg.player[p]), GetHostName(CT_Remote, Network_GetGameConfig(id)));
    /* set player, updates player counts */
    Network_SetPlayer (id, p, GUI_StringToAtom (name) );
    Dbg_Network ("hostPlayer[%u][%d] = %s\n", id, p, name);
  }
  Dbg_Network("created %u players, total %u\n", cfg.num, players);
  return cfg.num;
} /* Network_CreateLocalPlayers */

/*
 * create global players from game config id
 */
unsigned
Network_CreateGlobalPlayers(unsigned id)
{
  CFGGamePlayers cfg;
  unsigned p;
  char           name[256];
  assert(id == 0);
  /* extract data in struct, shouldn't fail */
  if (!RetrieveGamePlayers (CT_Remote, Network_GetGameConfig(id), &cfg)) {
    Dbg_Network("error in game config!?\n");
    return MAX_PLAYER;
  }
  /* check max player */
  if (players > MAX_PLAYER) {
    Dbg_Network("create failed, too many global players\n");
    return MAX_PLAYER;
  }
  /* clear local data of id */
  ClearHostLocalData(id);
  /* add players from game config */
  for (p = 0; p < cfg.num; p ++) {
    /* first add name atom, must be valid */
    assert (ATOM_INVALID != cfg.player[p]);
    Network_SetPlayer2(id, p, cfg.player[p]);
    /* now create unique string as section name */
    sprintf(name, "%s@%s", GUI_AtomToString(cfg.player[p]), GetHostName(CT_Remote, Network_GetGameConfig(id)));
    /* set player, updates player counts */
    Network_SetPlayer (id, p, GUI_StringToAtom (name) );
    Dbg_Network ("hostPlayer[%u][%d] = %s\n", id, p, name);
  }
  return cfg.num;
} /* Network_CreateGlobalPlayers */

/*****************
 * player config *
 *****************/

/*
 * player config received from client
 */
XBAtom
Network_ReceivePlayerConfig (CFGType cfgType, unsigned id, int player, const char *line)
{
  XBAtom   atom;

  assert (id < MAX_HOSTS);
  assert (player < NUM_LOCAL_PLAYER);
  /* get player for config */
  atom = Network_GetPlayer (id, player);
  if (ATOM_INVALID == atom) {
    return ATOM_INVALID;
  }
  /* check if there is any data */
  if (NULL != line) {
    AddToPlayerConfig (cfgType, atom, line);
    /* ok that's all for now */
    return ATOM_INVALID;
  }
  /* all data received */
  if (cfgType != CT_Central) {
    Dbg_Network ("received player config for %u(%u)\n", id, player);
    switch (player) {
    case 0:  Network_QueueEvent (XBNW_RightPlayerConfig, id); break;
    case 1:  Network_QueueEvent (XBNW_LeftPlayerConfig,  id); break;
    case 2:  Network_QueueEvent (XBNW_Joy1PlayerConfig,  id); break;
    case 3:  Network_QueueEvent (XBNW_Joy2PlayerConfig,  id); break;
    default: break;
    }
  } else {
    Dbg_Network ("received player config for %u(%u)\n", id, player);
  }
  return atom;
} /* Network_ReceivePlayerConfig */

/******************
 * state requests *
 ******************/

/*
 * receive host state for a host
 */
XBBool
Network_ReceiveHostState (unsigned id, XBHostState state)
{
  if (id < MAX_HOSTS) {
    hostState[id] = state;
    Network_QueueEvent (XBNW_HostChange, id);
    return XBTrue;
  }
  return XBFalse;
} /* Network_ReceiveHostState */

/*
 * receive host state request for a host
 */
XBBool
Network_ReceiveHostStateReq (unsigned who, unsigned id, XBHostState state)
{
  if (who < MAX_HOSTS && id < MAX_HOSTS) {
    hostStateReq[id][who] = state;
    return XBTrue;
  }
  return XBFalse;
} /* Network_ReceiveHostStateReq */

/*
 * receive team state for a host/player
 */
XBBool
Network_ReceiveTeamState (unsigned host, unsigned player, XBTeamState team)
{
  if (host < MAX_HOSTS && player < MAX_PLAYER) {
    teamState[host][player] = team;
    return XBTrue;
  }
  return XBFalse;
} /* Network_ReceiveTeamState */

/*
 * receive team state for a host/player
 */
XBBool
Network_ReceiveTeamStateReq (unsigned who, unsigned host, unsigned player, XBTeamState team)
{
  if (who < MAX_HOSTS && host < MAX_HOSTS && player < MAX_PLAYER) {
    teamStateReq[host][player][who] = team;
    return XBTrue;
  }
  return XBFalse;
} /* Network_ReceiveTeamStateReq */

/*
 * return host state
 */
XBHostState
Network_GetHostState (unsigned id)
{
  assert(id < MAX_HOSTS);
  return hostState[id];
} /* Network_GetHostState */

/*
 * store current teams as default
 */
void
Network_SetDefaultTeams(unsigned host, unsigned player)
{
  unsigned id, pl;
  for (id=0; id<MAX_HOSTS; id++) {
    for (pl=0; pl<NUM_LOCAL_PLAYER; pl++) {
      if (teamState[id][pl] > XBTS_None) {
	defTeam[id][pl] = teamState[id][pl];
      }
    }
  }
  defTeam[host][player] = XBTS_Red;
} /* Network_SetDefaultTeams */

/*
 * return default team state
 */
XBTeamState
Network_GetDefaultTeam (unsigned id, unsigned player)
{
  assert(id < MAX_HOSTS);
  assert(player < NUM_LOCAL_PLAYER);
  return defTeam[id][player];
} /* Network_GetTeamState */

/*
 * return team state
 */
XBTeamState
Network_GetTeamState (unsigned id, unsigned player)
{
  assert(id < MAX_HOSTS);
  assert(player < NUM_LOCAL_PLAYER);
  return teamState[id][player];
} /* Network_GetTeamState */

/*
 * return host state requests
 */
XBHostState *
Network_GetHostStateReq (unsigned id)
{
  assert(id < MAX_HOSTS);
  return &hostStateReq[id][0];
} /* Network_GetHostStateReq */

/*
 * return team state requests
 */
XBTeamState *
Network_GetTeamStateReq (unsigned id, unsigned player)
{
  assert(id < MAX_HOSTS);
  assert(player < NUM_LOCAL_PLAYER);
  return &teamStateReq[id][player][0];
} /* Network_GetTeamStateReq */

/*
 * check if all clients agree on a state for a host (at least two)
 */
XBBool
Network_HostReqClientsAgree(unsigned host, XBHostState state)
{
  unsigned id;
  unsigned count = 0;
  for (id=1; id<MAX_HOSTS; id++) {
    if (id != host) {
      switch (hostState[id]) {
      case XBHS_In:
      case XBHS_Ready:
	if (state != hostStateReq[host][id]) {
	  return XBFalse;
	}
	count ++;
	break;
      default:
	break;
      }
    }
  }
  return (count>1);
} /* Network_HostReqClientsAgree */

/*
 * check if all clients are ready (at least one)
 */
XBBool
Network_ClientsReady()
{
  unsigned id;
  unsigned count = 0;
  for (id=1; id<MAX_HOSTS; id++) {
    switch (hostState[id]) {
    case XBHS_Ready:
      count++;
    case XBHS_None:
      break;
    default:
      return XBFalse;
    }
  }
  return (count>0);
} /* Network_ClientsReady */

/*
 * check if clients agree on team state (at least two)
 */
XBBool
Network_TeamReqClientsAgree(unsigned host, unsigned player, unsigned state)
{
  unsigned id;
  unsigned count = 0;
  for (id=1; id<MAX_HOSTS; id++) {
    if (id != host) {
      switch (hostState[id]) {
      case XBHS_In:
      case XBHS_Ready:
	if (state != teamStateReq[host][player][id]) {
	  return XBFalse;
	}
	count ++;
	break;
      default:
	break;
      }
    }
  }
  return (count>1);
} /* Network_TeamReqClientsAgree */

/*
 * end of file network.c
 */
