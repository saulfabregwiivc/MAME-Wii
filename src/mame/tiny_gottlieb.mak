###########################################################################
#
#   tiny_gottlieb.mak
#
#   tiny MAME Wii build for 'gottlieb' driver makefile
#	Use 'make SUBTARGET=tiny_gottlieb' to build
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
# drivers referenced in tiny_gottlieb.c.
#-------------------------------------------------

CPUS += I86
CPUS += M6502
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_gottlieb.c.
#-------------------------------------------------

SOUNDS += SAMPLES
SOUNDS += DAC
SOUNDS += AY8910
SOUNDS += SP0250


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_gottlieb.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_gottlieb.o \
	$(DRIVERS)/gottlieb.o \
	$(AUDIO)/gottlieb.o \
	$(VIDEO)/gottlieb.o

