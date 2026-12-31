###########################################################################
#
#   wii.mak
#
#   Wii OSD makefile
#
###########################################################################
#
#   Copyright Aaron Giles
#   All rights reserved.
#
#   Redistribution and use in source and binary forms, with or without
#   modification, are permitted provided that the following conditions are
#   met:
#
#       * Redistributions of source code must retain the above copyright
#         notice, this list of conditions and the following disclaimer.
#       * Redistributions in binary form must reproduce the above copyright
#         notice, this list of conditions and the following disclaimer in
#         the documentation and/or other materials provided with the
#         distribution.
#       * Neither the name 'MAME' nor the names of its contributors may be
#         used to endorse or promote products derived from this software
#         without specific prior written permission.
#
#   THIS SOFTWARE IS PROVIDED BY AARON GILES ''AS IS'' AND ANY EXPRESS OR
#   IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
#   WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
#   DISCLAIMED. IN NO EVENT SHALL AARON GILES BE LIABLE FOR ANY DIRECT,
#   INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
#   (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
#   SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
#   HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
#   STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING
#   IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
#   POSSIBILITY OF SUCH DAMAGE.
#
###########################################################################


#-------------------------------------------------
# object and source roots
#-------------------------------------------------

WIISRC = $(SRC)/osd/$(OSD)
WIIOBJ = $(OBJ)/osd/$(OSD)

OBJDIRS += $(WIIOBJ)



#-------------------------------------------------
# OSD core library
#-------------------------------------------------

OSDCOREOBJS = \
	$(WIIOBJ)/wiiaudio.o \
	$(WIIOBJ)/wiidir.o \
	$(WIIOBJ)/wiifile.o \
	$(WIIOBJ)/wiiinput.o \
	$(WIIOBJ)/wiimain.o \
	$(WIIOBJ)/wiimisc.o \
	$(WIIOBJ)/wiisync.o \
	$(WIIOBJ)/wiithread.o \
	$(WIIOBJ)/wiitime.o \
	$(WIIOBJ)/wiivideo.o \
	$(WIIOBJ)/wiiwork.o \



#-------------------------------------------------
# OSD mini library
#-------------------------------------------------

OSDOBJS = \
	$(WIIOBJ)/wiimain.o \
	$(WIIOBJ)/wiimem2.o \
	$(WIIOBJ)/wiiplaylog.o

#-------------------------------------------------
# virtual memory rescue mode (pagefile paging)
#
# Both switches are ON by default:
#   WII_VM        builds the virtual memory code (-DWII_VM): wii_vm.c, dsihandler.S
#                 and the hooks in mame.c, konamiic.c, wiimem2.c and wiifile.c
#   WII_VM_SELECT adds the choice of pagefile device (-DWII_VM_SELECT): vm.cfg in
#                 the mame folder selects nand (default), sd or usb. Without it
#                 the pagefile always lives in the NAND.
#
# To turn them off, set the make variable to 0:
#   make WII_VM_SELECT=0      virtual memory on, NAND only
#   make WII_VM=0             no virtual memory at all (WII_VM_SELECT is ignored)
# (or change the defaults below). Do not add -DWII_VM / -DWII_VM_SELECT to DEFS by
# hand; use these variables. After changing them do a "make clean".
#-------------------------------------------------

WII_VM ?= 1
WII_VM_SELECT ?= 1

# Debug aid, off by default: checksum every page written to the pagefile and check it when
# it is read back (make WII_VM_VERIFY=1). The result is logged when the game ends.
WII_VM_VERIFY ?= 0

# a switch is on unless it is empty, 0, no or false
ifneq ($(filter-out 0 no NO false FALSE,$(strip $(WII_VM))),)
DEFS += -DWII_VM
ifneq ($(filter-out 0 no NO false FALSE,$(strip $(WII_VM_SELECT))),)
DEFS += -DWII_VM_SELECT
endif
ifneq ($(filter-out 0 no NO false FALSE,$(strip $(WII_VM_VERIFY))),)
DEFS += -DWII_VM_VERIFY
endif
OSDOBJS += \
	$(WIIOBJ)/wii_vm.o \
	$(WIIOBJ)/dsihandler.o
endif

# assembly sources (the DSI exception stub of the virtual memory code)
$(WIIOBJ)/%.o: $(WIISRC)/%.S | $(OSPREBUILD)
	@echo Assembling $<...
	$(CC) $(CDEFS) $(CFLAGS) -c $< -o $@


#-------------------------------------------------
# rules for building the libaries
#-------------------------------------------------

$(LIBOCORE): $(OSDCOREOBJS)

$(LIBOSD): $(OSDOBJS)
