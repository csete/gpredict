desktop_in_files = gpredict.desktop.in
desktopdir = $(datadir)/applications
desktop_DATA = $(desktop_in_files:.desktop.in=.desktop)

# Merge translations from po/ into the desktop file. The application name
# is not translated, so only the descriptive keys are looked up.
gpredict.desktop: gpredict.desktop.in $(top_srcdir)/po/LINGUAS
	$(AM_V_GEN)$(MSGFMT) --desktop --keyword= --keyword=GenericName \
		--keyword=Comment --keyword=Keywords \
		--template=$(srcdir)/gpredict.desktop.in -d $(top_srcdir)/po -o $@

EXTRA_DIST = $(desktop_in_files) $(desktop_DATA)

DISTCLEANFILES = gpredict.desktop

UPDATE_DESKTOP = \
	if which update-desktop-database>/dev/null 2>&1 ; then \
		update-desktop-database; \
	fi

install-data-hook:
if UPDATE_CACHES
	$(UPDATE_DESKTOP)
else
	@true
endif

uninstall-hook:
if UPDATE_CACHES
	$(UPDATE_DESKTOP)
else
	@true
endif
