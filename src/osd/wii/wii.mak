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
	$(WIIOBJ)/wiimem2.o

#-------------------------------------------------
# virtual memory rescue mode (pagefile paging)
#
# Off by default. To build it in, do ONE of:
#   - run make with WII_VM=1 (for example: make WII_VM=1 SUBTARGET=tiny_mystwarr)
#   - or add this line to the main makefile, before the "include" lines:
#         DEFS += -DWII_VM
#
# The pagefile lives in the NAND unless the choice of device is also enabled:
#   - make WII_VM=1 WII_VM_SELECT=1
#   - or add: DEFS += -DWII_VM_SELECT
# which makes MAME Wii read vm.cfg (in the mame folder) and use the NAND (default),
# the SD card or the USB drive. WII_VM_SELECT has no effect without WII_VM.
#-------------------------------------------------

ifneq ($(filter -DWII_VM,$(DEFS)),)
WII_VM = 1
endif
ifneq ($(filter -DWII_VM_SELECT,$(DEFS)),)
WII_VM_SELECT = 1
endif

ifdef WII_VM
ifeq ($(filter -DWII_VM,$(DEFS)),)
DEFS += -DWII_VM
endif
ifdef WII_VM_SELECT
ifeq ($(filter -DWII_VM_SELECT,$(DEFS)),)
DEFS += -DWII_VM_SELECT
endif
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
