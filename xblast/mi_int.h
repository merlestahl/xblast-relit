/*
 * file mi_int.h - Mmenu item for editing integers
 *
 * $Id$
 *
 * Program XBLAST 
 * (C) by Oliver Vogel (e-mail: m.vogel@ndh.net)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published
 * by the Free Software Foundation; either version 2; or (at your option)
 * any later version
 *
 * This program is distributed in the hope that it will be entertaining,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of 
 * MERCHANTABILTY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
 * Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.
 * 675 Mass Ave, Cambridge, MA 02139, USA.
 */
#ifndef _MI_INT_H
#define _MI_INT_H

#include "mi_base.h"
/*
 * type definitions
 */

/*
 * global prototypes
 */
extern XBMenuItem *MenuCreateInteger (int x, int y, int w_text, const char *text, int w, int *pValue, int min, int max);
extern void MenuDeleteInteger (XBMenuItem *);

#endif
/*
 * end of file mi_int.h
 */
