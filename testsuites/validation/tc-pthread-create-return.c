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
#include <rtems/score/threadimpl.h>

#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup CPthreadValCreateReturn spec:/c/pthread/val/create-return
 *
 * @ingroup TestsuitesValidationPosixThreads0
 *
 * @brief Tests the termination of threads which return from their entry.
 *
 * The system calls the thread exitted extension of pthread_create() before the
 * extension of the test, since it adds the extension during the system
 * initialization.
 *
 * This test case performs the following actions:
 *
 * - Create a joinable thread with pthread_create() whose start routine returns
 *   the address of an object. Join the thread.
 *
 *   - Check that the thread exit value of the thread is the return value of
 *     its start routine.
 *
 * - Start a task whose entry returns. A thread exitted extension of the test
 *   records the call for the task and lets the task exit.
 *
 *   - Check that the thread exitted extension of the test was called for the
 *     task. The thread exitted extension of pthread_create() returned before
 *     without terminating the task.
 *
 * @{
 */

/**
 * @brief Test context for spec:/c/pthread/val/create-return test case.
 */
typedef struct {
  /**
   * @brief This member contains the identifier of the worker task.
   */
  rtems_id worker_id;

  /**
   * @brief This member contains the identifier of the task for which the
   *   thread exitted extension of the test was called.
   */
  rtems_id exitted_task;

  /**
   * @brief This member contains the identifier of the extension set of the
   *   test.
   */
  rtems_id extension_id;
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

static void ThreadExitted( rtems_tcb *executing )
{
  Context *ctx;

  ctx = T_fixture_context();

  if ( executing->Object.id == ctx->worker_id ) {
    ctx->exitted_task = ctx->worker_id;
    rtems_task_exit();
  }
}

static const rtems_extensions_table extensions = {
  .thread_exitted = ThreadExitted
};

static void CPthreadValCreateReturn_Setup(
  CPthreadValCreateReturn_Context *ctx
)
{
  rtems_status_code sc;

  SetSelfPriority( PRIO_NORMAL );
  SetSelfAffinityOne( 0 );
  sc = rtems_extension_create(
    rtems_build_name( 'T', 'E', 'X', 'T' ),
    &extensions,
    &ctx->extension_id
  );
  T_rsc_success( sc );
}

static void CPthreadValCreateReturn_Setup_Wrap( void *arg )
{
  CPthreadValCreateReturn_Context *ctx;

  ctx = arg;
  CPthreadValCreateReturn_Setup( ctx );
}

static void CPthreadValCreateReturn_Teardown(
  CPthreadValCreateReturn_Context *ctx
)
{
  rtems_status_code sc;

  sc = rtems_extension_delete( ctx->extension_id );
  T_rsc_success( sc );
  SetSelfAffinityAll();
  RestoreRunnerPriority();
}

static void CPthreadValCreateReturn_Teardown_Wrap( void *arg )
{
  CPthreadValCreateReturn_Context *ctx;

  ctx = arg;
  CPthreadValCreateReturn_Teardown( ctx );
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
 * @brief Start a task whose entry returns. A thread exitted extension of the
 *   test records the call for the task and lets the task exit.
 */
static void CPthreadValCreateReturn_Action_1(
  CPthreadValCreateReturn_Context *ctx
)
{
  ctx->exitted_task = 0;
  ctx->worker_id = CreateTask( "WORK", PRIO_HIGH );
  SetAffinityOne( ctx->worker_id, 0 );
  StartTask( ctx->worker_id, Worker, ctx );
  KillZombies();

  /*
   * Check that the thread exitted extension of the test was called for the
   * task. The thread exitted extension of pthread_create() returned before
   * without terminating the task.
   */
  T_eq_u32( ctx->exitted_task, ctx->worker_id );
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
