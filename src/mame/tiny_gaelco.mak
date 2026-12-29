###########################################################################
#
#   tiny_gaelco.mak
#
#   tiny MAME Wii build for 'gaelco' driver makefile
#	Use 'make SUBTARGET=tiny_gaelco' to build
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
# drivers referenced in tiny_gaelco.c.
#-------------------------------------------------

CPUS += M680X0
CPUS += M6809
CPUS += MCS48
CPUS += Z80


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_gaelco.c.
#-------------------------------------------------

SOUNDS += YM3812
SOUNDS += OKIM6295


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_gaelco.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_gaelco.o \
	$(DRIVERS)/gaelco.o \
	$(MACHINE)/gaelcrpt.o \
	$(MACHINE)/gaelcrpt.o \
	$(DRIVERS)/gaelco.o \
	$(VIDEO)/gaelco.o \
	$(DRIVERS)/gaelco2.o \
	$(MACHINE)/gaelco2.o \
	$(VIDEO)/gaelco2.o \
	$(DRIVERS)/gaelco3d.o \
	$(VIDEO)/gaelco3d.o \
	$(DRIVERS)/glass.o \
	$(VIDEO)/glass.o \
	$(DRIVERS)/mastboy.o \
	$(DRIVERS)/splash.o \
	$(VIDEO)/splash.o \
	$(DRIVERS)/targeth.o \
	$(VIDEO)/targeth.o \
	$(DRIVERS)/thoop2.o \
	$(VIDEO)/thoop2.o \
	$(DRIVERS)/xorworld.o \
	$(VIDEO)/xorworld.o \
	$(DRIVERS)/wrally.o \
	$(MACHINE)/wrally.o \
	$(VIDEO)/wrally.o \
	$(DRIVERS)/tokyocop.o

