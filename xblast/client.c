/*
 * file client.c - communication interface for clients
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
#include "client.h"

#include "atom.h"
#include "com_to_server.h"
#include "com_dg_server.h"
#include "com_query.h"
#include "cfg_level.h"
#include "util.h"
#include "str_util.h"
#include "random.h"
#include "chat.h"

#ifdef WMS
#include "timeval.h"
#endif
#include "cfg_xblast.h"

/*
 * local macros
 */
#define TIME_POLL_QUERY 5

/*
 * local types
 */
typedef struct _xb_network_game_list XBNetworkGameList;
struct _xb_network_game_list {
  XBNetworkGameList *next;
  XBNetworkGame      game;
};

/*
 * local variables
 */
static XBComm  *comm  = NULL;
static XBComm  *dgram = NULL;
static XBComm **query = NULL;

static XBNetworkGameList *firstGame = NULL;
static XBNetworkGameList *lastGame  = NULL;
static XBNetworkGameList *nextGame  = NULL;
static unsigned           numGames  = 0;
static int                pingTime[MAX_HOSTS];
static unsigned           hostState[MAX_HOSTS];
static PlayerAction       playerAction[GAME_TIME+1][MAX_PLAYER];
static unsigned           serial;
static XBBool             rejected;
static XBBool             async;
static XBBool             fixed;

/*
 * local prototypes
 */
static void PollDatagram (const struct timeval *tv);

/*
 * try to connect to server
 */
XBBool
Client_Connect (CFGGameHost *cfg)
{
  /* inits */
  memset (pingTime, 0xFF, sizeof (pingTime));
  memset (hostState, 0xFF, sizeof (hostState));
  serial = 0xFF;
  /* create communincation */
  assert (comm == NULL);
  comm = C2S_CreateComm (cfg);
  if (NULL == comm) {
    return XBFalse;
  }
  return XBTrue;
} /* Client_Connect */

/*
 * return client id
 */
unsigned
Client_ID ()
{
  return serial;
} /* Client_ID */

/*
 * disconnect from server
 */
void
Client_Disconnect ()
{
  if (comm != NULL) {
    CommDelete (comm);
    comm = NULL;
  }
  if (dgram != NULL) {
    /* stop polling */
    GUI_SubtractPollFunction (PollDatagram);
    /* delete connection */
    CommDelete (dgram);
    dgram = NULL;
  }
} /* Client_Disconnect */

/*
 * nullify comm to denote disconnectedness
 */
void
Client_SetDisconnected ()
{
  comm = NULL;
  serial = 0xFF;
} /* Client_SetDisonnected */

/*
 * an error occured on comm socket, will be closed subsequently
 */
void
Client_NotifyError (void)
{
  /* shutdown datagram connection */
  if (dgram != NULL) {
    /* stop polling */
    GUI_SubtractPollFunction (PollDatagram);
    /* delete connection */
    CommDelete (dgram);
    dgram = NULL;
  }
  /* inform application */
  Network_QueueEvent (XBNW_Error, 0);
  GUI_SendEventValue (XBE_SERVER, XBSE_ERROR);
} /* Client_NotifyError */

/*
 * check version of remote client
 */
XBBool
Client_CheckRemoteVersion(unsigned id, XBAtom atom, CFGGamePlayers *cfg) {
  int maj, min, pat;

  /* check if initial game config from server - no version info here */
  if (cfg->num == 0) {
    Dbg_Out("Initial game config, ignoring version\n");
    return XBTrue;
  }
  /* otherwise check for existing version */
  if (! RetrieveGameVersion( CT_Remote, atom, &maj, &min, &pat ) ) {
    Dbg_Out("client %u sent no version, is < 2.10\n", id);
    return XBFalse;
  }
  Dbg_Out("client %u version = %i-%i-%i\n", id, maj, min, pat);
  return XBTrue;
} /* Server_CheckRemoteVersion */

/*
 * receive game config from server
 */
void
Client_ReceiveGameConfig (unsigned id, const char *data)
{
  CFGGameHost    cfgHost;
  CFGGameSetup   cfgLocal;
  CFGGameSetup   cfgRemote;
  CFGGamePlayers cfg;
  XBAtom         atom;
  
  atom = Network_ReceiveGameConfig (id, data, &cfg);
  /* check if data is complete */
  if (ATOM_INVALID != atom) {
    if (Client_CheckRemoteVersion(id, atom, &cfg)) {
      Network_ApplyGameConfig(id, atom, &cfg);
      /* changes for server game config */
      if (id == 0) {
	/* set correct hostname for server */
	if (RetrieveGameHost (CT_Remote, atom, &cfgHost) ) {
	  cfgHost.name = C2S_ServerName (comm);
	  StoreGameHost (CT_Remote, atom, &cfgHost);
	}
	/* set local overrides to game setup */
	if (RetrieveGameSetup (CT_Remote, atom,       &cfgRemote) &&
	    RetrieveGameSetup (CT_Local,  atomClient, &cfgLocal) ) {
	  cfgRemote.recordDemo = cfgLocal.recordDemo;
	  cfgRemote.bot = cfgLocal.bot;
	  cfgRemote.beep = cfgLocal.beep;
	  cfgRemote.Music = cfgLocal.Music;
	  StoreGameSetup (CT_Remote, atom, &cfgRemote);
	}
      }
    } else {
      Dbg_Out("Disconnecting from server\n");
      Network_QueueEvent (XBNW_Disconnected, 0);
    }
  }
} /* Client_ReceiveGameConfig */

/*
 * receive player config from server
 */
void
Client_ReceivePlayerConfig (unsigned id, unsigned player, const char *data)
{
  /* (void) Network_ReceivePlayerConfig (id, player, data); */
  (void) Network_ReceivePlayerConfig (CT_Remote, id, player, data);
} /* Client_ReceivePlayerConfig */

/*
 * receive level config from server
 */
void
Client_ReceiveLevelConfig (unsigned iob, const char *data)
{
  if (NULL != data) {
    AddToRemoteLevelConfig (iob, data);
    return;
  }
  /* yes, all data received */
  Dbg_Out("+++LEVEL+++ checking remote level for version\n");
  Client_LevelRejection( !CheckRemoteLevelConfig() );
  Network_QueueEvent (XBNW_LevelConfig, 0);
} /* Client_ReceiveLevelConfig */

/*
 * another host has disconnected
 */
void
Client_ReceiveDisconnect (unsigned id)
{
  Network_QueueEvent (XBNW_Disconnected, id);
} /* Client_ReceiveDisconnect */

/*
 * server has sent datagram port
 */
void
Client_ReceiveDgramPort (unsigned id, unsigned short port)
{
  CFGGameHost cfgHost;
  XBBool      usingNat = XBFalse;

  assert (comm != NULL);
  assert (dgram == NULL);

  serial = id;
  /* first check if we are using NAT to get to the server */
  if (id != 0 && id < MAX_HOSTS) {
    RetrieveGameHost (CT_Remote, atomArrayHost0[id], &cfgHost);
    if (0 == strcmp (cfgHost.name, C2S_ServerName (comm))) {
      usingNat = XBTrue;
    }
  }
#ifdef DEBUG_NAT
  usingNat = XBTrue;
#endif
  dgram = D2S_CreateComm (C2S_ClientName (comm), C2S_ServerName (comm), port);
  if (NULL == dgram) {
    /* error we disconnect */
    CommDelete (comm);
    return;
  }
  if (! usingNat) {
    /* send port to server */
    C2S_SendDgramPort (comm, D2S_Port (dgram));
  } else {
    Dbg_Out ("using NAT\n");
    /* send "any port" to notify use of n.a.t.  */
    C2S_SendDgramPort (comm, 0);
  }
  Dbg_Out(" client id is %u\n",id);
  SetHostType (XBPH_Client1 + id - 1);
  /* poll connection */
  GUI_AddPollFunction (PollDatagram);
} /* Client_ReceiveDgramPort */

/*
 * server has requested game start
 */
void
Client_ReceiveStart (unsigned id)
{
  Network_QueueEvent (XBNW_StartGame, id);
} /* Client_ReceiveStart */

/*
 * server hast sent new seed for random number generator
 */
void
Client_ReceiveRandomSeed (unsigned seed)
{
  SeedRandom (seed);
} /* Client_ReceiveRandomSeed */

/*
 * server notified that all clients reached sync point
 */
void
Client_ReceiveSync (XBNetworkEvent event)
{
  /* TODO filter events */
  Network_QueueEvent (event, 0);
} /* Client_ReceiveSync */

/*
 * tell server that a sync point has been reached
 */
void
Client_SendSync (XBNetworkEvent event)
{
  if (NULL != comm) {
    C2S_Sync (comm, event);
  }
} /* Client_SendSync */

/*
 * send host state to server
 */
void
Client_SendHostState (unsigned state)
{
  C2S_SendHostState(comm, state);
} /* Client_SendHostState */

/*
 * server has send host state for a host
 */
void
Client_ReceiveHostState (unsigned id, unsigned state)
{
  assert( id < MAX_HOSTS);
  hostState[id] = state;
  Network_QueueEvent (XBNW_HostChange, id);
} /* Client_ReceiveHostState */

/*
 * retrieve host state for a host
 */
unsigned
Client_GetHostState (unsigned id)
{
  assert( id < MAX_HOSTS);
  return hostState[id];
} /* Client_GetHostState */

/*
 * server has send team state for a host
 */
void
Client_ReceiveTeamState (unsigned id, unsigned team)
{
  Network_QueueEvent (XBNW_TeamChange, id);
  Network_QueueEvent (XBNW_TeamChangeData, team);
} /* Client_ReceiveTeamState */

/*
 * server has sent chat
 */
void Client_ReceiveChat(XBChat *chat)
{
  
  BMPlayer         *ps;
  int numOfPlayers=0;
  int counter=0,team=0;
  numOfPlayers=  GetNumOfPlayers();
  Dbg_Out("seetin  ting chat mode %u\n",chat->how); 
  if(chat->how!=numOfPlayers&& chat->how<255) {
    if(chat->how>numOfPlayers){
      /*team msg */
      for (ps = player_stat,counter=0; ps < player_stat + numOfPlayers; ps ++,counter++) 
	{
	  if(chat->fh==counter){
	    team=ps->team;
	    for (ps = player_stat,counter=0; ps < player_stat + numOfPlayers; ps ++,counter++) {
	      if(ps->team==team&&ps->local){
		Dbg_Out("seetin  ting chat2\n"); 
		SetChat(chat->txt,XBTrue);
		Chat_Receive(chat);
		break;
	      }
	    }
	    break;
	  }
	}
    }else
      { 
	/*private */
      for (ps = player_stat,counter=0; ps < player_stat + numOfPlayers; ps ++,counter++) 
	{
	  if(chat->how==ps->localDisplay){
	    
	    Dbg_Out("seetin  ting chat1 how %i localdisplay %i\n",chat->how,ps->localDisplay); 
	    SetChat(chat->txt,XBTrue);
	    Chat_Receive(chat);
	  }
	}
      }
  }else{
    /* public */
  Dbg_Out("seetin  ting chat0\n"); 
  SetChat(chat->txt,XBTrue);
  Chat_Receive(chat);
  }
} /* Client_ReceiveChat */

/*------------------------------------------------------------------------
 *
 * Datagrams from server
 *
 *------------------------------------------------------------------------*/

/*
 * server has finished level
 */
void
Client_ReceiveFinish ()
{
  /* inform application */
  GUI_SendEventValue (XBE_SERVER, XBSE_FINISH);
} /* Client_ReceiveFinish */

/*
 * server has send keys for new frame
 */
void
Client_ReceivePlayerAction (int gameTime, const PlayerAction *keys)
{
  assert (gameTime <= GAME_TIME);
  /* inform application */
  GUI_SendEventValue (XBE_SERVER, gameTime);
  /* copy keys (simple version) */
  memcpy (&playerAction[gameTime][0], keys, MAX_PLAYER*sizeof (PlayerAction));
} /* Client_ReceivePlayerAction */

/*
 * get server keys for new frame
 */
void
Client_GetPlayerAction (int gameTime, PlayerAction *keys)
{
  assert (gameTime <= GAME_TIME);
  /* copy keys (simple version) */
  memcpy (keys, &playerAction[gameTime][0], MAX_PLAYER*sizeof (PlayerAction));
} /* Client_PlayerAction */

/*
 * received ping time for one client
 */
void
Client_ReceivePingTime (unsigned clientID, int _pingTime)
{
  assert (clientID < MAX_HOSTS);
  /* check value */
  if (pingTime[clientID] != _pingTime) {
    pingTime[clientID] = _pingTime;
    /* inform application */
    Network_QueueEvent (XBNW_PingReceived, clientID);
  }
} /* Client_ReceivePingTime */

/*
 * get ping time of server to given host
 */
int
Client_GetPingTime (unsigned clientID)
{
  assert (clientID < MAX_HOSTS);
  return pingTime[clientID];
} /* Client_GetPingTime */

/*------------------------------------------------------------------------
 *
 * Datagrams to server
 *
 *------------------------------------------------------------------------*/

/*
 * polling for datagram connections: send pings, disconnect on timeout
 */
static void
PollDatagram (const struct timeval *tv)
{
  if (! D2S_Connected (dgram)) {
    D2S_SendConnect (dgram);
  }
  if (NULL != dgram && D2S_Timeout (dgram, tv)) {
    /* disconnect from server */
    Client_NotifyError ();
  }
} /* PollDatagram */

/*
 * reset datagram connection
 */
void
Client_ResetPlayerAction (void)
{
  if (NULL != dgram) {
    D2S_Reset (dgram);
  }
} /* Client_ResetPlayerAction */

/*
 * send own keys to server
 */
void
Client_SendPlayerAction (int gameTime, const PlayerAction *keys)
{
  D2S_SendPlayerAction (dgram, gameTime, keys);
} /* Client_SendPlayerAction */

/*
 * send end of level acknowledgement
 */
void
Client_FinishPlayerAction (int gameTime)
{
  D2S_SendFinish (dgram, gameTime);
} /* Client_FinishPlayerAction */

/*
 * flush out remaining data
 */
XBBool
Client_FlushPlayerAction (void)
{
  return D2S_Flush (dgram);
} /* Client_FlushPlayerAction */

/*------------------------------------------------------------------------*
 *
 * query for local and remote games
 *
 *------------------------------------------------------------------------*/

/*
 * delete current list of network games
 */
static void
DeleteGameList (void)
{
  XBNetworkGameList *next;

  while (firstGame != NULL) {
    next = firstGame->next;
    /* delete data */
    free (firstGame->game.host);
    free (firstGame->game.game);
    free (firstGame->game.version);
    free (firstGame);
    firstGame = next;
  }
  lastGame = NULL;
  nextGame = NULL;
  numGames = 0;
} /* DeleteGameList */

/*
 * Search lan query
 * try to establish COMM_Query sockets for each interface
 * send query on all created sockets
 */
void
Client_StartQuery (void)
{
  size_t                   numInter;
  const XBSocketInterface *inter;
  size_t                   i, j;

  assert (NULL == query);
  inter = Socket_GetInterfaces (&numInter);
  if (NULL == inter) {
    return;
  }
  /* alloc maximum possible pointers */
  query = calloc (1 + numInter, sizeof (XBComm *));
  assert (NULL != query);
  /* start query on each broadcast device */
  for (i = 0, j = 0; i < numInter; i ++) {
    if (NULL != inter[i].addrBroadcast &&
	NULL != (query[j] = Query_CreateComm (inter[i].addrDevice, 16168, inter[i].addrBroadcast) ) ) {
      Dbg_Out ("query %u, %s\n", i, inter[i].addrBroadcast);
      j ++;
    }
  }
  Client_RestartQuery ();
} /* Client_StartQuery */

/*
 * XBCC Search central query
 * try to establish COMM_Query sockets for each interface
 * send query on all created sockets
 */
void
Client_StartCentralQuery (void)
{
  size_t                   numInter;
  const XBSocketInterface *inter;
  size_t                   i, j;
  CFGCentralSetup          centralSetup;

  assert (NULL == query);
  inter = Socket_GetInterfaces (&numInter);
  if (NULL == inter) {
    return;
  }
  RetrieveCentralSetup (&centralSetup);
  if (NULL == centralSetup.name) {
    return;
  }
  /* alloc 1 pointer (to central) */
  query = calloc (1 + numInter, sizeof (XBComm *));
  assert (NULL != query);
  Dbg_Out("Connecting to central %s:%u\n", centralSetup.name, centralSetup.port);
  /*  Dbg_Out("Connecting to central %s:%u\n", centralSetup.name, 16168); */
  /* start query on one device */
#ifdef W32
  Dbg_Out("W32\n");
  for (i = 0, j = 0; i < numInter; i ++) { 
#else
  Dbg_Out("Linux\n");
  for (i = 1, j = 0; i < numInter; i ++) {
#endif
    if (NULL != (query[j] = Query_CreateComm (inter[i].addrDevice, centralSetup.port, centralSetup.name) ) ) {
      Dbg_Out ("query %u, %s\n", i, centralSetup.name);
      j ++;
    }
  }
  Client_RestartQuery ();
} /* Client_StartCentralQuery */

/*
 * send a query on all valid COMM_Query sockets
 */
void
Client_RestartQuery (void)
{
  DeleteGameList ();

  if (NULL != query) {
    struct timeval tv;
    int    i;
    gettimeofday (&tv, NULL);
    for (i = 0; query[i] != NULL; i ++) {
      if (! Query_isDeleted(query[i])) {
        Query_Send (query[i], &tv);
      }
    }
  }
} /* Client_RestartQuery */

/*
 * stop query to central/lan
 */
void
Client_StopQuery (void)
{
  size_t i;

  DeleteGameList ();

  /* delete communications */
  if (NULL == query) {
    return;
  }
  for (i = 0; query[i] != NULL; i ++) {
    if (!Query_isDeleted(query[i])) {
      CommDelete (query[i]);
    }
    free(query[i]);
  }
  free (query);
  query = NULL;
} /* Client_StopQuery */

/*
 * receive reply from a game server on lan or central
 */
void
Client_ReceiveReply (const char *host, unsigned short port, int ping, const char *version, 
		     const char *game, int numLives , int numWins , int frameRate)
{
  XBNetworkGameList *ptr;

  /* alloc data */
  ptr = calloc (1, sizeof (*ptr));
  assert (NULL != ptr);
  /* fill in data */
  ptr->game.host      = DupString (host);
  ptr->game.port      = port;
  ptr->game.ping      = ping;
  ptr->game.version   = DupString (version);
  ptr->game.game      = DupString (game);
  ptr->game.numLives  = numLives;
  ptr->game.numWins   = numWins;
  ptr->game.frameRate = frameRate;
  
  /* append to list */
  if (NULL == lastGame) {
    firstGame = lastGame = nextGame = ptr;
  } else {
    lastGame->next = ptr;
    lastGame       = ptr;
  }
  /* inform application */
  Network_QueueEvent (XBNW_NetworkGame, numGames ++);
} /* Client_ReceiveReply */

/*
 * game info for application
 */
const XBNetworkGame *
Client_FirstNetworkGame (unsigned index)
{
  unsigned i;
  const XBNetworkGame *ptr;

  /* find index-th game */
  nextGame = firstGame;
  for (i = 0; i < index; i ++) {
    if (nextGame == NULL) {
      return NULL;
    }
    nextGame = nextGame->next;
  }
  if (nextGame == NULL) {
    return NULL;
  }
  ptr      = &nextGame->game;
  nextGame =  nextGame->next;
  return ptr;
} /* Client_FirstNetworkGame */

/*
 * game info for application
 */
const XBNetworkGame *
Client_NextNetworkGame (void)
{
  const XBNetworkGame *ptr;

  if (NULL == nextGame) {
    return NULL;
  }
  ptr      = &nextGame->game;
  nextGame =  nextGame->next;
  return ptr;
} /* Client_NextNetworkGame */

/*
 * manually set rejection status for a level config
 */
void
Client_LevelRejection(XBBool rej)
{
  Dbg_Out("+++LEVEL+++ setting level rejection to %u\n", rej);
  rejected = rej;
} /* Client_LevelRejection */

/*
 * manually set fixed status for a level config
 */
void
Client_LevelFix(XBBool fx)
{
  Dbg_Out("+++LEVEL+++ setting level fix to %u\n", fx);
  fixed = fx;
} /* Client_LevelFix */

/*
 * query rejection status for level config
 */
XBBool
Client_RejectsLevel(void)
{
  Dbg_Out("+++LEVEL+++ querying level rejection = %u\n", rejected);
  return rejected;
} /* Client_RejectsLevel */

/*
 * query fixed status for a level config
 */
XBBool
Client_FixedLevel(void)
{
  Dbg_Out("+++LEVEL+++ querying level fix = %u\n", fixed);
  return fixed;
} /* Client_Fixed level */

/*
 * reset or fix a level config
 */
void
Client_ActivateLevel (unsigned how)
{
  if (how == 0) {
    Dbg_Out("+++LEVEL+++ received reset from server\n");
    Client_LevelRejection(XBTrue);
    /* clear level config in game_client: LevelFromServer */
  } else {
    Dbg_Out("+++LEVEL+++ received activation from server\n");
    Client_LevelFix(XBTrue);
  }
  Network_QueueEvent (XBNW_LevelConfig, how);
} /* Client_Activate level */

/*
 * send rejection status to server
 */
void
Client_SendLevelCheck ()
{
  if (NULL != comm) {
    Dbg_Out("+++LEVEL+++ sending LevelCheck(%u)\n",rejected);
    C2S_LevelCheck (comm, rejected);
  }
} /* Client_SendLevelCheck */

/*
 * manually set async status for level
 */
void
Client_SetLevelAsync(XBBool as)
{
  Dbg_Out("+++RESULT+++ setting async to %u\n",as);
  async = as;
} /* Client_SetLevelAsync */

/*
 * query async status for level
 */
XBBool
Client_LevelAsynced(void)
{
  Dbg_Out("+++RESULT+++ querying async=%u\n",async);
  return async;
} /* Client_LevelAsynced */

/*
 * send winner team to server
 */
void
Client_SendWinner(unsigned team)
{
  if (NULL != comm) {
    Dbg_Out("+++RESULT+++ sending winner team = %u\n",team);
    C2S_SendWinner (comm, team);
  }
} /* Client_SendWinner */

/*
 * receive async status from server
 */
void
Client_ReceiveAsync(unsigned ev)
{
  /* ev always equal to XBNW_SyncLevelResult */
  Dbg_Out("+++RESULT+++ receiving level result async\n");
  async = XBTrue;
  Network_QueueEvent(ev,XBTrue);
} /* Client_ReceiveAsync */

/*
 * send a chat to server
 */
void
Client_SendChat(unsigned fp, unsigned th, unsigned tp, unsigned how, char *txt)
{
  XBChat *chat;
  if (NULL != comm) {
    chat = Chat_Create(0x00,fp,th,tp,how,txt);
    Dbg_Out("+++CHAT+++ sending line to server %s\n",chat->txt);
    C2S_SendChat(comm, chat);
  }else{
    Dbg_Out("+++CHAT+++ sending NO line to server\n");
  }

} /* Client_SendChat */

/*
 * end of file client.c
 */
