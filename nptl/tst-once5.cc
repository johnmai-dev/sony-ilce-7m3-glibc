/* Copyright (C) 2015-2016 Free Software Foundation, Inc.
   This file is part of the GNU C Library.

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 2.1 of the License, or (at your option) any later version.

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; if not, see
   <http://www.gnu.org/licenses/>.  */

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>


static pthread_once_t once = PTHREAD_ONCE_INIT;

// Exception type thrown from the pthread_once init routine.
struct OnceException { };

// Count actual invocations, including those that throw.
static int calls;

static void
init_routine (void)
{
  if (++calls <= 2)
    throw OnceException ();
}

// Verify that an exception thrown from the pthread_once init routine
// is propagated to the pthread_once caller and that the function can
// be subsequently invoked to attempt the initialization again.
static int
do_test (void)
{
  // The first two calls throw.  The third succeeds and the fourth
  // must not run the initializer again.
  for (int i = 1; i <= 4; ++i)
    {
      try
        {
          int rc = pthread_once (&once, init_routine);
          if (rc)
            {
              fprintf (stderr, "pthread_once failed: %i (%s)\n",
                       rc, strerror (rc));
              return 1;
            }
          if (i <= 2 || calls != 3)
            {
              fprintf (stderr, "iteration %d: unexpected call count %d\n",
                       i, calls);
              return 1;
            }
        }
      catch (OnceException)
        {
          if (i > 2 || calls != i)
            {
              fputs ("pthread_once unexpectedly threw\n", stderr);
              return 1;
            }
        }
      catch (...)
        {
          fputs ("pthread_once threw an unknown exception\n", stderr);
          return 1;
        }
    }

  return 0;
}

#define TEST_FUNCTION do_test ()
#include "../test-skeleton.c"
