###########################################################################
#   Project: bufr2synop                                                   #
#                                                                         #
#   Copyright (C) 2016-2026 by Guillermo Ballester Valor                  #
#   gbvalor@ogimet.com                                                    #
#                                                                         #
#   GNU General Public License v2 or above                                #
###########################################################################
#
#  configure.ac for bufr2synop project
#

AC_INIT([bufr2synop],[0.47.0])
AC_CONFIG_SRCDIR([src/apps/bufrtotac.c])

# ABI version of the libraries, the N of libbufrdeco.so.N: the same as LIB_SOVERSION of
# CMakeLists.txt, where the rule to raise it is explained. Used with -version-info N:0:0 in
# src/*/Makefile.am
AC_SUBST([LIB_SOVERSION], [2])
AM_INIT_AUTOMAKE

AC_CONFIG_HEADERS(config.h)

AC_LANG([C])
AC_PROG_CC([gcc icc])
LT_INIT
AC_CONFIG_MACRO_DIR([m4])


# Checks for libraries.
# 
# AC_CHECK_LIB([bufr], [bufrread], , [AC_MSG_ERROR("You must install ECMWF bufrdc library")])

dnl
dnl This block finds the compiler 
dnl Default values for CFLAGS
dnl 
{ 
case "${CC}" in
        gcc*)
                CFLAGS="$CFLAGS -O2 -Wall -Wextra -W -g -Wno-stringop-truncation"
                ;;
        icc)
                CFLAGS="$CFLAGS -O2 -xHost -fstack-protector -Wall -g"
                ;;
esac
}

# The libraries export only the functions marked with BUFRDECO_API or BUFR2TAC_API in their
# public headers: the rest are compiled with hidden visibility (src/*/Makefile.am)
VISIBILITY_CFLAGS=
AC_MSG_CHECKING([whether $CC accepts -fvisibility=hidden])
save_CFLAGS="$CFLAGS"
# test the flag alone: CFLAGS may hold -Wno-stringop-truncation, which clang does not know, and
# -Werror would turn that warning into a false "no"
CFLAGS="-fvisibility=hidden -Werror"
AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[__attribute__((visibility("default"))) int f(void);]], [[]])],
  [VISIBILITY_CFLAGS="-fvisibility=hidden"; AC_MSG_RESULT([yes])],
  [AC_MSG_RESULT([no])])
CFLAGS="$save_CFLAGS"
AC_SUBST([VISIBILITY_CFLAGS])

AC_CONFIG_FILES([Makefile src/Makefile src/apps/Makefile src/bufrdeco/Makefile src/bufrdeco/bufrdeco.pc src/libraries/Makefile src/libraries/bufr2tac.pc src/scripts/Makefile examples/Makefile share/Makefile])
AC_OUTPUT 
