/*
 * file chat.c - manage chat data for both client and server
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

#include "common.h"

static size_t count = 0;

/*
 * clear all stored lines
 */
void
Chat_Clear() {
  count = 0;
} /* Chat_Clear*/

/*
 * store another line
 */
void
Chat_Push(const char *line)
{
  count ++;
} /* Chat_Push */

/*
 * remove and return first line
 */
const char *
Chat_Pop() {
  if (count == 0) {
    return(NULL);
  } else {
    count --;
    return "x";
  }
} /* Chat_Pop */

/*
 * end of file com.c
 */
