# Configuration variables governing the build of gpredict for win32

# pkgconfig path, assumes gtk+-3.10.4 win32 packages
# unpacked and paths adjusted (pkg-config files) at the same folder level
# as gpredict. Downloads used:
# 
# http://win32builder.gnome.org/gtk+-bundle_3.10.4-20131202_win32.zip
# NB: I had to create new .pc files for both gtk+-3.0.pc and gdk.pc
# (thanks GNOME for missing crucial bits out of builds). My versions
# are in this folder, and will need unpack paths inserting.

# Change the path below to select the appropriate install path and compiler 
# for 32 and 64 bit cross-compiles.  Note that if you have expicitly changed
# the PATH environment variable, you may need to make additional changes.
#
# Windows hosts (MSYS2 UCRT64 shell) will require a configuration like this:
# MINGW_ROOT=/ucrt64
# The older MSVCRT-based MSYS2 environments (/mingw32 and /mingw64) are
# deprecated and no longer provide GTK 3.
#
# Linux or other hosts require a path that is dependent upon the installation.
# MINGW_ROOT=../../../msys64/ucrt64
# The compiler must then target the UCRT as well.
#
MINGW_ROOT=/ucrt64

PKG_CONFIG_PATH = "$(abspath $(MINGW_ROOT)/lib/pkgconfig)"

# binary dependencies to be deployed with gpredict.exe
# librsvg-2-2.dll and libxml2-16.dll are needed for pixbufloader_svg.dll
# gspawn-win64-helper.exe and gspawn-win64-helper-console.exe are required for hyperlinks to launch
BINDEPS = \
	$(wildcard $(MINGW_ROOT)/bin/*.dll) \
	$(MINGW_ROOT)/lib/gdk-pixbuf-2.0/2.10.0/loaders/pixbufloader_svg.dll \
	$(MINGW_ROOT)/lib/gdk-pixbuf-2.0/2.10.0/loaders/libpixbufloader-png.dll \
	$(MINGW_ROOT)/lib/gdk-pixbuf-2.0/2.10.0/loaders/libpixbufloader-jpeg.dll \
	$(MINGW_ROOT)/bin/librsvg-2-2.dll \
	$(MINGW_ROOT)/bin/libxml2-16.dll \
	$(MINGW_ROOT)/bin/gspawn-win64-helper.exe \
	$(MINGW_ROOT)/bin/gspawn-win64-helper-console.exe

# where to put the loaders.cache file
LOADERS = lib/gdk-pixbuf-2.0/2.10.0

# other miscellaneous folders to deploy with the binary
GTKETC  = $(MINGW_ROOT)/etc
SCHEMAS = $(MINGW_ROOT)/share/glib-2.0/schemas
ADWAITA = $(MINGW_ROOT)/share/icons/Adwaita

# Autoversioning from nearest git tag, assumes v<x>.<y> tag format.

GITVER := $(shell git describe)
GITSEP := $(subst -, ,$(GITVER))
GITTAG := $(word 1,$(GITSEP))
GITBLD := $(word 2,$(GITSEP))
GITCOM := $(word 3,$(GITSEP))
GITMAJ := $(subst v,,$(word 1,$(subst ., ,$(GITTAG))))
GITMIN := $(word 2,$(subst ., ,$(GITTAG)))
