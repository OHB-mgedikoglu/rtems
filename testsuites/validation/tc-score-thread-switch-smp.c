/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup ScoreThreadValSwitchSmp
 */

/*
 * Copyright (C) 2026 embedded brains GmbH & Co. KG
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
#include <string.h>
#include <rtems/counter.h>
#include <rtems/score/atomic.h>
#include <rtems/score/smp.h>
#include <rtems/score/statesimpl.h>
#include <rtems/score/threadimpl.h>

#include "ts-config.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup ScoreThreadValSwitchSmp spec:/score/thread/val/switch-smp
 *
 * @ingroup TestsuitesValidationSmpOnly0
 *
 * @brief Tests the thread switch out and the thread switch in of threads which
 *   leave a processor in SMP configurations.
 *
 * This test case performs the following actions:
 *
 * - Let a worker thread execute on the second processor. Move the worker to
 *   the first processor while its thread switch out on the second processor
 *   takes some time.
 *
 *   - Check that the thread switch in of the worker on the first processor
 *     took place after the thread switch out of the worker on the second
 *     processor.
 *
 * - Let a worker thread execute on the second processor. Delete the worker and
 *   kill the zombie threads while the thread switch out of the worker takes
 *   some time.
 *
 *   - Check that the runner started to kill the zombie threads during the
 *     thread switch out of the worker. Check that the zombie threads were
 *     killed after the thread switch out of the worker.
 *
 *   - Check that the system did not invoke the thread delete extensions for
 *     the worker during its thread switch out. The system invokes them when it
 *     frees the thread control block.
 *
 *   - Check that the allocated stack area of the worker was kept during its
 *     thread switch out.
 *
 * @{
 */

/**
 * @brief Test context for spec:/score/thread/val/switch-smp test case.
 */
typedef struct {
  /**
   * @brief This member contains the worker task identifier.
   */
  rtems_id worker_id;

  /**
   * @brief This member references the worker thread.
   */
  Thread_Control *worker;

  /**
   * @brief This member contains the extension set identifier.
   */
  rtems_id extension_id;

  /**
   * @brief This member defines what the extensions observe.
   */
  Atomic_Uint mode;

  /**
   * @brief This member is true, if the worker executes.
   */
  Atomic_Uint worker_running;

  /**
   * @brief This member is true, if the delayed thread switch out of the worker
   *   ended.
   */
  Atomic_Uint out_done;

  /**
   * @brief This member is true, if the thread switch in of the worker on the
   *   first processor took place.
   */
  bool switch_in_seen;

  /**
   * @brief This member is true, if the thread switch out ended before the
   *   thread switch in of the worker on the first processor.
   */
  bool switch_in_after_out;

  /**
   * @brief This member is true, if the runner started to kill the zombie
   *   threads.
   */
  Atomic_Uint kill_started;

  /**
   * @brief This member is true, if the thread switch out of the worker
   *   observed that the runner started to kill the zombie threads.
   */
  Atomic_Uint kill_seen;

  /**
   * @brief This member is true, if the thread switch out ended before the
   *   runner returned from killing the zombie threads.
   */
  bool out_done_at_kill_return;

  /**
   * @brief This member is true, if the system invoked the thread delete
   *   extensions for the worker.
   */
  Atomic_Uint delete_seen;

  /**
   * @brief This member is true, if the system did not free the thread control
   *   block of the worker during its thread switch out.
   */
  Atomic_Uint tcb_kept;

  /**
   * @brief This member is true, if the allocated stack area of the worker was
   *   kept during its thread switch out.
   */
  Atomic_Uint stack_kept;
} ScoreThreadValSwitchSmp_Context;

static ScoreThreadValSwitchSmp_Context ScoreThreadValSwitchSmp_Instance;

typedef ScoreThreadValSwitchSmp_Context Context;

#define MODE_NONE 0

#define MODE_MIGRATE 1

#define MODE_DELETE 2

#define DELAY_NS 1000000

#define TIMEOUT_NS 100000000

static Context *switch_ctx;

static bool LoadFlag( const Atomic_Uint *flag )
{
  return _Atomic_Load_uint( flag, ATOMIC_ORDER_ACQUIRE ) != 0;
}

static void StoreFlag( Atomic_Uint *flag, bool value )
{
  _Atomic_Store_uint( flag, value ? 1 : 0, ATOMIC_ORDER_RELEASE );
}

static unsigned int LoadMode( const Context *ctx )
{
  return _Atomic_Load_uint( &ctx->mode, ATOMIC_ORDER_ACQUIRE );
}

static void StoreMode( Context *ctx, unsigned int mode )
{
  _Atomic_Store_uint( &ctx->mode, mode, ATOMIC_ORDER_RELEASE );
}

static void SwitchOut( rtems_tcb *executing, rtems_tcb *heir )
{
  Context            *ctx;
  uint8_t             stack[ 16 ];
  rtems_counter_ticks begin;
  rtems_counter_ticks timeout;
  bool                stack_kept;

  (void) heir;
  ctx = switch_ctx;

  if ( ctx == NULL || executing != ctx->worker ) {
    return;
  }

  if ( LoadMode( ctx ) == MODE_MIGRATE ) {
    if ( _SMP_Get_current_processor() != 1 ) {
      return;
    }

    rtems_counter_delay_nanoseconds( DELAY_NS );
    StoreFlag( &ctx->out_done, true );
    return;
  }

  if (
    LoadMode( ctx ) != MODE_DELETE ||
    ( executing->current_state & STATES_ZOMBIE ) == 0
  ) {
    return;
  }

  memcpy( stack, executing->Start.Initial_stack.area, sizeof( stack ) );
  begin = rtems_counter_read();
  timeout = rtems_counter_nanoseconds_to_ticks( TIMEOUT_NS );

  while (
    !LoadFlag( &ctx->kill_started ) &&
    rtems_counter_difference( rtems_counter_read(), begin ) < timeout
  ) {
    /* Wait for the runner */
  }

  StoreFlag( &ctx->kill_seen, LoadFlag( &ctx->kill_started ) );

  rtems_counter_delay_nanoseconds( DELAY_NS );
  StoreFlag( &ctx->tcb_kept, !LoadFlag( &ctx->delete_seen ) );
  stack_kept = memcmp(
                 stack,
                 executing->Start.Initial_stack.area,
                 sizeof( stack )
               ) == 0;
  StoreFlag( &ctx->stack_kept, stack_kept );
  StoreFlag( &ctx->out_done, true );
}

static void Delete( rtems_tcb *executing, rtems_tcb *deleted )
{
  Context *ctx;

  (void) executing;
  ctx = switch_ctx;

  if (
    ctx != NULL && deleted == ctx->worker && LoadMode( ctx ) == MODE_DELETE
  ) {
    StoreFlag( &ctx->delete_seen, true );
  }
}

static void SwitchIn( rtems_tcb *executing )
{
  Context *ctx;

  ctx = switch_ctx;

  if (
    ctx == NULL || executing != ctx->worker ||
    LoadMode( ctx ) != MODE_MIGRATE || _SMP_Get_current_processor() != 0
  ) {
    return;
  }

  ctx->switch_in_after_out = LoadFlag( &ctx->out_done );
  ctx->switch_in_seen = true;
}

static void Worker( rtems_task_argument arg )
{
  Context *ctx;

  ctx = (Context *) arg;
  StoreFlag( &ctx->worker_running, true );

  while ( true ) {
    if (
      LoadMode( ctx ) == MODE_MIGRATE && _SMP_Get_current_processor() == 0
    ) {
      SuspendSelf();
    }
  }
}

static void StartWorker( Context *ctx )
{
  StoreMode( ctx, MODE_NONE );
  StoreFlag( &ctx->worker_running, false );
  StoreFlag( &ctx->out_done, false );
  ctx->switch_in_seen = false;
  ctx->switch_in_after_out = false;
  StoreFlag( &ctx->kill_started, false );
  StoreFlag( &ctx->kill_seen, false );
  ctx->out_done_at_kill_return = false;
  StoreFlag( &ctx->delete_seen, false );
  StoreFlag( &ctx->tcb_kept, false );
  StoreFlag( &ctx->stack_kept, false );
  ctx->worker_id = CreateTask( "WORK", PRIO_HIGH );
  ctx->worker = GetThread( ctx->worker_id );
  SetAffinityOne( ctx->worker_id, 1 );
  StartTask( ctx->worker_id, Worker, ctx );

  while ( !LoadFlag( &ctx->worker_running ) ) {
    /* Wait for the worker */
  }
}

static void ScoreThreadValSwitchSmp_Setup(
  ScoreThreadValSwitchSmp_Context *ctx
)
{
  rtems_extensions_table table;
  rtems_status_code      sc;

  switch_ctx = ctx;
  RemoveProcessor( SCHEDULER_B_ID, 1 );
  AddProcessor( SCHEDULER_A_ID, 1 );
  SetSelfAffinityOne( 0 );
  SetSelfPriority( PRIO_NORMAL );

  memset( &table, 0, sizeof( table ) );
  table.thread_switch = SwitchOut;
  table.thread_switch_in = SwitchIn;
  table.thread_delete = Delete;
  sc = rtems_extension_create(
    rtems_build_name( 'S', 'W', 'I', 'T' ),
    &table,
    &ctx->extension_id
  );
  T_rsc_success( sc );
}

static void ScoreThreadValSwitchSmp_Setup_Wrap( void *arg )
{
  ScoreThreadValSwitchSmp_Context *ctx;

  ctx = arg;
  ScoreThreadValSwitchSmp_Setup( ctx );
}

static void ScoreThreadValSwitchSmp_Teardown(
  ScoreThreadValSwitchSmp_Context *ctx
)
{
  rtems_status_code sc;

  sc = rtems_extension_delete( ctx->extension_id );
  T_rsc_success( sc );

  switch_ctx = NULL;
  SetSelfAffinityAll();
  RemoveProcessor( SCHEDULER_A_ID, 1 );
  AddProcessor( SCHEDULER_B_ID, 1 );
  RestoreRunnerPriority();
}

static void ScoreThreadValSwitchSmp_Teardown_Wrap( void *arg )
{
  ScoreThreadValSwitchSmp_Context *ctx;

  ctx = arg;
  ScoreThreadValSwitchSmp_Teardown( ctx );
}

static T_fixture ScoreThreadValSwitchSmp_Fixture = {
  .setup = ScoreThreadValSwitchSmp_Setup_Wrap,
  .stop = NULL,
  .teardown = ScoreThreadValSwitchSmp_Teardown_Wrap,
  .scope = NULL,
  .initial_context = &ScoreThreadValSwitchSmp_Instance
};

/**
 * @brief Let a worker thread execute on the second processor. Move the worker
 *   to the first processor while its thread switch out on the second processor
 *   takes some time.
 */
static void ScoreThreadValSwitchSmp_Action_0(
  ScoreThreadValSwitchSmp_Context *ctx
)
{
  StartWorker( ctx );
  StoreMode( ctx, MODE_MIGRATE );
  SetAffinityOne( ctx->worker_id, 0 );
  StoreMode( ctx, MODE_NONE );
  DeleteTask( ctx->worker_id );
  KillZombies();

  /*
   * Check that the thread switch in of the worker on the first processor took
   * place after the thread switch out of the worker on the second processor.
   */
  T_true( ctx->switch_in_seen );
  T_true( ctx->switch_in_after_out );
}

/**
 * @brief Let a worker thread execute on the second processor. Delete the
 *   worker and kill the zombie threads while the thread switch out of the
 *   worker takes some time.
 */
static void ScoreThreadValSwitchSmp_Action_1(
  ScoreThreadValSwitchSmp_Context *ctx
)
{
  StartWorker( ctx );
  StoreMode( ctx, MODE_DELETE );
  DeleteTask( ctx->worker_id );
  StoreFlag( &ctx->kill_started, true );
  KillZombies();
  ctx->out_done_at_kill_return = LoadFlag( &ctx->out_done );
  StoreMode( ctx, MODE_NONE );

  /*
   * Check that the runner started to kill the zombie threads during the thread
   * switch out of the worker. Check that the zombie threads were killed after
   * the thread switch out of the worker.
   */
  T_true( LoadFlag( &ctx->kill_seen ) );
  T_true( ctx->out_done_at_kill_return );

  /*
   * Check that the system did not invoke the thread delete extensions for the
   * worker during its thread switch out. The system invokes them when it frees
   * the thread control block.
   */
  T_true( LoadFlag( &ctx->tcb_kept ) );

  /*
   * Check that the allocated stack area of the worker was kept during its
   * thread switch out.
   */
  T_true( LoadFlag( &ctx->stack_kept ) );
}

/**
 * @fn void T_case_body_ScoreThreadValSwitchSmp( void )
 */
T_TEST_CASE_FIXTURE(
  ScoreThreadValSwitchSmp,
  &ScoreThreadValSwitchSmp_Fixture
)
{
  ScoreThreadValSwitchSmp_Context *ctx;

  ctx = T_fixture_context();

  ScoreThreadValSwitchSmp_Action_0( ctx );
  ScoreThreadValSwitchSmp_Action_1( ctx );
}

/** @} */
