//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================

#include "osdepend.h"
#include "wiiaudio.h"
#include <gccore.h>
#include <ogcsys.h>
#include <unistd.h>
#include "mame.h"

#define AUDIO_BUFFER 3840 // (48000 / 50) * 2 * 2 = 3840

static u8 audiobuffer[2][AUDIO_BUFFER] __attribute__((__aligned__(32)));
// FIFO between the emulator (producer) and the audio thread (consumer)
#define FIFO_SIZE (AUDIO_BUFFER * 6)
#define FIFO_PREBUFFER (AUDIO_BUFFER * 2)	// fill level needed before (re)starting
static u8 fifo[FIFO_SIZE];
static int fifo_read = 0;
static int fifo_fill = 0;
static BOOL fifo_primed = FALSE;

// call with audiomutex locked (or before the DMA starts)
static void fifo_reset(void)
{
	fifo_read = fifo_fill = 0;
	fifo_primed = FALSE;
}

static void fifo_write(const u8 *src, int len)
{
	int pos, first;

	if (len > FIFO_SIZE)
		len = FIFO_SIZE;
	if (fifo_fill + len > FIFO_SIZE)	// overflow: drop the oldest audio
	{
		int drop = fifo_fill + len - FIFO_SIZE;
		fifo_read = (fifo_read + drop) % FIFO_SIZE;
		fifo_fill -= drop;
	}
	pos = (fifo_read + fifo_fill) % FIFO_SIZE;
	first = (len < FIFO_SIZE - pos) ? len : FIFO_SIZE - pos;
	memcpy(fifo + pos, src, first);
	memcpy(fifo, src + first, len - first);
	fifo_fill += len;
}

// dst must already be silent
static void fifo_read_block(u8 *dst)
{
	int first;

	if (!fifo_primed && fifo_fill >= FIFO_PREBUFFER)
		fifo_primed = TRUE;
	if (!fifo_primed)
		return;
	if (fifo_fill < AUDIO_BUFFER)	// underrun: build up a margin again
	{
		fifo_primed = FALSE;
		return;
	}
	first = (AUDIO_BUFFER < FIFO_SIZE - fifo_read) ? AUDIO_BUFFER : FIFO_SIZE - fifo_read;
	memcpy(dst, fifo + fifo_read, first);
	memcpy(dst + first, fifo, AUDIO_BUFFER - first);
	fifo_read = (fifo_read + AUDIO_BUFFER) % FIFO_SIZE;
	fifo_fill -= AUDIO_BUFFER;
}
static u8 whichab = 0;
static lwpq_t audioqueue;
static lwp_t audiothread;
static mutex_t audiomutex;
static volatile BOOL killaudio = FALSE;
static volatile BOOL audio_thread_done = FALSE;
static BOOL audio_ready = FALSE;

void osd_update_audio_stream(running_machine *machine, INT16 *buffer, int samples_this_frame)
{
	int bytes_to_copy = samples_this_frame * sizeof(INT16) * 2;

	LWP_MutexLock(audiomutex);
	fifo_write((const u8 *) buffer, bytes_to_copy);
	LWP_MutexUnlock(audiomutex);
}

void *wii_audio_thread()
{
	while (!killaudio)
	{
		memset(audiobuffer[whichab], 0, AUDIO_BUFFER);
		LWP_MutexLock(audiomutex);
		fifo_read_block(audiobuffer[whichab]);
		DCFlushRange(audiobuffer[whichab], AUDIO_BUFFER);
		LWP_MutexUnlock(audiomutex);
		LWP_ThreadSleep(audioqueue);
	}

	audio_thread_done = TRUE;
	return (void *)0;
}

void osd_set_mastervolume(int attenuation)
{
	// TODO
}

static void wii_audio_mix()
{
	whichab ^= 1;
	AUDIO_InitDMA((u32) audiobuffer[whichab], AUDIO_BUFFER);
	LWP_ThreadSignal(audioqueue);
}

static void wii_audio_cleanup(running_machine *machine)
{
	AUDIO_StopDMA();
	LWP_MutexLock(audiomutex);
	fifo_reset();
	LWP_MutexUnlock(audiomutex);
}

void wii_setup_audio()
{
	LWP_MutexInit(&audiomutex, 0);
	LWP_InitQueue(&audioqueue);
	LWP_CreateThread(&audiothread, wii_audio_thread, NULL, NULL, 0, 70);

	AUDIO_Init(NULL);
	audio_ready = TRUE;
}

void wii_init_audio(running_machine *machine)
{
	u32 sample_rate = (machine->sample_rate == 32000) ? AI_SAMPLERATE_32KHZ : AI_SAMPLERATE_48KHZ;

	memset(audiobuffer[0], 0, AUDIO_BUFFER);
	memset(audiobuffer[1], 0, AUDIO_BUFFER);
	LWP_MutexLock(audiomutex);
	fifo_reset();
	LWP_MutexUnlock(audiomutex);
	DCFlushRange(audiobuffer[0], AUDIO_BUFFER);
	DCFlushRange(audiobuffer[1], AUDIO_BUFFER);

	add_exit_callback(machine, wii_audio_cleanup);

	AUDIO_SetDSPSampleRate(sample_rate);
	AUDIO_RegisterDMACallback(wii_audio_mix);
	AUDIO_InitDMA((u32) audiobuffer[whichab], AUDIO_BUFFER);
	AUDIO_StartDMA();
}

void wii_shutdown_audio()
{
	void *status;
	int tries;

	if (!audio_ready)
		return;
	audio_ready = FALSE;

	AUDIO_StopDMA();
	AUDIO_RegisterDMACallback(NULL);

	// LWP_ThreadSignal only wakes a thread that is already sleeping on the
	// queue, so keep signalling until the thread reports that it is done
	// (a single signal can be lost if it arrives just before the sleep)
	killaudio = TRUE;
	for (tries = 0; !audio_thread_done && tries < 200; tries++)
	{
		LWP_ThreadSignal(audioqueue);
		usleep(5000);
	}

	// if the thread never exited, leak its objects instead of freeing them under it
	if (audio_thread_done)
	{
		LWP_JoinThread(audiothread, &status);
		LWP_CloseQueue(audioqueue);
		LWP_MutexDestroy(audiomutex);
	}
}
