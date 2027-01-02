/******************************************************************************

    tiny_namcos1.c

    mamedriv.c substitute file for tiny MAME build for 'namcos1'.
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
#include "tiny_namcos1.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_namcos1.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* namcos1: 35 juegos (incluidos clones) */
	DRIVER( shadowld )
	DRIVER( youkaidk )
	DRIVER( youkaidko )
	DRIVER( dspirit )
	DRIVER( dspirito )
	DRIVER( dspirita )
	DRIVER( blazer )
	DRIVER( quester )
	DRIVER( pacmania )
	DRIVER( pacmaniaj )
	DRIVER( galaga88 )
	DRIVER( galaga88j )
	DRIVER( ws )
	DRIVER( berabohm )
	DRIVER( berabohmo )
	DRIVER( mmaze )
	DRIVER( bakutotu )
	DRIVER( wldcourt )
	DRIVER( splatter )
	DRIVER( splattero )
	DRIVER( splatterj )
	DRIVER( faceoff )
	DRIVER( rompers )
	DRIVER( romperso )
	DRIVER( blastoff )
	DRIVER( ws89 )
	DRIVER( dangseed )
	DRIVER( ws90 )
	DRIVER( pistoldm )
	DRIVER( boxyboy )
	DRIVER( soukobdx )
	DRIVER( puzlclub )
	DRIVER( tankfrce )
	DRIVER( tankfrce4 )
	DRIVER( tankfrcej )

#endif	/* DRIVER_RECURSIVE */
