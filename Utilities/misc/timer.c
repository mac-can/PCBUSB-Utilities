/*  -- $HeadURL: https://svn.uv-software.net/projects/uv-software/CAN/I386/DRV/trunk/API/misc/timer.c $ --
 *
 *  project   :  Industrial Communication.
 *
 *  purpose   :  A high-resolution Timer.
 *
 *  copyright :  (C) 2013,2019,2026 by UV Software, Berlin
 *
 *  compiler  :  Microsoft Visual C/C++ Compiler
 *               Apple LLVM Compiler (clang)
 *               GNU C/C++ Compiler (gcc)
 *
 *  export    :  (see header file)
 *
 *  includes  :  timer.h (<stdint.h>)
 *
 *  author(s) :  Uwe Vogt, UV Software
 *
 *  e-mail    :  uwe.vogt@uv-software.de
 *
 *
 *  -----------  description  -------------------------------------------
 */
/** @file        timer.c
 *
 *  @brief       A high-resolution Timer.
 *
 *  @author      $Author: eris $
 *
 *  @version     $Rev: 1631 $
 *
 *  @todo        replace `gettimeofday' by `clock_gettime' and `usleep' by `clock_nanosleep'
 *
 *  @addtogroup  timer
 *  @{
 */

/*static const char _id[] = "$Id: timer.c 1631 2026-12-18 17:34:25Z eris $";*/


/*  -----------  includes  ----------------------------------------------
 */

#include "timer.h"                      /* interface prototypes */

#include <stdio.h>                      /* standard I/O routines */
#include <errno.h>                      /* system wide error numbers */
#include <string.h>                     /* string manipulation functions */
#include <stdlib.h>                     /* commonly used library functions */
#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>                    /* master include file for Windows */
#else
#include <unistd.h>                     /* standard symbolic constants and types */
#include <sys/time.h>                   /* system time types */
#include <time.h>                       /* time types */
#endif

/*  -----------  defines  -----------------------------------------------
 */

#define POSIX_DEPRECATED  0  /* set to non-zero value to use 'gettimeofday' and 'usleep'*/


/*  -----------  types  -------------------------------------------------
 */


/*  -----------  prototypes  --------------------------------------------
 */


/*  -----------  variables  ---------------------------------------------
 */

static timer_obj_t gpt0 = 0;            /**< general purpose timer (GPT0) */


/*  -----------  functions  ---------------------------------------------
 */

timer_obj_t timer_new(uint32_t microseconds)
{
#if !defined(_WIN32) && !defined(_WIN64)
#if (POSIX_DEPRECATED != 0)
    struct timeval tv = {0, 0};
    (void)gettimeofday(&tv, NULL);

    uint64_t llUntilStop = ((uint64_t)tv.tv_sec * (uint64_t)1000000) + (uint64_t)tv.tv_usec \
                         + ((uint64_t)microseconds);
#else
    struct timespec ts = {0, 0};
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);

    uint64_t llUntilStop = ((uint64_t)ts.tv_sec * (uint64_t)1000000) + ((uint64_t)ts.tv_nsec / (uint64_t)1000) \
                         + ((uint64_t)microseconds);
#endif
#else
    LARGE_INTEGER largeFrequency;       // high-resolution timer frequency
    LARGE_INTEGER largeCounter;         // high-resolution performance counter

    LONGLONG llUntilStop = 0;           // counter value when to stop (time-out)

    // retrieve the frequency of the high-resolution performance counter
    if (!QueryPerformanceFrequency(&largeFrequency))
        return 0;
    // retrieve the current value of the high-resolution performance counter
    if (!QueryPerformanceCounter(&largeCounter))
        return 0;
    // calculate the counter value for the desired time-out
    llUntilStop = largeCounter.QuadPart + ((largeFrequency.QuadPart * (LONGLONG)microseconds)
                                                                    / (LONGLONG)1000000);
#endif
    return (uint64_t)llUntilStop;
}

int timer_restart(timer_obj_t *self, uint32_t microseconds)
{
#if !defined(_WIN32) && !defined(_WIN64)
#if (POSIX_DEPRECATED != 0)
    struct timeval tv = {0, 0};
    (void)gettimeofday(&tv, NULL);

    uint64_t llUntilStop = ((uint64_t)tv.tv_sec * (uint64_t)1000000) + (uint64_t)tv.tv_usec \
                         + ((uint64_t)microseconds);
#else
    struct timespec ts = {0, 0};
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);

    uint64_t llUntilStop = ((uint64_t)ts.tv_sec * (uint64_t)1000000) + ((uint64_t)ts.tv_nsec / (uint64_t)1000) \
                         + ((uint64_t)microseconds);
#endif
#else
    LARGE_INTEGER largeFrequency;       // high-resolution timer frequency
    LARGE_INTEGER largeCounter;         // high-resolution performance counter

    LONGLONG llUntilStop = 0;           // counter value when to stop (time-out)

    // retrieve the frequency of the high-resolution performance counter
    if(!QueryPerformanceFrequency(&largeFrequency))
        return 0;
    // retrieve the current value of the high-resolution performance counter
    if(!QueryPerformanceCounter(&largeCounter))
        return 0;
    // calculate the counter value for the desired time-out
    llUntilStop = largeCounter.QuadPart + ((largeFrequency.QuadPart * (LONGLONG)microseconds)
                                                                    / (LONGLONG)1000000);
#endif
    // update the timer instance or the general purpose timer (NULL)
    if (self)
        *self = (uint64_t)llUntilStop;
    else
         gpt0 = (uint64_t)llUntilStop;
    return 1;
}

int timer_timeout(timer_obj_t *self)
{
#if !defined(_WIN32) && !defined(_WIN64)
#if (POSIX_DEPRECATED != 0)
    struct timeval tv = {0, 0};
    (void)gettimeofday(&tv, NULL);
    uint64_t llUntilStop = self ? (uint64_t)*self : (uint64_t)gpt0;
    uint64_t llNow = ((uint32_t)tv.tv_sec * (uint64_t)1000000) + (uint64_t)tv.tv_usec;
#else
    struct timespec ts = {0, 0};
    (void)clock_gettime(CLOCK_MONOTONIC, &ts);
    uint64_t llUntilStop = self ? (uint64_t)*self : (uint64_t)gpt0;
    uint64_t llNow = ((uint32_t)ts.tv_sec * (uint64_t)1000000) + ((uint64_t)ts.tv_nsec / (uint64_t)1000);
#endif
    if(llNow < llUntilStop)
        return 0;
    else
        return 1;
#else
    LARGE_INTEGER largeFrequency;       // high-resolution timer frequency
    LARGE_INTEGER largeCounter;         // high-resolution performance counter

    LONGLONG llUntilStop = self ? (LONGLONG)*self : (LONGLONG)gpt0;

    // retrieve the frequency of the high-resolution performance counter
    if (!QueryPerformanceFrequency(&largeFrequency))
        return 0;
    // retrieve the current value of the high-resolution performance counter
    if (!QueryPerformanceCounter(&largeCounter))
        return 0;
    // a time-out occurred, if the counter overruns the time-out value
    if (largeCounter.QuadPart < llUntilStop)
        return 0;
    else
        return 1;
#endif
}

int timer_delay(uint32_t microseconds)
{
#if !defined(_WIN32) && !defined(_WIN64)
#if (POSIX_DEPRECATED != 0)
    return (usleep((useconds_t)microseconds) != 0) ? 0 : 1;
#else
    struct timespec ts = {0, 0};
    ts.tv_sec = (time_t)(microseconds / 1000000);
    ts.tv_nsec = (long)((microseconds % 1000000) * 1000);

    return (nanosleep(&ts, NULL) == 0) ? 1 : 0;
#endif
#else
# ifndef TIMER_WAITABLE_TIMER
    timer_obj_t local = timer_new(microseconds);

    while (!timer_timeout(&local)) {
        Sleep(0);
    }
    return 1;
# else
    HANDLE timer;
    LARGE_INTEGER ft;

    ft.QuadPart = -(10 * (LONGLONG)microseconds); // Convert to 100 nanosecond interval, negative value indicates relative time

    if (microseconds >= 100) {  // FIXME: Who made this decision?
        if ((timer = CreateWaitableTimer(NULL, TRUE, NULL)) != NULL) {
            SetWaitableTimer(timer, &ft, 0, NULL, NULL, 0);
            WaitForSingleObject(timer, INFINITE);
            CloseHandle(timer);
        }
    }
    else {
        // According to MSDN's documentation for Sleep:
        // | A value of zero causes the thread to relinquish the remainder of its time slice to any other
        // | thread that is ready to run.If there are no other threads ready to run, the function returns
        // | immediately, and the thread continues execution.
        Sleep(0);
    }
    return 1;
# endif
#endif
}

/*  -----------  local functions  ---------------------------------------
 */


/** @}
 */
/*  ----------------------------------------------------------------------
 *  Uwe Vogt,  UV Software,  Chausseestrasse 33 A,  10115 Berlin,  Germany
 *  Tel.: +49-30-46799872,  Fax: +49-30-46799873,  Mobile: +49-170-3801903
 *  E-Mail: uwe.vogt@uv-software.de,  Homepage: http://www.uv-software.de/
 */
