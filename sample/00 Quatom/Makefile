CIRCLEHOME = /home/lbijn/circle

INCLUDE += -I $(CIRCLEHOME)/addon -I $(CIRCLEHOME)/addon/fatfs

# Ensure required include paths are present in CPPFLAGS as well so that
# builds which override CPPFLAGS (for example: make CPPFLAGS="-DUSE_HW_GPIO=1")
# still get the project's include directories.
CPPFLAGS += -I $(CIRCLEHOME)/include -I $(CIRCLEHOME) -I $(CIRCLEHOME)/addon -I $(CIRCLEHOME)/addon/fatfs

# NOTE: The use of CPPFLAGS to inject -DUSE_HW_GPIO into the build caused
# fragile behavior with the project's Rules.mk and toolchain on some hosts.
# To keep builds stable, USE_HW_GPIO is now controlled directly in source.
# Edit the macro in atomemulator.cpp near the GPIO implementation block:
#   // Set USE_HW_GPIO to 1 to enable hardware GPIO, or 0 for full emulation
#   #define USE_HW_GPIO 0
# This avoids Makefile-level overrides that remove required include paths.

# Disable dependency checking for this sample so that builds which override
# CPPFLAGS still succeed without requiring project-relative symlinks for
# header paths recorded in stale .d dependency files.
CHECK_DEPS = 0

OBJS = main.o kernel.o atom.o atomemulator.o atom_audio.o via6522.o pia8255.o AtomMC.o AtomVideo.o textconsole.o debugger.o

ADDON_DIR = $(CIRCLEHOME)/addon/SDCard

LIBS := $(CIRCLEHOME)/addon/wlan/libwlan.a \
        $(CIRCLEHOME)/addon/wlan/hostap/wpa_supplicant/libwpa_supplicant.a \
        $(CIRCLEHOME)/lib/net/libnet.a \
        $(CIRCLEHOME)/lib/sched/libsched.a \
        $(ADDON_DIR)/libsdcard.a \
        $(CIRCLEHOME)/addon/fatfs/libfatfs.a \
        $(CIRCLEHOME)/lib/fs/fat/libfatfs.a \
        $(CIRCLEHOME)/lib/fs/libfs.a \
        $(CIRCLEHOME)/lib/usb/libusb.a \
        $(CIRCLEHOME)/lib/input/libinput.a \
        $(CIRCLEHOME)/lib/sound/libsound.a \
        $(CIRCLEHOME)/lib/libcircle.a

include $(CIRCLEHOME)/Rules.mk

-include $(DEPS)
# FIX build: CHECK_DEPS=0 schakelt automatische headertracking uit.
# Een gewijzigde CVia6522 verandert ook de layout/array-stride van CAtomEmulator.
# Bouw daarom alle projectobjecten opnieuw bij wijzigingen aan deze gedeelde headers.
$(OBJS): atomemulator.h atom_audio.h via6522.h pia8255.h atom.h kernel.h
