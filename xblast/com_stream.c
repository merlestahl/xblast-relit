/*
 * file com_stream.c - base struct und functions for stream connections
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

#include "xblast.h"

/* stream whose telegrams are handled right now, NULL if it has been removed */
static XBCommStream *streamHandled = NULL;

/*
 * try to read telegrams from server
 */
static XBCommResult
ReadStream (XBComm * comm)
{
	XBTeleResult result;
	XBTelegram *tele;
	XBCommResult cResult;
	XBCommStream *stream = (XBCommStream *) comm;
	assert (NULL != stream);
	/* read data into queue */
	result = Net_Receive (stream->rcvQueue, stream->comm.socket);
	if (stream->prepFinish) {
		/* reading while waiting for eof */
		switch (result) {
		case XBT_R_EndOfFile:
			Dbg_Stream ("expected end of file on fd=%u\n", Socket_Fd (stream->comm.socket));
			break;
		case XBT_R_IOError:
			Dbg_Stream ("read error on fd=%u while waiting for eof\n", Socket_Fd (stream->comm.socket));
			break;
		default:
			Dbg_Stream ("successful read on fd=%u while waiting for eof\n", Socket_Fd (stream->comm.socket));
			break;
		}
		/* only stream remains to be removed, sends close to parent layer */
		Stream_CommFinish (stream);
		return XCR_OK;
	}
	else {
		/* active mode */
		switch (result) {
		case XBT_R_EndOfFile:
			Dbg_Stream ("unexpected end of file on fd=%u\n", Socket_Fd (stream->comm.socket));
			/* eof event to parent layer */
			(void)(*stream->eventFunc) (stream, XBST_EOF);
			return XCR_Finished;
		case XBT_R_IOError:
			Dbg_Stream ("read error on fd=%u\n", Socket_Fd (stream->comm.socket));
			/* state change to parent layer */
			assert (stream->eventFunc != NULL);
			(void)(*stream->eventFunc) (stream, XBST_IOREAD);
			return XCR_Error;
		case XBT_R_TeleError:
			Dbg_Stream ("invalid telegram on fd=%u\n", Socket_Fd (stream->comm.socket));
			assert (stream->eventFunc != NULL);
			(void)(*stream->eventFunc) (stream, XBST_IOREAD);
			return XCR_Error;
		default:
			Dbg_Stream ("successful read on fd=%u\n", Socket_Fd (stream->comm.socket));
		}
	}
	/* data in rcv queue, handle as much as possible */
	assert (stream->handleFunc != NULL);
	streamHandled = stream;
	while (NULL != (tele = Net_ReceiveTelegram (stream->rcvQueue))) {
		/* handle a single message */
		cResult = (*stream->handleFunc) (stream, tele);
		/* message not needed anymore */
		Net_DeleteTelegram (tele);
		/* the message may have closed the connection and removed the stream */
		if (streamHandled != stream) {
			return XCR_OK;
		}
		/* nothing more is expected from a host that is being disconnected */
		if (stream->prepFinish) {
			return XCR_OK;
		}
		/* return if handling fails, otherwise continue */
		if (cResult != XCR_OK) {
			Dbg_Stream ("parse error on fd=%u, shutting down\n", Socket_Fd (stream->comm.socket));
			return cResult;
		}
	}
	return XCR_OK;
}								/* ReadStream */

/*
 * XBComm write handler for XBCommStream
 */
static XBCommResult
WriteStream (XBComm * comm)
{
	XBTeleResult result;
	XBCommStream *stream = (XBCommStream *) comm;
	assert (NULL != stream);
	/* send top element of send queue */
	result = Net_Send (stream->sndQueue, stream->comm.socket);
	switch (result) {
	case XBT_R_Complete:		/* queue has been emptied */
		Dbg_Stream ("sent all telegrams on fd=%u\n", Socket_Fd (stream->comm.socket));
		/* no more writing needed */
		Socket_UnregisterWrite (CommSocket (&stream->comm));
		/* state change to parent layer */
		assert (stream->eventFunc != NULL);
		(void)(*stream->eventFunc) (stream, XBST_WAIT);
		/* shutdown for empty queue, if asked for */
		if (stream->prepFinish) {
			Socket_ShutdownWrite (CommSocket (&stream->comm));
			Dbg_Stream ("socket shutdown for writing\n");
		}
		return XCR_OK;
	case XBT_R_IOError:		/* error while sending telegram */
		Dbg_Stream ("i/o-error write to fd=%u, shutting down\n", Socket_Fd (stream->comm.socket));
		if (stream->prepFinish) {
			/* already disconnected, the place may belong to somebody else by now */
			Stream_CommFinish (stream);
			return XCR_OK;
		}
		/* state change to parent layer */
		assert (stream->eventFunc != NULL);
		(void)(*stream->eventFunc) (stream, XBST_IOWRITE);
		/* return error, deletes XBComm */
		return XCR_Error;
	default:					/* anything else */
		Dbg_Stream ("partial send on fd=%u\n", Socket_Fd (stream->comm.socket));
		/* state to parent layer */
		assert (stream->eventFunc != NULL);
		(void)(*stream->eventFunc) (stream, XBST_BUSY);
		return XCR_OK;
	}
}								/* WriteStream */

/*
 * add a XBCommStream
 */
void
Stream_CommInit (XBCommStream * stream, XBCommType commType, XBSocket * pSocket,
				 StreamHandleFunc handleFunc, StreamEventFunc eventFunc, XBCommFunc deleteFunc)
{
	assert (stream != NULL);
	/* add the underlying XBComm to internal list */
	CommInit (&stream->comm, commType, pSocket, ReadStream, WriteStream, deleteFunc);
	/* set stream specific handlers */
	stream->handleFunc = handleFunc;
	stream->eventFunc = eventFunc;
	/* flag: shutdown when send queue empty */
	stream->prepFinish = XBFalse;
	/* create queues */
	stream->sndQueue = Net_CreateSndQueue ();
	stream->rcvQueue = Net_CreateRcvQueue ();
	assert (NULL != stream->sndQueue);
	assert (NULL != stream->rcvQueue);
}								/* Stream_CommInit */

/*
 * remove a XBCommStream
 * does not free allocated XBComm memory!!
 */
void
Stream_CommFinish (XBCommStream * stream)
{
	if (streamHandled == stream) {
		streamHandled = NULL;
	}
	/* debug output before socket is freed */
	Dbg_Stream ("removing stream on fd=%u\n", Socket_Fd (stream->comm.socket));
	/* remove XBComm from internal list, socket is freed */
	CommFinish (&stream->comm);
	/* free up queues */
	Net_DeleteSndQueue (stream->sndQueue);
	Net_DeleteRcvQueue (stream->rcvQueue);
	/* close event to parent layer */
	assert (stream->eventFunc != NULL);
	(void)(*stream->eventFunc) (stream, XBST_CLOSE);
}								/* Stream_CommFinish */

/*
 * end of file com_stream.c
 */
