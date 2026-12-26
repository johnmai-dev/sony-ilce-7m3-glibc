/* Relative condition wait for the Sony ARM EABI.
   SPDX-License-Identifier: LGPL-2.1-or-later */

#include <errno.h>
#include <pthreadP.h>
#include <time.h>

int __pthread_cond_timedwait_reltime_np64 (pthread_cond_t *, pthread_mutex_t *,
                                           const struct __timespec64 *);

int
__pthread_cond_timedwait_reltime_np64 (pthread_cond_t *cond,
                                       pthread_mutex_t *mutex,
                                       const struct __timespec64 *interval)
{
  if (interval->tv_sec < 0 || !valid_nanoseconds (interval->tv_nsec))
    return EINVAL;

  /* Compute one deadline so that wakeups cannot restart the interval.
     Delegate cancellation, mutex reacquisition and signaling to NPTL.  */
  struct __timespec64 deadline;
  if (__clock_gettime64 (CLOCK_MONOTONIC, &deadline) != 0)
    return errno;
  deadline.tv_nsec += interval->tv_nsec;
  if (deadline.tv_nsec >= 1000000000)
    {
      deadline.tv_nsec -= 1000000000;
      ++deadline.tv_sec;
    }
  if (__builtin_add_overflow (deadline.tv_sec, interval->tv_sec,
                              &deadline.tv_sec))
    return EOVERFLOW;
  return __pthread_cond_clockwait64 (cond, mutex, CLOCK_MONOTONIC, &deadline);
}

int
pthread_cond_timedwait_reltime_np (pthread_cond_t *cond, pthread_mutex_t *mutex,
                                   const struct timespec *interval)
{
  struct __timespec64 ts = valid_timespec_to_timespec64 (*interval);
  return __pthread_cond_timedwait_reltime_np64 (cond, mutex, &ts);
}
