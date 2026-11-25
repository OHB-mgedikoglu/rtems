/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup NewlibValSched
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

#include <rtems.h>
#include <sys/lock.h>

#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup NewlibValSched spec:/newlib/val/sched
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the scheduler queries defined by Newlib.
 *
 * This test case performs the following actions:
 *
 * - Call _Sched_Count().
 *
 *   - Check that _Sched_Count() returned the count of scheduler instances
 *     configured by the test suite.
 *
 * - Call _Sched_Index() with each scheduler instance of the scheduler table
 *   configured by the application as the home scheduler of the calling thread.
 *   Move the processor 1 to the scheduler C and D, since a home scheduler
 *   needs a processor.
 *
 *   - Check that _Sched_Index() returned the position of the home scheduler of
 *     the calling thread in the scheduler table.
 *
 * @{
 */

#if defined( RTEMS_SMP )
#define SCHEDULER_COUNT 4

static const rtems_id scheduler_ids[ SCHEDULER_COUNT ] =
  { SCHEDULER_A_ID, SCHEDULER_B_ID, SCHEDULER_C_ID, SCHEDULER_D_ID };
#else
#define SCHEDULER_COUNT 1
#endif

static int CallSchedIndex( size_t i )
{
  int index;

#if defined( RTEMS_SMP )
  if ( i >= 2 ) {
    RemoveProcessor( SCHEDULER_B_ID, 1 );
    AddProcessor( scheduler_ids[ i ], 1 );
  }

  if ( i > 0 ) {
    SetSelfScheduler( scheduler_ids[ i ], PRIO_NORMAL );
  }
#else
  (void) i;
#endif

  index = _Sched_Index();

#if defined( RTEMS_SMP )
  if ( i > 0 ) {
    RestoreRunnerScheduler();
  }

  if ( i >= 2 ) {
    RemoveProcessor( scheduler_ids[ i ], 1 );
    AddProcessor( SCHEDULER_B_ID, 1 );
  }
#endif

  return index;
}

/**
 * @brief Call _Sched_Count().
 */
static void NewlibValSched_Action_0( void )
{
  int count;

  count = _Sched_Count();

  /*
   * Check that _Sched_Count() returned the count of scheduler instances
   * configured by the test suite.
   */
  T_eq_int( count, SCHEDULER_COUNT );
}

/**
 * @brief Call _Sched_Index() with each scheduler instance of the scheduler
 *   table configured by the application as the home scheduler of the calling
 *   thread. Move the processor 1 to the scheduler C and D, since a home
 *   scheduler needs a processor.
 */
static void NewlibValSched_Action_1( void )
{
  int    index[ SCHEDULER_COUNT ];
  size_t i;

  for ( i = 0; i < SCHEDULER_COUNT; ++i ) {
    index[ i ] = CallSchedIndex( i );
  }

  /*
   * Check that _Sched_Index() returned the position of the home scheduler of
   * the calling thread in the scheduler table.
   */
  for ( i = 0; i < SCHEDULER_COUNT; ++i ) {
    T_eq_int( index[ i ], (int) i );
  }
}

/**
 * @fn void T_case_body_NewlibValSched( void )
 */
T_TEST_CASE( NewlibValSched )
{
  NewlibValSched_Action_0();
  NewlibValSched_Action_1();
}

/** @} */
