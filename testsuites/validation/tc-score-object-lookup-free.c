/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup ScoreObjectValLookupFree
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
 * @defgroup ScoreObjectValLookupFree spec:/score/object/val/lookup-free
 *
 * @ingroup TestsuitesValidationUnlimitedSmp0
 *
 * @brief Tests an object lookup on another processor during the free of an
 *   allocation block of an object class.
 *
 * This test case performs the following actions:
 *
 * - Let the worker look up an object of the last allocation block and hold it
 *   with interrupts disabled. Delete the object while the worker holds it.
 *   Free one object of each other allocation block and the other object of the
 *   last allocation block, so that the class frees the last allocation block.
 *
 *   - Check that the object lookup of the worker returned the object.
 *
 *   - Check that the deletion closed the object while the worker held the
 *     object.
 *
 *   - Check that the object free did not finish while the worker held the
 *     object. Check that the last allocation block was not freed while the
 *     worker held the object.
 *
 *   - Check that the class freed the last allocation block after the worker
 *     enabled interrupts.
 *
 * @{
 */

/**
 * @brief Test context for spec:/score/object/val/lookup-free test case.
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
   * @brief The runner sets this member before it deletes the object.
   */
  Atomic_Uint started;

  /**
   * @brief The runner sets this member after it freed the objects.
   */
  Atomic_Uint done;

  /**
   * @brief The worker sets this member after it enabled interrupts.
   */
  Atomic_Uint finished;

  /**
   * @brief This member contains the object which the object lookup of the
   *   worker returned.
   */
  Objects_Control *object_seen;

  /**
   * @brief This member is true, if the worker saw the closed object with
   *   interrupts disabled.
   */
  bool closed_seen;

  /**
   * @brief This member is true, if the worker saw the freed allocation block
   *   with interrupts disabled.
   */
  bool freed_seen;

  /**
   * @brief This member is true, if the worker saw the end of the object free
   *   with interrupts disabled.
   */
  bool done_seen;
} ScoreObjectValLookupFree_Context;

static ScoreObjectValLookupFree_Context ScoreObjectValLookupFree_Instance;

typedef ScoreObjectValLookupFree_Context Context;

#define SPIN_COUNT 100000

#define FIRST_OBJECT TX_SMALL_PER_BLOCK

#define LAST_BLOCK 3

#define OBJECT_COUNT ( ( LAST_BLOCK + 1 ) * TX_SMALL_PER_BLOCK )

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
    i = 0;
    i < SPIN_COUNT && ctx->info->local_table[ OBJECT_COUNT - 1 ] != NULL;
    ++i
  ) {
    RTEMS_COMPILER_MEMORY_BARRIER();
  }

  ctx->closed_seen = ( i < SPIN_COUNT );

  for ( i = 0; i < SPIN_COUNT; ++i ) {
    if ( _Atomic_Load_uint( &ctx->done, ATOMIC_ORDER_ACQUIRE ) != 0 ) {
      break;
    }
  }

  ctx->done_seen = ( i < SPIN_COUNT );
  ctx->freed_seen = ( ctx->info->object_blocks[ LAST_BLOCK ] == NULL );

  if ( object != NULL ) {
    _ISR_lock_ISR_enable( &lock_context );
  }

  _Atomic_Store_uint( &ctx->finished, 1, ATOMIC_ORDER_RELEASE );
  (void) ReceiveAnyEvents();
}

/**
 * @brief Fill the class with objects and add three allocation blocks. Open the
 *   last object, which the worker looks up. Start the worker on the second
 *   processor.
 */
static void ScoreObjectValLookupFree_Setup(
  ScoreObjectValLookupFree_Context *ctx
)
{
  ctx->info = &TxSmallUnlimited_Information;

  _Objects_Allocator_lock();
  TxObjectsInitializeMinimal( ctx->info, NULL, NULL );
  TxObjectsStart( &ctx->objects, ctx->info );
  TxObjectsFill( &ctx->objects );
  TxObjectsAddBlocks( &ctx->objects, 3 );
  T_eq_sz( ctx->objects.count, OBJECT_COUNT );
  ctx->object = ctx->objects.objects[ OBJECT_COUNT - 1 ];
  T_eq_sz( TxObjectsGetBlock( ctx->info, ctx->object->id ), LAST_BLOCK );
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

static void ScoreObjectValLookupFree_Setup_Wrap( void *arg )
{
  ScoreObjectValLookupFree_Context *ctx;

  ctx = arg;
  ScoreObjectValLookupFree_Setup( ctx );
}

/**
 * @brief Delete the worker. Free all objects of the class.
 */
static void ScoreObjectValLookupFree_Teardown(
  ScoreObjectValLookupFree_Context *ctx
)
{
  DeleteTask( ctx->worker_id );
  RestoreRunnerPriority();

  _Objects_Allocator_lock();
  TxObjectsFreeAll( &ctx->objects );
  TxObjectsInitializeMinimal( ctx->info, NULL, NULL );
  _Objects_Allocator_unlock();
}

static void ScoreObjectValLookupFree_Teardown_Wrap( void *arg )
{
  ScoreObjectValLookupFree_Context *ctx;

  ctx = arg;
  ScoreObjectValLookupFree_Teardown( ctx );
}

static T_fixture ScoreObjectValLookupFree_Fixture = {
  .setup = ScoreObjectValLookupFree_Setup_Wrap,
  .stop = NULL,
  .teardown = ScoreObjectValLookupFree_Teardown_Wrap,
  .scope = NULL,
  .initial_context = &ScoreObjectValLookupFree_Instance
};

/**
 * @brief Let the worker look up an object of the last allocation block and
 *   hold it with interrupts disabled. Delete the object while the worker holds
 *   it. Free one object of each other allocation block and the other object of
 *   the last allocation block, so that the class frees the last allocation
 *   block.
 */
static void ScoreObjectValLookupFree_Action_0(
  ScoreObjectValLookupFree_Context *ctx
)
{
  size_t i;

  SendEvents( ctx->worker_id, RTEMS_EVENT_0 );

  while ( _Atomic_Load_uint( &ctx->holding, ATOMIC_ORDER_ACQUIRE ) == 0 ) {
    /* Wait */
  }

  _Atomic_Store_uint( &ctx->started, 1, ATOMIC_ORDER_RELEASE );

  _Objects_Allocator_lock();
  _Objects_Close( ctx->info, ctx->object );

  for ( i = FIRST_OBJECT; i < ctx->objects.count; i += 2 ) {
    TxObjectsFreeAt( &ctx->objects, i );
  }

  TxObjectsFreeAt( &ctx->objects, ctx->objects.count - 1 );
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
   * Check that the deletion closed the object while the worker held the
   * object.
   */
  T_true( ctx->closed_seen );

  /*
   * Check that the object free did not finish while the worker held the
   * object. Check that the last allocation block was not freed while the
   * worker held the object.
   */
  T_false( ctx->done_seen );
  T_false( ctx->freed_seen );

  /*
   * Check that the class freed the last allocation block after the worker
   * enabled interrupts.
   */
  T_null( ctx->info->object_blocks[ LAST_BLOCK ] );
}

/**
 * @fn void T_case_body_ScoreObjectValLookupFree( void )
 */
T_TEST_CASE_FIXTURE(
  ScoreObjectValLookupFree,
  &ScoreObjectValLookupFree_Fixture
)
{
  ScoreObjectValLookupFree_Context *ctx;

  ctx = T_fixture_context();

  ScoreObjectValLookupFree_Action_0( ctx );
}

/** @} */
