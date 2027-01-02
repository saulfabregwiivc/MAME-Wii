###########################################################################
#
#   tiny_namcos1.mak
#
#   tiny MAME Wii build for 'namcos1' driver makefile
#	Use 'make SUBTARGET=tiny_namcos1' to build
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
# drivers referenced in tiny_namcos1.c.
#-------------------------------------------------

CPUS += M6809
CPUS += M6800
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_namcos1.c.
#-------------------------------------------------

SOUNDS += YM2151
SOUNDS += NAMCO_CUS30
SOUNDS += DAC


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_namcos1.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_namcos1.o \
	$(DRIVERS)/namcos1.o \
	$(MACHINE)/namcos1.o \
	$(VIDEO)/namcos1.o

