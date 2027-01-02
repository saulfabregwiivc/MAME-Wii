###########################################################################
#
#   tiny_aburner.mak
#
#   tiny MAME Wii build for 'aburner' driver makefile
#	Use 'make SUBTARGET=tiny_aburner' to build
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
# drivers referenced in tiny_aburner.c.
#-------------------------------------------------

CPUS += M680X0
CPUS += Z80
CPUS += MCS48


#-------------------------------------------------
# Specify all the sound cores necessary for the
# drivers referenced in tiny_aburner.c.
#-------------------------------------------------

SOUNDS += YM2151
SOUNDS += SEGAPCM


#-------------------------------------------------
# This is the list of files that are necessary
# for building all of the drivers referenced
# in tiny_aburner.c
#-------------------------------------------------

DRVLIBS = \
	$(MAMEOBJ)/tiny_aburner.o \
	$(DRIVERS)/segaxbd.o \
	$(VIDEO)/segahang.o \
	$(VIDEO)/segas16a.o \
	$(VIDEO)/segas16b.o \
	$(VIDEO)/segas18.o \
	$(VIDEO)/segaorun.o \
	$(VIDEO)/segaxbd.o \
	$(VIDEO)/segaybd.o \
	$(MACHINE)/s16fd.o \
	$(MACHINE)/system16.o \
	$(VIDEO)/system16.o \
	$(MACHINE)/segaic16.o \
	$(VIDEO)/segaic16.o \
	$(VIDEO)/genesis.o \
	$(MACHINE)/fd1094.o \
	$(MACHINE)/fddebug.o \
	$(MACHINE)/fd1089.o

