/*
 * file sdl2_sound.c - mix and play sounds
 *
 * XBlast Relit, after the X11 version by Oliver Vogel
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
 */
#include "xblast.h"
#include "sdl2_common.h"

/*
 * local constants
 */
#define SAMPLE_RATE  22050		/* of all sound files */
#define BUFFER_SIZE  512		/* 23 ms */
#define MAX_VOICES   64			/* sounds at the same time */
#define MAX_SUM      2048			/* loudest single sound, 16 * 128 */
#define BEEP_LENGTH  (SAMPLE_RATE / 10)

/*
 * local types
 */

/* a sound file, 8 bit without sign */
typedef struct
{
	const char *name;
	XBBool repeat;				/* play until it is stopped */
	XBBool stereo;				/* left and right samples take turns */
} XBSoundFile;

typedef struct
{
	Uint8 *data;
	size_t len;					/* number of samples, for each side */
} XBSoundData;

/* a sound that is being played */
typedef struct
{
	int id;						/* -1 if unused */
	size_t pos;
	int left, right;			/* volume, sum is 16 */
} XBVoice;

/*
 * local variables
 */
static const XBSoundFile soundFile[SND_MAX] = {
	[SND_BAD] = {"xb_bad", XBFalse, XBTrue},	/* got a skull */
	[SND_DROP] = {"xb_drop", XBFalse, XBFalse},	/* dropped a bomb */
	[SND_NEWBOMB] = {"xbnbmb", XBFalse, XBFalse},	/* got an extra bomb */
	[SND_NEWKICK] = {"xbnkick", XBFalse, XBFalse},	/* got kick extra */
	[SND_NEWPUMP] = {"xbnpmp", XBFalse, XBFalse},	/* got pump extra */
	[SND_NEWRC] = {"xbnrc", XBFalse, XBFalse},	/* got rem. control */
	[SND_MOREFIRE] = {"xbfire", XBFalse, XBFalse},	/* got more range */
	[SND_DEAD] = {"xb_dead", XBFalse, XBTrue},	/* player died */
	[SND_EXPL] = {"xb_expl", XBFalse, XBFalse},	/* normal explosion */
	[SND_KICK] = {"xb_kick", XBFalse, XBFalse},	/* kick a bomb */
	[SND_PUMP] = {"xb_pump", XBFalse, XBFalse},	/* pump a bomb */
	[SND_OUCH] = {"xb_ouch", XBFalse, XBTrue},	/* player lost life */
	[SND_INTRO] = {"xb_intro", XBFalse, XBTrue},	/* intro fanfare */
	[SND_APPL] = {"xb_appl", XBFalse, XBTrue},	/* applause */
	[SND_APPL2] = {"xb_app2", XBFalse, XBTrue},	/* applause */
	[SND_BUTT] = {"xb_butt", XBFalse, XBFalse},	/* triggered button */
	[SND_SHOOT] = {"xb_shoot", XBFalse, XBTrue},	/* using rem. ctrl. */
	[SND_INVIS] = {"xb_nvis", XBFalse, XBTrue},	/* player invisible */
	[SND_INVINC] = {"xb_nvnc", XBFalse, XBTrue},	/* player invincible */
	[SND_NEWTELE] = {"xbntel", XBFalse, XBFalse},	/* player got telep. */
	[SND_TELE] = {"xbtele", XBFalse, XBFalse},	/* player uses tele. */
	[SND_INJ] = {"xbinj", XBFalse, XBTrue},	/* player got junkie */
	[SND_MINIBOMB] = {"xbmbmb", XBFalse, XBFalse},	/* small bomb expl. */
	[SND_WON] = {"xb_won", XBFalse, XBTrue},	/* player won */
	[SND_HAUNT] = {"xb_haunt", XBFalse, XBTrue},	/* haunting bomb */
	[SND_SPIRAL] = {"xb_spir", XBFalse, XBFalse},	/* spiral shrinking */
	[SND_SPBOMB] = {"xb_spbmb", XBFalse, XBFalse},	/* got special bomb */
	[SND_SLIDE] = {"xbslide", XBFalse, XBFalse},	/* bomb slide sound */
	[SND_FINALE] = {"xbfin", XBFalse, XBTrue},	/* final fanfare */
	[SND_WARN] = {"xb_warn", XBFalse, XBTrue},	/* shrink warn sound */
	[SND_STUN] = {"xb_stun", XBFalse, XBTrue},	/* player stun sound */
	[SND_WHIRL] = {"xb_whrl", XBTrue, XBTrue},	/* intro whirl */
	[SND_COMPOUND] = {"xb_cmpnd", XBFalse, XBTrue},	/* compound shrink */
	[SND_TELE1] = {"xbtele1", XBFalse, XBFalse},	/* teleport start */
	[SND_TELE2] = {"xbtele2", XBFalse, XBFalse},	/* teleport end */
	[SND_HOLY] = {"xbholy", XBFalse, XBTrue},	/* holy grail extra */
	[SND_ENCLOAK] = {"xbcloak", XBFalse, XBFalse},	/* encloak sound */
	[SND_DECLOAK] = {"xbdcloak", XBFalse, XBFalse},	/* decloak sound */
	[SND_FAST] = {"xbfast", XBFalse, XBFalse},	/* speed up extra */
	[SND_SLOW] = {"xbslow", XBFalse, XBFalse},	/* slow down extra */
	[SND_SLAY] = {"xbslay", XBFalse, XBFalse},	/* slay extra */
	[SND_LIFE] = {"xblife", XBFalse, XBFalse},	/* extra life */
	[SND_NEWCLOAK] = {"xbcloakx", XBFalse, XBFalse},	/* new cloak extra */
	[SND_BOMBMORPH] = {"xb_bombmorph", XBFalse, XBFalse},	/* bomb morph */
	[SND_STEP1] = {"xbstep1", XBFalse, XBFalse},	/* footstep #1 */
	[SND_STEP2] = {"xbstep2", XBFalse, XBFalse},	/* footstep #2 */
	[SND_STEP3] = {"xbstep3", XBFalse, XBFalse},	/* footstep #3 */
	[SND_STEP4] = {"xbstep4", XBFalse, XBFalse},	/* footstep #4 */
	[SND_STEP5] = {"xbstep5", XBFalse, XBFalse},	/* footstep #5 */
	[SND_STEP6] = {"xbstep6", XBFalse, XBFalse},	/* footstep #6 */
	[SND_SNG1] = {"xbsng1", XBTrue, XBTrue},	/* music #1 */
	[SND_SNG2] = {"xbsng2", XBTrue, XBTrue},	/* music #2 */
	[SND_SNG3] = {"xbsng3", XBTrue, XBTrue},	/* music #3 */
	[SND_SNG4] = {"xbsng4", XBTrue, XBTrue},	/* music #4 */
	[SND_SNG5] = {"xbsng5", XBTrue, XBTrue},	/* music #5 */
	[SND_SNG6] = {"xbsng6", XBTrue, XBTrue},	/* music #6 */
};

static SDL_AudioDeviceID device = 0;
static XBBool isStereo = XBTrue;
static XBBool onlyBeep = XBFalse;	/* beep for explosions, no other sounds */
static XBBool explosion = XBFalse;

/* shared with the audio thread, only use these while the device is locked */
static XBSoundData sound[SND_MAX];
static XBVoice voice[MAX_VOICES];
static int beepLeft = 0;

/*
 * add one sound to the sum, XBFalse if it has ended
 */
static XBBool
AddVoice (XBVoice * v, int *sum, int num)
{
	const XBSoundFile *file = soundFile + v->id;
	const XBSoundData *snd = sound + v->id;
	int i, left, right;

	for (i = 0; i < num; i++) {
		if (v->pos >= snd->len) {
			if (!file->repeat || 0 == snd->len) {
				return XBFalse;
			}
			v->pos = 0;
		}
		if (file->stereo) {
			left = 16 * (snd->data[2 * v->pos] - 128);
			right = 16 * (snd->data[2 * v->pos + 1] - 128);
		}
		else {
			left = v->left * (snd->data[v->pos] - 128);
			right = v->right * (snd->data[v->pos] - 128);
		}
		sum[2 * i] += left;
		sum[2 * i + 1] += right;
		v->pos++;
	}
	return XBTrue;
}								/* AddVoice */

/*
 * Convert the sum to samples. Many explosions at the same time are louder than
 * possible. Cutting them off would crackle, so turn down the volume as far as
 * needed, and slowly turn it up again afterwards.
 */
static void
Output (const int *sum, int num, Sint16 * out)
{
	static float volume = 1.0f;
	const float step = 1.0f / SAMPLE_RATE;
	int i, value, peak = MAX_SUM;

	for (i = 0; i < 2 * num; i++) {
		peak = MAX (peak, abs (sum[i]));
	}
	volume = MIN (volume, (float)MAX_SUM / peak);
	for (i = 0; i < num; i++) {
		if (volume + step < (float)MAX_SUM / peak) {
			volume += step;
		}
		value = (int)(sum[2 * i] * volume) * 32767 / MAX_SUM;
		out[2 * i] = value;
		value = (int)(sum[2 * i + 1] * volume) * 32767 / MAX_SUM;
		out[2 * i + 1] = value;
	}
}								/* Output */

/*
 * called by SDL in its own thread when it needs more samples
 */
static void
MixSounds (void *data, Uint8 * stream, int len)
{
	static int sum[2 * BUFFER_SIZE];
	Sint16 *out = (Sint16 *) stream;
	int left = len / (2 * sizeof (Sint16));
	int i, num, value;

	while (left > 0) {
		num = MIN (left, BUFFER_SIZE);
		memset (sum, 0, sizeof (sum));
		for (i = 0; i < MAX_VOICES; i++) {
			if (voice[i].id >= 0 && !AddVoice (voice + i, sum, num)) {
				voice[i].id = -1;
			}
		}
		for (i = 0; i < num && beepLeft > 0; i++, beepLeft--) {
			/* about 800 Hz */
			value = (beepLeft / 14) % 2 ? 400 : -400;
			sum[2 * i] += value;
			sum[2 * i + 1] += value;
		}
		for (i = 0; i < num && !isStereo; i++) {
			sum[2 * i] = sum[2 * i + 1] = (sum[2 * i] + sum[2 * i + 1]) / 2;
		}
		Output (sum, num, out);
		out += 2 * num;
		left -= num;
	}
}								/* MixSounds */

/*
 * start sound output
 */
XBBool
SND_Init (const CFGSoundSetup * setup)
{
	SDL_AudioSpec want;
	int i;

	assert (NULL != setup);
	if (0 != device || XBSM_None == setup->mode) {
		return XBTrue;
	}
	isStereo = setup->stereo;
	onlyBeep = (XBSM_Beep == setup->mode);
	for (i = 0; i < MAX_VOICES; i++) {
		voice[i].id = -1;
	}
	if (0 != SDL_InitSubSystem (SDL_INIT_AUDIO)) {
		fprintf (stderr, "no sound: %s\n", SDL_GetError ());
		return XBFalse;
	}
	SDL_zero (want);
	want.freq = SAMPLE_RATE;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = BUFFER_SIZE;
	want.callback = MixSounds;
	/* SDL converts to whatever the sound card needs */
	if (0 == (device = SDL_OpenAudioDevice (NULL, 0, &want, NULL, 0))) {
		fprintf (stderr, "no sound: %s\n", SDL_GetError ());
		SDL_QuitSubSystem (SDL_INIT_AUDIO);
		return XBFalse;
	}
	SDL_PauseAudioDevice (device, 0);
	return XBTrue;
}								/* SND_Init */

/*
 * stop sound output
 */
void
SND_Finish (void)
{
	int i;

	if (0 == device) {
		return;
	}
	SDL_CloseAudioDevice (device);
	device = 0;
	SDL_QuitSubSystem (SDL_INIT_AUDIO);
	for (i = 0; i < SND_MAX; i++) {
		free (sound[i].data);
		sound[i].data = NULL;
		sound[i].len = 0;
	}
	beepLeft = 0;
}								/* SND_Finish */

/*
 * stop a single sound or all of them
 */
XBBool
SND_Stop (SND_Id id)
{
	int i;

	if (0 == device) {
		return XBTrue;
	}
	SDL_LockAudioDevice (device);
	for (i = 0; i < MAX_VOICES; i++) {
		if (STOP_ALL_SOUNDS == id || id == voice[i].id) {
			voice[i].id = -1;
		}
	}
	SDL_UnlockAudioDevice (device);
	return XBTrue;
}								/* SND_Stop */

/*
 * play a sound, if it has been loaded
 */
XBBool
SND_Play (SND_Id id, int position)
{
	int i;

	if (0 == device || id >= SND_MAX) {
		return XBTrue;
	}
	if (onlyBeep) {
		/* beep once at the next frame */
		explosion = explosion || SND_MINIBOMB == id || SND_EXPL == id;
		return XBTrue;
	}
	position = MAX (0, MIN (position, MAX_SOUND_POSITION));
	SDL_LockAudioDevice (device);
	for (i = 0; i < MAX_VOICES && voice[i].id >= 0; i++) {
		continue;
	}
	if (i < MAX_VOICES && NULL != sound[id].data) {
		voice[i].pos = 0;
		voice[i].right = 1 + position * 14 / MAX_SOUND_POSITION;
		voice[i].left = 16 - voice[i].right;
		voice[i].id = id;
	}
	SDL_UnlockAudioDevice (device);
	return XBTrue;
}								/* SND_Play */

/*
 * load sound file
 */
XBBool
SND_Load (SND_Id id)
{
	Uint8 *data = NULL;
	char *path;
	FILE *fp;
	long len = 0;

	if (0 == device || onlyBeep || id >= SND_MAX || NULL != sound[id].data) {
		return XBTrue;
	}
	path = GetFilePath ("sounds", soundFile[id].name, "raw", "r");
	fp = (NULL != path) ? fopen (path, "rb") : NULL;
	free (path);
	if (NULL != fp) {
		if (0 == fseek (fp, 0, SEEK_END) && (len = ftell (fp)) > 0) {
			rewind (fp);
			data = malloc (len);
			assert (NULL != data);
			len = fread (data, 1, len, fp);
		}
		fclose (fp);
	}
	if (NULL == data) {
		fprintf (stderr, "failed to load sound %s\n", soundFile[id].name);
		return XBFalse;
	}
	SDL_LockAudioDevice (device);
	sound[id].data = data;
	sound[id].len = soundFile[id].stereo ? len / 2 : len;
	SDL_UnlockAudioDevice (device);
	return XBTrue;
}								/* SND_Load */

/*
 * forget sound file
 */
XBBool
SND_Unload (SND_Id id)
{
	Uint8 *data;
	int i;

	if (0 == device || id >= SND_MAX) {
		return XBTrue;
	}
	SDL_LockAudioDevice (device);
	for (i = 0; i < MAX_VOICES; i++) {
		if (id == voice[i].id) {
			voice[i].id = -1;
		}
	}
	data = sound[id].data;
	sound[id].data = NULL;
	sound[id].len = 0;
	SDL_UnlockAudioDevice (device);
	free (data);
	return XBTrue;
}								/* SND_Unload */

/*
 * called once per frame
 */
void
SND_Flush (void)
{
	if (explosion) {
		explosion = XBFalse;
		SND_Beep ();
	}
}								/* SND_Flush */

/*
 * beep once
 */
void
SND_Beep (void)
{
	if (0 != device) {
		SDL_LockAudioDevice (device);
		beepLeft = BEEP_LENGTH;
		SDL_UnlockAudioDevice (device);
	}
}								/* SND_Beep */

/*
 * end of file sdl2_sound.c
 */
