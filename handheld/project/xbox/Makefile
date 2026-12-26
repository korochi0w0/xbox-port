# Minecraft PE for the original Xbox.
#   NXDK_DIR=/path/to/nxdk make        -> bin/default.xbe and minecraft_xbox.iso
XBE_TITLE  = Minecraft
OUTPUT_DIR = bin
GEN_XISO   = minecraft_xbox.iso
NXDK_CXX   = y
NXDK_SDL   = y
NXDK_NET   = y

ifeq ($(NXDK_DIR),)
$(error Set NXDK_DIR to your nxdk checkout, e.g.  make NXDK_DIR=$$HOME/nxdk)
endif
export PATH := $(NXDK_DIR)/bin:$(PATH)
export NXDK_DIR

include sources.mk
SRCS = $(addprefix $(CURDIR)/../../,$(GAME_SRCS))

all: assets

include $(NXDK_DIR)/Makefile
include $(CURDIR)/third_party/pbgl/config_pbgl.make

GAMEFLAGS = -O2 -I$(CURDIR)/include -I$(CURDIR)/../../src $(PBGL_CFLAGS) \
	-DSTANDALONE_NO_SOCKETS -DPUBLISH \
	-include $(CURDIR)/../../src/platform/xbox/xbox_fs.h -w
$(OBJS): CXXFLAGS += $(GAMEFLAGS) -std=c++14

# world generation runs on its own thread
NXDK_LDFLAGS += -stack:524288 -map:main.map

main.exe: $(PBGL_LIB)

# Game data, minus the phone launch images and icons
.PHONY: assets
assets: $(OUTPUT_DIR) $(OUTPUT_DIR)/data/sound/sounds.bin
	@mkdir -p $(OUTPUT_DIR)/data/sound
	@cp -r ../../data/images ../../data/lang ../../data/texts $(OUTPUT_DIR)/data/
	@cp ../../data/structures.bin $(OUTPUT_DIR)/data/

# made once by tools_import_sounds.py; 120 MB, most of it music
$(OUTPUT_DIR)/data/sound/sounds.bin: ../../data/sound/sounds.bin
	@mkdir -p $(@D)
	cp -r ../../data/sound/. $(@D)/

$(GEN_XISO): assets
