# GCJ Makefile for SwingWT. Written by R.Rawson-Tetley 
# 23/04/2004
#
# Compiles SWT, SwingWT and a demo to native code using
# GCJ. Feel free to use this as a template Makefile for 
# your own GCJ projects.
#
# Linux/GTK2: Works fine for just about all distros 
# 	      (make sure you have the "unzip" command)
# 
# Win32:      You'll need cygwin and the GNU find tool.
#             Also need the command line *nix "unzip" utility.
#             
# MacOS X:    Just need GCJ 3.3+
#
# targets:
# 	all: Builds everything
# 	swt: Builds libswt for dynamic linking
# 	swing: Builds libswingwt for dynamic linking
# 	demo: Builds the SwingWT demo into an executable
# 	clean: Removes built files
# 	install: Installs the demo/libs
# 	uninstall: Uninstalls the demo/libs

SWTBUILD = 3054
SWTVER = "3.0RC1"
GCJ = gcj

SWINGWT_BASE = swingwt
#SWINGWT_BASE = java

ifdef WIN32

PLATFORM = Win32
SWINGWT = .
SWTDIR = $(SWINGWT)/lib/win32
SWT_LIBS = $(SWTDIR)/swt-awt-win32-$(SWTBUILD).dll $(SWTDIR)/swt-win32-$(SWTBUILD).dll
SWT_PLATFORM_JARS = 
LIB_SWT = swt.dll
LIB_SWINGWT = swingwt.dll
LIB_DIR = $(SWINGWT)/lib
DEMO = swingwtdemo.exe
SWT_SRC = $(SWINGWT)/lib/win32/swt-source.zip

endif

ifdef DARWIN

PLATFORM = Darwin/Carbon
SWINGWT = .
SWTDIR = $(SWINGWT)/lib/macosx_carbon
SWT_LIBS = $(SWTDIR)/libswt-carbon-$(SWTBUILD).jnilib $(SWTDIR)/libswt-pi-carbon-$(SWTBUILD).jnilib $(SWTDIR)/libswt-webkit-carbon-$(SWTBUILD).jnilib
SWT_PLATFORM_JARS = -I$(SWTDIR)/swt-pi.jar
LIB_SWT = libswt.so
LIB_SWINGWT = libswingwt.so
LIB_DIR = $(SWINGWT)/lib
DEMO = swingwtdemo
SWT_SRC = $(SWINGWT)/lib/macosx_carbon/swt-source.zip

else
SOURCES=src/storch/Block.java src/storch/ColorTable.java src/storch/GIFEditor.java src/storch/Level.java src/storch/Settings.java src/storch/ShrinkBlockList.java src/storch/ShrinkData.java src/storch/gui/FileList.java src/storch/gui/AboutDialog.java src/storch/gui/AdvancedWarning.java src/storch/gui/BlockChooser.java src/storch/gui/BombsPanel.java src/storch/gui/ColorChooser.java src/storch/gui/ColorPanel.java src/storch/gui/ComboBoxItem.java src/storch/gui/GUI.java src/storch/gui/GamePanel.java src/storch/gui/GeneralPanel.java src/storch/gui/GraphicsData.java src/storch/gui/GraphicsPanel.java src/storch/gui/GraphicsStyle.java src/storch/gui/ImagePanel.java src/storch/gui/LevelDocDialog.java src/storch/gui/LevelFileFilter.java src/storch/gui/Map.java src/storch/gui/MapPanel.java src/storch/gui/OptionsPanel.java src/storch/gui/ProbsPanel.java src/storch/gui/ScramblePanel.java src/storch/gui/SettingsDialog.java src/storch/gui/StandardFileFilter.java src/storch/gui/TNTFileFilter.java src/storch/gui/TimeSliderPanel.java src/storch/Storch.java src/storch/io/Converter.java src/storch/io/HTMLSaver.java src/storch/io/Level2HTML.java src/storch/io/Level2Std.java src/storch/io/Level2TNT.java src/storch/io/LevelDoc.java src/storch/io/LoadException.java src/storch/io/Loader.java src/storch/io/SaveException.java src/storch/io/Saver.java src/storch/io/Scramble.java src/storch/io/Std2Level.java src/storch/io/Std2TNT.java src/storch/io/StdLoader.java src/storch/io/StdSaver.java src/storch/io/TNT2Level.java src/storch/io/TNT2Std.java src/storch/io/TNTLoader.java src/storch/io/TNTSaver.java

OBJECTS=src/storch/gui/FileList.o src/storch/gui/AboutDialog.o src/storch/gui/AdvancedWarning.o src/storch/gui/BlockChooser.o src/storch/gui/BombsPanel.o src/storch/gui/ColorChooser.o src/storch/gui/ColorPanel.o src/storch/gui/ComboBoxItem.o src/storch/gui/GUI.o src/storch/gui/GamePanel.o src/storch/gui/GeneralPanel.o src/storch/gui/GraphicsData.o src/storch/gui/GraphicsPanel.o src/storch/gui/GraphicsStyle.o src/storch/gui/ImagePanel.o src/storch/gui/LevelDocDialog.o src/storch/gui/LevelFileFilter.o src/storch/gui/Map.o src/storch/gui/MapPanel.o src/storch/gui/OptionsPanel.o src/storch/gui/ProbsPanel.o src/storch/gui/ScramblePanel.o src/storch/gui/SettingsDialog.o src/storch/gui/StandardFileFilter.o src/storch/gui/TNTFileFilter.o src/storch/gui/TimeSliderPanel.o src/storch/Block.o src/storch/ColorTable.o src/storch/GIFEditor.o src/storch/Level.o src/storch/Settings.o src/storch/ShrinkBlockList.o src/storch/ShrinkData.o src/storch/Storch.o src/storch/io/Converter.o src/storch/io/HTMLSaver.o src/storch/io/Level2HTML.o src/storch/io/Level2Std.o src/storch/io/Level2TNT.o src/storch/io/LevelDoc.o src/storch/io/LoadException.o src/storch/io/Loader.o src/storch/io/SaveException.o src/storch/io/Saver.o src/storch/io/Scramble.o src/storch/io/Std2Level.o src/storch/io/Std2TNT.o src/storch/io/StdLoader.o src/storch/io/StdSaver.o src/storch/io/TNT2Level.o src/storch/io/TNT2Std.o src/storch/io/TNTLoader.o src/storch/io/TNTSaver.o
PLATFORM=Linux/GTK2
SWINGWT = /volumes/hdc1/programs/SwingWT
SWTDIR = $(SWINGWT)/lib/linux_gtk2
SWT_LIBS = $(SWTDIR)/libswt-atk-gtk-$(SWTBUILD).so $(SWTDIR)/libswt-gnome-gtk-$(SWTBUILD).so $(SWTDIR)/libswt-gtk-$(SWTBUILD).so  $(SWTDIR)/libswt-pi-gtk-$(SWTBUILD).so
SWT_PLATFORM_JARS = -I$(SWTDIR)/swt-pi.jar -I$(SWTDIR)/swt-mozilla.jar
LIB_SWT = libswt.so
LIB_DIR = $(SWINGWT)/lib
LIB_SWINGWT = $(SWINGWT)/lib/libswingwt.so $(SWINGWT)/lib/libswt.so
DEMO = swingwtdemo
SWT_SRC = $(SWINGWT)/lib/linux_gtk2/swt_patched_source_$(SWTVER).zip

endif

all:	Storch

swt:
	cd $(SWINGWT)
	echo ""
	echo "[$(LIB_SWT) $(PLATFORM)]"
	export LD_LIBRARY_PATH=$(SWTDIR)
	echo "  unzip $(SWT_SRC)"
	unzip $(SWT_SRC) > /dev/null
	find org -name '*.java' -printf "$(SWINGWT)/%p " > classlist.txt
	echo "  gcj $(LIB_SWT)"
	$(GCJ) -fjni -shared -o $(LIB_DIR)/$(LIB_SWT) $(SWT_LIBS) `cat classlist.txt`
	rm classlist.txt org -rf

swing:	swt
	cd $(SWINGWT)
	echo "[$(LIB_SWINGWT)]"
	find $(SWINGWT)/$(SWINGWT_BASE) -name '*.java' -printf "%p "  > classlist.txt
	find $(SWINGWT)/$(SWINGWT_BASE)x -name '*.java' -printf "%p "   >> classlist.txt
	echo "  gcj $(LIB_SWINGWT)"
	$(GCJ) -I$(SWTDIR)/swt.jar -shared -o $(LIB_DIR)/$(LIB_SWINGWT) $(LIB_DIR)/$(LIB_SWT) `cat classlist.txt` 
	@rm classlist.txt

demo:	swing
	@echo "[$(DEMO)]"
	@echo "  gcj $(DEMO)"
	@$(GCJ) -I$(SWTDIR)/swt.jar $(SWT_PLATFORM_JARS) -I$(LIB_DIR)/swingwt.jar -c $(SWINGWT)/demo/Everything.java -o $(SWINGWT)/demo.o
	@$(GCJ) --resource $(SWINGWT)/demo/Homepage.png $(SWINGWT)/demo/pic.gif -o $(SWINGWT)/res.o -c 
	@$(GCJ) --main=demo.Everything -o $(SWINGWT)/$(DEMO) $(SWINGWT)/res.o $(SWINGWT)/demo.o $(LIB_DIR)/$(LIB_SWT) $(LIB_DIR)/$(LIB_SWINGWT)
	@rm $(SWINGWT)/demo.o $(SWINGWT)/res.o -f
	@echo ""
	@echo "Now run 'make install' as root to install the demo."

Storch:	 $(OBJECTS)
	$(GCJ) --main=storch.Storch -o Storch $(OBJECTS) $(LIB_SWINGWT)
	@echo ""
	@echo "Now run 'make install' as root to install the demo."

install:
	@echo "[install]"
	@echo "  cp $(LIB_SWINGWT) $(LIB_SWT) /usr/lib"
	@cp lib/$(LIB_SWINGWT) lib/$(LIB_SWT) /usr/lib
	@echo "  cp libswt-gtk-$(SWTBUILD).so /usr/lib"
	@cp $(SWTDIR)/libswt*$(SWTBUILD)*.so /usr/lib
	@echo "  cp $(DEMO) /usr/bin"
	@cp $(DEMO) /usr/bin
	@echo ""
	@echo "Now run '$(DEMO)' to see the demo. You can"
	@echo "also uninstall with 'make uninstall' (as root)"

uninstall:
	@echo "[uninstall]"
	@echo "  rm /usr/lib/$(LIB_SWT) /usr/lib/$(LIB_SWINGWT)"
	@rm /usr/lib/$(LIB_SWT) -f
	@rm /usr/lib/$(LIB_SWINGWT).so -f
	@echo "  rm /usr/lib/libswt-gtk-$(SWTBUILD).so"
	@rm /usr/lib/libswt*$(SWTBUILD)*.so -f
	@echo "  rm /usr/bin/$(DEMO)"
	@rm /usr/bin/$(DEMO) -f

clean:
	@echo "[clean]"
	@echo "   rm $(DEMO), $(LIB_SWT) and $(LIB_SWINGWT)"
	-@rm $(SWINGWT)/$(DEMO)
	-@rm $(LIB_DIR)/$(LIB_SWINGWT)
	-@rm $(LIB_DIR)/$(LIB_SWT)
	-@rm $(SWINGWT)/org -rf
	rm  $(OBJECTS)

.SUFFIXES: .java .o

%.o: %.java
		$(GCJ) -I$(SWTDIR)/swt.jar --classpath=src $(SWT_PLATFORM_JARS) -I$(LIB_DIR)/swingwt.jar -c -o $@ $<