/******************************************************************************

    tiny_gaelco3d.c

    mamedriv.c substitute file for tiny MAME build for 'gaelco3d'.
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
#include "tiny_gaelco3d.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_gaelco3d.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* gaelco3d: 4 juegos (incluidos clones) */
	DRIVER( speedup )
	DRIVER( surfplnt )
	DRIVER( surfplnt40 )
	DRIVER( radikalb )

#endif	/* DRIVER_RECURSIVE */
