//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================

#include "osdepend.h"
#include <ogcsys.h>
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "wiiaudio.h"
#include "wiiinput.h"
#include "wiimisc.h"
#include "wiiplaylog.h"
#include "wiivideo.h"
#include "render.h"
#include "clifront.h"
#include "mame.h"
#include "emuopts.h"
#include "options.h"
#include "wiidefcfg.h"

extern void wii_mem_report(const char *where);
extern void wii_log_init(const char *filename);
extern void wii_log(const char *format, ...);
extern void wii_log_callback(void *param, const char *format, va_list args);
extern void wii_log_close(void);
extern void wii_mem_shutdown(void);
extern void wii_mem_init_mem1(void);
#if defined(WII_VM) && defined(WII_VM_SELECT)
extern void wii_vm_ensure_cfg(void);
#endif
extern void wii_mem_machine_start(void);


//============================================================
//  CONSTANTS
//============================================================

// we fake a keyboard with the following keys
enum
{
	KEY_ESCAPE,
	KEY_P1_START,
	KEY_BUTTON_1,
	KEY_BUTTON_2,
	KEY_BUTTON_3,
	KEY_JOYSTICK_U,
	KEY_JOYSTICK_D,
	KEY_JOYSTICK_L,
	KEY_JOYSTICK_R,
	KEY_TOTAL
};


//============================================================
//  GLOBALS
//============================================================

// a single rendering target
static render_target *our_target;

// a single input device
static input_device *keyboard_device;

// the state of each key
static UINT8 keyboard_state[KEY_TOTAL];

static running_machine *current_machine = NULL;

// Requests posted by the power/reset callbacks. Those callbacks run in interrupt /
// WPAD context, where it is not safe to call into MAME (allocations, options,
// scheduling), and where the machine may already have been freed. They only set a
// flag; osd_update() acts on it on the emulation thread, with a valid machine.
static volatile BOOL shutdown_requested = FALSE;
static volatile BOOL reset_requested = FALSE;
static BOOL shutdown_handled = FALSE;

static const options_entry wii_mame_options[] =
{
	{ "initpath", ".;/" WII_MAME_DIR, 0, "path to ini files" },
	{ NULL, NULL, OPTION_HEADER, "WII OPTIONS" },
	{ "safearea(0.01-1)", "1.0", 0, "Adjust video for safe areas on older TVs (.9 or .85 are usually good values)" },
	{ NULL }
};

//============================================================
//  FUNCTION PROTOTYPES
//============================================================

static INT32 keyboard_get_state(void *device_internal, void *item_internal);


static void wii_shutdown()
{
	shutdown_requested = TRUE;
}

static void wii_reset()
{
	reset_requested = TRUE;
}

static void wii_main_cleanup(running_machine *machine)
{
	// runs last when a machine is torn down: forget every pointer into it
	wii_mem_report("machine exit");
	our_target = NULL;
	current_machine = NULL;
}

//============================================================
//  wii_ensure_default_cfg
//
//  If <mame dir>/cfg/default.cfg is missing (or empty), write
//  the control mapping embedded in the executable. MAME loads
//  it through its normal config path (cfg_directory = cfg).
//============================================================

static void wii_ensure_default_cfg(void)
{
	static const char path[] = "cfg/default.cfg";
	FILE *f;
	long size = -1;

	f = fopen(path, "rb");
	if (f != NULL)
	{
		if (fseek(f, 0, SEEK_END) == 0)
			size = ftell(f);
		fclose(f);
		if (size > 0)
			return;
	}

	mkdir("cfg", 0777);		// fails harmlessly if it already exists

	f = fopen(path, "wb");
	if (f == NULL)
	{
		wii_log("[cfg] could not create %s\n", path);
		return;
	}
	if (fwrite(wii_default_cfg, 1, WII_DEFAULT_CFG_SIZE, f) != WII_DEFAULT_CFG_SIZE)
		wii_log("[cfg] short write to %s\n", path);
	else
		wii_log("[cfg] %s was missing, wrote the built-in default\n", path);
	fclose(f);
}

//============================================================
//  wii_upgrade_default_cfg
//
//  A default.cfg written by an older version has no mappings
//  for the Wii Remote + Nunchuk, and opens the menu with L
//  alone. Every port that still has its old default gets the
//  new one; anything the user has
//  remapped is left alone, except that C and Z of the Nunchuk
//  are renamed to their new codes.
//============================================================

// the old default is the new one without its Nunchuk alternatives
static void wii_old_seq(const char *seq, size_t length, char *old, size_t size)
{
	const char *end = seq + length;
	size_t used = 0;

	old[0] = 0;
	while (seq < end)
	{
		const char *next = strstr(seq, " OR ");
		int count = (next != NULL && next < end) ? (int)(next - seq) : (int)(end - seq);
		char part[128];

		snprintf(part, sizeof(part), "%.*s", count, seq);
		if (strstr(part, "ADDSW") == NULL && used < size)
			used += snprintf(old + used, size - used, "%s%s", used ? " OR " : "", part);
		seq += count + 4;
	}
}

// returns the built-in sequence that replaces "seq" in the given port, or NULL
static const char *wii_find_new_seq(const char *port, const char *seq, size_t length, int *newlength)
{
	static const char tag[] = "<newseq type=\"standard\">\n";
	// UI_CONFIGURE used to be L alone on the GameCube controller, now it is L + R
	static const char lr[] = "JOYCODE_1_BUTTON6 JOYCODE_1_BUTTON7";
	static const int l_length = sizeof("JOYCODE_1_BUTTON6") - 1;
	const char *p = wii_default_cfg;

	while ((p = strstr(p, port)) != NULL)
	{
		const char *s = strstr(p, tag);
		const char *combo;
		char before[512], old[512];
		size_t n;

		if (s == NULL)
			break;
		s += sizeof(tag) - 1;
		s += strspn(s, " ");
		n = strcspn(s, "\n");

		// "before" is the new default without the changes to the other controllers,
		// "old" is also without the Nunchuk
		snprintf(before, sizeof(before), "%.*s", (int)n, s);
		combo = strstr(s, lr);
		if (combo != NULL && combo < s + n)
			snprintf(before, sizeof(before), "%.*s%.*s", (int)(combo - s) + l_length, s,
					(int)(s + n - combo - (sizeof(lr) - 1)), combo + sizeof(lr) - 1);
		wii_old_seq(before, strlen(before), old, sizeof(old));

		if (!(length == n && strncmp(seq, s, n) == 0) &&
				((length == strlen(before) && strncmp(seq, before, length) == 0) ||
				(length == strlen(old) && strncmp(seq, old, length) == 0)))
		{
			*newlength = (int)n;
			return s;
		}
		p += strlen(port);
	}
	return NULL;
}

// Nunchuk C and Z used to be BUTTON16 and BUTTON17 of the Wii Remotes (joysticks 5-8).
// Renames them in place (the new names are shorter); returns TRUE if there were any.
static int wii_rename_nunchuk_cz(char *line)
{
	static const char *const names[2][2] = { { "BUTTON16", "ADDSW12" }, { "BUTTON17", "ADDSW13" } };
	char *p = line;
	int renamed = 0;

	while ((p = strstr(p, "JOYCODE_")) != NULL)
	{
		int i;

		p += 8;
		if (p[0] < '5' || p[0] > '8' || p[1] != '_')
			continue;
		p += 2;
		for (i = 0; i < 2; i++)
			if (strncmp(p, names[i][0], 8) == 0)
			{
				memcpy(p, names[i][1], 7);
				memmove(p + 7, p + 8, strlen(p + 8) + 1);
				renamed = 1;
				break;
			}
	}
	return renamed;
}

// returns the number of lines that need upgrading; if out is not NULL, the upgraded
// file is written to it
static int wii_upgrade_cfg_lines(FILE *in, FILE *out)
{
	char line[1024];
	char port[64] = "";		// the <port type="..."> tag being read, if any
	int count = 0;

	while (fgets(line, sizeof(line), in) != NULL)
	{
		int renamed = wii_rename_nunchuk_cz(line);
		const char *start = line + strspn(line, " \t");
		size_t length = strcspn(start, "\r\n");
		const char *tag = strstr(line, "<port type=\"");

		if (tag != NULL)
		{
			const char *end = strchr(tag, '>');

			port[0] = 0;
			if (end != NULL && end - tag + 1 < (int)sizeof(port))
				snprintf(port, sizeof(port), "%.*s", (int)(end - tag + 1), tag);
		}
		else if (strstr(line, "</port>") != NULL)
			port[0] = 0;

		if (port[0] != 0)
		{
			int newlength;
			const char *newseq = wii_find_new_seq(port, start, length, &newlength);

			if (newseq != NULL)
			{
				count++;
				if (out != NULL)
					fprintf(out, "%.*s%.*s%s", (int)(start - line), line, newlength, newseq, start + length);
				continue;
			}
		}

		count += renamed;
		if (out != NULL)
			fputs(line, out);
	}
	return count;
}

static void wii_upgrade_default_cfg(void)
{
	static const char path[] = "cfg/default.cfg";
	static const char temp[] = "cfg/default.tmp";
	FILE *in, *out;
	int count, failed;

	in = fopen(path, "rb");
	if (in == NULL)
		return;

	count = wii_upgrade_cfg_lines(in, NULL);
	if (count == 0 || fseek(in, 0, SEEK_SET) != 0 || (out = fopen(temp, "wb")) == NULL)
	{
		fclose(in);
		return;
	}

	wii_upgrade_cfg_lines(in, out);
	failed = ferror(in) || ferror(out);
	fclose(in);
	if (fclose(out) != 0)
		failed = 1;

	// FAT can't rename over an existing file
	if (!failed && remove(path) == 0 && rename(temp, path) == 0)
		wii_log("[cfg] updated the controls in %d lines of %s\n", count, path);
	else
		wii_log("[cfg] could not upgrade %s\n", path);
}

//============================================================
//  main
//============================================================

int main(int argc, char *argv[])
{
	const char *nargv[] = {
		""
	};
	int nargc = 1;
	int ret;
	BOOL cwd_ok;
	BOOL poweroff;
	L2Enhance();

	// IOS58 is the official IOS with USB 2.0. Reload it before anything opens a
	// device (Wiimotes, SD, USB). If it isn't installed, the current IOS stays.
	if (IOS_GetVersion() != 58)
		IOS_ReloadIOS(58);

	WPAD_Init();
	PAD_Init();

	WPAD_SetPowerButtonCallback((WPADShutdownCallback) wii_shutdown);
	SYS_SetPowerCallback(wii_shutdown);
	SYS_SetResetCallback(wii_reset);

	// also covers any exit() that does not come back through here
	atexit(wii_playlog_stop);

	fatInitDefault();
	cwd_ok = (chdir("usb:/" WII_MAME_DIR "/") == 0 || chdir("sd:/" WII_MAME_DIR "/") == 0);

	// log file in the mame folder (also receives MAME's own error/warning/info output)
	wii_log_init("mame_wii_log.txt");
	mame_set_output_channel(OUTPUT_CHANNEL_ERROR, wii_log_callback, NULL, NULL, NULL);
	mame_set_output_channel(OUTPUT_CHANNEL_WARNING, wii_log_callback, NULL, NULL, NULL);
	mame_set_output_channel(OUTPUT_CHANNEL_INFO, wii_log_callback, NULL, NULL, NULL);
	wii_log("[main] running on IOS%d\n", (int) IOS_GetVersion());

	// first run / deleted config: restore the default control mapping
	if (cwd_ok)
	{
		wii_ensure_default_cfg();
		wii_upgrade_default_cfg();
	}

#if defined(WII_VM) && defined(WII_VM_SELECT)
	// likewise for the virtual memory settings (which device holds the pagefile)
	if (cwd_ok)
		wii_vm_ensure_cfg();
#endif

	wii_setup_width(); 
	wii_setup_video();
	wii_setup_audio();

	// carve the big-block MEM1 heap now that video/GX/audio have their memory
	wii_mem_init_mem1();

	// cli_execute does the heavy lifting; if we have osd-specific options, we
	// would pass them as the third parameter here
	wii_mem_report("before cli_execute");
	//ret = cli_execute(nargc, (char **) nargv, wii_mame_options);
	ret = cli_execute(argc, argv, wii_mame_options);
	wii_mem_report("after cli_execute");

	// MAME is gone: nothing may call back into the emulator any more
	poweroff = shutdown_requested;
	WPAD_SetPowerButtonCallback(NULL);
	SYS_SetPowerCallback(NULL);
	SYS_SetResetCallback(NULL);

	// stop our threads and the audio DMA, then give the memory back, in this order
	wii_shutdown_audio();
	wii_shutdown_video();
	wii_mem_report("before exit");
	wii_log("[main] cli_execute returned %d\n", ret);
	wii_mem_shutdown();

	// play time for the Message Board (before the log closes, to report errors)
	wii_playlog_stop();
	wii_log_close();

	// flush and release the FAT devices so HBC/the menu get a clean card
	fatUnmount("sd:");
	fatUnmount("usb:");

	if (poweroff)
		SYS_ResetSystem(SYS_POWEROFF, 0, 0);

	return ret;
}


//============================================================
//  osd_init
//============================================================

void osd_init(running_machine *machine)
{
	current_machine = machine;
	wii_mem_machine_start();
	wii_mem_report("machine start");
	add_exit_callback(machine, wii_main_cleanup);
	our_target = render_target_alloc(current_machine, NULL, 0);

	if (our_target == NULL)
		fatalerror("Error creating render target");

	wii_init_dimensions();
	wii_init_input(current_machine);
	wii_init_audio(current_machine);
	wii_init_video(current_machine);

	return;
}


//============================================================
//  osd_wait_for_debugger
//============================================================

void osd_wait_for_debugger(const device_config *device, int firststop)
{
	// we don't have a debugger, so we just return here
}


//============================================================
//  osd_update
//============================================================

void osd_update(running_machine *machine, int skip_redraw)
{
	const render_primitive_list *primlist;

	// act on power/reset requests here, on the emulation thread
	if (shutdown_requested && !shutdown_handled)
	{
		shutdown_handled = TRUE;

		// mame_schedule_exit only returns to the game select screen if done in
		// game, so fake being out of a game before doing it
		options_set_string(mame_options(), OPTION_GAMENAME, "", OPTION_PRIORITY_CMDLINE);
		mame_schedule_exit(machine);
	}
	else if (reset_requested)
	{
		reset_requested = FALSE;
		mame_schedule_exit(machine);
	}

	if (our_target == NULL)
		return;

	// an exit, hard reset or game change is pending: the machine's bitmaps are
	// about to be freed, so make sure the render thread is not using them
	if (mame_is_scheduled_event_pending(machine))
	{
		wii_video_quiesce();
		wii_poll_input();
		return;
	}

	primlist = render_target_get_primitives(our_target);

	if (!skip_redraw)
	{
		// make that the size of our target
		render_target_set_bounds(our_target, wii_render_width(), wii_render_height(), 0);

		// lock them, and then render them
		wii_video_render(primlist);
	}

	wii_poll_input();
}


//============================================================
//  osd_customize_input_type_list
//============================================================

void osd_customize_input_type_list(input_type_desc *typelist)
{
	// This function is called on startup, before reading the
	// configuration from disk. Scan the list, and change the
	// default control mappings you want. It is quite possible
	// you won't need to change a thing.
}


//============================================================
//  keyboard_get_state
//============================================================

static INT32 keyboard_get_state(void *device_internal, void *item_internal)
{
	// this function is called by the input system to get the current key
	// state; it is specified as a callback when adding items to input
	// devices
	UINT8 *keystate = (UINT8 *)item_internal;
	return *keystate;
}
