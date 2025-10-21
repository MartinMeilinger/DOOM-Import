## Process this file with automake to produce Makefile.in
bin_PROGRAMS = doom_import

AM_CPPFLAGS = -I$(top_srcdir)

doom_import_SOURCES = main.cpp extractor.cpp dataio.cpp debug_functions.cpp structuring.cpp geometry.cpp polygon_triangulation.cpp textures.cpp
doom_import_LDADD = $(PNG_LIBS)
noinst_HEADERS = cmdline.h extractor.h dataio.h debug_functions.h structuring.h geometry.h polygon_triangulation.h textures.h
