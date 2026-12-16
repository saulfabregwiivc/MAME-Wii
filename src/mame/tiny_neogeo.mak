###########################################################################
#
#   tiny_neogeo.mak
#
#   tiny MAME Wii build for 'neogeo' driver makefile
#	Use 'make SUBTARGET=tiny_neogeo' to build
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
# drivers referenced in tiny_neogeo.c.
#-------------------------------------------------

CPUS += M680X0
CPUS += Z80
CPUS += MCS48


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_neogeo.c.
#-------------------------------------------------

SOUNDS += YM2610
SOUNDS += YM2610B


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_neogeo.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_neogeo.o \
	$(DRIVERS)/neogeo.o \
	$(DRIVERS)/neogeo.o \
	$(MACHINE)/neocrypt.o \
	$(MACHINE)/neoprot.o \
	$(MACHINE)/neoboot.o \
	$(VIDEO)/neogeo.o \
	$(VIDEO)/neogeo.o


#-------------------------------------------------
# layout dependencies
#-------------------------------------------------

$(DRIVERS)/neogeo.o:	$(LAYOUT)/neogeo.lh

