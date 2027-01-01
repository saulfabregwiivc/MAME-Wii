###########################################################################
#
#   tiny_zaxxon.mak
#
#   tiny MAME Wii build for 'zaxxon' driver makefile
#	Use 'make SUBTARGET=tiny_zaxxon' to build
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
# drivers referenced in tiny_zaxxon.c.
#-------------------------------------------------

CPUS += Z80
CPUS += MCS48


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_zaxxon.c.
#-------------------------------------------------

SOUNDS += SN76496
SOUNDS += SP0250
SOUNDS += SAMPLES


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_zaxxon.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_zaxxon.o \
	$(DRIVERS)/zaxxon.o \
	$(MACHINE)/segacrpt.o \
	$(AUDIO)/segasnd.o \
	$(AUDIO)/zaxxon.o \
	$(VIDEO)/zaxxon.o

