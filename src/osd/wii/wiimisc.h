//============================================================
//
//  Copyright (c) 1996-2009, Nicola Salmoria and the MAME Team.
//  Visit http://mamedev.org for licensing and usage restrictions.
//
//  MAME Wii by Toad King
//
//============================================================

#ifndef _WIIMISC_H_
#define _WIIMISC_H_

// Name of the MAME Wii data folder: sd:/<name>/ or usb:/<name>/
// Change it here, then rebuild with "make clean" and "make".
#define WII_MAME_DIR	"mame-wii"

void wii_init_width();
int wii_screen_width();

#endif
