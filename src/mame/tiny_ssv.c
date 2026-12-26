/******************************************************************************

    tiny_ssv.c

    mamedriv.c substitute file for tiny MAME build for 'ssv'.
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
#include "tiny_ssv.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_ssv.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* ssv: 27 juegos (incluidos clones) */
	DRIVER( dynagear )
	DRIVER( keithlcy )
	DRIVER( srmp4 )
	DRIVER( srmp4o )
	DRIVER( survarts )
	DRIVER( survartsu )
	DRIVER( drifto94 )
	DRIVER( eaglshot )
	DRIVER( hypreact )
	DRIVER( twineag2 )
	DRIVER( gdfs )
	DRIVER( ultrax )
	DRIVER( janjans1 )
	DRIVER( stmblade )
	DRIVER( hypreac2 )
	DRIVER( jsk )
	DRIVER( koikois2 )
	DRIVER( mslider )
	DRIVER( srmp7 )
	DRIVER( ryorioh )
	DRIVER( sxyreact )
	DRIVER( sxyreac2 )
	DRIVER( cairblad )
	DRIVER( janjans2 )
	DRIVER( vasara )
	DRIVER( vasara2 )
	DRIVER( vasara2a )

#endif	/* DRIVER_RECURSIVE */
