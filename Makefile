# XBlast Relit - build file
#
#   make          build the game
#   make run      build and start it
#   make clean    remove everything that was built
#
# Everything generated goes to build/, the source folders stay clean.

BUILD    := build
DATA     := $(abspath $(BUILD))/data
BIN      := $(BUILD)/xblast

CC       ?= gcc
CFLAGS   ?= -O2 -g
# The code predates strict aliasing and overflow optimisations. All computers in
# a network game must calculate identical results, so keep the maths predictable.
XB_CFLAGS := -std=gnu11 -Wall -fno-strict-aliasing -fwrapv -ffp-contract=off \
             -DGAME_DATADIR='"$(DATA)"' -Ixblast $(shell pkg-config --cflags x11)
XB_LIBS   := $(shell pkg-config --libs x11) -lm

# Shared game code plus the X11 front end. Left out: the Windows and SDL 1 front
# ends, the old sound server, and files that no build ever used.
EXCLUDE  := $(wildcard xblast/w32*.c xblast/sdl*.c) xblast/xbsndsrv.c \
            xblast/time.c xblast/randomlib.c xblast/try.c xblast/bad_words.c
SRC      := $(filter-out $(EXCLUDE),$(wildcard xblast/*.c))
OBJ      := $(SRC:xblast/%.c=$(BUILD)/obj/%.o)

.PHONY: all run data clean
all: $(BIN) data

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(XB_LIBS)

$(BUILD)/obj/%.o: xblast/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(XB_CFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

# The game expects one folder with image/, level/ and sounds/.
data: $(DATA)/.stamp
$(DATA)/.stamp: Makefile
	@rm -rf $(DATA) && mkdir -p $(DATA)/image $(DATA)/sounds
	@for d in block explosion misc score; do ln -s $(CURDIR)/images/$$d $(DATA)/image/$$d; done
	@ln -s $(CURDIR)/models $(DATA)/image/sprite
	@ln -s $(CURDIR)/levels $(DATA)/level
	@ln -s $(CURDIR)/sounds/*.raw $(CURDIR)/musics/*.raw $(DATA)/sounds/
	@touch $@

run: all
	$(BIN)

clean:
	rm -rf $(BUILD)

-include $(OBJ:.o=.d)
