/*
 * XBlast Relit - check that the game rules stay the same
 *
 *   replay play <demo>...                              replay recorded rounds
 *   replay record <rounds> <players> <seed> [<level>]  let bots play and record
 *
 * With <level> the rounds use the level list in order, starting at that number.
 * Otherwise the levels are random.
 *
 * Both run the real game loops without a window (see null_gui.c) and print one
 * line per round: level, length, winning team and a checksum over everything
 * that happened to players and walls.
 *
 * Functions named __wrap_* are put in place of the original ones by the linker,
 * the originals are then called __real_*.
 */
#include "xblast.h"

static uint32_t checksum;
static const char *roundName = "";

static XBBool recording = XBFalse;
static int roundsLeft;
static int levelIndex = -1;
static time_t fakeTime;

static void
AddToChecksum (int value)
{
	int i;

	/* FNV-1a */
	for (i = 0; i < 4; i++) {
		checksum = (checksum ^ ((uint32_t) value >> (8 * i) & 0xff)) * 16777619u;
	}
}

static void
AddPlayerToChecksum (const BMPlayer * ps)
{
	const int values[] = {
		ps->x, ps->y, ps->team, ps->d_ist, ps->d_look, ps->invincible, ps->dying, ps->stunned,
		ps->health, ps->illness, ps->speed, ps->illtime, ps->junkie, ps->lives, ps->range,
		ps->bombs, ps->special_bombs, ps->remote_control, ps->kick, ps->air_button, ps->teleport,
		ps->cloaking, ps->num_extras, ps->morphed, ps->jump_button, ps->revive, ps->frogger,
		ps->ghost, ps->num_snipe, ps->daleif, ps->farted, ps->farter, ps->smelly, ps->electrify,
		ps->through, ps->phantom
	};
	size_t i;

	for (i = 0; i < sizeof (values) / sizeof (values[0]); i++) {
		AddToChecksum (values[i]);
	}
}

/*
 * one step of the game
 */
extern void __real_GameTurn (int gameTime, int numPlayer, int *numActive);

void
__wrap_GameTurn (int gameTime, int numPlayer, int *numActive)
{
	int i, x, y;

	if (1 == gameTime) {
		checksum = 2166136261u;
	}
	__real_GameTurn (gameTime, numPlayer, numActive);
	for (i = 0; i < numPlayer; i++) {
		AddPlayerToChecksum (player_stat + i);
	}
	for (x = 0; x < MAZE_W; x++) {
		for (y = 0; y < MAZE_H; y++) {
			AddToChecksum (CheckMazeFree (x, y) | CheckMazeWall (x, y) << 1 |
						   CheckMazeExtra (x, y) << 2 | CheckMaze (x, y) << 3);
		}
	}
	AddToChecksum (NumberOfExplosions ());
	AddToChecksum (*numActive);
}

/*
 * end of a round
 */
extern const char *__real_LevelResult (int gameTime, int *lastTeam, int numPlayers,
									   const DBRoot * level, XBBool store);

const char *
__wrap_LevelResult (int gameTime, int *lastTeam, int numPlayers, const DBRoot * level, XBBool store)
{
	const char *msg = __real_LevelResult (gameTime, lastTeam, numPlayers, level, store);

	/* a local game asks twice, once for the demo and once for the score */
	if (!store) {
		printf ("%s%s players=%d frames=%d winner=%d checksum=%08x\n", roundName,
				GUI_AtomToString (DB_Atom (level)), numPlayers, gameTime, *lastTeam, checksum);
	}
	return msg;
}

/*
 * when recording, pick levels from the whole list
 */
extern XBAtom __real_GetNextLevel (void);

XBAtom
__wrap_GetNextLevel (void)
{
	if (!recording) {
		return __real_GetNextLevel ();
	}
	if (0 == roundsLeft--) {
		exit (0);
	}
	if (levelIndex >= 0) {
		return GetLevelAtom (levelIndex++ % GetNumLevels ());
	}
	return __real_GetNextLevel ();
}

/*
 * the time is used as random seed, make it repeatable
 */
extern time_t __real_time (time_t * result);

time_t
__wrap_time (time_t * result)
{
	if (!recording) {
		return __real_time (result);
	}
	fakeTime++;
	if (NULL != result) {
		*result = fakeTime;
	}
	return fakeTime;
}

static void
Play (const char *fileName)
{
	char name[256], label[300];
	const char *base = strrchr (fileName, '/');

	snprintf (name, sizeof (name), "%s", NULL != base ? base + 1 : fileName);
	if (NULL != strrchr (name, '.')) {
		*strrchr (name, '.') = 0;
	}
	snprintf (label, sizeof (label), "%s: ", name);
	roundName = label;
	if (!LoadDemoFromFile (GUI_StringToAtom (name))) {
		printf ("%scannot be loaded\n", label);
		return;
	}
	RunDemoGame ();
}

static void
Record (int rounds, int players, int seed)
{
	static const char *names[MAX_PLAYER] =
		{ "StupidBot", "Olaf", "Alex", "Harald", "Rodi", "Norbert" };
	CFGGame game;
	int i;

	recording = XBTrue;
	roundsLeft = rounds;
	fakeTime = 1000000000 + 100000 * (time_t) seed;
	srand (seed);
	SeedRandom (seed);
	if (!RetrieveGame (CT_Local, atomLocal, &game)) {
		exit (2);
	}
	game.setup.numWins = MAX_VICTORIES;
	game.setup.numLives = 1 + seed % 3;
	game.setup.frameRate = 20;
	game.setup.allLevels = XBTrue;
	game.setup.randomLevels = XBTrue;
	game.setup.randomPlayers = XBTrue;
	game.setup.levelOrder = 2;
	game.setup.recordDemo = XBTrue;
	game.setup.teamMode = XBTM_None;
	game.players.num = players;
	for (i = 0; i < players; i++) {
		game.players.player[i] = GUI_StringToAtom (names[i]);
		game.players.control[i] = XBPC_Bot;
		game.players.host[i] = XBPH_Local;
		game.players.team[i] = XBPT_None;
		game.players.teamColor[i] = COLOR_INVALID;
	}
	StoreGameSetup (CT_Local, atomLocal, &game.setup);
	StoreGamePlayers (CT_Local, atomLocal, &game.players);
	RunLocalGame ();
}

int
main (int argc, char *argv[])
{
	int i;

	setbuf (stdout, NULL);
	if (argc < 3) {
		fprintf (stderr, "usage: %s play <demo>... | record <rounds> <players> <seed> [<level>]\n", argv[0]);
		return 2;
	}
	/* same steps as in xblast.c */
	InitPaths (GAME_DATADIR);
	SetBaseX (XBLAST_BASE_X);
	SetBaseY (XBLAST_BASE_Y);
	SetMaxPlayers (6);
	SetImagesToRightSize ();
	ChangeImagesOfIntro ();
	SetMenuVars ();
	ChangeImagesOfStatus ();
	InitConfig ();
	SetHostType (XBPH_Local);

	if (0 == strcmp (argv[1], "record") && argc >= 5) {
		if (argc > 5) {
			levelIndex = atoi (argv[5]);
		}
		Record (atoi (argv[2]), atoi (argv[3]), atoi (argv[4]));
		return 0;
	}
	for (i = 2; i < argc; i++) {
		Play (argv[i]);
	}
	return 0;
}
