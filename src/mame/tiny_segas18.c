/******************************************************************************

    tiny_segas18.c

    mamedriv.c substitute file for tiny MAME build for 'segas18'.
    Generado automaticamente por make_tiny.py.

    Copyright Nicola Salmoria and the MAME Team.
    Visit http://mamedev.org for licensing and usage restrictions.

    The list of used drivers. Drivers have to be included here to be recognized
    by the executable.

    To save some typing, we use a hack here. This file is recursively #included
    twice, with different definitions of the DRIVER() macro. The first one
    declares external references to the drivers; the second one builds an array
    storing all the drivers.

******************************************************************************/

#include "driver.h"

#ifndef DRIVER_RECURSIVE

#define DRIVER_RECURSIVE

/* step 1: declare all external references */
#define DRIVER(NAME) GAME_EXTERN(NAME);
#include "tiny_segas18.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_segas18.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* segas18: 24 juegos (incluidos clones) */
	DRIVER( astorm )
	DRIVER( astorm3 )
	DRIVER( astormu )
	DRIVER( astormj )
	DRIVER( bloxeed )
	DRIVER( cltchitr )
	DRIVER( cltchitrj )
	DRIVER( desertbr )
	DRIVER( ddcrew )
	DRIVER( ddcrewu )
	DRIVER( ddcrew2 )
	DRIVER( ddcrew1 )
	DRIVER( ddcrewj )
	DRIVER( lghost )
	DRIVER( lghostu )
	DRIVER( mwalk )
	DRIVER( mwalku )
	DRIVER( mwalkj )
	DRIVER( pontoon )
	DRIVER( shdancer )
	DRIVER( shdancerj )
	DRIVER( shdancer1 )
	DRIVER( wwallyj )
	DRIVER( wwallyja )

#endif	/* DRIVER_RECURSIVE */
