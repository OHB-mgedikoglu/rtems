/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup ScoreObjectValLookupExtend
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
#include <rtems/score/atomic.h>
#include <rtems/score/objectimpl.h>

#include "tx-objects.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup ScoreObjectValLookupExtend spec:/score/object/val/lookup-extend
 *
 * @ingroup TestsuitesValidationUnlimitedSmp0
 *
 * @brief Tests an object lookup on another processor during the extension of
 *   an object class.
 *
 * This test case performs the following actions:
 *
 * - Let the worker look up an object of the class and hold it with interrupts
 *   disabled. Extend the class by an allocation block while the worker holds
 *   the object.
 *
 *   - Check that the object lookup of the worker returned the object.
 *
 *   - Check that the extension published the new local table while the worker
 *     held the object.
 *
 *   - Check that the extension did not finish while the worker held the
 *     object. Check that the maximum identifier of the class was unchanged
 *     while the worker held the object.
 *
 *   - Check that the extension increased the maximum number of objects of the
 *     class by the number of objects of an allocation block after the worker
 *     enabled interrupts.
 *
 * @{
 */

/**
 * @brief Test context for spec:/score/object/val/lookup-extend test case.
 */
typedef struct {
  /**
   * @brief This member references the object information of the class.
   */
  Objects_Information *info;

  /**
   * @brief This member contains the objects of the class which the test
   *   allocated.
   */
  TxObjects objects;

  /**
   * @brief This member references the object which the worker looks up.
   */
  Objects_Control *object;

  /**
   * @brief This member contains the identifier of the worker task.
   */
  rtems_id worker_id;

  /**
   * @brief The worker sets this member while it holds the object.
   */
  Atomic_Uint holding;

  /**
   * @brief The runner sets this member before it starts the extension.
   */
  Atomic_Uint started;

  /**
   * @brief The runner sets this member after the extension.
   */
  Atomic_Uint done;

  /**
   * @brief The worker sets this member after it enabled interrupts.
   */
  Atomic_Uint finished;

  /**
   * @brief This member contains the local table before the extension.
   */
  Objects_Control **local_table_before;

  /**
   * @brief This member contains the object which the object lookup of the
   *   worker returned.
   */
  Objects_Control *object_seen;

  /**
   * @brief This member contains the local table which the worker saw with
   *   interrupts disabled.
   */
  Objects_Control **local_table_seen;

  /**
   * @brief This member contains the maximum identifier which the worker saw
   *   with interrupts disabled.
   */
  Objects_Id maximum_id_seen;

  /**
   * @brief This member is true, if the worker saw the end of the extension
   *   with interrupts disabled.
   */
  bool done_seen;
} ScoreObjectValLookupExtend_Context;

static ScoreObjectValLookupExtend_Context ScoreObjectValLookupExtend_Instance;

typedef ScoreObjectValLookupExtend_Context Context;

#define SPIN_COUNT 100000

static void Worker( rtems_task_argument arg )
{
  Context         *ctx;
  ISR_lock_Context lock_context;
  Objects_Control *object;
  unsigned int     i;

  ctx = (Context *) arg;
  (void) ReceiveAnyEvents();

  object = _Objects_Get( ctx->object->id, &lock_context, ctx->info );
  ctx->object_seen = object;
  _Atomic_Store_uint( &ctx->holding, 1, ATOMIC_ORDER_RELEASE );

  while ( _Atomic_Load_uint( &ctx->started, ATOMIC_ORDER_ACQUIRE ) == 0 ) {
    /* Wait */
  }

  for (
    i = 0; i < SPIN_COUNT && ctx->info->local_table == ctx->local_table_before;
    ++i
  ) {
    RTEMS_COMPILER_MEMORY_BARRIER();
  }

  for ( i = 0; i < SPIN_COUNT; ++i ) {
    if ( _Atomic_Load_uint( &ctx->done, ATOMIC_ORDER_ACQUIRE ) != 0 ) {
      break;
    }
  }

  ctx->done_seen = ( i < SPIN_COUNT );
  ctx->local_table_seen = ctx->info->local_table;
  ctx->maximum_id_seen = ctx->info->maximum_id;

  if ( object != NULL ) {
    _ISR_lock_ISR_enable( &lock_context );
  }

  _Atomic_Store_uint( &ctx->finished, 1, ATOMIC_ORDER_RELEASE );
  (void) ReceiveAnyEvents();
}

/**
 * @brief Fill the class with objects and open the object which the worker
 *   looks up. Start the worker on the second processor.
 */
static void ScoreObjectValLookupExtend_Setup(
  ScoreObjectValLookupExtend_Context *ctx
)
{
  ctx->info = &TxSmallUnlimited_Information;

  _Objects_Allocator_lock();
  TxObjectsInitializeMinimal( ctx->info, NULL, NULL );
  TxObjectsStart( &ctx->objects, ctx->info );
  TxObjectsFill( &ctx->objects );
  ctx->object = ctx->objects.objects[ 0 ];
  (void) _Objects_Open_u32( ctx->info, ctx->object, 0 );
  _Objects_Allocator_unlock();

  _Atomic_Init_uint( &ctx->holding, 0 );
  _Atomic_Init_uint( &ctx->started, 0 );
  _Atomic_Init_uint( &ctx->done, 0 );
  _Atomic_Init_uint( &ctx->finished, 0 );

  SetSelfPriority( PRIO_NORMAL );
  ctx->worker_id = CreateTask( "WORK", PRIO_NORMAL );
  SetScheduler( ctx->worker_id, SCHEDULER_B_ID, PRIO_NORMAL );
  StartTask( ctx->worker_id, Worker, ctx );
}

static void ScoreObjectValLookupExtend_Setup_Wrap( void *arg )
{
  ScoreObjectValLookupExtend_Context *ctx;

  ctx = arg;
  ScoreObjectValLookupExtend_Setup( ctx );
}

/**
 * @brief Delete the worker. Close the object and free all objects of the
 *   class.
 */
static void ScoreObjectValLookupExtend_Teardown(
  ScoreObjectValLookupExtend_Context *ctx
)
{
  DeleteTask( ctx->worker_id );
  RestoreRunnerPriority();

  _Objects_Allocator_lock();
  _Objects_Close( ctx->info, ctx->object );
  TxObjectsFreeAll( &ctx->objects );
  TxObjectsInitializeMinimal( ctx->info, NULL, NULL );
  _Objects_Allocator_unlock();
}

static void ScoreObjectValLookupExtend_Teardown_Wrap( void *arg )
{
  ScoreObjectValLookupExtend_Context *ctx;

  ctx = arg;
  ScoreObjectValLookupExtend_Teardown( ctx );
}

static T_fixture ScoreObjectValLookupExtend_Fixture = {
  .setup = ScoreObjectValLookupExtend_Setup_Wrap,
  .stop = NULL,
  .teardown = ScoreObjectValLookupExtend_Teardown_Wrap,
  .scope = NULL,
  .initial_context = &ScoreObjectValLookupExtend_Instance
};

/**
 * @brief Let the worker look up an object of the class and hold it with
 *   interrupts disabled. Extend the class by an allocation block while the
 *   worker holds the object.
 */
static void ScoreObjectValLookupExtend_Action_0(
  ScoreObjectValLookupExtend_Context *ctx
)
{
  Objects_Control **local_table;
  Objects_Id        maximum_id;

  SendEvents( ctx->worker_id, RTEMS_EVENT_0 );

  while ( _Atomic_Load_uint( &ctx->holding, ATOMIC_ORDER_ACQUIRE ) == 0 ) {
    /* Wait */
  }

  local_table = ctx->info->local_table;
  maximum_id = ctx->info->maximum_id;
  ctx->local_table_before = local_table;
  _Atomic_Store_uint( &ctx->started, 1, ATOMIC_ORDER_RELEASE );

  _Objects_Allocator_lock();
  TxObjectsAdd( &ctx->objects );
  _Objects_Allocator_unlock();

  _Atomic_Store_uint( &ctx->done, 1, ATOMIC_ORDER_RELEASE );

  while ( _Atomic_Load_uint( &ctx->finished, ATOMIC_ORDER_ACQUIRE ) == 0 ) {
    /* Wait */
  }

  /*
   * Check that the object lookup of the worker returned the object.
   */
  T_eq_ptr( ctx->object_seen, ctx->object );

  /*
   * Check that the extension published the new local table while the worker
   * held the object.
   */
  T_ne_ptr( ctx->local_table_seen, local_table );

  /*
   * Check that the extension did not finish while the worker held the object.
   * Check that the maximum identifier of the class was unchanged while the
   * worker held the object.
   */
  T_false( ctx->done_seen );
  T_eq_u32( ctx->maximum_id_seen, maximum_id );

  /*
   * Check that the extension increased the maximum number of objects of the
   * class by the number of objects of an allocation block after the worker
   * enabled interrupts.
   */
  T_eq_u32(
    _Objects_Get_maximum_index( ctx->info ),
    _Objects_Get_index( maximum_id ) + ctx->info->objects_per_block
  );
}

/**
 * @fn void T_case_body_ScoreObjectValLookupExtend( void )
 */
T_TEST_CASE_FIXTURE(
  ScoreObjectValLookupExtend,
  &ScoreObjectValLookupExtend_Fixture
)
{
  ScoreObjectValLookupExtend_Context *ctx;

  ctx = T_fixture_context();

  ScoreObjectValLookupExtend_Action_0( ctx );
}

/** @} */
