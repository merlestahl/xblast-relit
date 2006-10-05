/*
 * File intro.c - misc. intros and inbetween screens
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
 * local constants
 */
#ifdef WMS
#define M_PI 3.14159265358979323846f
#endif

#define TIMEOUT_GAME_INTRO  10
#define TIMEOUT_LEVEL_INTRO 15
#define TIMEOUT_SCOREBOARD   6
#define TIMEOUT_LEVEL_END    3

#define MAX_AUDIENCE (3*(MAZE_W+1))+100
int GetScoreNameWidth(void);
int GetScoreNameHeight(void);

int GetScoreNameWidth(void){
  return (2*GetBlockWidth()+4*GetBaseX());
}

int GetScoreNameHeight(void){
  return (5*GetBaseY());
 }

/*
 * local types
 */
typedef struct
{
	int xPos;
	int yPos;
	Sprite *sprite;
	int team;
	int numData;
	int phase;
	const BMSpriteAnimation *data;
} BMAudience;

/*
 * local variables
 */
static BMPosition scorePos[MAX_PLAYER];
static BMPosition namePos[MAX_PLAYER];
/* audience */
static int numAudience = 0;
static BMAudience audience[MAX_AUDIENCE];
static const int audienceSpriteAnime[] = {
	SpriteStopDown,
	SpriteLooser, SpriteLooser1, SpriteLooser2,
	SpriteWinner, SpriteWinner2, SpriteWinner3,
	MAX_ANIME
};

/* animation for winner at level end*/
static int winnerCount;
//static int     winnerTeam;
static int winnerNum;
static Sprite *winnerSprite[MAX_PLAYER];

/*
 * draw intro text box
 */
static void
DrawIntroTextBoxes (const IntroTextBox * box)
{
	assert (box != NULL);
	while (box->text != NULL) {
		GUI_DrawTextbox (box->text, box->flags, &box->rect);
		box++;
	}
}								/* DrawIntroTextBoxes */

/*
 * fade screen
 */
void
DoFade (XBFadeMode fadeMode, int maxLine)
{
	XBEventData eData;

	/* inits */
	GUI_SetTimer (FRAME_TIME, XBTrue);
	GUI_InitFade (fadeMode, maxLine);
	/* do it */
	while (GUI_DoFade ()) {
		/* fade finished, wait for timer event */
		while (XBE_TIMER != GUI_WaitEvent (&eData))
			continue;
	}
	GUI_SetTimer (0, XBTrue);
}								/* DoFade */

/*
 * wait for user input, return XBFalse if user wants to quit
 */
static XBBool
DoWait (int sec, XBBool countdown, PFV func)
{
	XBEventCode code;
	XBEventData data;
	int count = sec * 20;

	GUI_SetKeyboardMode (KB_MENU);
	GUI_SetMouseMode (XBTrue);
	GUI_SetTimer (50, XBTrue);
	/* wait for events */
	for (;;) {
		code = GUI_WaitEvent (&data);
		switch (code) {
			/* timeout and countdown handling */
		case XBE_TIMER:
			/* exec user function */
			if (NULL != func) {
				(*func) ();
			}
			if (0 == sec) {
				break;
			}
			/* handle countdown */
			count--;
			if (count <= 0) {
				return XBTrue;
			}
			if (!countdown) {
				break;
			}
			/* display countdown */
			switch (count) {
			case 61:
				SetMessage ("3", XBTrue);
				break;
			case 41:
				SetMessage ("2", XBTrue);
				break;
			case 21:
				SetMessage ("1", XBTrue);
				break;
			case 1:
				SetMessage ("0", XBTrue);
				break;
			default:
				break;
			}
			break;
			/* keypresses and joystick ... */
		case XBE_MENU:
			switch (data.value) {
			case XBMK_SELECT:	/* space or button */
			case XBMK_DEFAULT:	/* return */
				return XBTrue;
			case XBMK_ABORT:	/* escape */
				return XBFalse;
			default:
				break;
			}
			break;
			/* any mouse button press */
		case XBE_MOUSE_1:
		case XBE_MOUSE_2:
		case XBE_MOUSE_3:
			return XBTrue;
		default:
			/* check for chatting */
			Chat_Event (code, data);
			break;
		}
	}
	return XBFalse;
}								/* DoWait */

/*
 * show intro
 */
void
DoIntro (void)
{
	XBEventData data;
	BMRectangle rect;
	XBEventCode event;
	double pfactor;
	int count;
	int x, y, w, h, lw;


	rect.x = GetBlockWidth()*6;
	rect.y = GetBlockHeight()*5;
	rect.w = GetBlockWidth()*3;
	rect.h = GetBlockHeight();
 
	/* clear pixmap with default bitmap */
	GUI_ClearPixmap ();
	/* standard init text */
	DrawIntroTextBoxes (introBox);
	/* Flush graphics */
	GUI_FlushPixmap (0);
	/* Syn to Display */
	GUI_Sync ();
	/* load sounds for intro */
	SND_Load (SND_EXPL);
	SND_Load (SND_INTRO);
	/* wait for kb event */
	GUI_SetTimer (FRAME_TIME, XBTrue);
	GUI_SetKeyboardMode (KB_MENU);
	GUI_SetMouseMode (XBTrue);
	for (count = 0; count < INTRO_LENGTH; count++) {
		if (!(count % CHAR_ANIME)) {
			SND_Play (SND_EXPL, (count / CHAR_ANIME) * 3 + 1);
		}
		/* draw growing poly */
		pfactor = (double)(count + 1) / INTRO_LENGTH;
		x = (int) (0.5 + (7.5 - pfactor * 4.5) * GetBlockWidth());
		y = (int) (0.5 + (7.5 - pfactor * 6.0) * GetBlockHeight());
		w = (int) (0.5 + pfactor *  9.0 * GetBlockWidth());
		h = (int) (0.5 + pfactor * 12.0 * GetBlockHeight());
		lw = (int)(0.5 + pfactor * 8);
		GUI_DrawPolygon (x, y, w, h, lw, pointx, SIZE_OF_X, XBTrue);
		MarkMazeRect (x - lw / 2, y - lw / 2, w + lw, h + lw);

		if (count < CHAR_ANIME) {
			CopyExplBlock (0, 5, blockB[count]);
		}
		else if (count < (CHAR_ANIME * 2)) {
			CopyExplBlock (0, 5, blockB[CHAR_ANIME - 1]);
			CopyExplBlock (3, 5, blockL[count - CHAR_ANIME]);
		}
		else if (count < (CHAR_ANIME * 3)) {
			CopyExplBlock (0, 5, blockB[CHAR_ANIME - 1]);
			CopyExplBlock (3, 5, blockL[CHAR_ANIME - 1]);
			CopyExplBlock (6, 5, blockA[count - CHAR_ANIME * 2]);
		}
		else if (count < (CHAR_ANIME * 4)) {
			CopyExplBlock (0, 5, blockB[CHAR_ANIME - 1]);
			CopyExplBlock (3, 5, blockL[CHAR_ANIME - 1]);
			CopyExplBlock (6, 5, blockA[CHAR_ANIME - 1]);
			CopyExplBlock (9, 5, blockS[count - CHAR_ANIME * 3]);
		}
		else {
			CopyExplBlock (0, 5, blockB[CHAR_ANIME - 1]);
			CopyExplBlock (3, 5, blockL[CHAR_ANIME - 1]);
			CopyExplBlock (6, 5, blockA[CHAR_ANIME - 1]);
			CopyExplBlock (9, 5, blockS[CHAR_ANIME - 1]);
			CopyExplBlock (12, 5, blockT[count - CHAR_ANIME * 4]);
		}

		/* update sound */
		SND_Flush ();
		/* set rectangles to redrawn */
		SetRedrawRectangles ();
		/* redraw all blocks */
		GUI_FlushBlocks ();
		/* update explosions animations */
		UpdateExpl ();
		/* copyright text */
		if (count == INTRO_LENGTH - 1) {
			DrawIntroTextBoxes (creditsBox);
		}
		/* update window from pixmap */
		GUI_FlushPixmap (XBTrue);
		/* clear the redraw map */
		ClearRedrawMap ();

		/* check event */
		while (XBE_TIMER != (event = GUI_WaitEvent (&data))) {
			switch (event) {
			case XBE_MENU:
			case XBE_MOUSE_1:
			case XBE_MOUSE_2:
			case XBE_MOUSE_3:
				if (count < INTRO_LENGTH - 2) {
					count = INTRO_LENGTH - 3;
				}
				break;
			default:
				break;
			}
		}
	}
	SND_Play (SND_INTRO, SOUND_MIDDLE_POSITION);
	/* wait for keystroke or timer */
	DoWait (TIMEOUT_GAME_INTRO, XBFalse, NULL);
	/* unload sounds */
	SND_Stop (SND_INTRO);
	SND_Stop (SND_EXPL);
	SND_Unload (SND_EXPL);
	SND_Unload (SND_INTRO);
	/* fade out screen */
	DoFade (XBFM_BLACK_OUT,  GetPixH()+GetScoreH());
}								/* DoIntro */

/*
 * redraw screen?
 */
static void
LoadUpdateWindow (void)
{
	/* shuffle sprites and mark them */
	ShuffleAllSprites ();
	/* set rectangles to be redrawn */
	SetRedrawRectangles ();
	/* shuffle sprites and mark them */
	MarkAllSprites ();
	/* update maze pixmap */
	UpdateMaze ();
	/* draw sprites into pixmap */
	DrawAllSprites ();
	/* update window from pixmap */
	GUI_FlushPixmap (XBTrue);
	/* clear the redraw map */
	ClearRedrawMap ();
}								/* LoadUpdateWindow */

/*
 * poll events
 */
static XBBool
LoadPoll (void)
{
	XBEventCode eCode;
	XBEventData eData;
	while (XBE_NONE != (eCode = (GUI_PeekEvent (&eData)))) {
		/* check for escape */
		if (XBE_MENU == eCode && XBMK_ABORT == eData.value) {
			return XBFalse;
		}
	}
	return XBTrue;
}								/* LoadPoll */

/*
 * show player sprites in intro
 */
XBBool
InitPlayerSprites (int numPlayers, const CFGPlayer * cfgPlayer)
{
	int i, j, x;
	XBBool ok;
	Sprite *sprite[MAX_PLAYER + 1];

	assert (cfgPlayer != NULL);
	/* inits */
	memset (&sprite, 0, sizeof (sprite));
	/* setup background graphics */
	ConfigScoreGraphics (graphicsLoadSprite);
	ConfigScoreMap (mapLoadSprite);
	ClearStatusBar (BTFree, BTFree);
	/* only escape-key to poll */
	GUI_SetTimer (0, XBTrue);
	GUI_SetMouseMode (XBFalse);
	GUI_SetKeyboardMode (KB_MENU);
	/* load sounds for intro */
	SND_Load (SND_WHIRL);
	SND_Play (SND_WHIRL, SOUND_MIDDLE_POSITION);
	/* text message */
	
	sprite[MAX_PLAYER] = CreateTextSprite ("Loading ...",  GetPixW()/2 - 3*GetBlockWidth(),  GetPixH()/2 + GetBlockHeight(),
					       6*GetBlockWidth(), GetBlockHeight(), FF_White | FF_Large | FF_Outlined,
					       SPM_MAPPED);
	assert (sprite[MAX_PLAYER] != NULL);
#ifdef DEBUG
	Dbg_StartClock ();
#endif
	ok = XBFalse;
	/* show first animation for each player */
	x = ( GetPixW() - numPlayers*GetBlockWidth()) / 2;
	for (i = 0; i < numPlayers; i++) {
		GUI_LoadPlayerSprite (i, 0, &cfgPlayer[i].graphics);
		if (!LoadPoll ()) {
			goto Finish;
		}
		sprite[i] = CreatePlayerSprite (i, x,  GetPixH()/2 - GetBlockHeight(), SpriteStopDown, SPM_MAPPED);
		assert (sprite[i] != NULL);
		x += GetBlockWidth();
	}
	LoadUpdateWindow ();
	/* load rest of animation */
	for (i = 0; i < numPlayers; i++) {
		for (j = 1; j < MAX_ANIME_EPM; j++) {
			GUI_LoadPlayerSprite (i, j, &cfgPlayer[i].graphics);
			if (!LoadPoll ()) {
				goto Finish;
			}
		}
		GUI_LoadPlayerScoreTiles (i, &cfgPlayer[i].graphics);
		SetSpriteAnime (sprite[i], SpriteWinner);
		LoadUpdateWindow ();
		if (!LoadPoll ()) {
			goto Finish;
		}
	}
	/* successful ;-) */
	Dbg_Out ("%d sprites loaded in %lu msec\n", numPlayers, Dbg_FinishClock ());
	ok = XBTrue;
  Finish:
	/* delete old sprites */
	for (i = 0; i <= MAX_PLAYER; i++) {
		if (NULL != sprite[i]) {
			DeleteSprite (sprite[i]);
		}
	}
	FinishLevelGraphics ();
	/* stop sound */
	SND_Stop (SND_WHIRL);
	SND_Unload (SND_WHIRL);
	/* that's all */
	return ok;
}								/* LoadPlayerSprites */

/*
 * show level intro
 */
XBBool
LevelIntro (int numPlayers, const DBRoot * level, int timeOut)
{
	int i, player;
	BMPlayer *ps;
	int numInfo;
	const char **info;
	static char tmp[128];
	ResetStatusBar (player_stat, N_("Press Space or Return"), XBFalse);
	/* draw player positions */
	for (player = 0, ps = player_stat; player < numPlayers; player++, ps++) {
		MoveSprite (ps->sprite, ps->x, ps->y);
		SetSpriteMode (ps->sprite, ps->in_active ? SPM_UNMAPPED : SPM_MAPPED);
		SetSpriteAnime (ps->sprite, SpriteStopDown);
	}
	/* Update Window */
	DrawMaze ();
	DrawAllSprites ();
	/* draw level title und hint */
	titleBox[1].text = GetLevelName (level);
	sprintf (tmp, "created by %s", GetLevelAuthor (level));
	titleBox[2].text = tmp;
	titleBox[3].text = GetLevelHint (level);
	DrawIntroTextBoxes (titleBox);
	/* player info */
	info = GetPlayerInfo (&numInfo);
	for (i = 0; i < numInfo; i++) {
		playerInfoBox[2 + i].text = info[i];
	}
	playerInfoBox[2 + i].text = NULL;
	DrawIntroTextBoxes (playerInfoBox);
	/* level info */
	info = GetLevelInfo (&numInfo);
	for (i = 0; i < numInfo; i++) {
		levelInfoBox[2 + i].text = info[i];
	}
	levelInfoBox[2 + i].text = NULL;
	DrawIntroTextBoxes (levelInfoBox);
	/* extra info */
	info = GetExtraInfo (&numInfo);
	for (i = 0; i < numInfo; i++) {
		extraInfoBox[2 + i].text = info[i];
	}
	extraInfoBox[2 + i].text = NULL;
	DrawIntroTextBoxes (extraInfoBox);
	/* update window from pixmap */
	DoFade (XBFM_IN, GetPixH() + GetScoreH());
	GUI_FlushPixmap (XBFalse);
	/* clear the redraw map */
	ClearRedrawMap ();
	/* negative timeout, simulate keypress */
	if (timeOut < 0) {
		return XBTrue;
	}
	/* now wait for select */
	Dbg_Out ("Gonna wait %i seconds\n", timeOut);
	return DoWait (timeOut, XBTrue, LoadUpdateWindow);
}								/* LevelIntro */

/*
 * show winner animation
 */
static void
LevelAnimateWinner (void)
{
	int i;
	/* animate winner sprites */
	for (i = 0; i < winnerNum; i++) {
		SetSpriteMode (winnerSprite[i], SPM_MAPPED);
		SetSpriteAnime (winnerSprite[i], winnerAnime[winnerCount]);
	}
	/* next frames */
	winnerCount++;
	if (winnerCount >= NUM_WINNER_ANIME) {
		winnerCount = 0;
	}
	/* graphics update etc */
	LoadUpdateWindow ();
}								/* LevelAnimateWinner */

/*
 * show level end
 */
XBBool
LevelEnd (int numPlayers, int lastTeam, const char *msg, int timeOut)
{
	int i;
	int player;
	for (player = 0; player < numPlayers; player++) {
		((player_stat[player].sprite)->player).player = player_stat[player].id;
	}
	/* counter for winner animation */
	winnerCount = 0;
	/* which sprites do we animate */
	winnerNum = 0;
	for (i = 0; i < numPlayers; i++) {
		if (lastTeam == player_stat[i].team) {
			winnerSprite[winnerNum] = player_stat[i].sprite;
			winnerNum++;
		}
	}
	/* show level result */
	SetMessage (msg, XBTrue);
	/* player applause */
	if (lastTeam >= 0) {
		SND_Stop(STOP_ALL_SOUNDS);
		SND_Play (SND_WON, SOUND_MIDDLE_POSITION);
	}
	/* negative timeout, just return */
	if (timeOut < 0) {
		return XBTrue;
	}
	/* zero timeout: wait space, otherwise space or timeout */
	return DoWait (timeOut ? TIMEOUT_LEVEL_END : 0, XBFalse, LevelAnimateWinner);
}								/* LevelEnd */

/*
 * prepare scoreboard
 */
void
InitScoreBoard (int numPlayers, int numWins)
{
	int i, j, x, y;
	int yStart, yStep;
	int yAudience, xStart;

	/* determine start pos */
	switch (numPlayers) {
	case 2:
		yStart = 5;
		yStep = 4;
		yAudience = 3;
		break;
	case 3:
		yStart = 4;
		yStep = 3;
		yAudience = 3;
		break;
	case 4:
		yStart = 4;
		yStep = 2;
		yAudience = 3;
		break;
	case 5:
		yStart = 3;
		yStep = 2;
		yAudience = 3;
		break;
	case 6:
		yStart = 1;
		yStep = 2;
		yAudience = 1;
		break;
	default:
		yStart = 1;
		yStep = 2;
		yAudience = 3;
		break;
	}

	/* fill map */
	for (y = 0; y < yAudience; y++) {
		for (x = 0; x < MAZE_W; x++) {
			mapScoreBoard[x][y] = 7;
		}
	}
	/* clear the rest */
	for (; y < MAZE_H; y++) {
		for (x = 0; x < MAZE_W; x++) {
			mapScoreBoard[x][y] = 6;
		}
	}

	if (numPlayers <= 6) {
		/* draw podests */
		for (i = 0; i < numPlayers; i++) {
			/* higher part */
			for (x = 0; x < 3; x++) {
				mapScoreBoard[x][yStart + yStep * i] = 0;
				mapScoreBoard[x][yStart + yStep * i + 1] = 1;
			}
			/* steps */
			mapScoreBoard[x][yStart + yStep * i] = 2;
			mapScoreBoard[x][yStart + yStep * i + 1] = 3;
			x++;
			/* lower part */
			for (; x < MAZE_W && x < (6 + numWins); x++) {
				mapScoreBoard[x][yStart + yStep * i] = 4;
				mapScoreBoard[x][yStart + yStep * i + 1] = 5;
			}
		}
		/* set player positions */
		for (i = 0; i < numPlayers; i++) {
			scorePos[i].x = GetBlockWidth() * 4;
			scorePos[i].y = (yStart + yStep * i - 1) * GetBlockHeight() + 4 * GetBaseY();
			namePos[i].x = GetBlockWidth() / 4;
			namePos[i].y = (yStart + yStep * i + 1) * GetBlockHeight() + 3 * GetBaseY() / 2;
		}
	}
	/* load additional sprites for audience */
	for (i = numPlayers; i < NUM_AUDIENCE; i++) {
		const CFGPlayerGraphics *gfx = DefaultPlayerGraphics (i % NUM_DEFAULT_PLAYERS);
		for (j = 0; audienceSpriteAnime[j] != MAX_ANIME; j++) {
			GUI_LoadPlayerSprite (i % MAX_PLAYER, audienceSpriteAnime[j], gfx);
		}
	}
	/* set audience positions and sprite */
	numAudience = 0;
	for (y = 0; y < GetBlockHeight() * yAudience; y += GetBlockHeight()) {
		xStart = (y == GetBlockHeight()) ? -GetBlockWidth() / 2 : 0;
		for (x = xStart; x < GetPixW(); x += GetBlockWidth()) {
			audience[numAudience].xPos = x + OtherRandomNumber (GetBaseX()) - GetBaseX() / 2;
			audience[numAudience].yPos = y - OtherRandomNumber (GetBaseY()) - 4 * GetBlockHeight() / 3;
			audience[numAudience].team = OtherRandomNumber (MAX (NUM_AUDIENCE, numPlayers));
			numAudience++;
		}
	}
#if 0
	/* SMPF circle test */
	for (i = 0; i < 16; i++) {
		audience[numAudience].xPos =
			(int)floor (3 * GetPixW() * cos (M_PI + (2 * M_PI * i / 16)) / 12 + GetPixW() / 2 -
						GetBlockWidth() / 2);
		audience[numAudience].yPos =
			(int)floor (3 * GetPixH() * sin (M_PI + (2 * M_PI * i / 16)) / 12 + GetPixH() / 2 -
						GetBlockHeight() / 2);
		audience[numAudience].team = OtherRandomNumber (MAX (NUM_AUDIENCE, numPlayers));
		numAudience++;
	}
#endif
}								/* InitScoreBoard */

/*
 * initialize winner screen
 */
void
InitWinner (int numPlayers)
{
	int i, x, y;
	int xStart, xStep;
	int yAudience;

	/* determine start pos */
	yAudience = 3;
	switch (numPlayers) {
	case 2:
		xStart = 7;
		xStep = 4;
		break;
	case 3:
		xStart = 5;
		xStep = 4;
		break;
	case 4:
		xStart = 3;
		xStep = 4;
		break;
	case 5:
		xStart = 1;
		xStep = 4;
		break;
	default:
		xStart = 1;
		xStep = 3;
		break;
	}
	/* audience */
	for (y = 1; y <= yAudience; y++) {
		for (x = 0; x < MAZE_W; x++) {
			mapScoreBoard[x][y] = 7;
		}
	}
	for (x = 0; x < MAZE_W; x++) {
		mapScoreBoard[x][0] = 1;
		mapScoreBoard[x][y] = 8;
	}
	y++;
	/* clear the rest */
	for (; y < MAZE_H; y++) {
		for (x = 0; x < MAZE_W; x++) {
			mapScoreBoard[x][y] = 6;
		}
	}
	/* winner */
	for (x = MAZE_W / 2 - 1; x < MAZE_W / 2 + 2; x++) {
		scorePos[0].x = (GetPixW() - GetBlockWidth()) / 2;
		scorePos[0].y = 4 * GetBlockHeight() + 6 * GetBaseY();
	}
	/* other players */
	for (i = 1, x = xStart; i < numPlayers; i++) {
		scorePos[i].x = x * GetBlockWidth();;
		scorePos[i].y = 9 * GetBlockHeight() + 4 * GetBaseY();
		x += xStep;
	}
	/* set audience positions and sprite */
	numAudience = 0;
	for (y = GetBlockHeight(); y <= GetBlockHeight() * yAudience; y += GetBlockHeight()) {
		xStart = (y == 2 * GetBlockHeight()) ? -GetBlockWidth() / 2 : 0;
		for (x = xStart; x < GetPixW(); x += GetBlockWidth()) {
			audience[numAudience].xPos = x + OtherRandomNumber (GetBaseX()) - GetBaseX() / 2;
			audience[numAudience].yPos = y - OtherRandomNumber (GetBaseY()) - 4 * GetBlockHeight() / 3;
			audience[numAudience].team = OtherRandomNumber (MAX (numPlayers, NUM_AUDIENCE));
			numAudience++;
		}
	}
	/* SMPF circle test */
#if 0
	for (i = 0; i < 16; i++) {
		audience[numAudience].xPos =
			(int)floor (3 * GetPixW() * cos (M_PI + (2 * M_PI * i / 16)) / 12 + GetPixW() / 2 -
						GetBlockWidth() / 2);
		audience[numAudience].yPos =
			(int)floor (3 * GetPixH() * sin (M_PI + (2 * M_PI * i / 16)) / 12 + GetPixH() / 2 + GetBlockHeight());
		audience[numAudience].team = OtherRandomNumber (MAX (NUM_AUDIENCE, numPlayers));
		numAudience++;
	}
#endif
}								/* InitScoreBoard */

/*
 * show audience
 */
static void
ShowAudience (int numPlayers, int lastTeam)
{
	int i;
	BMAudience *ptr;
	for (i = 0, ptr = audience; i < numAudience; i++, ptr++) {
		/* set animation */
		if (ptr->team < numPlayers) {
			if ((1 << ptr->team) & lastTeam) {
				/* his team has won the game */
				ptr->data = winnerAnime;
				ptr->numData = NUM_WINNER_ANIME;
			}
			else {
				/* his team has lost the game */
				ptr->data = looserAnime;
				ptr->numData = NUM_LOOSER_ANIME;
			}
		}
		else {
			if (MAX_PLAYER == lastTeam) {
				/* draw game or timeout */
				ptr->data = otherLooserAnime;
				ptr->numData = NUM_OTHER_LOOSER_ANIME;
			}
			else {
				/* some has won */
				ptr->data = otherWinnerAnime;
				ptr->numData = NUM_OTHER_WINNER_ANIME;
			}
		}
		ptr->phase = OtherRandomNumber (ptr->numData);
		/* create sprite */
		ptr->sprite =
			CreatePlayerSprite (ptr->team, ptr->xPos, ptr->yPos, ptr->data[ptr->phase], SPM_MAPPED);
	}
}								/* ShowAudience */

/*
 * show laola in audience
 */
static void
ShowLaOla (void)
{
	int i;
	BMAudience *ptr;
	for (i = 0, ptr = audience; i < numAudience; i++, ptr++) {
		/* set animation */
		ptr->data = laOlaAnime;
		ptr->numData = NUM_LAOLA_ANIME;
		ptr->phase =
			(2 * NUM_LAOLA_ANIME - 2 * ptr->xPos / GetBlockWidth() +
			 OtherRandomNumber (5)) % NUM_LAOLA_ANIME;
		/* create sprite */
		ptr->sprite =
			CreatePlayerSprite (ptr->team, ptr->xPos, ptr->yPos, ptr->data[ptr->phase], SPM_MAPPED);
	}
}								/* ShowLaOla */

/*
 * animate audience
 */
static void
AnimateAudience (void)
{
	int i;
	BMAudience *ptr;
	/* create audience sprites */
	for (i = 0, ptr = audience; i < numAudience; i++, ptr++) {
		/* set new animation frame */
		SetSpriteAnime (ptr->sprite, ptr->data[ptr->phase]);
		/* increment frame counter */
		ptr->phase++;
		if (ptr->phase >= ptr->numData) {
			ptr->phase = 0;
		}
	}
}								/* AnimateAudience */

/*
 * remove audience sprites
 */
static void
HideAudience (void)
{
	int i;
	for (i = 0; i < numAudience; i++) {
		assert (audience[i].sprite != NULL);
		DeleteSprite (audience[i].sprite);
	}
}								/* HideAudience */

/*
 * update score window
 */
static void
ScoreUpdateWindow (void)
{
	/* sprite animations */
	AnimateAudience ();
	/* shuffle sprites and mark them */
	ShuffleAllSprites ();
	/* set rectangles to be redrawn */
	SetRedrawRectangles ();
	/* shuffle sprites and mark them */
	MarkAllSprites ();
	/* update maze pixmap */
	UpdateMaze ();
	/* draw sprites into pixmap */
	DrawAllSprites ();
	/* update window from pixmap */
	GUI_FlushPixmap (XBTrue);
	/* clear the redraw map */
	ClearRedrawMap ();
}								/* ScoreUpdateWindow */

/*
 * show the scoreboard after level
 */
XBBool
ShowScoreBoard (int lastTeam, int maxNumWins, int numPlayers, BMPlayer * playerStat, int timeOut)
{
	int i, j, n = 0;
	BMPlayer *ps;
	int numTrophies = 0;
	XBBool result = XBTrue;
	Sprite *trophy[MAX_PLAYER * MAX_VICTORIES];
	Sprite *name[MAX_PLAYER];
	int winningTeam = 0;
	/* load score board map */
	ResetInfo ();
	ConfigScoreGraphics (graphicsScoreBoard);
	ConfigScoreMap (mapScoreBoard);
	/* draw maze in pixmap */
	DrawMaze ();
	ResetStatusBar (playerStat, N_("Scoreboard"), XBFalse);
	for (i = 0, ps = playerStat; i < numPlayers; i++, ps++) {

		if (numPlayers > 6) {
			ps->x =
				(int)floor (3 * GetPixW() * cos (M_PI + (2 * M_PI * i / numPlayers)) / 12 + GetPixW() / 2 -
							GetBlockWidth() / 2);
			ps->y =
				(int)floor (3 * GetPixH() * sin (M_PI + (2 * M_PI * i / numPlayers)) / 12 + GetPixH() / 2 -
							GetBlockHeight() / 2);
		}
		else{
			ps->x = scorePos[i].x;
			ps->y = scorePos[i].y;
		}

		/* draw player sprites */
		MoveSprite (ps->sprite, ps->x, ps->y);
		SetSpriteMode (ps->sprite, SPM_MAPPED);
		if (ps->in_active) {
			SetSpriteAnime (ps->sprite, SpriteStopUp);
		}
		else if (ps->team == lastTeam) {
			SetSpriteAnime (ps->sprite, SpriteWinner);
		}
		else if (ps->victories == maxNumWins) {
			SetSpriteAnime (ps->sprite, SpriteStopDown);
		}
		else {
			SetSpriteAnime (ps->sprite, SpriteLooser);
		}
		n = (n > ps->victories) ? n : ps->victories;
		/* draw "score" bombs */
		if (numPlayers <= 6){
			for (j = 0; j < ps->victories; j++) {
				trophy[numTrophies++] =
					CreateBombSprite (BB_NORMAL, (6 + j) * GetBlockWidth(), ps->y + GetBlockHeight(), 0,
									  SPM_MAPPED);
			}
			/* draw player names */
			name[i] =
				CreateTextSprite (p_string[i].name, namePos[i].x, namePos[i].y, GetScoreNameWidth(),
								  GetScoreNameHeight(), FF_White | FF_Medium | FF_Boxed, SPM_MAPPED);
		
		}
	}

	if (numPlayers > 6){
		for (j = 0; j < n; j++) {
			trophy[numTrophies++] =
				CreateBombSprite (BB_NORMAL, (j - n / 2) * GetBlockWidth() + GetBlockWidth() * MAZE_W / 2,
								  GetBlockHeight() * (MAZE_H - 2) + GetBlockHeight() / 2, 0, SPM_MAPPED);
		}
	}

	/* now show audience */
	for (i = 0, ps = playerStat; i < numPlayers; i++, ps++) {
		if (ps->team == lastTeam) {
			winningTeam |= 1 << i;
		}
	}
	Dbg_Out ("The players that won are: %i\n", winningTeam);
	ShowAudience (numPlayers, winningTeam);
	/* draw it */
	DrawAllSprites ();
	/* update window */
	GUI_FlushScoreBoard ();
	DoFade (XBFM_IN, GetPixH());
	GUI_FlushPixmap (XBFalse);
	/* applause */
	SND_Play (SND_APPL, SOUND_MIDDLE_POSITION);
	/* non-negative timeout, wait till keypress or timeout */
	if (timeOut >= 0) {
		result = DoWait (timeOut ? TIMEOUT_SCOREBOARD : 0, XBTrue, ScoreUpdateWindow);
	}
	/* fade out screen */
	DoFade (XBFM_BLACK_OUT, GetPixH());
	/* clean up */
	for (i = 0; i < numTrophies; i++) {
		assert (trophy[i] != NULL);
		DeleteSprite (trophy[i]);
	}
	if (numPlayers <= 6) {
		for (i = 0; i < numPlayers; i++) {
			assert (name[i] != NULL);
			DeleteSprite (name[i]);
		}
	}
	HideAudience ();
	FinishLevelGraphics ();
	ClearRedrawMap ();
	return result;
}								/* ShowScoreBoard */

/*
 * show winner after game
 */
void
ShowWinner (int lastTeam, int numPlayers, BMPlayer * playerStat)
{
	int i, j, k, x, n, s;
	BMPlayer *ps;
	Sprite *name = NULL;
	char *msg = NULL;
	int xStart, xStep;
	char totalName[256];
	int nTeamPlayers[MAX_HOSTS];
	int teamStart[MAX_HOSTS];
	int nTeamPlayersSet[MAX_HOSTS];
	int teams = 0;
	/* clear team size arrays */
	for (i = 0; i < MAX_HOSTS; i++) {
		nTeamPlayers[i] = 0;
		nTeamPlayersSet[i] = 0;
	}
	/* count teams and sizes */
	for (i = 0, ps = playerStat; i < numPlayers; ps++, i++) {
		nTeamPlayers[ps->team]++;
		if (nTeamPlayers[ps->team] == 1) {
			teams++;
		}
	}
	/* calculate step length */
	if ((numPlayers - nTeamPlayers[lastTeam]) >= 5) {
		xStep = 2;
	}
	else {
		xStep = 3;
	}
	/* output results */
	Dbg_Out ("Team configuration:\n");
	s = 0;
	for (i = 0; i < MAX_HOSTS; i++) {
		if (i == lastTeam) {
			Dbg_Out ("Winning team %i, %i players:\n", i, nTeamPlayers[i]);
		}
		else {
			Dbg_Out ("Loosing team %i, %i players:\n", i, nTeamPlayers[i]);
			teamStart[i] = s;
			if (nTeamPlayers[i] > 0) {
				s = s + 2 * nTeamPlayers[i] - 1 + xStep;
			}
		}
	}
	s = s - 3;
	n = nTeamPlayers[lastTeam];
	switch (n) {
	case 1:
		xStart = 7;
		xStep = 2;
		break;
	case 2:
		xStart = 6;
		xStep = 2;
		break;
	case 3:
		xStart = 5;
		xStep = 2;
		break;
	case 4:
		xStart = 4;
		xStep = 2;
		break;
	case 5:
		xStart = 3;
		xStep = 2;
		break;
	default:
		xStart = 3;
		xStep = 1;
		break;
	}
	/* winners */

	if (numPlayers <= 6) {
	for (x = xStart - 1; x <= xStart + xStep * (n - 1) + 1; x++) {
		/* winner position */
		mapScoreBoard[x][6] = 0;
		mapScoreBoard[x][7] = 0;
		mapScoreBoard[x][8] = 1;
	}
	}
	for (x = xStart, i = 0; i < n; i++) {
		/* draw big podests */
		scorePos[i].x = x * GetBlockWidth();

	if (numPlayers > 6) {

		scorePos[i].y = 7 * GetBlockHeight() + 0 * GetBaseY();
	}else{
		scorePos[i].y = 4 * GetBlockHeight() + 6 * GetBaseY();
	}
		x += xStep;
	}

	if (numPlayers > 6) {
	for (i = 0, j = 0, ps = playerStat; i < numPlayers; ps++, i++) {
		if (ps->team != lastTeam) {
			scorePos[j + n].x =
				(int)floor (3 * GetPixW() * cos (M_PI + (2 * M_PI * j / (numPlayers - n))) / 12 +
							GetPixW() / 2 - GetBlockWidth() / 2);
			scorePos[j + n].y =
				(int)floor (3 * GetPixH() * sin (M_PI + (2 * M_PI * j / (numPlayers - n))) / 12 +
							GetPixH() / 2 + GetBlockHeight());
			j++;
		}
	}
	}else{
	s = s / 2;
	for (i = 0, j = 0, ps = playerStat; i < numPlayers; ps++, i++) {
		if (ps->team != lastTeam) {
			x = 7 + teamStart[ps->team] - s + nTeamPlayersSet[ps->team] * 2;
			Dbg_Out ("x = %d\n", x);
			nTeamPlayersSet[ps->team]++;
			mapScoreBoard[x][10] = 4;
			mapScoreBoard[x][11] = 5;
			if (nTeamPlayersSet[ps->team] < nTeamPlayers[ps->team]) {
				mapScoreBoard[x + 1][10] = 4;
				mapScoreBoard[x + 1][11] = 5;
			}
			scorePos[j + n].x = x * GetBlockWidth();
			scorePos[j + n].y = 9 * GetBlockHeight() + 4 * GetBaseY();
			j++;
		}
	}
	}
	ResetInfo ();
	ConfigScoreGraphics (graphicsScoreBoard);
	ConfigScoreMap (mapScoreBoard);
	/* draw maze in pixmap */
	DrawMaze ();
	/* init */
	for (i = 0; i < 256; i++) {
		totalName[i] = 0;
	}
	for (i = 0, j = 0, k = 0, ps = playerStat; i < numPlayers; i++, ps++) {
		if (ps->team == lastTeam) {
			/* show winner sprite */
			ps->x = scorePos[k].x;
			ps->y = scorePos[k].y;
			SetSpriteAnime (ps->sprite, SpriteBigWinner);
			/* show winner name */
			if (k > 0) {
				strcat (totalName, " & ");
			}
			strcat (totalName, p_string[i].name);
			/* set winning message */
			msg = p_string[i].wingame;
			k++;
		}
		else {
			ps->x = scorePos[j + n].x;
			ps->y = scorePos[j + n].y;
			if (ps->in_active) {
				SetSpriteAnime (ps->sprite, SpriteStopUp);
			}
			else if (ps->victories == 0) {
				SetSpriteAnime (ps->sprite, SpriteDamagedDown);
			}
			else {
				SetSpriteAnime (ps->sprite, SpriteLooser);
			}
			j++;
		}
		/* draw player sprites */
		MoveSprite (ps->sprite, ps->x, ps->y);
		SetSpriteMode (ps->sprite, SPM_MAPPED);
	}
	if (numPlayers <= 6) {
	name =
		CreateTextSprite (totalName, (30 - (n * 3)) * GetBlockWidth() / 4, 49 * GetBlockHeight() / 6,
						  n * 3 * GetBlockWidth() / 2, 2 * GetBlockHeight() / 3,
						  FF_White | FF_Medium | FF_Boxed, SPM_MAPPED);
}
	/* display message */
	assert (msg != NULL);
	ResetStatusBar (playerStat, msg, XBFalse);
	/* now show audience */
	ShowLaOla ();
	/* draw it */
	DrawAllSprites ();
	/* update window */
	GUI_FlushScoreBoard ();
	DoFade (XBFM_IN, GetPixH());
	GUI_FlushPixmap (XBFalse);
	/* sound */
	SND_Load (SND_FINALE);
	SND_Play (SND_FINALE, SOUND_MIDDLE_POSITION);
	/* wait for select key to continue */
	DoWait (0, XBFalse, ScoreUpdateWindow);
	/* fade out screen */
	DoFade (XBFM_WHITE_OUT, GetPixH() + GetScoreH());
	/* clean up */
	if (NULL != name) {
		DeleteSprite (name);
	}
	HideAudience ();
	FinishLevelGraphics ();
	SND_Stop (SND_FINALE);
	SND_Unload (SND_FINALE);
}								/* ShowWinner */

/*
 * end of file intro.c
 */
