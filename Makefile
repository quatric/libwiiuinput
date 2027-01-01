ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>/devkitPro")
endif

export DEVKITPPC ?= $(DEVKITPRO)/devkitPPC
export WUT_ROOT  ?= $(DEVKITPRO)/wut

include $(WUT_ROOT)/share/wut_rules

# devkitPPC's own archiver: no LTO here, and a gcc-ar elsewhere on the PATH
# may not find its plugin
AR      := $(DEVKITPPC)/bin/powerpc-eabi-ar

CFLAGS  := -O2 -Wall -Wextra -ffunction-sections -fdata-sections $(MACHDEP) \
           -D__WIIU__ -D__WUT__ -Iinclude -I$(WUT_ROOT)/include

# The GameCube controller adapter and USB game controllers (Nintendont's
# controller.ini layouts). Both on by default; neither needs another library.
WITH_GCADAPTER ?= 1
WITH_HIDPADS   ?= 1
# USB pen tablets and the uDraw GameTablet (input_tablet.h)
WITH_TABLET    ?= 1
# Microphones: the Wii Speak, USB microphones and the GamePad's
# (input_wiispeak.h, input_usbmic.h, input_drcmic.h)
WITH_MIC       ?= 1
# The Logitech Speed Force Wireless wheel for Wii
WITH_WHEEL     ?= 1
# Drawsome, guitar, drums and other Wii Remote accessories (input_ext.h)
WITH_EXTENSIONS ?= 1
# The Skylanders portal and the Disney Infinity base (input_toys.h)
WITH_TOYS      ?= 1
ifeq ($(WITH_WHEEL),1)
 CFLAGS += -DHAVE_WHEEL
endif
ifeq ($(WITH_EXTENSIONS),1)
 CFLAGS += -DHAVE_EXTENSIONS
endif
ifeq ($(WITH_TOYS),1)
 CFLAGS += -DHAVE_TOYS
endif
ifeq ($(WITH_GCADAPTER),1)
 CFLAGS += -DHAVE_GCADAPTER
endif
ifeq ($(WITH_HIDPADS),1)
 CFLAGS += -DHAVE_HIDPADS
endif
ifeq ($(WITH_TABLET),1)
 CFLAGS += -DHAVE_TABLET
endif
ifeq ($(WITH_MIC),1)
 CFLAGS += -DHAVE_MIC
 # The Wii Speak's boot firmware is built into the library, so
 # WS_BuiltinFirmware() hands it to WS_Open. It is Nintendo's and never in
 # this repository: `make firmware SDK=<RVL_SDK>/RVL/lib/pmic.a` puts it at
 # data/pmic_firm.bin (ignored by git), or PMIC_FIRM=<file> names one.
 # PMIC_FIRM=none builds without it; apps then load it themselves.
 PMIC_FIRM ?= $(wildcard data/pmic_firm.bin)
 ifneq ($(filter-out none,$(strip $(PMIC_FIRM))),)
  ifeq ($(wildcard $(PMIC_FIRM)),)
   $(error PMIC_FIRM=$(PMIC_FIRM) does not exist)
  endif
  FIRM_FILE := $(abspath $(PMIC_FIRM))
  CFLAGS += -DWS_FIRMWARE_FILE='"$(FIRM_FILE)"'
 else ifneq ($(strip $(PMIC_FIRM)),none)
  $(warning No Wii Speak firmware: run `make firmware SDK=<RVL_SDK>/RVL/lib/pmic.a` to build it in)
 endif
endif

SRCS    := $(wildcard source/*.c)
# one folder of objects for each set of options, so switching them rebuilds
BUILD   := build/$(WITH_GCADAPTER)$(WITH_HIDPADS)$(WITH_TABLET)$(WITH_MIC)$(WITH_WHEEL)$(WITH_EXTENSIONS)$(WITH_TOYS)$(if $(FIRM_FILE),f)
OBJS    := $(patsubst source/%.c,$(BUILD)/%.o,$(SRCS))
LIB     := lib/libinput-wiiu.a
PUBLIC  := include/input_wiiu.h include/input_tablet.h include/input_wiispeak.h include/input_usbmic.h include/input_drcmic.h include/input_ext.h include/input_toys.h include/input_printer.h
HEADERS := source/libinput_internal.h source/libinput_hid.h source/libinput_hidparse.h source/libinput_uhs.h source/libinput_ext_proto.h source/libinput_toys_proto.h source/libinput_wheel_proto.h $(PUBLIC) source/libinput_printer_enc.h

all: $(LIB)

# made again every time: it may hold another set of options' objects
$(LIB): $(OBJS) FORCE
	@mkdir -p lib
	@rm -f $@
	$(AR) rcs $@ $(OBJS)

$(BUILD)/%.o: source/%.c $(HEADERS)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

# rebuilt when the firmware file changes
$(BUILD)/libinput_wiispeak_firm.o: $(FIRM_FILE)

# the Wii Speak's firmware, out of your own RVL SDK's pmic.a
SDK ?=
firmware:
	@if [ -z "$(SDK)" ]; then echo "make firmware SDK=/path/to/RVL_SDK/RVL/lib/pmic.a"; exit 1; fi
	@mkdir -p data
	python3 tools/extract_pmic_firmware.py "$(SDK)" -o data/pmic_firm.bin

install: $(LIB)
	@mkdir -p $(DESTDIR)$(DEVKITPRO)/portlibs/wiiu/lib $(DESTDIR)$(DEVKITPRO)/portlibs/wiiu/include
	cp $(LIB) $(DESTDIR)$(DEVKITPRO)/portlibs/wiiu/lib/
	cp $(PUBLIC) $(DESTDIR)$(DEVKITPRO)/portlibs/wiiu/include/

# the controller test program (example/padtest), a .wuhb for the Homebrew Launcher
padtest: $(LIB)
	@$(MAKE) --no-print-directory -C example/padtest

# the printing code as a command line tool, on the PC
print_cli:
	@mkdir -p build-test
	cc -O2 -Wall -Wextra -Iinclude -Isource tools/print_cli.c source/libinput_printer.c source/libinput_printer_enc.c -o build-test/print_cli

clean:
	rm -rf build lib build-test
	@$(MAKE) --no-print-directory -C example/padtest clean

# host test of the controller.ini reader (no devkitPro needed)
test:
	@mkdir -p build-test
	cc -Wall -Wextra -fsanitize=address,undefined -Iinclude -Isource tests/print_test.c source/libinput_printer_enc.c source/libinput_printer.c source/libinput_printer_dialog.c -o build-test/print_test
	build-test/print_test
	cc -DHAVE_HIDPADS -Wall -Wextra -fsanitize=address,undefined -Isource tests/hid_test.c source/libinput_hid.c source/libinput_hidpads_data.c -o build-test/hid_test
	build-test/hid_test
	cc -Wall -Wextra -fsanitize=address,undefined -Isource tests/wheel_test.c source/libinput_wheel_proto.c -o build-test/wheel_test
	build-test/wheel_test
	cc -Wall -Wextra -fsanitize=address,undefined -Iinclude -Isource tests/ext_test.c source/libinput_ext_proto.c -o build-test/ext_test
	build-test/ext_test
	cc -Wall -Wextra -fsanitize=address,undefined -Iinclude -Isource tests/toys_test.c source/libinput_toys_proto.c -o build-test/toys_test
	build-test/toys_test

.PHONY: all install clean test padtest firmware FORCE
