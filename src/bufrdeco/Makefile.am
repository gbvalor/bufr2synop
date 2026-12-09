###########################################################################
#   Project: bufr2synop                                                   #
#                                                                         #
#   Copyright (C) 2016-2022 by Guillermo Ballester Valor                  #
#   gbvalor@ogimet.com                                                    #
#                                                                         #
#   GNU General Public License v2 or above                                #
###########################################################################
#
#  Makefile.am for bufr2synop/src/bufrdeco
#

METASOURCES = AUTO

# set the include path found by configure
AM_CPPFLAGS= $(all_includes)

include_HEADERS = bufrdeco.h
# not installed: declarations shared only by the sources of the library
noinst_HEADERS = bufrdeco_internal.h

lib_LTLIBRARIES = libbufrdeco.la

libbufrdeco_la_SOURCES = bufrdeco.h bufrdeco.c bufrdeco_read.c bufrdeco_tableB.c bufrdeco_tableC.c \
	bufrdeco_utils.c bufrdeco_tree.c bufrdeco_data.c bufrdeco_compressed.c bufrdeco_f2.c \
	bufrdeco_print.c bufrdeco_memory.c bufrdeco_csv.c bufrdeco_tableD.c bufrdeco_wmo.c bufrdeco_print_html.c \
	bufrdeco_json.c bufrdeco_offsets.c
 
libbufrdeco_la_LIBADD = -lm
libbufrdeco_la_LDFLAGS = -version-info $(LIB_SOVERSION):0:0

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = bufrdeco.pc

AM_CFLAGS = -W -Wall $(VISIBILITY_CFLAGS)

EXTRA_DIST = CMakeLists.txt bufrdeco.pc.in
