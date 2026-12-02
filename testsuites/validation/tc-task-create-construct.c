/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsTaskValCreateConstruct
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

#include "tr-task-create.h"
#include "tr-thread-initialize.h"
#include "ts-config.h"
#include "tx-support.h"
#include "tx-task-create.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsTaskValCreateConstruct spec:/rtems/task/val/create-construct
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationOneCpu0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the delegations of the rtems_task_create() and
 *   rtems_task_construct() directives to the Classic API task creation and to
 *   the thread initialization.
 *
 * This test case performs the following actions:
 *
 * - Run the Classic API task creation tests defined by
 *   spec:/rtems/task/req/create-task with rtems_task_create().
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with rtems_task_create().
 *
 * - Run the Classic API task creation tests defined by
 *   spec:/rtems/task/req/create-task with rtems_task_construct().
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with rtems_task_construct() and a
 *   storage free handler.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with rtems_task_construct() and no
 *   storage free handler.
 *
 * @{
 */

static TaskCreateContext tc_ctx;

static rtems_status_code CreateByCreate(
  TaskCreateContext       *ctx,
  const rtems_task_config *config,
  rtems_id                *id
)
{
  rtems_status_code sc;
  size_t            stack_size;
  size_t            deallocate_count;

  deallocate_count = test_task_stack_deallocate_count();

  if ( ctx->reject_stack ) {
    stack_size = SIZE_MAX;
  } else {
    stack_size = TEST_MINIMUM_STACK_SIZE;
  }

  sc = rtems_task_create(
    config->name,
    config->initial_priority,
    stack_size,
    config->initial_modes,
    config->attributes,
    id
  );

  ctx->stack_free_calls = test_task_stack_deallocate_count() -
                          deallocate_count;

  if ( sc == RTEMS_SUCCESSFUL ) {
    test_task_stack_get_last(
      &ctx->thread.stack_area_begin,
      &ctx->thread.stack_area_size
    );
  }

  return sc;
}

static void InitializeCreate( void )
{
  memset( &tc_ctx, 0, sizeof( tc_ctx ) );
  tc_ctx.create = CreateByCreate;
  TaskCreateInitialize( &tc_ctx );
  tc_ctx.stack_status = RTEMS_UNSATISFIED;
  SetSelfPriority( PRIO_NORMAL );
}

static void Destroy( void )
{
  ThreadCreateDestroy( &tc_ctx.thread );
  RestoreRunnerPriority();
}

#define STORAGE_COUNT 4

#define TASK_STORAGE_SIZE                            \
  RTEMS_TASK_STORAGE_SIZE(                           \
    TEST_MAXIMUM_TLS_SIZE + TEST_MINIMUM_STACK_SIZE, \
    RTEMS_FLOATING_POINT                             \
  )

RTEMS_ALIGNED( RTEMS_TASK_STORAGE_ALIGNMENT )
static char task_storage[ STORAGE_COUNT ][ TASK_STORAGE_SIZE ];

static bool storage_in_use[ STORAGE_COUNT ];

static void ( *storage_free )( void * );

static void ( *destroy_task )( ThreadCreateContext * );

static size_t storage_free_calls;

static void StorageFree( void *ptr )
{
  size_t i;

  ++storage_free_calls;

  for ( i = 0; i < STORAGE_COUNT; ++i ) {
    if ( ptr == task_storage[ i ] ) {
      T_true( storage_in_use[ i ] );
      storage_in_use[ i ] = false;
      return;
    }
  }

  T_unreachable();
}

static size_t GetFreeStorage( void )
{
  size_t i;

  for ( i = 0; i < STORAGE_COUNT; ++i ) {
    if ( !storage_in_use[ i ] ) {
      break;
    }
  }

  return i;
}

static size_t GetFreeStacks( ThreadCreateContext *base )
{
  size_t count;
  size_t i;

  (void) base;
  count = 0;

  for ( i = 0; i < STORAGE_COUNT; ++i ) {
    if ( !storage_in_use[ i ] ) {
      ++count;
    }
  }

  return count;
}

static rtems_status_code CreateByConstruct(
  TaskCreateContext       *ctx,
  const rtems_task_config *config,
  rtems_id                *id
)
{
  rtems_task_config storage_config;
  rtems_status_code sc;
  size_t            i;
  size_t            free_calls;

  free_calls = storage_free_calls + test_task_stack_deallocate_count();
  i = GetFreeStorage();

  if ( i == STORAGE_COUNT ) {
    /* The storage free handler runs when a zombie thread gets killed */
    KillZombies();
    i = GetFreeStorage();
  }

  T_assert_lt_sz( i, STORAGE_COUNT );
  storage_config = *config;
  storage_config.storage_area = task_storage[ i ];
  storage_config.storage_free = storage_free;
  storage_config.maximum_thread_local_storage_size = TEST_MAXIMUM_TLS_SIZE;

  if ( ctx->reject_stack ) {
    storage_config.storage_size = 0;
  } else {
    storage_config.storage_size = sizeof( task_storage[ i ] );
  }

  storage_in_use[ i ] = true;
  ctx->thread.stack_area_begin = storage_config.storage_area;
  ctx->thread.stack_area_size = storage_config.storage_size;
  sc = rtems_task_construct( &storage_config, id );
  ctx->stack_free_calls = storage_free_calls +
                          test_task_stack_deallocate_count() - free_calls;

  /*
   * The directive invokes the storage free handler after a failed thread
   * initialization.  Without a handler and after other errors, the storage
   * area is free after the directive call.
   */
  if (
    sc != RTEMS_SUCCESSFUL &&
    ( sc != RTEMS_UNSATISFIED || storage_free == NULL )
  ) {
    storage_in_use[ i ] = false;
  }

  return sc;
}

static void DestroyThread( ThreadCreateContext *base )
{
  size_t deallocate_count;

  deallocate_count = test_task_stack_deallocate_count();
  ( *destroy_task )( base );

  if ( storage_free == NULL ) {
    /* Nothing reports the end of the use of the storage area */
    KillZombies();
    T_eq_sz( test_task_stack_deallocate_count(), deallocate_count );
    memset( storage_in_use, 0, sizeof( storage_in_use ) );
  }
}

static void InitializeConstruct( void ( *the_storage_free )( void * ) )
{
  KillZombies();
  memset( &tc_ctx, 0, sizeof( tc_ctx ) );
  memset( storage_in_use, 0, sizeof( storage_in_use ) );
  storage_free = the_storage_free;
  tc_ctx.create = CreateByConstruct;
  TaskCreateInitialize( &tc_ctx );
  tc_ctx.stack_status = RTEMS_INVALID_SIZE;
  tc_ctx.thread.get_free_stacks = GetFreeStacks;
  destroy_task = tc_ctx.thread.destroy;
  tc_ctx.thread.destroy = DestroyThread;
  SetSelfPriority( PRIO_NORMAL );
}

/**
 * @brief Run the Classic API task creation tests defined by
 *   spec:/rtems/task/req/create-task with rtems_task_create().
 */
static void RtemsTaskValCreateConstruct_Action_0( void )
{
  InitializeCreate();
  RtemsTaskReqCreateTask_Run( &tc_ctx );
  Destroy();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with rtems_task_create().
 */
static void RtemsTaskValCreateConstruct_Action_1( void )
{
  InitializeCreate();
  ScoreThreadReqInitialize_Run( &tc_ctx.thread );
  Destroy();
}

/**
 * @brief Run the Classic API task creation tests defined by
 *   spec:/rtems/task/req/create-task with rtems_task_construct().
 */
static void RtemsTaskValCreateConstruct_Action_2( void )
{
  InitializeConstruct( StorageFree );
  RtemsTaskReqCreateTask_Run( &tc_ctx );
  Destroy();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with rtems_task_construct() and a
 *   storage free handler.
 */
static void RtemsTaskValCreateConstruct_Action_3( void )
{
  InitializeConstruct( StorageFree );
  ScoreThreadReqInitialize_Run( &tc_ctx.thread );
  Destroy();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with rtems_task_construct() and no
 *   storage free handler.
 */
static void RtemsTaskValCreateConstruct_Action_4( void )
{
  InitializeConstruct( NULL );
  ScoreThreadReqInitialize_Run( &tc_ctx.thread );
  Destroy();
}

/**
 * @fn void T_case_body_RtemsTaskValCreateConstruct( void )
 */
T_TEST_CASE( RtemsTaskValCreateConstruct )
{
  RtemsTaskValCreateConstruct_Action_0();
  RtemsTaskValCreateConstruct_Action_1();
  RtemsTaskValCreateConstruct_Action_2();
  RtemsTaskValCreateConstruct_Action_3();
  RtemsTaskValCreateConstruct_Action_4();
}

/** @} */
