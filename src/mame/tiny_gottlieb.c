/******************************************************************************

    tiny_gottlieb.c

    mamedriv.c substitute file for tiny MAME build for 'gottlieb'.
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
#include "tiny_gottlieb.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_gottlieb.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* gottlieb: 24 juegos (incluidos clones) */
	DRIVER( reactor )
	DRIVER( qbert )
	DRIVER( qberta )
	DRIVER( qbertj )
	DRIVER( myqbert )
	DRIVER( qberttst )
	DRIVER( qbtrktst )
	DRIVER( insector )
	DRIVER( tylz )
	DRIVER( argusg )
	DRIVER( mplanets )
	DRIVER( mplanetsuk )
	DRIVER( krull )
	DRIVER( kngtmare )
	DRIVER( sqbert )
	DRIVER( qbertqub )
	DRIVER( curvebal )
	DRIVER( screwloo )
	DRIVER( mach3 )
	DRIVER( cobram3 )
	DRIVER( usvsthem )
	DRIVER( 3stooges )
	DRIVER( vidvince )
	DRIVER( wizwarz )

#endif	/* DRIVER_RECURSIVE */
