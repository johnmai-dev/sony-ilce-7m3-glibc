/* Smoke test for the Sony ARM relative condition wait.
   SPDX-License-Identifier: LGPL-2.1-or-later */
#include <assert.h>
#include <errno.h>
#include <gnu/libc-version.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
static int ready;

static void *
notify (void *unused)
{
  (void) unused;
  assert (pthread_mutex_lock (&mutex) == 0);
  ready = 1;
  assert (pthread_cond_signal (&cond) == 0);
  assert (pthread_mutex_unlock (&mutex) == 0);
  return NULL;
}

static int
wait_for (time_t sec, long nsec)
{
  struct timespec interval = { .tv_sec = sec, .tv_nsec = nsec };
  return pthread_cond_timedwait_reltime_np (&cond, &mutex, &interval);
}

int
main (void)
{
  assert (strcmp (gnu_get_libc_version (), "2.44") == 0);
  assert (pthread_mutex_lock (&mutex) == 0);
  assert (wait_for (0, -1) == EINVAL);
  assert (wait_for (0, 1000000000) == EINVAL);
  assert (wait_for (-1, 0) == EINVAL);
  if (sizeof (time_t) == 8)
    assert (wait_for ((time_t) INT64_MAX, 0) == EOVERFLOW);
  assert (wait_for (0, 0) == ETIMEDOUT);

  struct timespec start, end;
  assert (clock_gettime (CLOCK_MONOTONIC, &start) == 0);
  assert (wait_for (0, 20000000) == ETIMEDOUT);
  assert (clock_gettime (CLOCK_MONOTONIC, &end) == 0);
  assert ((end.tv_sec - start.tv_sec) * 1000000000LL
          + end.tv_nsec - start.tv_nsec >= 20000000);

  pthread_t thread;
  assert (pthread_create (&thread, NULL, notify, NULL) == 0);
  while (!ready)
    assert (wait_for (5, 0) == 0);
  assert (pthread_mutex_unlock (&mutex) == 0);
  assert (pthread_join (thread, NULL) == 0);
  printf ("glibc %s, time_t %zu bits: PASS\n",
          gnu_get_libc_version (), sizeof (time_t) * 8);
  return 0;
}
