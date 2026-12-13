# SPDX-License-Identifier: CC0-1.0
#
# SPDX-FileContributor: Adrian "asie" Siekierka, 2023

WONDERFUL_TOOLCHAIN ?= /opt/wonderful
TARGET = wswan/medium
include $(WONDERFUL_TOOLCHAIN)/target/$(TARGET)/makedefs.mk

PYTHON3		?= python3
UV		?= uv
LUA		?= $(WONDERFUL_TOOLCHAIN)/bin/wf-lua

ifdef VERSION
PROD		:= true
else
VERSION		?= $(shell git rev-parse --short=8 HEAD)
PROD		:= false
endif

# Metadata
# --------

NAME		:= menu

# Source code paths
# -----------------

INCLUDEDIRS	:= src/menu src/shared
SOURCEDIRS	:= src/menu src/shared
ASSETDIRS	:= assets/menu
CBINDIRS	:= data/menu

# Defines passed to all files
# ---------------------------

DEFINES		:= -DVERSION=\"$(VERSION)\" -DLIBWS_USE_EXTBANK
ifneq ($(PROD),true)
DEFINES		+= -DCONFIG_ENABLE_DEV_MODE
endif

# Libraries
# ---------

export LIBNILE_PATH	:= vendor/libnile
export ATHENAOS_PATH	:= vendor/AthenaOS
LIBS		:= -lnilefs -lnile -lwsx -lws
LIBDIRS		:= $(WF_ARCH_LIBDIRS) \
		   $(LIBNILE_PATH)/dist/$(TARGET)

# Build artifacts
# ---------------

BUILDDIR	:= build/menu
ELF		:= build/$(NAME).elf
ELF_STAGE1	:= build/$(NAME)_stage1.elf
ROM		:= dist/NILESWAN/MENU.WS

# Verbose flag
# ------------

ifeq ($(V),1)
_V		:=
else
_V		:= @
endif

# Source files
# ------------

ifneq ($(ASSETDIRS),)
    SOURCES_WFPROCESS	:= $(shell find -L $(ASSETDIRS) -name "*.lua")
    INCLUDEDIRS		+= $(addprefix $(BUILDDIR)/,$(ASSETDIRS))
endif
ifneq ($(CBINDIRS),)
    SOURCES_CBIN	:= $(shell find -L $(CBINDIRS) -name "*.bin")
    INCLUDEDIRS		+= $(addprefix $(BUILDDIR)/,$(CBINDIRS))
endif
SOURCES_S	:= $(shell find -L $(SOURCEDIRS) -name "*.s")
SOURCES_C	:= $(shell find -L $(SOURCEDIRS) -name "*.c")
SOURCES_LANG	:= $(shell find -L lang)

SOURCES_CBIN += build/bootstub.bin build/font_tiny8.bin build/font_tiny16.bin

# Compiler and linker flags
# -------------------------

WARNFLAGS	:= -Wall

INCLUDEFLAGS	:= $(foreach path,$(INCLUDEDIRS),-I$(path)) \
		   $(foreach path,$(LIBDIRS),-isystem $(path)/include)

LIBDIRSFLAGS	:= $(foreach path,$(LIBDIRS),-L$(path)/lib)

ASFLAGS		:= -x assembler-with-cpp $(DEFINES) $(WF_ARCH_CFLAGS) \
		   $(INCLUDEFLAGS) -ffunction-sections -fdata-sections -fno-common

CFLAGS		:= -std=gnu11 $(WARNFLAGS) $(DEFINES) $(WF_ARCH_CFLAGS) \
		   $(INCLUDEFLAGS) -ffunction-sections -fdata-sections -fno-common -O2

LDFLAGS		:= -T$(WF_LDSCRIPT) $(LIBDIRSFLAGS) \
		   $(WF_ARCH_LDFLAGS) $(LIBS)

BUILDROMFLAGS	:= -c src/menu/wfconfig.toml --trim

# Intermediate build files
# ------------------------

OBJS_ASSETS	:= $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_CBIN))) \
		   $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_WFPROCESS))) \
		   $(BUILDDIR)/assets/menu/lang_gen.o

OBJS_SOURCES	:= $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_S))) \
		   $(addsuffix .o,$(addprefix $(BUILDDIR)/,$(SOURCES_C)))

OBJS		:= $(OBJS_ASSETS) $(OBJS_SOURCES)

DEPS		:= $(OBJS:.o=.d)

# Targets
# -------

.PHONY: all clean dist distclean fonts athenaos-compatible athenaos-native libnile-bootfriend libnile-medium plugin-uxnws usage usage-symbols rotate-icons

all: $(ROM) compile_commands.json

dist: all athenaos-compatible athenaos-native plugin-uxnws dist/NILESWAN/font8/default.sff dist/NILESWAN/font8/vdefault.sff dist/NILESWAN/font16/default.sff dist/NILESWAN/font16/vdefault.sff dist/NILESWAN/font16/zh_hans/default.sff dist/NILESWAN/font16/zh_hans/vdefault.sff dist/NILESWAN/unicode/shiftjis.tbl
	@echo "  DIST"
	@cp $(ATHENAOS_PATH)/dist/AthenaBIOS-*-ww.raw dist/NILESWAN/BIOSATHC.RAW
	@cp $(ATHENAOS_PATH)/dist/AthenaBIOS-*-nileswan.raw dist/NILESWAN/BIOSATHN.RAW
	@cp $(ATHENAOS_PATH)/dist/AthenaOS-*-nileswan.raw dist/NILESWAN/ATHENAFX.RAW
	@rm -r dist/NILESWAN/license || true
	@cp -R docs/license dist/NILESWAN/license
	@$(MKDIR) -p dist/NILESWAN/license/font/default8
	@$(MKDIR) -p dist/NILESWAN/license/font/default16
	@cp fonts/misaki/LICENSE dist/NILESWAN/license/font/default8/LICENSE.misaki
	@cp fonts/boutique/LICENSE dist/NILESWAN/license/font/default8/LICENSE.boutique
	@cp fonts/baekmuk/COPYRIGHT dist/NILESWAN/license/font/default16/LICENSE.baekmuk
	@cp fonts/mplus/LICENSE_E dist/NILESWAN/license/font/default16/LICENSE.mplus
	@cp vendor/modified-ark-pixel-font/LICENSE-OFL dist/NILESWAN/license/font/default16/LICENSE.arkpixel
	@cp vendor/uxnws/uxnws.nileswan.wsc dist/NILESWAN/PLUG_UXN.BIN

dist/NILESWAN/unicode/shiftjis.tbl: fonts/tables/SHIFTJIS.TXT fonts/tablegen.lua
	@echo "  TABLE   $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/tablegen.lua shiftjis fonts/tables/SHIFTJIS.TXT $@

dist/NILESWAN/font16/default.sff: fonts/builder.lua fonts/build/ark-pixel-12px-proportional-ja.bdf
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -t default16 -o $@

dist/NILESWAN/font16/vdefault.sff: fonts/builder.lua fonts/build/ark-pixel-12px-proportional-ja.bdf
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -r -t default16 -o $@

dist/NILESWAN/font16/zh_hans/default.sff: fonts/builder.lua fonts/build/ark-pixel-12px-proportional-ja.bdf
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -t default16 -o $@ -l zh_hans

dist/NILESWAN/font16/zh_hans/vdefault.sff: fonts/builder.lua fonts/build/ark-pixel-12px-proportional-ja.bdf
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -r -t default16 -o $@ -l zh_hans

dist/NILESWAN/font8/default.sff: fonts/builder.lua
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -t default8 -o $@

dist/NILESWAN/font8/vdefault.sff: fonts/builder.lua
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -r -t default8 -o $@

build/font_tiny16.bin: fonts/builder.lua fonts/build/ark-pixel-12px-proportional-ja.bdf
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -t tiny16 -o $@

build/font_tiny8.bin: fonts/builder.lua
	@echo "  FONT    $@"
	@$(MKDIR) -p $(@D)
	@$(LUA) fonts/builder.lua -t tiny8 -o $@

distclean: clean

fonts/build/ark-pixel-12px-proportional-ja.bdf:
	@echo "  UV      $@"
	@$(MKDIR) -p $(@D)
	$(_V)$(UV) --directory vendor/modified-ark-pixel-font sync
	$(_V)$(UV) --directory vendor/modified-ark-pixel-font run -m tools.build_fonts --cleanup --font-sizes 12 --width-modes proportional --font-formats bdf
	$(_V)cp vendor/modified-ark-pixel-font/build/outputs/* fonts/build/

athenaos-compatible:
	@$(MAKE) -C $(ATHENAOS_PATH) VERSION=0.0.0 bios

athenaos-native:
	@$(MAKE) -C $(ATHENAOS_PATH) VERSION=0.0.0 CONFIG=config/config.nileswan.mk

libnile-bootfriend:
	@$(MAKE) -C $(LIBNILE_PATH) TARGET=wswan/bootfriend DEFINES="-DLIBNILE_ENABLE_FAST_ALIGNED_READS" install

libnile-medium:
	@$(MAKE) -C $(LIBNILE_PATH) TARGET=wswan/medium DEFINES="-DLIBNILE_ENABLE_FAST_ALIGNED_READS" install

plugin-uxnws:
	@$(MAKE) -C vendor/uxnws PLATFORM=nileswan

build/bootstub.bin: libnile-bootfriend
	$(_V)$(MAKE) -f Makefile.bootstub --no-print-directory

$(ROM) $(ELF): $(ELF_STAGE1)
	@echo "  ROM     $@"
	@$(MKDIR) -p $(@D)
	$(_V)$(BUILDROM) -o $(ROM) --output-elf $(ELF) $(BUILDROMFLAGS) $<

$(ELF_STAGE1): $(OBJS)
	@echo "  LD      $@"
	@$(MKDIR) -p $(@D)
	$(_V)$(CC) -r -o $(ELF_STAGE1) $(OBJS) $(WF_CRT0) $(LDFLAGS)

clean:
	@echo "  CLEAN"
	$(_V)$(MAKE) -f Makefile.bootstub clean --no-print-directory
	$(_V)$(RM) $(ELF_STAGE1) $(ELF) dist/ $(BUILDDIR) compile_commands.json || true
	$(_V)cd $(LIBNILE_PATH) && $(MAKE) TARGET=wswan/bootfriend clean
	$(_V)cd $(LIBNILE_PATH) && $(MAKE) TARGET=wswan/medium clean
	$(_V)cd $(ATHENAOS_PATH) && $(MAKE) clean
	$(_V)cd $(ATHENAOS_PATH) && $(MAKE) CONFIG=config/config.nileswan.mk clean
	$(_V)cd vendor/uxnws && $(MAKE) clean
	$(_V)rm fonts/build/* || true

usage-symbols: $(ELF)
	$(_V)$(ROMUSAGE) $< -g -C -d 0 --symbol-top 128

usage: $(ELF)
	$(_V)$(ROMUSAGE) $< -g -C

compile_commands.json: $(OBJS) | Makefile
	@echo "  MERGE   compile_commands.json"
	$(_V)$(WF)/bin/wf-compile-commands-merge $@ $(patsubst %.o,%.cc.json,$^)

# Rules
# -----

$(BUILDDIR)/%.s.o : %.s | $(OBJS_ASSETS) libnile-medium
	@echo "  AS      $<"
	@$(MKDIR) -p $(@D)
	$(_V)$(CC) $(ASFLAGS) -MMD -MP -MJ $(patsubst %.o,%.cc.json,$@) -c -o $@ $<

$(BUILDDIR)/%.c.o : %.c | $(OBJS_ASSETS) libnile-medium
	@echo "  CC      $<"
	@$(MKDIR) -p $(@D)
	$(_V)$(CC) $(CFLAGS) -MMD -MP -MJ $(patsubst %.o,%.cc.json,$@) -c -o $@ $<

$(BUILDDIR)/%.bin.o $(BUILDDIR)/%_bin.h : %.bin
	@echo "  BIN2S   $<"
	@$(MKDIR) -p $(@D)
	$(_V)$(WF)/bin/wf-bin2s --address-space __far --section ".rom0_ff.bootstub" $(@D) $<
	$(_V)$(CC) $(CFLAGS) -MMD -MP -c -o $(BUILDDIR)/$*.bin.o $(BUILDDIR)/$*_bin.s

$(BUILDDIR)/assets/menu/lang_gen.o $(BUILDDIR)/assets/menu/lang_gen.h : $(SOURCES_LANG)
	@echo "  LANG"
	@$(MKDIR) -p $(@D)
	$(_V)$(PYTHON3) tools/gen_strings.py lang $(BUILDDIR)/assets/menu/lang_gen.c $(BUILDDIR)/assets/menu/lang_gen.h
	$(_V)$(CC) $(CFLAGS) -MMD -MP -c -o $(BUILDDIR)/assets/menu/lang_gen.o $(BUILDDIR)/assets/menu/lang_gen.c

$(BUILDDIR)/build/font_tiny8.bin.o $(BUILDDIR)/build/font_tiny8_bin.h : build/font_tiny8.bin
	@echo "  BIN2S   $<"
	@$(MKDIR) -p $(@D)
	$(_V)$(WF)/bin/wf-bin2s --address-space __far --section ".rom0_ff.tiny8" $(@D) $<
	$(_V)$(CC) $(CFLAGS) -MMD -MP -c -o $(BUILDDIR)/build/font_tiny8.bin.o $(BUILDDIR)/build/font_tiny8_bin.s

$(BUILDDIR)/build/font_tiny16.bin.o $(BUILDDIR)/build/font_tiny16_bin.h : build/font_tiny16.bin
	@echo "  BIN2S   $<"
	@$(MKDIR) -p $(@D)
	$(_V)$(WF)/bin/wf-bin2s --address-space __far --section ".rom0_ff.tiny16" $(@D) $<
	$(_V)$(CC) $(CFLAGS) -MMD -MP -c -o $(BUILDDIR)/build/font_tiny16.bin.o $(BUILDDIR)/build/font_tiny16_bin.s

$(BUILDDIR)/%.lua.o : %.lua
	@echo "  PROCESS $<"
	@$(MKDIR) -p $(@D)
	$(_V)$(WF)/bin/wf-process -o $(BUILDDIR)/$*.s -t $(TARGET) --depfile $(BUILDDIR)/$*.lua.d --depfile-target $(BUILDDIR)/$*.lua.o $<
	$(_V)$(CC) $(ASFLAGS) -c -o $(BUILDDIR)/$*.lua.o $(BUILDDIR)/$*.s

# Utility functions

rotate-icons:
	wf-lua tools/icon_rotate.lua assets/menu/icons/8mono.png assets/menu/icons/8mono_rot.png 8 8
	wf-lua tools/icon_rotate.lua assets/menu/icons/8color.png assets/menu/icons/8color_rot.png 8 8
	wf-lua tools/icon_rotate.lua assets/menu/icons/16mono.png assets/menu/icons/16mono_rot.png 16 16
	wf-lua tools/icon_rotate.lua assets/menu/icons/16color.png assets/menu/icons/16color_rot.png 16 16
	wf-lua tools/icon_rotate.lua assets/menu/bar_icons.png assets/menu/bar_icons_rot.png 8 8
	wf-lua tools/icon_rotate.lua assets/menu/bootstub_tiles.png assets/menu/bootstub_tiles_rot.png 8 8

# Include dependency files if they exist
# --------------------------------------

-include $(DEPS)
