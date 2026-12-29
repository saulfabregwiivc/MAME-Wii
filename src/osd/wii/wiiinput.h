//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================

#ifndef _WIIINPUT_H_
#define _WIIINPUT_H_

#include "mame.h"

void wii_init_input(running_machine *machine);
void wii_poll_input();

/* TRUE while the "back" button of the menus is held (see wiiinput.c) */
int wii_menu_back_held(void);

#endif
