###########################################################################
#
#   tiny_ssv.mak
#
#   tiny MAME Wii build for 'ssv' driver makefile
#	Use 'make SUBTARGET=tiny_ssv' to build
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
# drivers referenced in tiny_ssv.c.
#-------------------------------------------------

CPUS += V60
CPUS += V810
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_ssv.c.
#-------------------------------------------------

SOUNDS += ES5506


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_ssv.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_ssv.o \
	$(DRIVERS)/ssv.o \
	$(VIDEO)/ssv.o
