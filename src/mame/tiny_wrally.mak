###########################################################################
#
#   tiny_wrally.mak
#
#   tiny MAME Wii build for 'wrally' driver makefile
#	Use 'make SUBTARGET=tiny_wrally' to build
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
# drivers referenced in tiny_wrally.c.
#-------------------------------------------------

CPUS += M680X0
CPUS += MCS51
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_wrally.c.
#-------------------------------------------------

SOUNDS += OKIM6295


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_wrally.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_wrally.o \
	$(DRIVERS)/wrally.o \
	$(MACHINE)/wrally.o \
	$(VIDEO)/wrally.o \
	$(VIDEO)/wrally.o \
	$(MACHINE)/gaelcrpt.o \
	$(MACHINE)/gaelcrpt.o

