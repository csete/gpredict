ACLOCAL_AMFLAGS = -I m4
SUBDIRS = src doc icons pixmaps data po

BUILT_SOURCES = $(top_builddir)/.version
MOSTLYCLEANFILES = $(top_builddir)/.version
$(top_builddir)/.version:
	echo $(VERSION) > $@-t && mv $@-t $@
dist-hook:
	echo $(VERSION) > $(distdir)/.tarball-version

pkgdata_DATA = AUTHORS NEWS README COPYING

EXTRA_DIST = \
	autogen.sh                       \
	git-version-gen                  \
	packaging/debian/control         \
	packaging/debian/copyright       \
	packaging/debian/gpredict.docs   \
	packaging/debian/gpredict.lintian-overrides \
	packaging/debian/README.source   \
	packaging/debian/rules           \
	packaging/debian/source/format   \
	packaging/snap/snapcraft.yaml    \
	packaging/win32/build-config.h   \
	packaging/win32/config.mk        \
	packaging/win32/gpredict.rc      \
	packaging/win32/Makefile         \
	packaging/win32/README           \
	packaging/win32/resource.h       \
	packaging/win32/win32-fetch.c    \
	packaging/win32/win32-fetch.h    \
	packaging/win32/icons/gpredict-icon.ico
