/******************************************************************************

    tiny_gaelco2.c

    mamedriv.c substitute file for tiny MAME build for 'gaelco2'.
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
#include "tiny_gaelco2.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_gaelco2.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* gaelco2: 12 juegos (incluidos clones) */
	DRIVER( aligator )
	DRIVER( aligatorun )
	DRIVER( touchgo )
	DRIVER( touchgon )
	DRIVER( touchgoe )
	DRIVER( wrally2 )
	DRIVER( maniacsq )
	DRIVER( snowboar )
	DRIVER( snowboara )
	DRIVER( bang )
	DRIVER( bangj )
	DRIVER( grtesoro )

#endif	/* DRIVER_RECURSIVE */
