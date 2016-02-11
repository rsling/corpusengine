# Process this file with autoconf to produce a configure script.
# Copyright (c) 2003-2016 Pavel Rychly, Milos Jakubicek

AC_COPYRIGHT([Copyright (c) 1999-2016, Pavel Rychly, Milos Jakubicek])
AC_INIT(finlib, 2.35.1, pary@fi.muni.cz)
AC_CONFIG_AUX_DIR(config)
AX_PREFIX_CONFIG_H(finlib/config.hh, FINLIB, finlib/config.hh)
AC_CONFIG_SRCDIR(finlib/fstream.hh)
AM_INIT_AUTOMAKE

AC_CONFIG_MACRO_DIR(config)
# Checks for programs.
AC_PROG_CXX
AC_PROG_LIBTOOL

# Checks for libraries.
AC_SEARCH_LIBS([strverscmp],[iberty strverscmp],[],[AC_MSG_ERROR([The strverscmp() function is not available. Most probably you are using a non-GNU system, in which case you should try to install the libiberty library (provided under GPL) or download and compile strverscmp sources from GNUlib (provided under GPL) and make sure configure finds them by setting the LIBS and LDFLAGS environment variables appropriately.])])

AM_CXXFLAGS="-fexceptions -fstack-protector --param=ssp-buffer-size=4"
AM_CPPFLAGS="-Wall -Wp,-D_FORTIFY_SOURCE=2 -Wno-deprecated"
AC_SUBST(AM_CXXFLAGS)
AC_SUBST(AM_CPPFLAGS)

# Checks for header files.
AC_HEADER_STDC
AC_CHECK_HEADERS([fcntl.h netinet/in.h unistd.h])

# Checks for typedefs, structures, and compiler characteristics.
AC_C_CONST
AC_C_INLINE
AC_TYPE_SIZE_T
AC_TYPE_OFF_T
AC_SYS_LARGEFILE

# Checks for library functions.
AC_FUNC_FSEEKO
AC_FUNC_MMAP
AC_FUNC_STAT
AC_CHECK_FUNCS([memmove setlocale strchr strdup strerror strpbrk])
AC_REPLACE_FUNCS([getopt])

case $host_os in
    *darwin* ) AC_DEFINE([DARWIN], [1], [MacOS/DARWIN system]) ;;
esac

# Regexp implementation selection (--with-icu, --with-pcre)
regexpimpl=regex
AC_ARG_WITH(icu,AS_HELP_STRING([--with-icu],[Use ICU regexps]),
[
   case "${withval}" in
       yes) 
	   AC_DEFINE(USE_ICU, 1, [Define to 1 if using ICU regexps])
	   AC_MSG_NOTICE([selecting ICU regexps])
	   regexlibs="-licuuc -licui18n"
	   regexpimpl=icu
	;;
       no)  ;;
       *) AC_MSG_ERROR(bad value ${withval} for --with-icu) ;;
   esac
])
AC_ARG_WITH(pcre,AS_HELP_STRING([--with-pcre],[Use PCRE regexps]),
[
   case "${withval}" in
       yes) 
	   AC_DEFINE(USE_PCRE, 1, [Define to 1 if using pcre regexps])
	   AC_MSG_NOTICE([selecting pcre regexps])
	   if test $regexpimpl = icu; then
	      AC_MSG_ERROR([cannot use both ICU and pcre regexps, select one])
	   fi
	   test $PCRE_VERSION || PCRE_VERSION=`pcre-config --version` || AC_MSG_ERROR([pcre-config not found, export PCRE_VERSION=<pcreversion>])
	   AX_COMPARE_VERSION([$PCRE_VERSION],[ge],[8.10],[AC_MSG_NOTICE([Found PCRE version $PCRE_VERSION])],[AC_MSG_ERROR([Need PCRE version >= 8.10])])
	   regexpimpl=pcre

	   # find pcre library
	   if test -f pcre/configure; then
	      AC_CONFIG_SUBDIRS([pcre])
	      AC_SUBST([PCRE_SUBDIRS],[pcre])
	      regexlibs='$(top_builddir)'/pcre/libpcre.la
	      CPPFLAGS="$CPPFLAGS -I\$(top_srcdir)/pcre"
	   else if test -f ../pcre/configure; then
	      regexlibs='$(top_builddir)'/../pcre/libpcre.la
	      CPPFLAGS="$CPPFLAGS -I\$(top_srcdir)/../pcre"
	   else
	      regexlibs=-lpcre
	   fi
	   fi
	   AC_MSG_NOTICE([PCRE from $regexlibs])
	;;
       no)  ;;
       *) AC_MSG_ERROR(bad value ${withval} for --with-pcre) ;;
   esac
])

if test $regexpimpl = regex; then
     AC_DEFINE(USE_REGEX, 1, [Define to 1 if using standard regexps])
     AC_MSG_NOTICE([selecting standard regexps])
     regexlibs=
fi
AC_SUBST(regexlibs)


AC_CONFIG_FILES(Makefile finlib/Makefile src/Makefile)
AC_OUTPUT
