# PC build of the Xbox port, for testing without a console:
#   make -f pc_test.mk && ../../../build/pc/mcxbox   (run from the data folder)
# 32-bit so that sizes and `long` match the console.
include sources.mk
ROOT := ../..
OUT  ?= ../../../build/pc
CXX  := g++
FLAGS := -m32 -msse -mfpmath=sse -O1 -g -DXBOX -DPOSIX -DLINUX -D_FILE_OFFSET_BITS=64 -DGLDEBUG_OFF -Iinclude -I/usr/include/SDL2 -I$(ROOT)/src -std=c++11 -fpermissive -w -MMD -MP $(EXTRA)
OBJS := $(GAME_SRCS:%.cpp=$(OUT)/%.o) $(OUT)/src/main_xbox_heap.o
WRAP := -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free
$(OUT)/mcxbox: $(OBJS)
	$(CXX) -m32 $(WRAP) -o $@ $(OBJS) $(LDEXTRA) -l:libSDL2-2.0.so.0 -l:libGL.so.1 -lpthread
$(OUT)/%.o: $(ROOT)/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(FLAGS) -c $< -o $@
-include $(OBJS:.o=.d)
