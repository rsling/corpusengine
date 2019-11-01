# Process this file with autoconf to produce a configure script.
# Copyright (c) 2003-2018  Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Vit Baisa

AC_COPYRIGHT([Copyright (c) 2003-2018, Pavel Rychly, Vojtech Kovar, Milos Jakubicek, Vit Baisa])
AC_INIT(bonito, open-3.116.13, pary@fi.muni.cz)
AC_SUBST(MANATEE_MINVERSION, 2.159.5)
AC_CONFIG_AUX_DIR(config)
AC_CONFIG_SRCDIR(conclib.py)
AM_INIT_AUTOMAKE


# Checks for programs.
AM_PATH_PYTHON(2.4)
AC_PATH_PROG(cheetah, cheetah, "", $PATH:.)

# Checks for libraries.

# MANATEE_REGISTRY environment variable
AC_ARG_VAR(MANATEE_REGISTRY, [default MANATEE_REGISTRY path])
AM_CONDITIONAL(MANATEE_REGISTRY_STR, test -n "$MANATEE_REGISTRY")



AC_CONFIG_FILES(Makefile version.py)
AC_OUTPUT
