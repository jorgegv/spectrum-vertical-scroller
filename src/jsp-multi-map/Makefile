# Scrolling demo with the JSP sprite library, for the ZX Spectrum and all the
# JSP modes for the Amstrad CPC.  All generated files go to build/<TARGET>/
#
# Two programs are built for each target:
#   scroll: interactive (QAOP: move, S: scroll step, D: debug panel)
#   walk:   automatic walk, shows the FPS for each direction and scroll step

# targets: the CPC ones are named after the JSP modes
TARGETS		= zx cpc2 cpc1 cpc1_mono cpc0 cpc2_fast cpc1_fast cpc0_fast cpc1_imask cpc0_imask
TARGET		?= zx
PROG		?= scroll

# JSP library sources
JSP		?= ../../../jsp

# emulators
FUSE		?= fuse
CAP32DIR	?= $(HOME)/src/cpc/caprice32
CAP32		?= $(CAP32DIR)/cap32 -c $(CAP32DIR)/cap32.cfg

ifeq ($(filter $(TARGET),$(TARGETS)),)
$(error Unknown TARGET '$(TARGET)', use one of: $(TARGETS))
endif

BUILD		= build/$(TARGET)
HASH		:= \#

# compiler configuration
CFLAGS_COMMON	= -vn -compiler=sdcc -I$(JSP)/include -I. -I$(BUILD)

ifeq ($(TARGET),zx)

ZCC		= zcc +zx
CFLAGS		= $(CFLAGS_COMMON)
LDFLAGS		= -pragma-define:REGISTER_SP=0xE7E7 -pragma-define:CRT_ENABLE_EIDI=1 \
			-lndos -m -create-app
JSP_PLATFORM	= zx
PIXELS_PER_BYTE	= 8
APP		= tap

else

# CPC_MODE1_MONO etc.
CPC_MODE	:= CPC_MODE$(shell echo $(TARGET:cpc%=%) | tr a-z A-Z)

# In Modes 0 and 1 a cell of the JSP grid must be 1 byte wide (byte-cell
# model): this is what lets JSP draw its cells directly from the offscreen
# buffer, which is stored in byte columns.  The other modes have 8-byte tiles
# with the default model.
ifneq ($(filter cpc1 cpc1_fast cpc1_imask cpc0 cpc0_fast cpc0_imask,$(TARGET)),)
CELL_MODEL	= JSP_CELL_MODEL_BYTE
else
CELL_MODEL	= JSP_CELL_MODEL_PIXEL
endif

CPC_DEFS	= -DJSP_TARGET_CPC -D$(CPC_MODE) -D$(CELL_MODEL)

# the stack goes just below the JSP data, which depends on the mode
JSP_DATA_START	:= $(shell printf '%d' $$(( $$( \
			printf '$(HASH)include "jsp_config.h"\nJSP_CPC_DATA_START\n' | \
			cc -E -P -x c -I$(JSP)/include $(CPC_DEFS) - | tail -n1 ) )) )

ZCC		= zcc +cpc
CFLAGS		= $(CFLAGS_COMMON) $(CPC_DEFS) $(CPC_DEFS:-D%=-Ca-D%) -Ca-I$(JSP) -Ca-I$(JSP)/lib/cpc
LDFLAGS		= -pragma-define:REGISTER_SP=$(JSP_DATA_START) -pragma-define:CRT_ENABLE_EIDI=1 \
			-pragma-redirect:fputc_cons=fputc_cons_generic \
			-m -create-app -subtype=dsk
JSP_PLATFORM	= cpc
PIXELS_PER_BYTE	= $(if $(filter cpc2% cpc1_mono,$(TARGET)),8,$(if $(filter cpc1%,$(TARGET)),4,2))
APP		= dsk

endif

# JSP is built with the same optimization flags that it uses itself
JSP_CFLAGS	= $(if $(filter zx,$(TARGET)),-SO3 --opt-code-size,-SO2) --max-allocs-per-node200000

# sources
TILES		= $(notdir $(basename $(wildcard tiles/*.tile)))
SRCS_C		= $(filter-out main.c,$(wildcard *.c))
JSP_SRCS	= $(wildcard $(JSP)/lib/*.c $(JSP)/lib/*.asm $(JSP)/lib/$(JSP_PLATFORM)/*.asm)
JSP_OBJS	= $(patsubst $(JSP)/lib/%,$(BUILD)/jsp/%.o,$(JSP_SRCS))
OBJS		= $(SRCS_C:%.c=$(BUILD)/%.o) $(TILES:%=$(BUILD)/tiles/%.o) $(BUILD)/scroll_map_data.o $(JSP_OBJS)
HEADERS		= $(wildcard *.h) $(BUILD)/config.h $(BUILD)/graphics.h

.SILENT:
.SECONDARY:
.DEFAULT_GOAL	:= help
.PHONY: help build all run clean

# Show this help
help:
	@if [ -t 1 ] && [ -z "$$NO_COLOR" ]; then c='\033[1;31m'; r='\033[0m'; else c=; r=; fi; \
	awk -v c="$$c" -v r="$$r" 'BEGIN { FS = ":" } \
		/^# / { desc = substr($$0, 3); next } \
		/^[a-zA-Z0-9][a-zA-Z0-9_.-]*:($$|[^=])/ { \
			if (desc != "") { printf "  %s%-18s%s %s\n", c, $$1, r, desc; desc = "" } \
			next \
		} \
		{ desc = "" }' $(MAKEFILE_LIST)
	echo
	echo "  TARGET: $(TARGETS)"
	echo "  PROG:   scroll (interactive), walk (automatic, shows FPS table)"

# Build both programs for one target: make build TARGET=cpc1
build: $(BUILD)/scroll.$(APP) $(BUILD)/walk.$(APP)

# Build both programs for all targets
all:
	for t in $(TARGETS); do echo "== $$t"; $(MAKE) --no-print-directory build TARGET=$$t || exit 1; done

# Build and run one program in an emulator: make run TARGET=cpc1 PROG=walk
run: $(BUILD)/$(PROG).$(APP)
ifeq ($(TARGET),zx)
	$(FUSE) $<
else
	$(CAP32) -a 'run"$(PROG).' $<
endif

# Remove all generated files
clean:
	rm -rf build

$(BUILD)/%.$(APP): $(BUILD)/main-%.o $(OBJS)
	echo "Linking $@"
	$(ZCC) $(CFLAGS) $(LDFLAGS) $^ -o $(BUILD)/$*

$(BUILD)/main-scroll.o: main.c $(HEADERS)
	$(ZCC) $(CFLAGS) -c $< -o $@

$(BUILD)/main-walk.o: main.c $(HEADERS)
	$(ZCC) $(CFLAGS) -DWALK -c $< -o $@

$(BUILD)/%.o: %.c $(HEADERS)
	$(ZCC) $(CFLAGS) -c $< -o $@

$(BUILD)/scroll_map_data.o: $(BUILD)/scroll_map_data.c $(HEADERS)
	$(ZCC) $(CFLAGS) -c $< -o $@

$(BUILD)/tiles/%.o: $(BUILD)/tiles/%.c
	$(ZCC) $(CFLAGS) -c $< -o $@

$(BUILD)/jsp/%.o: $(JSP)/lib/%
	mkdir -p $(@D)
	$(ZCC) $(CFLAGS) $(JSP_CFLAGS) -c $< -o $@

$(BUILD)/tiles/%.c: tiles/%.tile tiles/tile2c.pl
	mkdir -p $(@D)
	tiles/tile2c.pl $(PIXELS_PER_BYTE) $< > $@

$(BUILD)/scroll_map_data.c $(BUILD)/scroll_map_data.sh &: create-map.sh config.sh $(wildcard maps/*)
	mkdir -p $(@D)
	TARGET=$(TARGET) ./create-map.sh $(BUILD)

$(BUILD)/config.h: create-config.sh config.sh $(BUILD)/scroll_map_data.sh
	TARGET=$(TARGET) ./create-config.sh $(BUILD)

$(BUILD)/graphics.h: $(wildcard tiles/*.tile)
	mkdir -p $(@D)
	( echo "#include <stdint.h>"; for t in $(TILES); do echo "extern uint8_t $${t}_tile[];"; done ) > $@
