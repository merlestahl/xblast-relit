/*
 * XBlast Relit - front end without window and sound, for the tests
 *
 * Time does not pass here: whenever the game waits for the next frame it gets
 * it immediately, and whenever it waits for the user "Return" is pressed.
 */
#include "xblast.h"

static XBBool timerOn = XBFalse;
static XBKeyboardMode keyboardMode = KB_NONE;

/* setup */
XBBool GUI_Init (int argc, char *argv[]) { return XBTrue; }
void GUI_Finish (void) {}
void GUI_OnQuit (XBQuitFunction quitFunc) {}
void GUI_LoadConfig (void) {}
void GUI_SaveConfig (void) {}
void GUI_FinishConfig (void) {}

/* events */
void GUI_SetTimer (long msec, XBBool periodic) { timerOn = (msec != 0); }
void GUI_SetKeyboardMode (XBKeyboardMode mode) { keyboardMode = mode; }

XBEventCode
GUI_WaitEvent (XBEventData * data)
{
	static XBBool pressKey = XBFalse;
	XBEventCode code = NextEvent (data);

	if (XBE_NONE != code) {
		return code;
	}
	pressKey = !pressKey;
	if (KB_MENU == keyboardMode && (pressKey || !timerOn)) {
		data->value = XBMK_SELECT;
		return XBE_MENU;
	}
	if (!timerOn) {
		fprintf (stderr, "the game waits for something that never happens\n");
		exit (2);
	}
	return XBE_TIMER;
}

XBEventCode GUI_PeekEvent (XBEventData * data) { return NextEvent (data); }
void GUI_SendEventValue (XBEventCode code, int value) { QueueEventValue (code, value); }
void GUI_UpdateKeyTables (void) {}
void GUI_SetMouseMode (XBBool enable) {}
void GUI_AddPollFunction (XBPollFunction func) {}
void GUI_SubtractPollFunction (XBPollFunction func) {}
void GUI_ShowCursor (XBBool enable) {}
void GUI_Sync (void) {}
void GUI_Bell (void) {}
int GUI_NumJoysticks (void) { return 0; }
void HandleMenuJoystick (int fd) {}
void HandleXBlastJoystick (int fd) {}

/* picture */
void GUI_AddMazeRectangle (int x, int y) {}
void GUI_AddStatRectangle (int x, int y) {}
void GUI_AddChatRectangle (int x, int y) {}
void GUI_AddTilesRectangle (int x, int y) {}
void GUI_FlushPixmap (XBBool flag) {}
void GUI_FlushScoreBoard (void) {}
void GUI_ClearPixmap (void) {}
void GUI_InitFade (XBFadeMode mode, int maxLines) {}
XBBool GUI_DoFade (void) { return XBFalse; }

/* sprites */
XBBool GUI_LoadPlayerSprite (int player, int anime, const CFGPlayerGraphics * config) { return XBTrue; }
void GUI_LoadIconSprite (int index, XBColor color) {}
void GUI_DrawExplosionSprite (int x, int y, int block) {}
void GUI_DrawPlayerSprite (const Sprite * spl) {}
void GUI_DrawBombSprite (const Sprite * spl) {}
void GUI_DrawIconSprite (const Sprite * spl) {}
void GUI_DrawTextSprite (const Sprite * spl) {}

/* text */
void GUI_DrawSimpleTextbox (const char *text, unsigned flags, const BMRectangle * rect) {}
void GUI_DrawTextbox (const char *text, unsigned flags, const BMRectangle * rect) {}
void GUI_DrawPolygon (int x, int y, int w, int h, int lw, const BMPoint * points, int npoints,
					  XBBool black_white) {}

/* blocks */
void GUI_DrawBlock (int x, int y, int block) {}
void GUI_DrawExplosion (int x, int y, int block) {}
void GUI_FlushBlocks (void) {}
void GUI_InitExplosionBlocks (void) {}
void GUI_LoadBlockRgb (int id, const char *name) {}
void GUI_LoadBlockCch (int id, const char *name, XBColor fg, XBColor bg, XBColor add) {}
void GUI_FreeBlock (int block) {}
void GUI_FreeExplosionBlocks (void) {}
void GUI_LoadPlayerScoreTiles (int player, const CFGPlayerGraphics * config) {}
void GUI_DrawScoreBlock (int x, int y, int block) {}
void GUI_DrawTimeLed (int x, int block) {}
XBColor GUI_ParseColor (const char *name) { return SET_COLOR (0, 0, 0); }

/* messages */
void
GUI_ErrorMessage (const char *fmt, ...)
{
	va_list args;

	va_start (args, fmt);
	vfprintf (stderr, fmt, args);
	va_end (args);
	fputc ('\n', stderr);
}

/* sound */
XBBool SND_Init (const CFGSoundSetup * setup) { return XBTrue; }
XBBool SND_Stop (SND_Id id) { return XBTrue; }
XBBool SND_Play (SND_Id id, int position) { return XBTrue; }
XBBool SND_Load (SND_Id id) { return XBTrue; }
XBBool SND_Unload (SND_Id id) { return XBTrue; }
void SND_Flush (void) {}
void SND_Finish (void) {}
void SND_Beep (void) {}
void HandleSound (int fd) {}
