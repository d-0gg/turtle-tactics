#---------------------------------------------------------------------------------
# Turtle Tactics - Wii homebrew build
# Needs devkitPPC and libogc: export DEVKITPRO=/opt/devkitpro
#---------------------------------------------------------------------------------
.SUFFIXES:

ifeq ($(strip $(DEVKITPPC)),)
$(error "Set DEVKITPPC. export DEVKITPPC=$DEVKITPRO/devkitPPC")
endif

include $(DEVKITPPC)/wii_rules

TARGET   := turtle-tactics
BUILD    := build
SOURCES  := source

LIBDIRS  := $(DEVKITPRO)/libogc

CFLAGS   := -g -O2 -Wall -Wextra $(MACHDEP) -I$(LIBDIRS)/include -I$(CURDIR)/$(SOURCES)
LDFLAGS  := -g $(MACHDEP) -Wl,-Map,$(TARGET).map
LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib/wii)
LIBS     := -lwiiuse -lbte -lasnd -logc -lm

CFILES := $(wildcard $(SOURCES)/*.c)
OFILES := $(patsubst $(SOURCES)/%.c,$(BUILD)/%.o,$(CFILES))

all: $(TARGET).dol

$(BUILD):
	@mkdir -p $@

$(BUILD)/%.o: $(SOURCES)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $@

$(TARGET).dol: $(TARGET).elf
	elf2dol $< $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).dol $(TARGET).map

.PHONY: all clean
