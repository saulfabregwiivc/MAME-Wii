/******************************************************************************

    tiny_starwars.c

    mamedriv.c substitute file for tiny MAME build for 'starwars'.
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
#include "tiny_VECTOR.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_VECTOR.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* asteroid: 12 juegos (incluidos clones) */
	DRIVER( asteroid )
	DRIVER( asteroid2 )
	DRIVER( asteroid1 )
	DRIVER( asteroidb )
	DRIVER( asterock )
	DRIVER( meteorts )
	DRIVER( meteorho )
	DRIVER( astdelux )
	DRIVER( astdelux2 )
	DRIVER( astdelux1 )
	DRIVER( llander )
	DRIVER( llander1 )

	/* bzone: 5 juegos (incluidos clones) */
	DRIVER( bzone )
	DRIVER( bzone2 )
	DRIVER( bzonec )
	DRIVER( bradley )
	DRIVER( redbaron )

	/* starwars: 4 juegos (incluidos clones) */
	DRIVER( starwars )
	DRIVER( starwars1 )
	DRIVER( tomcatsw )
	DRIVER( esb )

#endif	/* DRIVER_RECURSIVE */
