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

/* player atoms */
static XBAtom hostPlayer[MAX_HOSTS][MAX_PLAYER];
static XBAtom hostPlayer2[MAX_HOSTS][MAX_PLAYER];

/* ping times */
static unsigned   hostPing[MAX_HOSTS];

/* host/team states per host */
static XBHostState   hostState[MAX_HOSTS];
static XBTeamState   teamState[MAX_HOSTS][NUM_LOCAL_PLAYER];

/* requested raw host/team states received for each host */
static XBHostState   hostStateReq[MAX_HOSTS][MAX_HOSTS];
static XBTeamState   teamStateReq[MAX_HOSTS][NUM_LOCAL_PLAYER][MAX_HOSTS];

/******************
 * initialization *
 ******************/

/*
 * clear host data
 */
void
Network_ClearHost(unsigned id)
{
  unsigned host;
  unsigned pl;
  /* clear data for host id */
  hostPing[id] = -1;
  hostState[id] = XBHS_None;
  for (pl=0; pl<NUM_LOCAL_PLAYER; pl++) {
    hostPlayer[id][pl] = ATOM_INVALID;
    hostPlayer2[id][pl] = ATOM_INVALID;
#ifdef STATES
    teamState[id][pl] = XBTS_Invalid;
#endif
  }
  for (host = 0; host<MAX_HOSTS; host++) {
    hostStateReq[id][host] = XBHS_None;
    hostStateReq[host][id] = XBHS_None;
    for (pl=0; pl<NUM_LOCAL_PLAYER; pl++) {
#ifdef STATES
      teamStateReq[id][pl][host] = XBTS_Invalid;
      teamStateReq[host][pl][id] = XBTS_Invalid;
#endif
    }
  }
  DeleteGameConfig (CT_Remote, atomArrayHost0[id]);
  Dbg_Out("cleared host data #%u\n",id);
} /* Network_Clear */

/*
 * clear all host and event data
 */
void
Network_Clear()
{
  unsigned id;
  /* clear data */
  memset(hostPlayer, 0, sizeof(hostPlayer));
  memset(hostPlayer2, 0, sizeof(hostPlayer2));
  memset(hostPing, -1, sizeof(hostPing));
  memset(hostState, 0, sizeof(hostState));
  memset(hostStateReq, 0, sizeof(hostStateReq));
  memset(teamState, 0, sizeof(teamState));
  memset(teamStateReq, 0, sizeof(teamStateReq));
  /* clear remote game configs in database */
  for (id = 1; id < MAX_HOSTS; id++) {
    DeleteGameConfig (CT_Remote, atomArrayHost0[id]);
  }
} /* Network_Clear */

/************************************
 * network events for client/server *
 ************************************/

#ifdef DEBUG_NETWORK
/*
 * network event to string
 */
static const char *
EventName (XBNetworkEvent msg)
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
  case XBNW_StartGame: 	       return "StartGame";
  case XBNW_EndOfInit: 	       return "EndOfInit";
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
  Dbg_Out ("queue network event %s %u\n", EventName (msg), id);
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
  Dbg_Out ("get network event %s %u\n", EventName (msg), *pId);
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
} /* Network_SetType */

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

/***************
 * game config *
 ***************/

/*
 * store game config from server or client in database
 */
XBAtom
Network_ReceiveGameConfig (unsigned id, const char *data, CFGGamePlayers *cfg)
{
  XBAtom         atom;

  assert (id < MAX_HOSTS);
  assert (cfg != NULL);

  atom = atomArrayHost0[id];
  if (NULL != data) {
    AddToGameConfig (CT_Remote, atom, data);
    return ATOM_INVALID;
  }
  /* yes, all data received, extract to cfg */
  (void) RetrieveGamePlayers (CT_Remote, atom, cfg);
  Dbg_Out ("Client %u sent game config\n", id);
  return atom;
}

/*
 * configure game data from game config struct
 */
void
Network_ApplyGameConfig(unsigned id, XBAtom atom, CFGGamePlayers *cfg)
{
  unsigned       i;
  char           name[256];
  char           tmp[256];
  /* init player configs */
  Dbg_Out("expecting %u players\n", cfg->num);
  for (i = 0; i < cfg->num; i ++) {
    assert (ATOM_INVALID != cfg->player[i]);
    strcpy (name, GUI_AtomToString (cfg->player[i]) );
    strcpy (tmp, name);
    if (id != 0) {
      strcat (tmp, "@");
      strcat (tmp, GetHostName (CT_Remote, atom) );
    }
    Network_SetPlayer (id, i, GUI_StringToAtom (tmp) );
    Network_SetPlayer2 (id, i, GUI_StringToAtom (name) );
    Dbg_Out ("hostPlayer[%u][%d] = \"%s\" \"%s\"\n", id, i, tmp, name);
    /* set name */
  }
  /* clear other players */
  for (; i < NUM_LOCAL_PLAYER; i ++) {
    Network_SetPlayer (id, i, ATOM_INVALID);
  }
  /* inform user interface */
  Network_QueueEvent (XBNW_GameConfig, id);
  /* that's all */
  return;
} /* Network_ReceiveGameConfig */


/*****************
 * player config *
 *****************/

/*
 * player config received from client
 */
XBAtom
Network_ReceivePlayerConfig (CFGType cfgType, unsigned id, int player, const char *line) // XBCC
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
    /* AddToPlayerConfig (CT_Remote, atom, line); */
    AddToPlayerConfig (cfgType, atom, line); // XBCC
    /* ok that's all for now */
    return ATOM_INVALID;
  }
  /* all data received */
  /* create message */
  if(cfgType!=CT_Central) {
    Dbg_Out ("peer id=%u send player %d config\n", id, player);
    switch (player) {
    case 0:  Network_QueueEvent (XBNW_RightPlayerConfig, id); break;
    case 1:  Network_QueueEvent (XBNW_LeftPlayerConfig,  id); break;
    case 2:  Network_QueueEvent (XBNW_Joy1PlayerConfig,  id); break;
    case 3:  Network_QueueEvent (XBNW_Joy2PlayerConfig,  id); break;
    default: break;
    }
  } else {
    //    Dbg_Out ("peer id=%u send player %d config\n", id, player);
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
    /* TODO: get rid of these events, not needed for -DSTATES */
    Network_QueueEvent (XBNW_TeamChange, host * NUM_LOCAL_PLAYER + player);
    Network_QueueEvent (XBNW_TeamChangeData, team);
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
 * end of file network.c
 */
