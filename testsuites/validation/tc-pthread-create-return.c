/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CPthreadValCreateReturn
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

#include <pthread.h>
#include <rtems.h>
#include <rtems/score/atomic.h>
#include <rtems/score/isrlevel.h>

#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup CPthreadValCreateReturn spec:/c/pthread/val/create-return
 *
 * @ingroup TestsuitesValidationPosixThreads0
 *
 * @brief Tests the termination of threads which return from their entry.
 *
 * This test case performs the following actions:
 *
 * - Create a joinable thread with pthread_create() whose start routine returns
 *   the address of an object. Join the thread.
 *
 *   - Check that the thread exit value of the thread is the return value of
 *     its start routine.
 *
 * - Start a task whose entry returns.
 *
 *   - Check that the system terminated the task with the
 *     INTERNAL_ERROR_THREAD_EXITTED fatal code.
 *
 * @{
 */

/**
 * @brief Test context for spec:/c/pthread/val/create-return test case.
 */
typedef struct {
  /**
   * @brief This member is a fatal extension invocation counter.
   */
  Atomic_Uint counter;

  /**
   * @brief This member contains the last fatal source.
   */
  rtems_fatal_source source;

  /**
   * @brief This member contains the last fatal code.
   */
  rtems_fatal_code code;
} CPthreadValCreateReturn_Context;

static CPthreadValCreateReturn_Context CPthreadValCreateReturn_Instance;

typedef CPthreadValCreateReturn_Context Context;

static int exit_object;

static void *Routine( void *arg )
{
  return arg;
}

static void Worker( rtems_task_argument arg )
{
  (void) arg;
}

static unsigned int GetFatalCounter( const Context *ctx )
{
  return _Atomic_Load_uint( &ctx->counter, ATOMIC_ORDER_RELAXED );
}

static unsigned int ResetFatalInfo( Context *ctx )
{
  ctx->source = RTEMS_FATAL_SOURCE_APPLICATION;
  ctx->code = INTERNAL_ERROR_NO_MPCI;

  return GetFatalCounter( ctx );
}

static void FatalTaskExit(
  rtems_fatal_source source,
  rtems_fatal_code   code,
  void              *arg
)
{
  Context *ctx;

  ctx = arg;
  ctx->source = source;
  ctx->code = code;
  _Atomic_Fetch_add_uint( &ctx->counter, 1, ATOMIC_ORDER_RELAXED );
  _ISR_Set_level( 0 );
  rtems_task_exit();
}

static void CPthreadValCreateReturn_Setup( void )
{
  SetSelfPriority( PRIO_NORMAL );
  SetSelfAffinityOne( 0 );
}

static void CPthreadValCreateReturn_Setup_Wrap( void *arg )
{
  (void) arg;
  CPthreadValCreateReturn_Setup();
}

static void CPthreadValCreateReturn_Teardown( void )
{
  SetSelfAffinityAll();
  RestoreRunnerPriority();
}

static void CPthreadValCreateReturn_Teardown_Wrap( void *arg )
{
  (void) arg;
  CPthreadValCreateReturn_Teardown();
}

static T_fixture CPthreadValCreateReturn_Fixture = {
  .setup = CPthreadValCreateReturn_Setup_Wrap,
  .stop = NULL,
  .teardown = CPthreadValCreateReturn_Teardown_Wrap,
  .scope = NULL,
  .initial_context = &CPthreadValCreateReturn_Instance
};

/**
 * @brief Create a joinable thread with pthread_create() whose start routine
 *   returns the address of an object. Join the thread.
 */
static void CPthreadValCreateReturn_Action_0( void )
{
  pthread_t thread;
  void     *value;

  value = NULL;
  T_eq_int( pthread_create( &thread, NULL, Routine, &exit_object ), 0 );
  T_eq_int( pthread_join( thread, &value ), 0 );

  /*
   * Check that the thread exit value of the thread is the return value of its
   * start routine.
   */
  T_eq_ptr( value, &exit_object );
}

/**
 * @brief Start a task whose entry returns.
 */
static void CPthreadValCreateReturn_Action_1(
  CPthreadValCreateReturn_Context *ctx
)
{
  rtems_id     id;
  unsigned int counter;

  SetFatalHandler( FatalTaskExit, ctx );
  counter = ResetFatalInfo( ctx );
  id = CreateTask( "WORK", PRIO_HIGH );
  SetAffinityOne( id, 0 );
  StartTask( id, Worker, ctx );
  SetFatalHandler( NULL, NULL );
  KillZombies();

  /*
   * Check that the system terminated the task with the
   * INTERNAL_ERROR_THREAD_EXITTED fatal code.
   */
  T_eq_uint( GetFatalCounter( ctx ), counter + 1 );
  T_eq_int( ctx->source, INTERNAL_ERROR_CORE );
  T_eq_ulong( ctx->code, INTERNAL_ERROR_THREAD_EXITTED );
}

/**
 * @fn void T_case_body_CPthreadValCreateReturn( void )
 */
T_TEST_CASE_FIXTURE(
  CPthreadValCreateReturn,
  &CPthreadValCreateReturn_Fixture
)
{
  CPthreadValCreateReturn_Context *ctx;

  ctx = T_fixture_context();

  CPthreadValCreateReturn_Action_0();
  CPthreadValCreateReturn_Action_1( ctx );
}

/** @} */
