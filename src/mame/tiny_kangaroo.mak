###########################################################################
#
#   tiny_kangaroo.mak
#
#   tiny MAME Wii build for 'kangaroo' driver makefile
#	Use 'make SUBTARGET=tiny_kangaroo' to build
#
#   Generado automaticamente por make_tiny.py. Revisar antes de usar.
#
#   Copyright Nicola Salmoria and the MAME Team.
#   Visit  http://mamedev.org for licensing and usage restrictions.
#
###########################################################################

MAMESRC = $(SRC)/mame
MAMEOBJ = $(OBJ)/mame

AUDIO = $(MAMEOBJ)/audio
DRIVERS = $(MAMEOBJ)/drivers
LAYOUT = $(MAMEOBJ)/layout
MACHINE = $(MAMEOBJ)/machine
VIDEO = $(MAMEOBJ)/video

OBJDIRS += \
	$(AUDIO) \
	$(DRIVERS) \
	$(LAYOUT) \
	$(MACHINE) \
	$(VIDEO) \


#-------------------------------------------------
# Specify all the CPU cores necessary for the
# drivers referenced in tiny_kangaroo.c.
#-------------------------------------------------

CPUS += Z80
CPUS += MB88XX
CPUS += MCS48


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_kangaroo.c.
#-------------------------------------------------

SOUNDS += AY8910


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_kangaroo.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_kangaroo.o \
	$(DRIVERS)/kangaroo.o \
	$(VIDEO)/kangaroo.o \
	$(VIDEO)/kangaroo.o

