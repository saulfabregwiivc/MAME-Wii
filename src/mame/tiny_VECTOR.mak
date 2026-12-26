###########################################################################
#
#   tiny_VECTOR.mak
#
#   tiny MAME Wii build for 'starwars' driver makefile
#	Use 'make SUBTARGET=tiny_starwars' to build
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
# drivers referenced in tiny_VECTOR.c.
#-------------------------------------------------

CPUS += M680X0
CPUS += M6809
CPUS += M6502
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_VECTOR.c.
#-------------------------------------------------

SOUNDS += DISCRETE
SOUNDS += POKEY
SOUNDS += TMS5220


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_VECTOR.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_VECTOR.o \
	$(DRIVERS)/asteroid.o \
	$(DRIVERS)/bzone.o \
	$(DRIVERS)/starwars.o \
	$(VIDEO)/avgdvg.o \
	$(MACHINE)/mathbox.o \
	$(MACHINE)/atari_vg.o \
	$(MACHINE)/asteroid.o \
	$(AUDIO)/asteroid.o \
	$(AUDIO)/llander.o \
	$(MACHINE)/asteroid.o \
	$(DRIVERS)/bzone.o \
	$(AUDIO)/bzone.o \
	$(AUDIO)/redbaron.o \
	$(AUDIO)/bzone.o \
	$(DRIVERS)/starwars.o \
	$(MACHINE)/starwars.o \
	$(AUDIO)/starwars.o \
	$(MACHINE)/starwars.o \
	$(MACHINE)/slapstic.o \
	$(MACHINE)/slapstic.o

#-------------------------------------------------
# layout dependencies
#-------------------------------------------------

$(DRIVERS)/bzone.o:	$(LAYOUT)/bzone.lh

