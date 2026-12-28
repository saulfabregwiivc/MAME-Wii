###########################################################################
#
#   tiny_dkong.mak
#
#   tiny MAME Wii build for 'dkong' driver makefile
#	Use 'make SUBTARGET=tiny_dkong' to build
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
# drivers referenced in tiny_dkong.c.
#-------------------------------------------------

CPUS += Z80
CPUS += S2650
CPUS += MCS48
CPUS += M6502


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_dkong.c.
#-------------------------------------------------

SOUNDS += DISCRETE
SOUNDS += TMS5110
SOUNDS += NES


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_dkong.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_dkong.o \
	$(DRIVERS)/dkong.o \
	$(VIDEO)/dkong.o \
	$(AUDIO)/dkong.o \
	$(VIDEO)/dkong.o

