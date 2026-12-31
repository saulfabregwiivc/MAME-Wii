//============================================================
//
//  wiiplaylog.c - play time for the Wii Message Board
//
//  Before launching a channel, the System Menu writes
//  play_rec.dat with the channel's name and title ID and the
//  current time, both as start and as end time. The running
//  title has to move the end time forward before it quits
//  (games built with Nintendo's SDK do), or the Message Board
//  shows 0:00. On its next start the System Menu moves the
//  record into the Message Board and deletes the file.
//
//============================================================

#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include "wiiplaylog.h"

extern void wii_log(const char *format, ...);

typedef struct
{
	u32 checksum;			// sum of the other 31 words
	u16 name[42];			// channel name (UTF-16) and padding
	u64 ticks_boot;			// ticks since 2000-01-01, local time
	u64 ticks_last;
	char title_id[6];
	u8 unknown[18];
} __attribute__((packed)) play_rec;

typedef char play_rec_size_check[(sizeof(play_rec) == 128) ? 1 : -1];

// IOS wants 32-byte aligned buffers and paths
static const char play_rec_path[] __attribute__((aligned(32))) =
		"/title/00000001/00000002/data/play_rec.dat";

static union
{
	play_rec rec;
	u32 word[32];
} play_buf __attribute__((aligned(32)));

static int play_time_saved = 0;

static u32 play_rec_checksum(void)
{
	u32 sum = 0;
	int i;

	for (i = 1; i < 32; i++)
		sum += play_buf.word[i];
	return sum;
}

void wii_playlog_stop(void)
{
	u64 now;
	s32 fd, res;

	if (play_time_saved)
		return;

	fd = IOS_Open(play_rec_path, IPC_OPEN_RW);
	if (fd < 0)
	{
		// normal if the menu did not write a record (e.g. started by a loader)
		wii_log("[playlog] no play record (IOS_Open: %d)\n", (int) fd);
		return;
	}

	res = IOS_Read(fd, &play_buf, sizeof(play_buf));
	now = gettime();

	// leave alone anything that is not a sane record: the Homebrew Channel
	// writes a broken one on purpose so that the menu throws it away
	if (res != sizeof(play_buf) || play_buf.rec.checksum != play_rec_checksum() ||
			play_buf.rec.ticks_boot == 0 || now < play_buf.rec.ticks_boot)
		wii_log("[playlog] play record not valid, left unchanged (read: %d)\n", (int) res);
	else
	{
		play_buf.rec.ticks_last = now;
		play_buf.rec.checksum = play_rec_checksum();

		if (IOS_Seek(fd, 0, 0) != 0)
			res = -1;
		else
			res = IOS_Write(fd, &play_buf, sizeof(play_buf));

		if (res == sizeof(play_buf))
		{
			play_time_saved = 1;
			wii_log("[playlog] saved %u seconds of play time for %.6s\n",
					(unsigned) ticks_to_secs(now - play_buf.rec.ticks_boot), play_buf.rec.title_id);
		}
		else
			wii_log("[playlog] could not write the play record (%d)\n", (int) res);
	}

	IOS_Close(fd);
}
