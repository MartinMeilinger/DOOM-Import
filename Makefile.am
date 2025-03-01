## Process this file with automake to produce Makefile.in

AM_CPPFLAGS = -I$(top_srcdir)
SUBDIRS = src wad_files
EXTRA_DIST = README.md

all-local: doom_import

doom_import:
	$(LN_S) -f src/doom_import doom_import

.PHONY: doom_import

clean-local: clean-out-folder
	rm -f ./doom_import

clean-out-folder:
	rm -fr out/*
