/******************************************************************************

    tiny_dkong.c

    mamedriv.c substitute file for tiny MAME build for 'dkong'.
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
#include "tiny_dkong.c"

/* step 2: define the drivers[] array */
#undef DRIVER
#define DRIVER(NAME) &GAME_NAME(NAME),
const game_driver * const drivers[] =
{
#include "tiny_dkong.c"
	0	/* end of array */
};

#else	/* DRIVER_RECURSIVE */

	/* dkong: 31 juegos (incluidos clones) */
	DRIVER( radarscp )
	DRIVER( radarscp1 )
	DRIVER( dkong )
	DRIVER( dkongo )
	DRIVER( dkongj )
	DRIVER( dkongjo )
	DRIVER( dkongjo1 )
	DRIVER( dkongf )
	DRIVER( dkongjr )
	DRIVER( dkongjrj )
	DRIVER( dkongjnrj )
	DRIVER( dkongjrb )
	DRIVER( dkongjre )
	DRIVER( jrking )
	DRIVER( dkong3 )
	DRIVER( dkong3j )
	DRIVER( dkong3b )
	DRIVER( pestplce )
	DRIVER( herbiedk )
	DRIVER( hunchbkd )
	DRIVER( sbdk )
	DRIVER( herodk )
	DRIVER( herodku )
	DRIVER( 8ballact )
	DRIVER( 8ballact2 )
	DRIVER( shootgal )
	DRIVER( spclforc )
	DRIVER( spcfrcii )
	DRIVER( drakton )
	DRIVER( drktnjr )
	DRIVER( strtheat )

#endif	/* DRIVER_RECURSIVE */
