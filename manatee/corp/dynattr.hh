//  $Id: dynattr.hh,v 2.0.1.1 2004-03-17 00:07:59 pary Exp $
//  Copyright (c) 2000-2001  Pavel Rychly

#ifndef DYNATTR_HH
#define DYNATTR_HH

#include "dynfun.hh"
#include "posattr.hh"

PosAttr *createDynAttr (const std::string &type, const std::string &apath, 
			const std::string &n,
			DynFun *fun, PosAttr *from, const std::string &locale, 
			bool trasquery=false);

#endif
