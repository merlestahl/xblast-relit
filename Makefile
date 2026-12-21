# XBlast Relit - build file
#
#   make          build the game
#   make run      build and start it
#   make deb      build a package for Ubuntu and Debian
#   make rpm      build a package for Fedora
#   make install  install without a package, to PREFIX (/usr/local)
#   make test     check that the game rules are unchanged
#   make memtest  the same, but also look for memory errors
#   make clean    remove everything that was built
#
# Everything generated goes to build/, the source folders stay clean.

, := ,
BUILD    := build
DATA     := $(abspath $(BUILD))/data
# where the finished game looks for its files
GAMEDATA ?= $(DATA)
BIN      := $(BUILD)/xblast
VERSION  := 1.0.1

CC       ?= gcc
CFLAGS   ?= -O2 -g
# C23 is called gnu2x here, because older compilers do not know its final name.
# The code predates strict aliasing and overflow optimisations. All computers in
# a network game must calculate identical results, so keep the maths predictable.
XB_CFLAGS := -std=gnu2x -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare \
             -Wno-missing-field-initializers -Werror=implicit-function-declaration -Werror=format-security \
             -fno-strict-aliasing -fwrapv -ffp-contract=off \
             -DGAME_DATADIR='"$(GAMEDATA)"' -Ixblast $(shell pkg-config --cflags sdl2)
XB_LIBS   := $(shell pkg-config --libs sdl2) -lm

SRC      := $(wildcard xblast/*.c)
OBJ      := $(SRC:xblast/%.c=$(BUILD)/obj/%.o)

.PHONY: all run install deb rpm test memtest data clean
all: $(BIN) data

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $(XB_LIBS)

$(BUILD)/obj/%.o: xblast/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(XB_CFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

# The game expects one folder with image/, level/, sounds/ and x11/.
data: $(DATA)/.stamp
$(DATA)/.stamp: Makefile
	@rm -rf $(DATA) && mkdir -p $(DATA)/image $(DATA)/sounds
	@for d in block explosion misc score; do ln -s $(CURDIR)/images/$$d $(DATA)/image/$$d; done
	@ln -s $(CURDIR)/models $(DATA)/image/sprite
	@ln -s $(CURDIR)/levels $(DATA)/level
	@ln -s $(CURDIR)/x11 $(DATA)/x11
	@ln -s $(CURDIR)/sounds/*.raw $(CURDIR)/musics/*.raw $(DATA)/sounds/
	@touch $@

run: all
	$(BIN)

# The installed game has its data in a different place, so it is built separately.
PREFIX   ?= /usr/local
BINDIR    = $(PREFIX)/games
SHARE     = $(PREFIX)/share
GAMES     = $(DESTDIR)$(SHARE)/games/xblast-relit
INSTALL  := $(BUILD)/install

install:
	$(MAKE) BUILD=$(INSTALL) GAMEDATA=$(SHARE)/games/xblast-relit $(INSTALL)/xblast
	install -D -m 755 $(INSTALL)/xblast $(DESTDIR)$(BINDIR)/xblast-relit
	install -d $(GAMES)/image/sprite $(GAMES)/level $(GAMES)/sounds $(GAMES)/x11
	cp -r levels/. $(GAMES)/level/
	cp -r images/. $(GAMES)/image/
	cp -r models/. $(GAMES)/image/sprite/
	cp -r x11/. $(GAMES)/x11/
	cp sounds/*.raw musics/*.raw $(GAMES)/sounds/
	chmod -R u=rwX,go=rX $(GAMES)
	install -D -m 644 packaging/xblast-relit.desktop $(DESTDIR)$(SHARE)/applications/xblast-relit.desktop
	install -D -m 644 xblast/xblast.man $(DESTDIR)$(SHARE)/man/man6/xblast-relit.6
	for s in 32 48 64 128 256; do install -D -m 644 packaging/icons/$$s.png \
		$(DESTDIR)$(SHARE)/icons/hicolor/$${s}x$$s/apps/xblast-relit.png; done

deb:
	VERSION=$(VERSION) BUILD=$(abspath $(BUILD)) sh packaging/build-deb.sh

rpm:
	rpmbuild -bb packaging/xblast-relit.spec --define "game_version $(VERSION)" \
		--define "source_dir $(CURDIR)" --define "_topdir $(abspath $(BUILD))/rpm" \
		--define "_rpmdir $(abspath $(BUILD))"

# The tests run the real game without a window and replay recorded rounds.
TEST_OBJ := $(filter-out $(BUILD)/obj/sdl2_% $(BUILD)/obj/xblast.o,$(OBJ)) \
            $(addprefix $(BUILD)/obj/test_,main.o null_gui.o replay.o)
TEST_WRAP := $(addprefix -Wl$(,)--wrap=,GameTurn LevelResult GetNextLevel time)

$(BUILD)/xblast-replay: $(TEST_OBJ)
	$(CC) $(CFLAGS) $(LDFLAGS) $(TEST_WRAP) -o $@ $^ $(XB_LIBS)

$(BUILD)/obj/test_main.o: xblast/xblast.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(XB_CFLAGS) $(CFLAGS) -Dmain=XBlastMain -MMD -MP -c -o $@ $<

$(BUILD)/obj/test_%.o: tests/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(XB_CFLAGS) $(CFLAGS) -MMD -MP -c -o $@ $<

test: $(BUILD)/xblast-replay data
	@mkdir -p $(BUILD)/test-home
	@cd tests && HOME=$(abspath $(BUILD))/test-home $(abspath $<) play demo/*.dem \
		> $(abspath $(BUILD))/replay.txt
	@diff tests/expected.txt $(BUILD)/replay.txt && \
		echo "All $$(wc -l < tests/expected.txt) recorded rounds play exactly as expected."

memtest:
	$(MAKE) BUILD=$(BUILD)/memtest CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover" \
		ASAN_OPTIONS=detect_leaks=0 test

clean:
	rm -rf $(BUILD)

-include $(OBJ:.o=.d) $(TEST_OBJ:.o=.d)
