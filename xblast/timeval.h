/*
 * timeval.h    1.0 01/12/19
 *
 * Defines gettimeofday, timeval, etc. for Win32
 *
 * By Wu Yongwei
 *
 */

#ifndef _TIMEVAL_H
#define _TIMEVAL_H

#ifndef _WINSOCKAPI_
#ifndef _WINSOCK2API_

/* mingw32 libs (-mno-cygwin) */
#if defined(__MINGW32__) || defined(WMS)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <time.h>

/* gcc test */
#ifndef __GNUC__
#define EPOCHFILETIME (116444736000000000i64)
#else
#define EPOCHFILETIME (116444736000000000LL)
#endif

/* mingw has timeval already defined */
#ifndef _TIMEVAL_DEFINED
struct timeval {
    long tv_sec;        /* seconds */
    long tv_usec;  /* microseconds */
};
#endif

struct timezone {
    int tz_minuteswest; /* minutes W of Greenwich */
    int tz_dsttime;     /* type of dst correction */
};

extern __inline int gettimeofday(struct timeval *tv, struct timezone *tz);

#else  /* __MINGW32__ */

#include <sys/time.h>

#endif /* _WIN32 */

#endif // winsock2

#endif // winsock

#endif /* _TIMEVAL_H */
