/*
 * file version.c - tools for version data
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
 * 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "version.h"
#include "atom.h"

/*
 * return local version data as XBVersion
 */
void
Version_GetLocal(XBVersion *ver) {
  assert(NULL != ver);
  ver->major = VERSION_MAJOR;
  ver->minor = VERSION_MINOR;
  ver->patch = VERSION_PATCH;
} /* GetLocalVersion */

/*
 * return temporary version string
 */
char *
Version_ToString(XBVersion ver) {
  static char tmp[20];
  sprintf(tmp,"%i.%i.%i",ver.major,ver.minor,ver.patch);
  return tmp;
} /* VersionToString */

/*
 * clear a version string
 */
void
Version_Clear(XBVersion *ver)
{
  assert (NULL != ver);
  ver->major = 0;
  ver->minor = 0;
  ver->patch = 0;
} /* Version_Clear */

/*
 * clear a version string
 */
XBBool
Version_isDefined(XBVersion *ver)
{
  assert (NULL != ver);
  return ( ver->major != 0 || ver->minor!=0 || ver->patch!=0);
} /* Version_Clear */

/*
 * end of file com.c
 */
