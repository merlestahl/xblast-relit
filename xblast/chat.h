/*
 * file chat.h - managing chat data for both client and server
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
#ifndef XBLAST_CHAT_H
#define XBLAST_CHAT_H

#define CHAT_LINE_SIZE 40

#include "common.h"
#include "xblast.h"

/*
 * type declarations
 */
typedef struct _xb_chat XBChat;

typedef enum {
  XBCM_Public,
  XBCM_Team,
  XBCM_Private,
  XBCM_System,
} XBChatMode;

typedef enum {
  XBCS_Created,
  XBCS_Set,
  XBCS_Input,
  XBCS_Inactive,
  XBCS_Sent,
  XBCS_Received,
} XBChatStatus;

/*
 * global prototypes
 */

/* init */
extern void Chat_Clear();

/* create */
extern XBChat * Chat_Create();

/* modify */
extern void Chat_Set(XBChat *chat, unsigned char fh, unsigned char fp, unsigned char th, unsigned char tp, unsigned char how, const char *txt);

/* get */
extern void Chat_Receive(XBChat *);
extern XBChat * Chat_Pop();

/* packing/unpacking */
size_t Chat_PackData (XBChat *chat, char **data, unsigned *iob);
XBChat * Chat_UnpackData (const char* data, size_t len, unsigned iob);

/* chat input */
void Chat_Activate(unsigned int local);
void Chat_StartInput(unsigned int local);
void Chat_SendInput(unsigned int local);
void Chat_CancelInput(unsigned  int local);
void Chat_Backspace();
XBBool Chat_AddAscii(char ascii);
void Chat_NextTarget(unsigned int local);

#endif
/*
 * end of file chat.h
 */
