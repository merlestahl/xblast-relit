/*
 * file server.c - communication interface for the server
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
#include "server.h"
#ifdef WMS
#include "timeval.h"
#endif

#include "cfg_player.h"
#include "com_listen.h"
#include "com_to_client.h"
#include "com_dg_client.h"
#include "com_reply.h"
#include "random.h"

#include "com_newgame.h"  // XBCC
#include "cfg_xblast.h" // XBCC

#include "chat.h"
#include "version.h"

/*
 * local variables
 */
static XBComm *listenComm   = NULL;
static XBComm *replyComm    = NULL;
static XBComm **query       = NULL; // XBCC

static XBBool  fixedUdpPort = XBFalse;
static XBBool  allowNat     = XBFalse;
static XBBool  beep     = XBFalse;
static PlayerAction playerAction[MAX_HOSTS][MAX_PLAYER];
static unsigned  levelStatus[MAX_HOSTS];
static unsigned   levelWinner[MAX_HOSTS];
static unsigned   hostState[MAX_HOSTS];
static XBBool     isServer   = XBFalse;

XBBool GetIsServer(){
  return isServer;
}

void SetIsServer(XBBool value){
  isServer=value;
}
/*
 * server starts to listen for clients
 */
XBBool
Server_StartListen (CFGGameHost *cfg)
{
  CFGGame   cfgGame;
  CFGPlayer cfgPlayer;
  int               i;
  /* init */
  memset (hostState, 0xFF, sizeof (hostState));
  /* Step 1: game setup */
  if (RetrieveGame (CT_Local, atomServer, &cfgGame) ) {
    StoreGame (CT_Remote, atomLocal, &cfgGame);
  }
  StoreGameVersion(CT_Remote, atomLocal);
  /* Step 2: player data */
  for (i = 0; i < cfgGame.players.num; i ++) {
    Network_SetPlayer (0, i, cfgGame.players.player[i]);
    if (ATOM_INVALID != cfgGame.players.player[i]) {
      if (RetrievePlayer (CT_Local, cfgGame.players.player[i], cfgGame.players.teamColor[i], &cfgPlayer)) {
	StorePlayer (CT_Remote, cfgGame.players.player[i], &cfgPlayer);
      }
    }
  }
  for (; i < NUM_LOCAL_PLAYER; i ++) {
    Network_SetPlayer (0, i, ATOM_INVALID);
  }
  /* listen on tcp-port for clients */
  assert (listenComm == NULL);
  listenComm = CommCreateListen (cfg, XBFalse); // XBCC not central
  if (NULL == listenComm) {
    return XBFalse;
  }
  /* allow client to browse for games */
  if (cfg->browseLan) {
    assert (NULL == replyComm);
    replyComm = Reply_CreateComm (16168, cfg, &cfgGame.setup);
    if (NULL == replyComm) {
      Dbg_Out ("failed to open reply socket\n");
    }
  }
  if (query!=NULL) {
    Server_StopNewGame(); // see Server_StopListen 
  }
  if (cfg->central) {
    Server_StartCentralNewGame(cfg, &cfgGame.setup);
  }
  /* flag for fixed udp-ports */
  fixedUdpPort = cfg->fixedUdpPort;
  /* flag to allow clients using NAT */
  allowNat     = cfg->allowNat;
  beep         = cfg->beep;
  /* that'S all */
  return XBTrue;
} /* Server_StartListen */

/*
 * delete port for listening
 */
void
Server_StopListen (void)
{
  /* delete listen port */
  assert (NULL != listenComm);
  CommDelete (listenComm);
  listenComm = NULL;
  /* delete reply socket */
  if (NULL != replyComm) {
    CommDelete (replyComm);
    replyComm = NULL;
  }
  if (query!=NULL) {
    /* Server_CloseNewGame(); */
    /* Server_StopNewGame(); for some reason if closed now socket does not flush */
  }
} /* Server_StopListen */

/*
 * send disconnect signal to a client
 */
void
Server_SendDisconnect (unsigned clientID)
{
  assert (clientID > 0);
  assert (clientID < MAX_HOSTS);
  /* disconnect from client */
  if (S2C_Connected (clientID) ) {
    S2C_Disconnect (clientID);
  }
  if (D2C_Connected (clientID) ) {
    D2C_Disconnect (clientID);
  }
} /* Server_SendDisconnect */

/*
 * send disconnect signal to all clients
 */
void
Server_SendDisconnectAll (void)
{
  unsigned clientID;

  /* disconnect from client */
  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    Server_SendDisconnect (clientID);
  }
} /* Server_SendDisconnectAll */

/*
 * a client has connected to server
 */
void
Server_Accept (unsigned id, const char *hostName, unsigned port)
{
  CFGGameHost cfg;
  unsigned    client;
  int         player;
  XBAtom      atom;
  time_t ltime;

  assert (hostName != NULL);
  assert (id > 0);
  assert (id < MAX_HOSTS);
  time(&ltime);

  /* produce beep if wanted*/
  if (beep){
#ifdef W32
    fprintf (stderr,"\n%s client adr=%s:%u id=%u connected \a\n",ctime(&ltime),hostName, port, id);
    
#else  
Dbg_Out ("\n%s client adr=%s:%u id=%u connected \a\n",ctime(&ltime),hostName, port, id);

#endif
  }
  else{
    Dbg_Out ("\n%s client adr=%s:%u id=%u connected \n",ctime(&ltime),hostName, port, id);
  }
  /* clear host entry in database */
  DeleteGameConfig (CT_Remote, atomArrayHost0[id]);
  /* store in database */
  memset (&cfg, 0, sizeof (cfg));
  cfg.name = hostName;
  cfg.port = port;
  StoreGameHost (CT_Remote, atomArrayHost0[id], &cfg);
  /* create message */
  Network_QueueEvent (XBNW_Accepted, id);
  /* 2. send configuration of other clients to this client */
  for (client = 0; client < MAX_HOSTS; client ++) {
    if (client == 0 || S2C_Connected (client) ) {
      /* 2a game players */
      S2C_SendGameConfig (id, client, client ? atomArrayHost0[client] : atomLocal);
      /* detailed player setup */
      for (player = 0; player < NUM_LOCAL_PLAYER; player ++) {
	atom = Network_GetPlayer (client, player);
	if (ATOM_INVALID != atom) {
	  S2C_SendPlayerConfig (id, client, player, atom); // XBCC
	}
      }
    }
  }
  /* 3. create udp connection for client */
  D2C_CreateComm (id, S2C_LocalName (id), fixedUdpPort);
  S2C_SendDgramPort (id, D2C_Port (id));
  /* 4. query client player config */
  S2C_QueryGameConfig (id);
} /* Server_Accept */

/*
 * check version of client
 */
XBBool
Server_CheckRemoteVersion(unsigned id, XBAtom atom) {
  int maj, min, pat;

  if (! RetrieveGameVersion( CT_Remote, atom, &maj, &min, &pat ) ) {
    Dbg_Out("client %u sent no version, is < 2.10\n", id);
    return XBFalse;
  }
  Dbg_Out("client %u version = %i-%i-%i\n", id, maj, min, pat);
  return XBTrue;
} /* Server_CheckRemoteVersion */

/*
 * game config received from client
 */
void
Server_ReceiveGameConfig (unsigned id, const char *line)
{
  XBAtom   atom;
  unsigned client;
  int      player;
  CFGGamePlayers cfg;

  atom = Network_ReceiveGameConfig (id, line, &cfg);
  /* check if data is complete */
  if (ATOM_INVALID != atom) {
    if (Server_CheckRemoteVersion(id, atom)) {
      Network_ApplyGameConfig(id, atom, &cfg);
      /* 1. send game config to other clients */
      for (client = 1; client < MAX_HOSTS; client ++) {
	if (S2C_Connected (client) ) {
	  S2C_SendGameConfig (client, id, atom);
	}
      }
      /* 2. query player config */
      for (player = 0; player < cfg.num; player ++) {
	DeletePlayerConfig (CT_Demo, Network_GetPlayer (id, player));
	S2C_QueryPlayerConfig (id, player);
      }
    } else {
      Dbg_Out("Disconnecting client %u !\n", id);
      Server_SendDisconnect(id);
    }
  }
} /* Server_ReceiveGameConfig */

/*
 * player config received from client
 */
void
Server_ReceivePlayerConfig (unsigned id, int player, const char *line)
{
  unsigned client;
  XBAtom   atom;

  /* store player for config */
  atom = Network_ReceivePlayerConfig (CT_Remote, id, player, line); // XBCC
  /* if atom is valid, data is complete */
  if (ATOM_INVALID != atom) {
    /* 2. send player config to other clients */
    for (client = 1; client < MAX_HOSTS; client ++) {
      if (S2C_Connected (client) ) {
	S2C_SendPlayerConfig (client, id, player, atom);
      }
    }
  }
} /* Server_ReceivePlayerConfig */

/*
 * a client has disconnected: remove sockets and inform other clients
 */
void
Server_ReceiveDisconnect (unsigned id)
{
  unsigned clientID;

  /* send disconnect message to other clients */
  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (clientID != id && S2C_Connected (clientID) ) {
      S2C_HostDisconnected (clientID, id);
    }
  }
  /* delete datagram connection */
  if (D2C_Connected (id) ) {
    D2C_Disconnect (id);
  }
  /* create message */
  Network_QueueEvent (XBNW_Disconnected, id);
  Dbg_Out ("client id=%u disconnected\n", id);
} /* Server_ReceiveDisconnect */

/*
 * client has sent dgram port
 */
void
Server_ReceiveDgramPort (unsigned id, unsigned short port)
{
  /* set port for datagram conection */
  if (0 != port || allowNat) {
    D2C_Connect (id, S2C_HostName (id), port);
  } else {
    Server_SendDisconnect (id);
  }
} /* Server_ReceiveDgramPort */

/*
 * send start game to single client
 */
void
Server_SendStart (unsigned id)
{
  /* send game config to client */
  S2C_SendGameConfig (id, 0, atomArrayHost0[0]);
  /* send start signal to client */
  S2C_StartGame (id);
} /* Server_SendStart */

/*
 * send random seed to clients
 */
void
Server_SendRandomSeed ()
{
  unsigned client;
  unsigned seed = GetRandomSeed ();

  for (client = 1; client < MAX_HOSTS; client ++) {
    if (S2C_Connected (client) ) {
      S2C_SendRandomSeed (client, seed);
    }
  }
} /* Server_SendRandomSeed */

/*
 * send level data to all clients
 */
void
Server_SendLevel (const DBRoot *level)
{
  unsigned client;

  Dbg_Out("+++LEVEL+++ sending level data to clients\n");
  S2C_ShowConnected();
  for (client = 1; client < MAX_HOSTS; client ++) {
    if (S2C_Connected (client) ) {
      S2C_SendLevelConfig (client, level);
    }
  }
} /* Server_SendLevel */

/*
 * reset datagrams connections for new level
 */
void
Server_ResetPlayerAction (void)
{
  unsigned client;

  for (client = 1; client < MAX_HOSTS; client ++) {
    if (D2C_Connected (client) ) {
      D2C_Reset (client);
    }
  }
} /* Server_ResetPlayerAction */

/*
 * send player action to client
 */
void
Server_SendPlayerAction (int gameTime, const PlayerAction *playerAction)
{
  unsigned client;

  for (client = 1; client < MAX_HOSTS; client ++) {
    if (D2C_Connected (client) ) {
      D2C_SendPlayerAction (client, gameTime, playerAction);
    }
  }
} /* Server_SendPlayerAction */

/*
 * send chat to clients
 * TODO: do not ignore how settings!
 */
void
Server_SendChat (unsigned fp, unsigned th, unsigned tp, unsigned how, char *txt)
{
  XBChat *chat;
  unsigned client;

    chat = Chat_Create(0x00,fp,th,tp,how,txt);
  Dbg_Out("+++CHAT+++ sending line to clients %s",chat->txt);
  for (client = 1; client < MAX_HOSTS; client ++) {
    if (S2C_Connected (client) ) {
      Dbg_Out("%u ",client);
      S2C_SendChat (client, chat);
    }
  }
  Dbg_Out("\n");
} /* Server_SendChat */
static void
Server_ReSendChat (XBChat *chat)
{
  unsigned client;
Dbg_Out("+++CHAT+++ sending line to clients ");
  for (client = 1; client < MAX_HOSTS; client ++) {
    if (S2C_Connected (client) ) {
      Dbg_Out("%u ",client);
      S2C_SendChat (client, chat);
    }
  }
  Dbg_Out("\n");
} /* Server_ReSendChat */
/*
 * send finish player actions (= end of level) to clients
 */
void
Server_FinishPlayerAction (int gameTime)
{
  unsigned client;

  for (client = 1; client < MAX_HOSTS; client ++) {
    if (D2C_Connected (client) ) {
      D2C_SendFinish (client, gameTime);
    }
  }
} /* Server_FinishPlayerAction */

/*
 * flush last player actions
 */
XBBool
Server_FlushPlayerAction (void)
{
  XBBool   result;
  unsigned client;

  result = XBTrue;
  for (client = 1; client < MAX_HOSTS; client ++) {
    if (D2C_Connected (client) ) {
      if (! D2C_Flush (client)) {
	result = XBFalse;
      }
    }
  }
  return result;
} /* Server_FlushPlayerAction */

/*
 * client has reached a sync point
 */
void
Server_ReceiveSync (unsigned id, XBNetworkEvent event)
{
  /* inform application */
  Network_QueueEvent (event, id);
} /* Server_ReceiveSync */

/*
 * tell clients that all clients have reached sync point
 */
void
Server_SendSync (XBNetworkEvent event)
{
  unsigned clientID;

  /* to all connected client */
  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (S2C_Connected (clientID) ) {
      S2C_Sync (clientID, event);
    }
  }
} /* Server_SendSync */

/*
 * receive host state change from client
 */
void
Server_ReceiveHostState (unsigned id, unsigned state)
{
  assert(id < MAX_HOSTS);
  hostState[id] = state;
  Network_QueueEvent (XBNW_HostChange, id);
} /* Server_ReceiveHostState */

/*
 * retrieve host state change from client
 */
unsigned
Server_GetHostState (unsigned id)
{
  assert(id < MAX_HOSTS);
  return hostState[id];
} /* Server_GetHostState */

/*
 * send host state to all clients
 */
void
Server_SendHostState (unsigned id, unsigned state)
{
  unsigned clientID;

  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (S2C_Connected (clientID) ) {
      S2C_SendHostState (clientID, id, state);
    }
  }
} /* Server_SendHostState */

/*
 * send team state to all clients
 */
void
Server_SendTeamState (unsigned id, unsigned team)
{
  unsigned clientID;

  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (S2C_Connected (clientID) ) {
      S2C_SendTeamState (clientID, id, team);
    }
  }
} /* Server_SendTeamState */

/*
 * received level finish from clients
 */
void
Server_ReceiveFinish (unsigned id)
{
} /* Server_ReceiveFinish */

/*
 * received keys from one client
 */
void
Server_ReceivePlayerAction (unsigned id, int gameTime, const PlayerAction *keys)
{
  int i;

  assert (id > 0);
  assert (id < MAX_HOSTS);
  assert (playerAction != NULL);

  for (i = 0; i < MAX_PLAYER; i ++) {
    if (keys[i].dir != GoDefault) {
      playerAction[id][i].dir     = keys[i].dir;
    }
    if (keys[i].bomb) {
      playerAction[id][i].bomb    = XBTrue;
    }
    if (keys[i].special) {
      playerAction[id][i].special = XBTrue;
    }
    if (keys[i].pause) {
      playerAction[id][i].pause   = XBTrue;
    }
    if (keys[i].abort != ABORT_NONE) {
      playerAction[id][i].abort   = keys[i].abort;
    }
    /* Skywalker */
    if (keys[i].laola) {
      playerAction[id][i].laola  = XBTrue;
    } else {
      playerAction[id][i].laola  = XBFalse;
      if (keys[i].looser) {
	playerAction[id][i].looser  = XBTrue;
      } else {
	playerAction[id][i].looser  = XBFalse;
      }
    }
    /* */
  }
} /* Server_ReceivePlayerAction */

/*
 * read player keys from local buffer
 */
void
Server_GetPlayerAction (unsigned id, int player, PlayerAction *action)
{
  assert (id > 0);
  assert (id < MAX_HOSTS);
  assert (player < MAX_PLAYER);
  assert (playerAction != NULL);
  /* copy data */
  *action = playerAction[id][player];
} /* Server_GetPlayerAction */

/*
 * clear player action data
 */
void
Server_ClearPlayerAction (void)
{
  unsigned id;
  int      player;

  for (id = 0; id < MAX_HOSTS; id ++) {
    for (player = 0; player < MAX_PLAYER; player ++) {
      playerAction[id][player].player  = player;
      playerAction[id][player].dir     = GoDefault;
      playerAction[id][player].bomb    = XBFalse;
      playerAction[id][player].special = XBFalse;
      playerAction[id][player].pause   = XBFalse;
      playerAction[id][player].abort   = ABORT_NONE;
    }
  }
} /* Server_ClearPlayerAction */

/*
 * deal with i/o error on client-server tcp connection
 */
void
Server_NotifyError (unsigned clientID)
{
  assert (clientID > 0);
  assert (clientID < MAX_HOSTS);
  if (S2C_Connected (clientID) ) {
    S2C_Disconnect (clientID);
  }
  if (D2C_Connected (clientID) ) {
    D2C_Disconnect (clientID);
  }
  /* inform application */
  Network_QueueEvent (XBNW_Error, clientID);
} /* Server_NotifyError */

/*
 * last ping time of client
 */
int
Server_GetPingTime (unsigned clientID)
{
  assert (clientID > 0);
  assert (clientID < MAX_HOSTS);
  if (! D2C_Connected (clientID) ) {
    return -1;
  }
  return (int) D2C_LastPing (clientID);
} /* Server_PingTime */

/*
 * ping received => inform application
 */
void
Server_ReceivePing (unsigned clientID)
{
  Network_QueueEvent (XBNW_PingReceived, clientID);
} /* Server_ReceivePing */

/*
 * server received chat from a client
 */
void Server_ReceiveChat(XBChat *chat){

  BMPlayer         *ps;
  int numOfPlayers=0;
  int counter=0,team=0;
  numOfPlayers=  GetNumOfPlayers();
  Dbg_Out("seetin  ting chat mode %u\n",chat->how); 
    if(chat->how!=numOfPlayers && chat->how<255) {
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
  SetChat(chat->txt,XBTrue);
  Chat_Receive(chat);
  Dbg_Out("seetin  ting chat0\n"); 
  }
  Server_ReSendChat(chat);
} /* Server_ReceiveChat */

/*
 * create connection to central for game info
 */
void
Server_StartCentralNewGame (const CFGGameHost *cfg, const CFGGameSetup *setup)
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
  /* start query on one device */
  Dbg_Out("numInter = %d\n",numInter);

  /* FIXXX used to be i=1 worked on linux */
#ifdef W32
  Dbg_Out("W32\n");
#ifdef CYG
  for (i = 0, j = 0; (j == 0) && (i < numInter); i ++) {
#else
  for (i = 1, j = 0; (j == 0) && (i < numInter); i ++) {
#endif
#else
  Dbg_Out("Linux\n");
  for (i = 1, j = 0; (j == 0) && (i < numInter); i ++) {
#endif
    if (NULL != (query[j] = NewGame_CreateComm (inter[i].addrDevice, centralSetup.port, centralSetup.name, cfg, setup) ) ) {
      Dbg_Out ("query %u, %s\n", i, centralSetup.name);
      j ++;
    }
  }
  Server_RestartNewGame(1,"");
} /* Server_StartCentralNewGame */

/*
 * send game info to central
 */
/* GAMEONFIX */
void
Server_RestartNewGame (int num, const char *score)
{
  if (NULL != query) {
    struct timeval tv;
    int    i;
    gettimeofday (&tv, NULL);
    for (i = 0; query[i] != NULL; i ++) {
      NewGame_Send (query[i], &tv, num, score);
    }
  }
} /* Server_RestartQuery */
/* GAMEONFIX */

/*
 * send request to central for removing game info
 */
void
Server_CloseNewGame (void)
{
  if (NULL != query) {
    struct timeval tv;
    int    i;
    gettimeofday (&tv, NULL);
    for (i = 0; query[i] != NULL; i ++) {
      NewGame_Close (query[i], &tv);
    }
  }
} /* Server_CloseNewGame */

/*
 * delete connection to central
 */
void
Server_StopNewGame (void)
{
  size_t i;
  Dbg_Out("Close connection to central\n");

  /* delete communications */
  if (NULL == query) {
    return;
  }
  for (i = 0; query[i] != NULL; i ++) {
    CommDelete (query[i]);
  }
  free (query);
  query = NULL;
} /* Server_StopQuery */


/*
 * clear level status list for level checking
 */
void
Server_ClearLevelStatus(void)
{
  unsigned i;
  Dbg_Out("+++LEVEL+++ clearing level status\n");
  for (i=0; i<MAX_HOSTS; i++) { levelStatus[i] = 255; } /* undefined value */
} /* Server_ClearLevelStatus */

/*
 * set the level status for a single client
 */
void
Server_SetLevelStatus (unsigned id, XBBool val)
{
  assert(id < MAX_HOSTS);
  Dbg_Out("+++LEVEL+++ level is ");
  if (val) {
    levelStatus[id] = 1;
    Dbg_Out("accepted");
  } else {
    levelStatus[id] = 0;
    Dbg_Out("rejected");
  }
  Dbg_Out(" by %u\n",id);
} /* Server_SetLevelStatus */

/*
 * check level status list for rejections
 */
XBBool
Server_LevelApproved(void)
{
  unsigned i;
  Dbg_Out("+++LEVEL+++ querying level status = ");
  for (i = 0; i<MAX_HOSTS; i++) {
    if (levelStatus[i] != 255) {
      if (levelStatus[i] == 0) {
	Dbg_Out("rejected\n");
	return XBFalse;
      }
    }
  }
  Dbg_Out("approved\n");
  return XBTrue;
} /* Server_LevelApproved */

/*
 * send level activation to all clients
 */
void
Server_SendLevelActivate()
{
  unsigned clientID;
  Dbg_Out("+++LEVEL+++ sending activation to clients\n");
  S2C_ShowConnected();
  /* to all connected client */
  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (S2C_Connected (clientID) ) {
      S2C_SendLevelActivate (clientID);
    }
  }
} /* Server_SendLevelActivate */

/*
 * send level reset to all clients
 */
void
Server_SendLevelReset()
{
  unsigned clientID;

  Dbg_Out("+++LEVEL+++ sending reset to clients\n");
  S2C_ShowConnected();
  /* to all connected client */
  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (S2C_Connected (clientID) ) {
      S2C_SendLevelReset (clientID);
    }
  }
} /* Server_SendLevelReset */

/*
 * receive a level check result from a client
 */
void
Server_ReceiveLevelCheck(unsigned id, unsigned stat)
{
  Dbg_Out("+++LEVEL+++ receiving level status at %u = %u\n",id,stat);
  levelStatus[id] = stat;
  Network_QueueEvent (XBNW_LevelConfig, id);
} /* Server_ReceiveLevelCheck */

/*
 * clear the winner list for async checking
 */
void
Server_ClearLevelWinners(void)
{
  unsigned i;
  Dbg_Out("+++RESULT+++ clearing winner list\n");
  for (i=0; i<MAX_HOSTS; i++) { levelWinner[i] = 255; } /* undefined value */
} /* Server_ClearLevelWinners */

/*
 * set the winner team on given host
 */
void
Server_SetLevelWinners (unsigned id, unsigned team)
{
  assert(id < MAX_HOSTS);
  Dbg_Out("+++RESULT+++ set winner at %u to %u\n", id, team);
  levelWinner[id] = team;
} /* Server_SetLevelWinners */

/*
 * receive the winner team from a client
 */
void
Server_ReceiveWinnerTeam(unsigned id, unsigned team)
{
  assert(id > 0);
  assert(id < MAX_HOSTS);
  Dbg_Out("+++RESULT+++ receiving winner at %u = %u\n", id, team);
  levelWinner[id] = team;
  Network_QueueEvent (XBNW_SyncLevelResult, id);
} /* Server_ReceiveWinnerTeam */

/*
 * check winner list for async
 */
XBBool
Server_LevelAsync()
{
  unsigned i;
  unsigned win = 255;
  Dbg_Out("+++RESULT+++ querying level winners = ");
  for (i = 0; i< MAX_HOSTS; i ++) {
    if (levelWinner[i] != 255) {
      if (win == 255) {
	win = levelWinner[i];
      } else if (win != levelWinner[i]) {
	Dbg_Out("async\n");
	return XBTrue;
      }
    }
  }
  Dbg_Out("matching\n");
  return XBFalse;
} /* Server_LevelAsync */

/*
 * send a level sync result to all clients
 */
void
Server_SendLevelSync()
{
  unsigned clientID;

  /* to all connected client */
  Dbg_Out("+++RESULT+++ Sending LevelSync to clients\n");
  S2C_ShowConnected();
  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (S2C_Connected (clientID) ) {
      S2C_SendLevelSync (clientID);
    }
  }
} /* Server_SendLevelSync */

/*
 * send a level async signal to all clients
 */
void
Server_SendLevelAsync()
{
  unsigned clientID;

  /* to all connected client */
  Dbg_Out("+++RESULT+++ Sending LevelAsync to clients\n");
  S2C_ShowConnected();
  for (clientID = 1 ; clientID < MAX_HOSTS; clientID ++) {
    if (S2C_Connected (clientID) ) {
      S2C_SendLevelAsync (clientID);
    }
  }
} /* Server_SendLevelAsync */

/*
 * end of file server.c
 */
