###########################################################################
#
#   tiny_gaelco3d.mak
#
#   tiny MAME Wii build for 'gaelco3d' driver makefile
#	Use 'make SUBTARGET=tiny_gaelco3d' to build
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
# drivers referenced in tiny_gaelco3d.c.
#-------------------------------------------------

CPUS += M680X0
CPUS += TMS32031
CPUS += ADSP21XX
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_gaelco3d.c.
#-------------------------------------------------

SOUNDS += DMADAC


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_gaelco3d.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_gaelco3d.o \
	$(DRIVERS)/gaelco3d.o \
	$(VIDEO)/gaelco3d.o \
	$(VIDEO)/gaelco3d.o

