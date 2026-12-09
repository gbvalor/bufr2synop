###########################################################################
#   Project: bufr2synop                                                   #
#                                                                         #
#   Copyright (C) 2016-2022 by Guillermo Ballester Valor                  #
#   gbvalor@ogimet.com                                                    #
#                                                                         #
#   GNU General Public License v2 or above                                #
###########################################################################
#
#  Makefile.am for bufr2synop/src/libraries
#

METASOURCES = AUTO

# set the include path found by configure
AM_CPPFLAGS= $(all_includes)  -I$(top_srcdir)/src/bufrdeco

include_HEADERS = bufr2tac.h metbuoy.h metsynop.h mettemp.h metpilot.h metclimat.h metcommon.h
# not installed: declarations shared only by the sources of the library
noinst_HEADERS = bufr2tac_internal.h

lib_LTLIBRARIES = libbufr2tac.la

libbufr2tac_la_SOURCES = bufr2tac.h bufr2tac.c bufr2tac_buoy.c bufr2tac_csv.c bufr2tac_env.c \
	bufr2tac_io.c bufr2tac_json.c bufr2tac_mrproper.c bufr2tac_print.c bufr2tac_sqparse.c \
	bufr2tac_tablec.c bufr2tac_synop.c bufr2tac_temp.c bufr2tac_pilot.c bufr2tac_utils.c bufr2tac_x01.c \
	bufr2tac_x02.c bufr2tac_x04.c bufr2tac_x05.c bufr2tac_x06.c bufr2tac_x07.c \
	bufr2tac_x08.c bufr2tac_x10.c bufr2tac_x11.c bufr2tac_x12.c bufr2tac_x13.c \
	bufr2tac_x14.c bufr2tac_x20.c bufr2tac_x22.c bufr2tac_x31.c bufr2tac_x33.c \
	bufr2tac_xml.c bufr2tac_climat.c bufr2tac_print_temp.c bufr2tac_print_pilot.c bufr2tac_print_buoy.c \
	bufr2tac_print_climat.c bufr2tac_print_synop.c bufr2tac_error.c
libbufr2tac_la_LIBADD = $(top_builddir)/src/bufrdeco/libbufrdeco.la -lm
libbufr2tac_la_LDFLAGS = -version-info $(LIB_SOVERSION):0:0

pkgconfigdir = $(libdir)/pkgconfig
pkgconfig_DATA = bufr2tac.pc
AM_CFLAGS = -W -Wall $(VISIBILITY_CFLAGS)

EXTRA_DIST = CMakeLists.txt bufr2tac.pc.in
