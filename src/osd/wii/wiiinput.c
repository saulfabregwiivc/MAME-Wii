//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================

#include "osdepend.h"
#include "wiiinput.h"
#include "wiimisc.h"
#include <wiiuse/wpad.h>
#include <ogc/pad.h>
#include "ui.h"
#include "uimenu.h"

static int gamecube_buttons[4][8];
static int gamecube_hats[4][4];
static int gamecube_axis[4][6];
static int wiimote_buttons[4][17];
// A and B of a Wii Remote with a Nunchuk. They are reported as their own inputs, so that
// they can be mapped without affecting A and B of a Remote held sideways.
static int wiimote_nunchuk_ab[4][2];
static int wiimote_hats[4][4];
static int wiimote_axis[4][6];
static int wiimote_pointer[4][2];

static int joypad_get_state(void *device_internal, void *item_internal)
{
        return *(int *) item_internal;
}

void wii_init_input(running_machine *machine)
{
	int i;
	input_device_class_enable(machine, DEVICE_CLASS_LIGHTGUN, TRUE);
	input_device_class_enable(machine, DEVICE_CLASS_JOYSTICK, TRUE);

	WPAD_SetDataFormat(WPAD_CHAN_ALL, WPAD_FMT_BTNS_ACC_IR);
	WPAD_SetVRes(WPAD_CHAN_ALL, wii_screen_width(), 480);

	for (i = 0; i < 4; i++)
	{
		static const char* const buttons[8] = { "A", "B", "X", "Y", "Z", "L", "R", "Start" };
		char name[11];
		int j;
		input_device *devinfo;

		snprintf(name, 11, "GameCube %d", i + 1);
		devinfo = input_device_add(machine, DEVICE_CLASS_JOYSTICK, name, NULL);

		for (j = 0; j < 8; j++)
			input_device_item_add(devinfo, buttons[j], &gamecube_buttons[i][j], (input_item_id)(ITEM_ID_BUTTON1 + j), joypad_get_state);

		input_device_item_add(devinfo, "D-Pad Up", &gamecube_hats[i][0], ITEM_ID_HAT1UP, joypad_get_state);
		input_device_item_add(devinfo, "D-Pad Down", &gamecube_hats[i][1], ITEM_ID_HAT1DOWN, joypad_get_state);
		input_device_item_add(devinfo, "D-Pad Left", &gamecube_hats[i][2], ITEM_ID_HAT1LEFT, joypad_get_state);
		input_device_item_add(devinfo, "D-Pad Right", &gamecube_hats[i][3], ITEM_ID_HAT1RIGHT, joypad_get_state);
		input_device_item_add(devinfo, "Main X Axis", &gamecube_axis[i][0], ITEM_ID_XAXIS, joypad_get_state);
		input_device_item_add(devinfo, "Main Y Axis", &gamecube_axis[i][1], ITEM_ID_YAXIS, joypad_get_state);
		input_device_item_add(devinfo, "C X Axis", &gamecube_axis[i][2], ITEM_ID_RXAXIS, joypad_get_state);
		input_device_item_add(devinfo, "C Y Axis", &gamecube_axis[i][3], ITEM_ID_RYAXIS, joypad_get_state);
		input_device_item_add(devinfo, "L Analog", &gamecube_axis[i][4], ITEM_ID_ZAXIS, joypad_get_state);
		input_device_item_add(devinfo, "Y Analog", &gamecube_axis[i][5], ITEM_ID_RZAXIS, joypad_get_state);
	}

	for (i = 0; i < 4; i++)
	{
		static const char* const buttons[17] = { "2", "1", "B", "A", "Plus", "Minus", "Home", "Classic Controller A", "Classic Controller B", "Classic Controller X", "Classic Controller Y", "Classic Controller L", "Classic Controller ZL", "Classic Controller R", "Classic Controller ZR", "Nunchuk C", "Nunchuk Z" };
		char name[10];
		int j;
		input_device *devinfo;

		snprintf(name, 10, "Wiimote %d", i + 1);
		devinfo = input_device_add(machine, DEVICE_CLASS_JOYSTICK, name, NULL);

		for (j = 0; j < 17; j++)
			input_device_item_add(devinfo, buttons[j], &wiimote_buttons[i][j], (input_item_id)(ITEM_ID_BUTTON1 + j), joypad_get_state);

		// JOYCODE_x_ADDSW1 and ADDSW2 in the cfg files
		input_device_item_add(devinfo, "Nunchuk A", &wiimote_nunchuk_ab[i][0], ITEM_ID_ADD_SWITCH1, joypad_get_state);
		input_device_item_add(devinfo, "Nunchuk B", &wiimote_nunchuk_ab[i][1], ITEM_ID_ADD_SWITCH2, joypad_get_state);

		input_device_item_add(devinfo, "D-Pad Up", &wiimote_hats[i][0], ITEM_ID_HAT1UP, joypad_get_state);
		input_device_item_add(devinfo, "D-Pad Down", &wiimote_hats[i][1], ITEM_ID_HAT1DOWN, joypad_get_state);
		input_device_item_add(devinfo, "D-Pad Left", &wiimote_hats[i][2], ITEM_ID_HAT1LEFT, joypad_get_state);
		input_device_item_add(devinfo, "D-Pad Right", &wiimote_hats[i][3], ITEM_ID_HAT1RIGHT, joypad_get_state);
		input_device_item_add(devinfo, "Left X Axis", &wiimote_axis[i][0], ITEM_ID_XAXIS, joypad_get_state);
		input_device_item_add(devinfo, "Left Y Axis", &wiimote_axis[i][1], ITEM_ID_YAXIS, joypad_get_state);
		input_device_item_add(devinfo, "Right X Axis", &wiimote_axis[i][2], ITEM_ID_RXAXIS, joypad_get_state);
		input_device_item_add(devinfo, "Right Y Axis", &wiimote_axis[i][3], ITEM_ID_RYAXIS, joypad_get_state);
		input_device_item_add(devinfo, "L Analog", &wiimote_axis[i][4], ITEM_ID_ZAXIS, joypad_get_state);
		input_device_item_add(devinfo, "R Analog", &wiimote_axis[i][5], ITEM_ID_RZAXIS, joypad_get_state);
	}
	
	for (i = 0; i < 4; i++)
	{
		char name[18];
		input_device *devinfo;

		snprintf(name, 18, "Wiimote Pointer %d", i + 1);
		devinfo = input_device_add(machine, DEVICE_CLASS_LIGHTGUN, name, NULL);
		input_device_item_add(devinfo, "X", &wiimote_pointer[i][0], ITEM_ID_XAXIS, joypad_get_state);
		input_device_item_add(devinfo, "Y", &wiimote_pointer[i][1], ITEM_ID_YAXIS, joypad_get_state);
	}
}

// set once the calibration of a connected Classic Controller has been logged
static int classic_seen[4];

// Convert a raw Classic Controller or Nunchuk stick position to -65536..65536. The calibration
// sent by the controller is used only if it makes sense: bad values (which old libogc
// versions don't filter out) give inverted, dead or drifting directions.
static int wii_stick_axis(int pos, int min, int center, int max, int nominal_center, int nominal_range)
{
	const int full = 128 * 512;
	const int dead = full * 12 / 100;
	int range, value;

	if (center < nominal_center * 3 / 4 || center > nominal_center * 5 / 4 ||
			center - min < nominal_range * 3 / 4 || max - center < nominal_range * 3 / 4)
	{
		center = nominal_center;
		range = nominal_range;
	}
	else
		range = (pos < center) ? center - min : max - center;

	value = (pos - center) * full / range;
	if (value > full) value = full;
	if (value < -full) value = -full;

	// dead zone, rescaled so the movement still starts from zero
	if (value > dead) return (int)((long long)(value - dead) * full / (full - dead));
	if (value < -dead) return (int)((long long)(value + dead) * full / (full - dead));
	return 0;
}

// with a Nunchuk, A and B take the place of 2 and 1 in the menus. Each press keeps the
// meaning it had when it started, so that the button which opened or closed a menu
// doesn't turn into another one while it is still held.
enum { PRESS_NONE, PRESS_NORMAL, PRESS_MENU };
static UINT8 a_press[4], b_press[4];

static UINT32 wii_menu_button(UINT32 buttons, UINT32 from, UINT32 to, UINT8 *press, int in_menu)
{
	if (!(buttons & from))
		*press = PRESS_NONE;
	else if (*press == PRESS_NONE)
		*press = in_menu ? PRESS_MENU : PRESS_NORMAL;

	if (*press == PRESS_MENU)
		buttons = (buttons & ~from) | to;
	return buttons;
}

// The "back" button of the menus, one state per GameCube controller and per Wii Remote.
// Only presses that start inside a menu count, so a button held during the game or
// while assigning a control doesn't close anything.
static UINT8 gamecube_back[4], wiimote_back[4];

static void wii_update_back(int held, UINT8 *press, int in_menu)
{
	if (!held)
		*press = PRESS_NONE;
	else if (*press == PRESS_NONE)
		*press = in_menu ? PRESS_MENU : PRESS_NORMAL;
}

int wii_menu_back_held(void)
{
	int i;

	if (ui_is_menu_active() && !ui_menu_is_polling_input())
		for (i = 0; i < 4; i++)
			if (gamecube_back[i] == PRESS_MENU || wiimote_back[i] == PRESS_MENU)
				return TRUE;
	return FALSE;
}

void wii_poll_input()
{
	int i;

	PAD_ScanPads();

	for (i = 0; i < 4; i++)
	{
		static const int const buttonmap[8] = { PAD_BUTTON_A, PAD_BUTTON_B, PAD_BUTTON_X, PAD_BUTTON_Y, PAD_TRIGGER_Z, PAD_TRIGGER_L, PAD_TRIGGER_R, PAD_BUTTON_START };
		int j;

		UINT16 buttons = PAD_ButtonsHeld(i);

		wii_update_back(buttons & PAD_BUTTON_B, &gamecube_back[i],
				ui_is_menu_active() && !ui_menu_is_polling_input());

		for (j = 0; j < 8; j++)
			gamecube_buttons[i][j] = ((buttons & buttonmap[j]) != 0) ? 0x80 : 0;

		gamecube_hats[i][0] = ((buttons & PAD_BUTTON_UP) != 0) ? 0x80 : 0;
		gamecube_hats[i][1] = ((buttons & PAD_BUTTON_DOWN) != 0) ? 0x80 : 0;
		gamecube_hats[i][2] = ((buttons & PAD_BUTTON_LEFT) != 0) ? 0x80 : 0;
		gamecube_hats[i][3] = ((buttons & PAD_BUTTON_RIGHT) != 0) ? 0x80 : 0;
		
		gamecube_axis[i][0] = PAD_StickX(i) * 512;
		gamecube_axis[i][1] = PAD_StickY(i) * -512;
		gamecube_axis[i][2] = PAD_SubStickX(i) * 512;
		gamecube_axis[i][3] = PAD_SubStickY(i) * -512;
		gamecube_axis[i][4] = PAD_TriggerL(i) * 512;
		gamecube_axis[i][5] = PAD_TriggerR(i) * 512;
	}

	WPAD_ScanPads();

	for (i = 0; i < 4; i++)
	{
		static const int const buttonmap[15] = { WPAD_BUTTON_2, WPAD_BUTTON_1, WPAD_BUTTON_B, WPAD_BUTTON_A, WPAD_BUTTON_PLUS | WPAD_CLASSIC_BUTTON_PLUS, WPAD_BUTTON_MINUS | WPAD_CLASSIC_BUTTON_MINUS, WPAD_BUTTON_HOME | WPAD_CLASSIC_BUTTON_HOME, WPAD_CLASSIC_BUTTON_A, WPAD_CLASSIC_BUTTON_B, WPAD_CLASSIC_BUTTON_X, WPAD_CLASSIC_BUTTON_Y, WPAD_CLASSIC_BUTTON_FULL_L, WPAD_CLASSIC_BUTTON_ZL, WPAD_CLASSIC_BUTTON_FULL_R, WPAD_CLASSIC_BUTTON_ZR };
		int j;
		WPADData *wd = WPAD_Data(i);

		UINT32 buttons = wd->btns_h;
		int nunchuk = (wd->exp.type == WPAD_EXP_NUNCHUK);
		UINT32 nunchuk_buttons = nunchuk ? buttons : 0;

		// the upper bits belong to the extension, and mean different things for each one
		// (Nunchuk Z and C are the same bits as Classic Controller Up and Left)
		if (wd->exp.type != WPAD_EXP_CLASSIC)
			buttons &= 0xffff;

		{
			// back: B on the Classic Controller, B on the Remote with a Nunchuk, else 1
			UINT32 back = (wd->exp.type == WPAD_EXP_CLASSIC) ? WPAD_CLASSIC_BUTTON_B :
					nunchuk ? WPAD_BUTTON_B : WPAD_BUTTON_1;

			wii_update_back((wd->btns_h & back) != 0, &wiimote_back[i],
					ui_is_menu_active() && !ui_menu_is_polling_input());
		}

		{
			// not while assigning a control: there the buttons must be what they are
			int in_menu = nunchuk && ui_is_menu_active() && !ui_menu_is_polling_input();

			if (in_menu)
				buttons &= ~(WPAD_BUTTON_1 | WPAD_BUTTON_2);
			buttons = wii_menu_button(buttons, WPAD_BUTTON_A, WPAD_BUTTON_2, &a_press[i], in_menu);
			buttons = wii_menu_button(buttons, WPAD_BUTTON_B, WPAD_BUTTON_1, &b_press[i], in_menu);
		}

		for (j = 0; j < 15; j++)
			wiimote_buttons[i][j] = ((buttons & buttonmap[j]) != 0) ? 0x80 : 0;

		wiimote_buttons[i][15] = ((nunchuk_buttons & WPAD_NUNCHUK_BUTTON_C) != 0) ? 0x80 : 0;
		wiimote_buttons[i][16] = ((nunchuk_buttons & WPAD_NUNCHUK_BUTTON_Z) != 0) ? 0x80 : 0;

		// with a Nunchuk, A and B move to their own inputs (in the menus they were
		// already turned into 2 and 1 above)
		wiimote_nunchuk_ab[i][0] = ((nunchuk_buttons & buttons & WPAD_BUTTON_A) != 0) ? 0x80 : 0;
		wiimote_nunchuk_ab[i][1] = ((nunchuk_buttons & buttons & WPAD_BUTTON_B) != 0) ? 0x80 : 0;
		if (nunchuk)
			wiimote_buttons[i][2] = wiimote_buttons[i][3] = 0;	// "B" and "A"

		wiimote_hats[i][0] = ((buttons & (WPAD_BUTTON_RIGHT | WPAD_CLASSIC_BUTTON_UP))    != 0) ? 0x80 : 0;
		wiimote_hats[i][1] = ((buttons & (WPAD_BUTTON_LEFT  | WPAD_CLASSIC_BUTTON_DOWN))  != 0) ? 0x80 : 0;
		wiimote_hats[i][2] = ((buttons & (WPAD_BUTTON_UP    | WPAD_CLASSIC_BUTTON_LEFT))  != 0) ? 0x80 : 0;
		wiimote_hats[i][3] = ((buttons & (WPAD_BUTTON_DOWN  | WPAD_CLASSIC_BUTTON_RIGHT)) != 0) ? 0x80 : 0;

		// with a Nunchuk the Wii Remote is held upright, not sideways
		if (nunchuk)
		{
			wiimote_hats[i][0] = ((buttons & WPAD_BUTTON_UP)    != 0) ? 0x80 : 0;
			wiimote_hats[i][1] = ((buttons & WPAD_BUTTON_DOWN)  != 0) ? 0x80 : 0;
			wiimote_hats[i][2] = ((buttons & WPAD_BUTTON_LEFT)  != 0) ? 0x80 : 0;
			wiimote_hats[i][3] = ((buttons & WPAD_BUTTON_RIGHT) != 0) ? 0x80 : 0;
		}

		// only read these when a Classic Controller is really plugged in: with anything
		// else this memory holds data of another extension, or nothing
		if (wd->exp.type == WPAD_EXP_CLASSIC)
		{
			const struct classic_ctrl_t *cc = &wd->exp.classic;
			const struct joystick_t *l = &cc->ljs;
			const struct joystick_t *r = &cc->rjs;
			// nominal stick centre and travel: left 6 bits, right 5 bits, Wii U Pro (type 2) 8 bits
			int pro = (cc->type == 2);
			int lc = pro ? 128 : 32, lr = pro ? 72 : 26;
			int rc = pro ? 128 : 16, rr = pro ? 72 : 13;

			wiimote_axis[i][0] =  wii_stick_axis(l->pos.x, l->min.x, l->center.x, l->max.x, lc, lr);
			wiimote_axis[i][1] = -wii_stick_axis(l->pos.y, l->min.y, l->center.y, l->max.y, lc, lr);
			wiimote_axis[i][2] =  wii_stick_axis(r->pos.x, r->min.x, r->center.x, r->max.x, rc, rr);
			wiimote_axis[i][3] = -wii_stick_axis(r->pos.y, r->min.y, r->center.y, r->max.y, rc, rr);
			wiimote_axis[i][4] = cc->l_shoulder * 128.0f * 512;
			wiimote_axis[i][5] = cc->r_shoulder * 128.0f * 512;

			if (!classic_seen[i])
				mame_printf_info("[input] classic controller %d (type %d): left x %d/%d/%d y %d/%d/%d, right x %d/%d/%d y %d/%d/%d (min/center/max)\n",
						i + 1, cc->type,
						l->min.x, l->center.x, l->max.x, l->min.y, l->center.y, l->max.y,
						r->min.x, r->center.x, r->max.x, r->min.y, r->center.y, r->max.y);
			classic_seen[i] = 1;
		}
		else if (nunchuk)
		{
			const struct joystick_t *js = &wd->exp.nunchuk.js;

			// the Nunchuk stick takes the place of the Classic Controller left stick
			wiimote_axis[i][0] =  wii_stick_axis(js->pos.x, js->min.x, js->center.x, js->max.x, 128, 80);
			wiimote_axis[i][1] = -wii_stick_axis(js->pos.y, js->min.y, js->center.y, js->max.y, 128, 80);
			for (j = 2; j < 6; j++)
				wiimote_axis[i][j] = 0;
			classic_seen[i] = 0;
		}
		else
		{
			for (j = 0; j < 6; j++)
				wiimote_axis[i][j] = 0;
			classic_seen[i] = 0;
		}

		if (wd->ir.valid)
		{
			wiimote_pointer[i][0] = (wd->ir.x - (wii_screen_width() / 2)) * INPUT_ABSOLUTE_MAX / (wii_screen_width() / 2);
			wiimote_pointer[i][1] = (wd->ir.y - 240) * INPUT_ABSOLUTE_MAX / 240;
		}
		else
		{
			// Should make offscreen reloading work
			wiimote_pointer[i][0] = INPUT_ABSOLUTE_MAX + 1;
			wiimote_pointer[i][1] = INPUT_ABSOLUTE_MAX + 1;
		}
	}
}
