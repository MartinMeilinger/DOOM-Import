## Process this file with automake to produce Makefile.in
bin_PROGRAMS = doom_import

AM_CXXFLAGS = -I$(top_srcdir)
AM_CXXFLAGS += -pedantic
AM_CXXFLAGS += -Wall
AM_CXXFLAGS += -Wextra
AM_CXXFLAGS += -std=c++17

doom_import_SOURCES = main.cpp extractor.cpp dataio.cpp debug_functions.cpp structuring.cpp geometry.cpp polygon_triangulation.cpp textures.cpp textured_geometry.cpp
doom_import_LDADD = $(PNG_LIBS)
noinst_HEADERS = cmdline.h extractor.h dataio.h debug_functions.h structuring.h geometry.h polygon_triangulation.h textures.h textured_geometry.h
