/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup AcfgValPosixThreads
 */

/*
 * Copyright (C) 2026 OHB System AG
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <errno.h>
#include <pthread.h>
#include <rtems/posix/pthreadimpl.h>
#include <rtems/score/threadimpl.h>

#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup AcfgValPosixThreads spec:/acfg/val/posix-threads
 *
 * @ingroup TestsuitesValidationPosixThreads0
 *
 * @brief Tests the maximum number of POSIX threads and the minimum stack size
 *   of POSIX threads which the test suite configures.
 *
 * The test suite defines CONFIGURE_MAXIMUM_POSIX_THREADS to one and
 * CONFIGURE_MINIMUM_POSIX_THREAD_STACK_SIZE to the minimum task stack size of
 * the test suites.
 *
 * This test case performs the following actions:
 *
 * - Create as many POSIX threads as the test suite configures. The stack size
 *   attribute of each thread is one less than the minimum stack size which the
 *   test suite configures.
 *
 *   - Check that each POSIX thread was created. This shows that the configured
 *     number of POSIX threads can be active at the same time.
 *
 *   - Check that the stack of each POSIX thread has at least the configured
 *     minimum stack size, although the stack size attribute was less.
 *
 * - Try to create one more POSIX thread.
 *
 *   - Check that the create failed with EAGAIN, since all configured POSIX
 *     threads are active.
 *
 * @{
 */

#define MAX_POSIX_THREADS 1

#define EVENT_RELEASE RTEMS_EVENT_0

static pthread_t threads[ MAX_POSIX_THREADS ];

static int eno[ MAX_POSIX_THREADS ];

static void *Occupant( void *arg )
{
  (void) arg;
  ReceiveAllEvents( EVENT_RELEASE );

  return NULL;
}

static size_t GetStackSize( pthread_t id )
{
  Thread_Control  *the_thread;
  ISR_lock_Context lock_context;
  size_t           size;

  the_thread = _Thread_Get( id, &lock_context );
  T_quiet_not_null( the_thread );
  size = the_thread->Start.Initial_stack.size;
  _ISR_lock_ISR_enable( &lock_context );

  return size;
}

static void AcfgValPosixThreads_Setup( void )
{
  size_t i;

  T_eq_u32(
    _Objects_Get_maximum_index( &_POSIX_Threads_Information.Objects ),
    MAX_POSIX_THREADS
  );

  for ( i = 0; i < MAX_POSIX_THREADS; ++i ) {
    eno[ i ] = -1;
  }
}

static void AcfgValPosixThreads_Setup_Wrap( void *arg )
{
  (void) arg;
  AcfgValPosixThreads_Setup();
}

static void AcfgValPosixThreads_Teardown( void )
{
  size_t i;

  for ( i = 0; i < MAX_POSIX_THREADS; ++i ) {
    if ( eno[ i ] == 0 ) {
      SendEvents( threads[ i ], EVENT_RELEASE );
      T_eq_int( pthread_join( threads[ i ], NULL ), 0 );
    }
  }

  KillZombies();
}

static void AcfgValPosixThreads_Teardown_Wrap( void *arg )
{
  (void) arg;
  AcfgValPosixThreads_Teardown();
}

static T_fixture AcfgValPosixThreads_Fixture = {
  .setup = AcfgValPosixThreads_Setup_Wrap,
  .stop = NULL,
  .teardown = AcfgValPosixThreads_Teardown_Wrap,
  .scope = NULL,
  .initial_context = NULL
};

/**
 * @brief Create as many POSIX threads as the test suite configures. The stack
 *   size attribute of each thread is one less than the minimum stack size
 *   which the test suite configures.
 */
static void AcfgValPosixThreads_Action_0( void )
{
  pthread_attr_t attr;
  size_t         i;

  T_eq_int( pthread_attr_init( &attr ), 0 );
  T_eq_int(
    pthread_attr_setstacksize( &attr, TEST_MINIMUM_STACK_SIZE - 1 ),
    0
  );

  for ( i = 0; i < MAX_POSIX_THREADS; ++i ) {
    eno[ i ] = pthread_create( &threads[ i ], &attr, Occupant, NULL );
  }

  T_eq_int( pthread_attr_destroy( &attr ), 0 );

  /*
   * Check that each POSIX thread was created. This shows that the configured
   * number of POSIX threads can be active at the same time.
   */
  for ( i = 0; i < MAX_POSIX_THREADS; ++i ) {
    T_eq_int( eno[ i ], 0 );
  }

  /*
   * Check that the stack of each POSIX thread has at least the configured
   * minimum stack size, although the stack size attribute was less.
   */
  for ( i = 0; i < MAX_POSIX_THREADS; ++i ) {
    T_ge_sz( GetStackSize( threads[ i ] ), TEST_MINIMUM_STACK_SIZE );
  }
}

/**
 * @brief Try to create one more POSIX thread.
 */
static void AcfgValPosixThreads_Action_1( void )
{
  pthread_t other;
  int       other_eno;

  other_eno = pthread_create( &other, NULL, Occupant, NULL );

  /*
   * Check that the create failed with EAGAIN, since all configured POSIX
   * threads are active.
   */
  T_eq_int( other_eno, EAGAIN );
}

/**
 * @fn void T_case_body_AcfgValPosixThreads( void )
 */
T_TEST_CASE_FIXTURE( AcfgValPosixThreads, &AcfgValPosixThreads_Fixture )
{
  AcfgValPosixThreads_Action_0();
  AcfgValPosixThreads_Action_1();
}

/** @} */
