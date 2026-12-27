###########################################################################
#
#   tiny_gaelco2.mak
#
#   tiny MAME Wii build for 'gaelco2' driver makefile
#	Use 'make SUBTARGET=tiny_gaelco2' to build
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
# drivers referenced in tiny_gaelco2.c.
#-------------------------------------------------

CPUS += M680X0
CPUS += MCS51
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_gaelco2.c.
#-------------------------------------------------

SOUNDS += GAELCO_GAE1
SOUNDS += GAELCO_CG1V


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_gaelco2.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_gaelco2.o \
	$(DRIVERS)/gaelco2.o \
	$(MACHINE)/gaelco2.o \
	$(VIDEO)/gaelco2.o \
	$(VIDEO)/gaelco2.o

