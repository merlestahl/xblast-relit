/*
 * file game_client.c - run game as client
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
#include "game_client.h"

#include "atom.h"
#include "bomb.h"
#include "client.h"
#include "intro.h"
#include "demo.h"
#include "cfg_level.h"
#include "game.h"
#include "level.h"
#include "status.h"
#include "geom.h"
#include "bot.h"
#include "snd.h"

/*
 * local variables
 */
static CFGGame      clientGame;
static PlayerAction clientAction[MAX_PLAYER];
static XBBool       playerLinked[MAX_PLAYER];

/*
 *
 */
static void 
InitPlayerLink (void)
{
  int i;

  assert (clientGame.players.num <= MAX_PLAYER);
  for (i = 0; i < clientGame.players.num; i ++) {
    playerLinked[i] = XBTrue;
  }
  for (; i < MAX_PLAYER; i ++) {
    playerLinked[i] = XBFalse;
  }
} /* InitPlayerLink */

/*
 *
 */
static XBBool
UpdatePlayerLink (void)
{
  int    i;
  XBBool result = XBFalse;

  for (i = 0; i < clientGame.players.num; i ++) {
    if (! playerLinked[i] &&
	! player_stat[i].in_active) {
      player_stat[i].in_active = XBTrue;
      result = XBTrue;
    }
  }
  return result;
} /* UpdatePlayerLink */


/*
 * wait for level data from server
 */
static XBBool
WaitForServerEvent (XBNetworkEvent waitEvent, XBBool needFlush)
{
  XBEventData    eData;
  XBNetworkEvent netEvent; 
  unsigned       id;
  XBPlayerHost   host;
  int            i;

  /* set event handling */
  GUI_SetTimer (FRAME_TIME, XBTrue);
  GUI_SetKeyboardMode (KB_NONE);
  GUI_SetMouseMode (XBFalse);
  while (1) {
    /* update window */
    GameUpdateWindow ();
    /* wait for next event */
    if (XBE_TIMER == GUI_WaitEvent (&eData) ) {
      /* try to flush udp connections */
      if (needFlush) {
	needFlush = Client_FlushPlayerAction ();
      }
      /* check for incoming network events */
      while (XBNW_None != (netEvent = Network_GetEvent (&id) ) ) {
	if (netEvent == waitEvent) {
	  return XBTrue;
	} else if (netEvent == XBNW_Disconnected) {
	  /* check if any host has disconnected ... */
	  if (id == 0) {
	    Dbg_Out(" wait event %i netevent %i\n",waitEvent,netEvent);
	    /* ... the server, game is over */
	    Client_Disconnect ();
	    return XBFalse;
	  } else {
	    /* just one of the clients ... */
	    host = XBPH_Client1 + id - 1;
	    for (i = 0; i < clientGame.players.num; i ++) {
	      if (clientGame.players.host[i] == host) {
		playerLinked[i] = XBFalse;
		Dbg_Out ("unlink player %d\n", i + 1);
	      }
	    }
	  }
	} else if (netEvent == XBNW_Error) {
	    return XBFalse; /* lost connection */
	}
      }
    }
  }
  return XBFalse;
} /* WaitForServerEvent */

/*
 * synchronize with server
 */
static XBBool
SyncWithServer (XBNetworkEvent syncEvent, XBBool needFlush, XBBool showMsg)
{
  Dbg_Out("waiting for others \n");
  if (showMsg) {
    SetMessage ("Waiting for others ...", XBTrue);
  }
  Client_SendSync (syncEvent);
  if (!WaitForServerEvent (syncEvent, XBFalse)) {
    GUI_ErrorMessage("Lost connection to server\n");
    return XBFalse;
  }
  return XBTrue;
} /* SyncWithServer */

/*
 * wait for level data from server
 */
static const DBRoot *
LevelFromServer (void)
{
  int cnt = 0;
  do {
    Dbg_Out("+++LEVEL+++ negotiations running\n");  
    if (! WaitForServerEvent (XBNW_LevelConfig, XBFalse) ) {
      Dbg_Out("+++LEVEL+++ negotiations failed\n");  
      GUI_ErrorMessage ("Lost connection to server after %i level proposals\n",cnt/2);
      return NULL;
    }
    cnt++;
    if (!Client_FixedLevel()) {
      Dbg_Out("+++LEVEL+++ Received level data from server\n");
      if (Client_RejectsLevel()) {
	Dbg_Out("+++LEVEL+++ Resetting level config\n");
	ClearRemoteLevelConfig();
      } else {
	Dbg_Out("+++LEVEL+++ Accepting level proposal from server\n");
      }
      Client_SendLevelCheck();
    }
  } while (!Client_FixedLevel());
  Dbg_Out("+++LEVEL+++ Received level activation by server\n");
  if (Client_RejectsLevel()) {
    GUI_ErrorMessage ("Level rejected by client, disconnecting - protocol error");
    return NULL;
  }
  Dbg_Out("+++LEVEL+++ negotiations finished, proceeding\n");
  return GetRemoteLevelConfig ();
} /* LevelFromServer */

/*
 *
 */
static int 
ClientRunLevel (int numActive, const DBRoot *level)
{
  int          gameTime;
  int          pauseStatus;
  int          lastTeam, counter,winner;
  BMPlayer         *ps=NULL;
  const char  *msg;
  int  away=1;
  XBEventData  data;

  /* sanity check */
  assert (NULL != level);
  /* necesary inits */
  winner      = -1;
  gameTime    = 0;
  pauseStatus = -1;
  lastTeam    = -1;
  /* start demo recording */
  if (clientGame.setup.recordDemo) {
    DemoInitLevel (DB_Atom (level));
  }
  /* Config level */
  ConfigLevel (level);
  /* clear async flag */
  Client_SetLevelAsync(XBFalse);
  /* show level info */
  if (! LevelIntro (clientGame.players.num, level, clientGame.setup.infoTime)) {
    goto Exit;
  }
  /* sync with server */
  Client_ResetPlayerAction ();
  Dbg_Out(" synclevelintro \n");
  if (!SyncWithServer (XBNW_SyncLevelIntro, XBFalse, XBTrue) ) {
    goto Exit;
  }
  LevelBegin (GetLevelName (level));
  /* Set status bar to new level */
  ResetStatusBar (player_stat, GetLevelName (level), XBTrue);
  /* init events */
  GUI_SetTimer (0, XBFalse);
  GUI_SetKeyboardMode (KB_XBLAST);
  GUI_SetMouseMode (XBTrue);
  if(clientGame.setup.Music){
  SND_Load (SND_SNG1);
  SND_Play (SND_SNG1, SOUND_MIDDLE_POSITION);
  }
  ClearPlayerAction (clientAction);
  /* now start */
  do {
    /*
     * INGAME mode
     */
    /* clear input data */
    ClearPlayerAction (clientAction);
    /* wait for "next frame" from server */
    if (! GameEventLoop (XBE_SERVER, &data) ) {
      /* forced exit */
      goto Exit;
    }
    switch ((XBServerEvent) data.value) {
      /* level is done */
    case XBSE_FINISH:
      goto Finish;
      /* connection has broken down */
    case XBSE_ERROR:
      GUI_ErrorMessage ("Lost connection to server");
      goto Exit;
      /* show next frame */
    default:
      if (gameTime+1 < data.value) {
	Dbg_Out ("XBE_Server %d lost",  gameTime+1);
	GUI_SendEventValue (XBE_SERVER, gameTime+1);
      }
      break;
    }
    /* increment game clock */
    gameTime ++;
    /* bot */
    for (ps = player_stat,counter=0; ps < player_stat + clientGame.players.num; ps ++,counter++) {
      if (ps->local) {
	break;
	
      }
    }
      if(!clientAction[counter].away){
	away=0;
	ps->bot=XBFalse;
      }
    if(clientGame.setup.bot||ps->bot==XBTrue){
      gestionBot (player_stat,clientAction,counter,clientGame.players.num);
    }
    /* handle game turn */
    GameTurn (gameTime, clientGame.players.num, &numActive);
    /* send own keys to server */
    Client_SendPlayerAction (gameTime, clientAction);
    /* insert keys from server */
    Client_GetPlayerAction (gameTime, clientAction);
    /* record demo if needed */
    if (clientGame.setup.recordDemo) {
      DemoRecordFrame (gameTime, clientAction);
    }
    /* evaluate input data */
    (void) GameEvalAction (clientGame.players.num, clientAction);
    /* update window */
    GameUpdateWindow ();
  } while (1);
 Finish:
  Dbg_Out("End of Level \n");
  if(clientGame.setup.Music){
  SND_Stop(SND_SNG1);
  }
 if(away==1)
    {
    ps->bot=XBTrue;
  }
  /* send finish message */
  Client_FinishPlayerAction (gameTime + 1);
  /* wait for server to acknowledge */ 
  LevelResult (gameTime, &lastTeam, clientGame.players.num, level, XBFalse);
  /* finish demo file if needed */
  if (clientGame.setup.recordDemo) {
    DemoFinishLevel (gameTime,winner);
  }
  /* send winner team */
  Client_SendWinner(lastTeam);
  /* wait for server to send response*/
  if (!WaitForServerEvent (XBNW_SyncLevelResult, XBFalse)) {
    GUI_ErrorMessage("Lost connection to server\n");
    goto Exit;
  }
  /* check if async was responded*/
  if (Client_LevelAsynced()) {
    GUI_ErrorMessage("Async level, making it a draw\n");
    lastTeam=MAX_PLAYER;
  } else {
    /* calc result etc */
    msg = LevelResult (gameTime, &lastTeam, clientGame.players.num, level, XBTrue);
    /* show message and winner Animation */
    if (! LevelEnd (clientGame.players.num, lastTeam, msg, XBTrue) ) {
      lastTeam = -1;
    }
  }
  /* clean up */
 Exit:
  fprintf(stderr," exiting!!!!!!!!!!!!!!\n"); 
  if(clientGame.setup.Music){
  SND_Stop(SND_SNG1);
  }
  DeleteAllExplosions ();
  FinishLevel ();
  /* fade out image */
  DoFade (XBFM_BLACK_OUT, PIXH+1);
  /* that´s all */
  return lastTeam;
} /* ClientRunLevel */

/*
 *
 */
void
RunClientGame (XBPlayerHost hostType)
{
  const DBRoot  *level;
  int            lastTeam;
  int            teamActive, reinco;
  int            i, maxNumWins;
  int            numActive;
  XBBool         connected = XBTrue;
  XBBool         initDone  = XBFalse;

  /* get game configs */
  if (! RetrieveGame (CT_Remote, atomArrayHost0[0], &clientGame) ) {
    goto Exit;
  }
  if(clientGame.setup.beep){
#ifdef W32
    fprintf(stderr,"\a");
#else
    Dbg_Out("\a");
#endif
  }
  /* common inits */
  if (! InitGame (hostType, CT_Remote, &clientGame, clientAction)) {
    goto Exit;
  }
  initDone = XBTrue;
  /* init connection status */
  InitPlayerLink ();
  /* clear level data for next run */
  /* must be done before SyncEndOfInit */
  ClearRemoteLevelConfig ();
  Client_LevelFix(XBFalse);
  Client_LevelRejection(XBTrue);
  /* sync with server */
  Dbg_Out(" syncendofinit \n");
  if (!SyncWithServer (XBNW_SyncEndOfInit, XBFalse, XBFalse) ) {
    connected = XBFalse;
    goto Exit;
  }
  /* game loop */
  maxNumWins = 0;
  numActive  = clientGame.players.num;
  teamActive=0;
  reinco=0;
  if(clientGame.setup.teamMode) {
    for (i = 0; i < clientGame.players.num; i ++) {
      if (! player_stat[i].in_active) {
	if(!(reinco&(1 << player_stat[i].team))) {
	  reinco|=1 << player_stat[i].team;
	  teamActive++;
	}
      }
    }
  } else {
    for (i = 0; i < clientGame.players.num; i ++) {
      if (! player_stat[i].in_active) {
	teamActive ++;
      }
    }
  }

  Dbg_Out ("There are according to reinco %i teams\n", teamActive);

  do {
    /* load and run next level */
    if (NULL == (level = LevelFromServer () ) ) {
      goto Exit;
    }
    Dbg_Out (" starting level\n");
    lastTeam = ClientRunLevel (teamActive, level);
    /* check for quick exit */
    if (-1 == lastTeam) {
      goto Exit;
    }
    /* calculate new maxmium # of victories */
    for (i = 0; i < clientGame.players.num; i ++) {
      if (player_stat[i].victories > maxNumWins) {
	maxNumWins = player_stat[i].victories;
      }
    }
    /* sync before showing score board */
    Client_SendSync (XBNW_SyncLevelEnd);
    if (!SyncWithServer (XBNW_SyncLevelEnd, XBFalse, XBTrue) ) {
      goto Exit;
    }
    /* correct number of players */
    UpdatePlayerLink ();
    /* show scores */
    if (! ShowScoreBoard (lastTeam, maxNumWins, clientGame.players.num, player_stat, XBTrue)) {
      goto Exit;
    }
    /* clear level data for next run */
    /* must be before scoreboard */
    ClearRemoteLevelConfig ();
    Client_LevelFix(XBFalse);
    Client_LevelRejection(XBTrue);
    /* sync after showing score board */
    if (!SyncWithServer (XBNW_SyncScoreboard, XBFalse, XBTrue) ) {
      goto Exit;
    }
    /* determine number of active players */
    reinco=0;
    teamActive=0;
    numActive = 0;
    for (i = 0; i < clientGame.players.num; i ++) {
      if (! player_stat[i].in_active) {
	numActive ++;
	if(clientGame.setup.teamMode) {
	  if(!(reinco&(1 << player_stat[i].team))) {
	    reinco|=1 << player_stat[i].team;
	    teamActive++;
	  }
	} else {
	  teamActive++;
	}
      }
    }
    Dbg_Out ("%d active teams\n", teamActive);
    Dbg_Out ("%d active players\n", numActive);
  } while (numActive > 1 && teamActive > 1 && 
	   maxNumWins < clientGame.setup.numWins);
  /* TODO: socket is not closed properly here !!! */
  SetMessage ("Waiting for server", XBTrue);
  (void) WaitForServerEvent (XBNW_None, XBFalse);
  /* and the winner is ... */
  // XBCC send password or someting ??

  InitWinner (clientGame.players.num);
  ShowWinner (lastTeam, clientGame.players.num, player_stat);
  /* that' all */
  FinishGame (&clientGame);
  return;

  /*
   * fast exit via Escape key ...
   */
 Exit:
  Dbg_Out ("aborting client game\n");
  if (connected) {
    Client_Disconnect ();
  } else {
    GUI_ErrorMessage ("Lost connection to server\n");
  }
  if (initDone) {
    FinishGame (&clientGame);
  }
  return;
} /* RunClientGame */

/*
 * end of file game_client.c
 */
