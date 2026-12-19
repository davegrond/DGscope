# ZOYI ZT703S/ZT706S PC GUI - Windows build: static Qt 6, plain make + g++.
#
# Needs MSYS2 with the UCRT64 packages listed in setup_msys2.sh. From a
# UCRT64 shell:
#     make                 builds build/win/DGscope.exe and build/win/mcpstand.exe
#     make BUILD=<dir>     puts objects and the exe somewhere else
# qmake is not used: the static kit's qmake6 -query reports wrong paths,
# so the real ones are set below.

QT_PREFIX := /ucrt64/qt6-static
QT_LIBDIR := $(QT_PREFIX)/lib
QT_PLUGINS := $(QT_PREFIX)/share/qt6/plugins
MOC       := $(QT_PREFIX)/share/qt6/bin/moc.exe
RCC       := $(QT_PREFIX)/share/qt6/bin/rcc.exe

QT_INCDIR := $(QT_PREFIX)/include/qt6
QT_INCS   := -I$(QT_INCDIR) -I$(QT_INCDIR)/QtCore -I$(QT_INCDIR)/QtGui \
             -I$(QT_INCDIR)/QtWidgets -I$(QT_INCDIR)/QtSerialPort -I$(QT_INCDIR)/QtNetwork \
             -I$(QT_INCDIR)/QtHttpServer -I$(QT_INCDIR)/QtWebSockets
INCS      := $(QT_INCS) -I.
# Compiler only: Qt as -isystem, so -MMD leaves Qt headers out of the .d
# files. g++ writes them as C:/msys64/... and make reads "C:" as a target.
# moc keeps INCS.
CXX_INCS  := $(patsubst -I%,-isystem %,$(QT_INCS)) -I.

BUILD  ?= build/win
TARGET := $(BUILD)/DGscope.exe
# The MCP development stand is part of the default build. A stale stand left
# over from an earlier build once hid a fixed bug, so every build makes both.
MCPSTAND_TARGET := $(BUILD)/mcpstand.exe
MCPSTAND_OBJ := $(BUILD)/tools/mcpstand.o

CXX      := g++
WINDRES  := windres
# -g and no -s strip: Windows crash offsets can then be symbolized with addr2line.
# The kit's CMake targets (lib/cmake/Qt6Core/*.cmake) say release consumers
# compile with QT_NO_DEBUG + the module QT_*_LIB defines; missing them
# against static Qt headers caused a heap-corruption crash (any QSS on
# -> deterministic death). -DQT_STATIC: belt and braces for static kits.
CXXFLAGS := -std=c++17 -O2 -g -Wall -Wextra \
            -DQT_NO_DEBUG -DQT_CORE_LIB -DQT_GUI_LIB -DQT_WIDGETS_LIB \
            -DQT_SERIALPORT_LIB -DQT_NETWORK_LIB -DQT_HTTPSERVER_LIB -DQT_WEBSOCKETS_LIB
LDFLAGS  := -static -mwindows

SRCS := $(wildcard *.cpp) $(wildcard core/*.cpp) $(wildcard ui/*.cpp)
OBJS := $(patsubst %.cpp,$(BUILD)/%.o,$(SRCS)) $(BUILD)/qrc_displays.o
VERSION_RC := $(BUILD)/dgscope_version.rc
RES_OBJ    := $(BUILD)/dgscope_version.o

# Headers containing Q_OBJECT.
# core/x.h -> $(BUILD)/moc_core/x.cpp (mirrored under BUILD, keeps names unique).
MOC_HEADERS := core/scpiclient.h core/framepump.h core/remotehub.h core/mcpserver.h core/remoteserver.h \
               core/remoteapi.h core/virtualmeter.h ui/mainwindow.h ui/waveview.h ui/pcdecoderpanel.h \
               ui/overview.h ui/virtualdialog.h ui/controldock.h ui/measbar.h ui/dmmpanel.h \
               ui/genpanel.h ui/analysispanel.h ui/serverdialog.h
MOC_OBJS    := $(patsubst %.h,$(BUILD)/moc_%.o,$(MOC_HEADERS))

vpath %.h core ui .

# Static link line: plugin first (main.o's Q_IMPORT_PLUGIN references it),
# top-level Qt libs explicit (a .prl lists only dependencies), then the
# .prl closure, minus libraries this kit lists but does not need.
PRL_LIBS := $(shell sh prl-libs.sh $(QT_PREFIX) $(QT_LIBDIR) $(QT_PLUGINS) \
    $(QT_PLUGINS)/platforms/qwindows.prl $(QT_PLUGINS)/tls/qschannelbackend.prl $(QT_PLUGINS)/imageformats/qjpeg.prl \
    $(QT_LIBDIR)/Qt6Widgets.prl $(QT_LIBDIR)/Qt6SerialPort.prl $(QT_LIBDIR)/Qt6Network.prl \
    $(QT_LIBDIR)/Qt6HttpServer.prl $(QT_LIBDIR)/Qt6WebSockets.prl \
    | tr ' ' '\n' \
    | grep -vE '^(-lssl|-lglib-2\.0|-lintl|-lpcre2-8|%/|.*libQt6OpenGL\.a)$$' \
    | tr '\n' ' ')
QT_LIBS := $(QT_PLUGINS)/platforms/libqwindows.a $(QT_PLUGINS)/tls/libqschannelbackend.a \
    $(QT_PLUGINS)/imageformats/libqjpeg.a -L$(QT_LIBDIR) \
    -lQt6Widgets -lQt6SerialPort -lQt6Network -lQt6HttpServer -lQt6WebSockets \
    $(PRL_LIBS) -lssl -lcrypto -ldbghelp -lcfgmgr32 -lbcrypt -lwinmm -lz
# -lbcrypt: MSYS2's static libcrypto calls BCryptGenRandom and its .prl
# does not name bcrypt.

all: $(TARGET) $(MCPSTAND_TARGET)

$(TARGET): $(OBJS) $(MOC_OBJS) $(RES_OBJ)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) -o $@ $(OBJS) $(MOC_OBJS) $(RES_OBJ) $(QT_LIBS)

TEST_TARGET := $(BUILD)/dgscope-regressions.exe
TEST_OBJ := $(BUILD)/tests/dgscope_regressions.o

$(TEST_TARGET): $(TEST_OBJ) $(filter-out $(BUILD)/main.o,$(OBJS)) $(MOC_OBJS)
	$(CXX) -static -mconsole -o $@ $^ $(QT_LIBS)

DECODER_TEST := $(BUILD)/decoder-tests.exe
DECODER_CASES := $(filter-out $(TEST_OBJ),$(patsubst %.cpp,$(BUILD)/%.o,$(wildcard tests/*.cpp)))

$(DECODER_TEST): $(DECODER_CASES) $(filter $(BUILD)/core/decode%.o,$(OBJS))
	$(CXX) -static -mconsole -o $@ $^

.PHONY: soak
SOAK_SECONDS ?= 1800
soak: $(TEST_TARGET)
	QT_ENABLE_HIGHDPI_SCALING=0 QT_SCALE_FACTOR=1 ./$(TEST_TARGET) --soak $(SOAK_SECONDS)

.PHONY: startup
startup: $(TEST_TARGET)
	@for i in 1 2 3 4 5; do QT_ENABLE_HIGHDPI_SCALING=0 QT_SCALE_FACTOR=1 ./$(TEST_TARGET) --startup || exit 1; done

.PHONY: benchmark
benchmark: $(TEST_TARGET)
	QT_ENABLE_HIGHDPI_SCALING=0 QT_SCALE_FACTOR=1 ./$(TEST_TARGET) --benchmark

test: $(TEST_TARGET) $(DECODER_TEST)
	./$(DECODER_TEST)
	QT_ENABLE_HIGHDPI_SCALING=0 QT_SCALE_FACTOR=1 ./$(TEST_TARGET)

check-version:
	sh tools/check-version.sh

# Release preparation: point the README download links at the new release
# tags, labels and URLs in one edit. CI runs --check so a hand-edited line
# cannot ship a label that disagrees with its URL.
VERSION ?=

release-links:
	@if [ -z "$(VERSION)" ]; then echo "usage: make release-links VERSION=1.0"; exit 2; fi
	sh tools/release-links.sh "$(VERSION)"

check-release-links:
	sh tools/release-links.sh --check

# One command prepares a release: version, README links, screenshots, changelog,
# commit, tag and push. The tag workflow publishes the Windows 10/11 release.
release:
	@if [ -z "$(VERSION)" ]; then echo "usage: make release VERSION=1.0 [RELEASE_ARGS=--yes]"; exit 2; fi
	bash tools/release.sh "$(VERSION)" --notes "release/$(VERSION).md" $(RELEASE_ARGS)

# Full publication: release, let the tag workflow verify the draft asset and
# publish, then copy the published EXE and APKs into $(LOCAL_DIR) so they can
# be started from this checkout. Waits up to VERIFY_TIMEOUT seconds (default
# 900) for the workflow.
LOCAL_DIR ?= build/local

publish: $(MCPSTAND_TARGET)
	@if [ -z "$(VERSION)" ]; then echo "usage: make publish VERSION=1.0"; exit 2; fi
	bash tools/release.sh "$(VERSION)" --notes "release/$(VERSION).md" --yes
	VERIFY_TIMEOUT=$${VERIFY_TIMEOUT:-900} bash tools/verify-release.sh "$(VERSION)" --keep "$(LOCAL_DIR)"

# Download the published EXE and APKs into $(LOCAL_DIR) without a new release.
sync-local:
	@if [ -z "$(VERSION)" ]; then echo "usage: make sync-local VERSION=1.0"; exit 2; fi
	VERIFY_TIMEOUT=$${VERIFY_TIMEOUT:-900} bash tools/verify-release.sh "$(VERSION)" --keep "$(LOCAL_DIR)"

# Check an already published release without preparing a new one.
verify-release:
	@if [ -z "$(VERSION)" ]; then echo "usage: make verify-release VERSION=1.0"; exit 2; fi
	bash tools/verify-release.sh "$(VERSION)"

PANELSHOT_TARGET := $(BUILD)/panelshot.exe
PANELSHOT_OBJ := $(BUILD)/tools/panelshot.o

$(PANELSHOT_TARGET): $(PANELSHOT_OBJ) $(filter-out $(BUILD)/main.o,$(OBJS)) $(MOC_OBJS)
	$(CXX) -static -mconsole -o $@ $^ $(QT_LIBS)

# Regenerate the front-panel screenshots the release notes embed, rendered from
# a simulated meter state (see tools/panelshot.cpp).
panel-shot: $(PANELSHOT_TARGET)
	./$(PANELSHOT_TARGET) --out docs/beta/channel-off-lcds.png --theme night --lang en
	./$(PANELSHOT_TARGET) --out docs/beta/nl/channel-off-lcds.png --theme night --lang nl

APPSHOT_TARGET := $(BUILD)/appshot.exe
APPSHOT_OBJ := $(BUILD)/tools/appshot.o

$(APPSHOT_TARGET): $(APPSHOT_OBJ) $(filter-out $(BUILD)/main.o,$(OBJS)) $(MOC_OBJS)
	$(CXX) -static -mconsole -o $@ $^ $(QT_LIBS)

# The complete scope window: the hero shot and the three theme images.
app-shot: $(APPSHOT_TARGET)
	./$(APPSHOT_TARGET) --out docs/beta/video-pal.png --lang en --theme night --virtual --video --video-line
	./$(APPSHOT_TARGET) --out docs/beta/video-ntsc.png --lang en --theme night --virtual --video --ntsc --tiles
	./$(APPSHOT_TARGET) --out docs/beta/nl/video-pal.png --lang nl --theme night --virtual --video --video-line
	./$(APPSHOT_TARGET) --out docs/beta/nl/video-ntsc.png --lang nl --theme night --virtual --video --ntsc --tiles
	./$(APPSHOT_TARGET) --out docs/beta/oscilloscope.png --lang en --theme night
	./$(APPSHOT_TARGET) --out docs/beta/nl/oscilloscope.png --lang nl --theme night
	./$(APPSHOT_TARGET) --out docs/beta/logic-levels.png --lang en --logic --theme night
	./$(APPSHOT_TARGET) --out docs/beta/nl/logic-levels.png --lang nl --logic --theme night
	./$(APPSHOT_TARGET) --out docs/beta/ripple.png --lang en --ripple --theme night
	./$(APPSHOT_TARGET) --out docs/beta/nl/ripple.png --lang nl --ripple --theme night
	./$(APPSHOT_TARGET) --out docs/beta/theme-light.png --lang en --theme white
	./$(APPSHOT_TARGET) --out docs/beta/nl/theme-light.png --lang nl --theme white
	./$(APPSHOT_TARGET) --out docs/beta/theme-navy.png --lang en --theme navy
	./$(APPSHOT_TARGET) --out docs/beta/nl/theme-navy.png --lang nl --theme navy
	./$(APPSHOT_TARGET) --out docs/beta/theme-dark-mode.png --lang en --theme darkmode
	./$(APPSHOT_TARGET) --out docs/beta/nl/theme-dark-mode.png --lang nl --theme darkmode
	./$(APPSHOT_TARGET) --out docs/beta/toolset-menu.png --lang en --theme night --toolset menu
	./$(APPSHOT_TARGET) --out docs/beta/nl/toolset-menu.png --lang nl --theme night --toolset menu
	./$(APPSHOT_TARGET) --out docs/beta/toolset-colour-code.png --lang en --theme night --toolset 0
	./$(APPSHOT_TARGET) --out docs/beta/nl/toolset-colour-code.png --lang nl --theme night --toolset 0
	./$(APPSHOT_TARGET) --out docs/beta/toolset-wheatstone.png --lang en --theme night --toolset 20
	./$(APPSHOT_TARGET) --out docs/beta/nl/toolset-wheatstone.png --lang nl --theme night --toolset 20
	./$(APPSHOT_TARGET) --out docs/beta/decoder-pc.png --lang en --theme night --decoder
	./$(APPSHOT_TARGET) --out docs/beta/nl/decoder-pc.png --lang nl --theme night --decoder
	./$(APPSHOT_TARGET) --out docs/beta/logic-analyzer.png --lang en --theme night --logic-analyzer
	./$(APPSHOT_TARGET) --out docs/beta/usb-connect.png --lang en --theme night --usb-connect
	./$(APPSHOT_TARGET) --out docs/beta/ic-database.png --lang en --theme night --database
	./$(APPSHOT_TARGET) --out docs/beta/ic-gates.png --lang en --theme night --gates
	./$(APPSHOT_TARGET) --out docs/beta/ic-controllers.png --lang en --theme night --gates --chip ESP32-DevKitC
	./$(APPSHOT_TARGET) --out docs/beta/ic-board-info.png --lang en --theme night --gates --chip "LILYGO T-Display-S3" --points
	./$(APPSHOT_TARGET) --out docs/beta/ic-opamp.png --lang en --theme night --gates --chip LM358
	./$(APPSHOT_TARGET) --out docs/beta/ic-timer.png --lang en --theme night --gates --chip NE555P
	./$(APPSHOT_TARGET) --out docs/beta/ic-retro.png --lang en --theme night --gates --chip 6510
	./$(APPSHOT_TARGET) --out docs/beta/ic-agnus.png --lang en --theme night --gates --chip 8371 --board "Commodore Amiga"
	./$(APPSHOT_TARGET) --out docs/beta/ic-signals.png --lang en --theme night --gates --chip 6510 --board "Commodore 64" --points
	./$(APPSHOT_TARGET) --out docs/beta/ic-driver.png --lang en --theme night --gates --chip ULN2003
	./$(APPSHOT_TARGET) --out docs/beta/nl/logic-analyzer.png --lang nl --theme night --logic-analyzer
	./$(APPSHOT_TARGET) --out docs/beta/nl/usb-connect.png --lang nl --theme night --usb-connect
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-database.png --lang nl --theme night --database
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-gates.png --lang nl --theme night --gates
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-controllers.png --lang nl --theme night --gates --chip ESP32-DevKitC
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-board-info.png --lang nl --theme night --gates --chip "LILYGO T-Display-S3" --points
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-opamp.png --lang nl --theme night --gates --chip LM358
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-timer.png --lang nl --theme night --gates --chip NE555P
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-retro.png --lang nl --theme night --gates --chip 6510
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-agnus.png --lang nl --theme night --gates --chip 8371 --board "Commodore Amiga"
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-signals.png --lang nl --theme night --gates --chip 6510 --board "Commodore 64" --points
	./$(APPSHOT_TARGET) --out docs/beta/nl/ic-driver.png --lang nl --theme night --gates --chip ULN2003
	./$(APPSHOT_TARGET) --out docs/beta/terminal.png --lang en --theme night --decoder --terminal
	./$(APPSHOT_TARGET) --out docs/beta/nl/terminal.png --lang nl --theme night --decoder --terminal

GALLERYSHOT_TARGET := $(BUILD)/galleryshot.exe
GALLERYSHOT_OBJ := $(BUILD)/tools/galleryshot.o

$(GALLERYSHOT_TARGET): $(GALLERYSHOT_OBJ) $(filter-out $(BUILD)/main.o,$(OBJS)) $(MOC_OBJS)
	$(CXX) -static -mconsole -o $@ $^ $(QT_LIBS)

# The remaining front-page pages (collapsed controls, spectrum, theme editor,
# generator and multimeter), in both languages (see tools/galleryshot.cpp).
gallery-shot: $(GALLERYSHOT_TARGET)
	./$(GALLERYSHOT_TARGET) --out docs/beta --lang en --theme night
	./$(GALLERYSHOT_TARGET) --out docs/beta/nl --lang nl --theme night
	./$(GALLERYSHOT_TARGET) --out docs/beta --lang en --theme white --only multimeter --suffix -light
	./$(GALLERYSHOT_TARGET) --out docs/beta/nl --lang nl --theme white --only multimeter --suffix -light
	./$(GALLERYSHOT_TARGET) --out docs/beta --lang en --theme warmlight --only multimeter --suffix -warm
	./$(GALLERYSHOT_TARGET) --out docs/beta/nl --lang nl --theme warmlight --only multimeter --suffix -warm

# Development stand for the MCP endpoint: virtual meter, hub, dispatcher and
# HTTP server without the GUI, so MCP Inspector or an AI client can connect.
$(MCPSTAND_TARGET): $(MCPSTAND_OBJ) $(filter-out $(BUILD)/main.o,$(OBJS)) $(MOC_OBJS)
	$(CXX) -static -mconsole -o $@ $^ $(QT_LIBS)

mcp-stand: $(MCPSTAND_TARGET)
	./$(MCPSTAND_TARGET)

DIALOGSHOT_TARGET := $(BUILD)/dialogshot.exe
DIALOGSHOT_OBJ := $(BUILD)/tools/dialogshot.o

$(DIALOGSHOT_TARGET): $(DIALOGSHOT_OBJ) $(filter-out $(BUILD)/main.o,$(OBJS)) $(MOC_OBJS)
	$(CXX) -static -mconsole -o $@ $^ $(QT_LIBS)

# The Virtual meter dialog, in both languages (see tools/dialogshot.cpp).
dialog-shot: $(DIALOGSHOT_TARGET)
	./$(DIALOGSHOT_TARGET) --out docs/beta/virtual-meter.png --lang en --theme night
	./$(DIALOGSHOT_TARGET) --out docs/beta/nl/virtual-meter.png --lang nl --theme night

# The phone picture in the README and the release body: captured from an
# attached emulator or phone when there is one (see tools/phone-shot.sh).
phone-shot:
	bash tools/phone-shot.sh

# Everything the release preparation regenerates from a simulated meter,
# plus the phone picture when a device is attached.
screenshots: panel-shot app-shot gallery-shot dialog-shot phone-shot

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	MSYS2_ARG_CONV_EXCL=-MT $(CXX) $(CXXFLAGS) $(CXX_INCS) -MMD -MP -MT$@ -c $< -o $@

$(VERSION_RC): core/version.h tools/version-rc.sh
	@mkdir -p $(dir $@)
	sh tools/version-rc.sh > $@

$(RES_OBJ): $(VERSION_RC) packaging/DGscope.ico
	$(WINDRES) -I. -O coff -o $@ $<

$(BUILD)/qrc_displays.cpp: ui/displays.qrc data/ic/chips.json data/ic/controllers.json data/ic/LICENSE.txt ui/pm5544.png android/shared/src/main/resources/dgscope-palettes.json ui/dial-cap.png ui/zoyi-segments.ttf ui/english.json ui/app-icon.png
	@mkdir -p $(dir $@)
	$(RCC) -name zoyi_displays $< -o $@

$(BUILD)/qrc_displays.o: $(BUILD)/qrc_displays.cpp
	MSYS2_ARG_CONV_EXCL=-MT $(CXX) $(CXXFLAGS) $(CXX_INCS) -c $< -o $@

$(BUILD)/moc_%.cpp: %.h
	@mkdir -p $(dir $@)
	$(MOC) $(INCS) $< -o $@

$(BUILD)/moc_%.o: $(BUILD)/moc_%.cpp
	@mkdir -p $(dir $@)
	MSYS2_ARG_CONV_EXCL=-MT $(CXX) $(CXXFLAGS) $(CXX_INCS) -MMD -MP -MT$@ -c $< -o $@

clean:
	rm -rf $(BUILD)

.SECONDARY:   # keep moc intermediates across links (make would delete them)

# Header dependencies: -MMD writes a .d next to each object. -MT$@ (kept out
# of MSYS path conversion) names the target in make's /c/... spelling; g++
# itself would write C:/..., which never matches. Moc objects need a .d too:
# a class with no explicit destructor gets its vtable in moc_<class>.o, so a
# header it only includes can change its layout. Flag changes need make -B.
-include $(OBJS:.o=.d) $(MOC_OBJS:.o=.d) $(TEST_OBJ:.o=.d) $(DECODER_CASES:.o=.d) $(PANELSHOT_OBJ:.o=.d) $(APPSHOT_OBJ:.o=.d) $(GALLERYSHOT_OBJ:.o=.d) \
         $(MCPSTAND_OBJ:.o=.d) $(DIALOGSHOT_OBJ:.o=.d)

.PHONY: all clean test check-version panel-shot app-shot gallery-shot dialog-shot screenshots mcp-stand release-links check-release-links release publish verify-release
