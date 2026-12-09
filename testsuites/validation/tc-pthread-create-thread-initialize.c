/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CPthreadValCreateThreadInitialize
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

#include <pthread.h>
#include <string.h>
#include <rtems/test-thread-queue.h>
#include <rtems/posix/priorityimpl.h>
#include <rtems/score/schedulerimpl.h>
#include <rtems/score/threadimpl.h>

#include "tr-thread-initialize.h"
#include "ts-config.h"
#include "tx-support.h"
#include "tx-thread-create.h"

#include <rtems/test.h>

/**
 * @defgroup CPthreadValCreateThreadInitialize \
 *   spec:/c/pthread/val/create-thread-initialize
 *
 * @ingroup TestsuitesValidationPosixThreads0
 *
 * @brief Tests the delegation of the pthread_create() function to the thread
 *   initialization.
 *
 * This test case performs the following actions:
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the explicit
 *   scheduling, and an allocated stack for a thread stack size below the
 *   minimum.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the explicit
 *   scheduling, and an allocated stack for a thread stack size above the
 *   minimum.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the explicit
 *   scheduling, and the stack of the attributes object.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the inherited
 *   scheduling, and an allocated stack for a thread stack size below the
 *   minimum.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the inherited
 *   scheduling, and an allocated stack for a thread stack size above the
 *   minimum.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the inherited
 *   scheduling, and the stack of the attributes object.
 *
 * @{
 */

typedef enum {
  STACK_ALLOCATED_SMALL,
  STACK_ALLOCATED_LARGE,
  STACK_GIVEN
} StackKind;

typedef struct {
  /**
   * @brief This member contains the thread creation test context.
   */
  ThreadCreateContext base;

  /**
   * @brief This member is true, if the created thread shall inherit the
   *   scheduling of the calling thread.
   */
  bool inherit;

  /**
   * @brief This member specifies how the created thread gets its stack.
   */
  StackKind stack_kind;

  /**
   * @brief This member is true, if a thread uses the stack of the attributes
   *   object.
   */
  bool given_stack_in_use;

  /**
   * @brief This member contains the count of task stack deallocations before
   *   the test action.
   */
  size_t deallocate_count;

  /**
   * @brief This member contains the identifier of the created thread.
   */
  pthread_t thread;
} Context;

static Context tc_ctx;

#define STACK_AREA_SIZE                              \
  RTEMS_TASK_STORAGE_SIZE(                           \
    TEST_MAXIMUM_TLS_SIZE + TEST_MINIMUM_STACK_SIZE, \
    RTEMS_FLOATING_POINT                             \
  )

RTEMS_ALIGNED( RTEMS_TASK_STORAGE_ALIGNMENT )
static char stack_area[ STACK_AREA_SIZE ];

static void *Routine( void *arg )
{
  ThreadCreateBody( arg );
  return NULL;
}

static size_t GetStackSize( const Context *ctx )
{
  if ( ctx->stack_kind == STACK_ALLOCATED_SMALL ) {
    return TEST_MINIMUM_STACK_SIZE - 1;
  }

  return TEST_MINIMUM_STACK_SIZE + CPU_STACK_ALIGNMENT;
}

static void PrepareAttributes( Context *ctx, pthread_attr_t *attr )
{
  const ThreadCreateRequest *request;
  struct sched_param         param;

  request = &ctx->base.request;
  T_eq_int( pthread_attr_init( attr ), 0 );

  if ( !ctx->inherit ) {
    T_eq_int(
      pthread_attr_setinheritsched( attr, PTHREAD_EXPLICIT_SCHED ),
      0
    );
    T_eq_int( pthread_attr_setschedpolicy( attr, SCHED_FIFO ), 0 );
    memset( &param, 0, sizeof( param ) );
    param.sched_priority = _POSIX_Priority_From_core(
      request->scheduler,
      request->priority
    );
    T_eq_int( pthread_attr_setschedparam( attr, &param ), 0 );
  }

  if ( ctx->stack_kind == STACK_GIVEN ) {
    T_eq_int(
      pthread_attr_setstack( attr, stack_area, sizeof( stack_area ) ),
      0
    );
  } else {
    T_eq_int( pthread_attr_setstacksize( attr, GetStackSize( ctx ) ), 0 );
  }
}

static size_t GetAllocatedStackSize( pthread_t id )
{
  Thread_Control  *the_thread;
  ISR_lock_Context lock_context;
  size_t           size;

  the_thread = _Thread_Get( id, &lock_context );
  T_quiet_assert_not_null( the_thread );
  size = the_thread->Start.Initial_stack.size;
  _ISR_lock_ISR_enable( &lock_context );

  return size;
}

static Status_Control Create( ThreadCreateContext *base )
{
  Context            *ctx;
  pthread_attr_t      attr;
  rtems_id            runner_scheduler_id;
  rtems_id            scheduler_id;
  rtems_task_priority runner_priority;
  int                 eno;

  ctx = RTEMS_CONTAINER_OF( base, Context, base );

  /* The function cannot specify the object name */
  base->request.name = 0;

  /*
   * The function takes the home scheduler of the calling thread as the home
   * scheduler of the created thread.
   */
  runner_scheduler_id = GetSelfScheduler();
  runner_priority = GetSelfPriority();
  scheduler_id = _Scheduler_Build_id(
    _Scheduler_Get_index( base->request.scheduler )
  );

  if ( scheduler_id != runner_scheduler_id ) {
    SetSelfScheduler( scheduler_id, runner_priority );
  }

  if ( ctx->inherit ) {
    base->request.priority = _Thread_Get_executing()->Real_priority.priority;
  }

  PrepareAttributes( ctx, &attr );
  eno = pthread_create( &ctx->thread, &attr, Routine, base );
  T_eq_int( pthread_attr_destroy( &attr ), 0 );

  if ( scheduler_id != runner_scheduler_id ) {
    SetSelfScheduler( runner_scheduler_id, runner_priority );
  }

  if ( eno == 0 ) {
    if ( ctx->stack_kind == STACK_GIVEN ) {
      ctx->given_stack_in_use = true;
      base->stack_area_begin = stack_area;
      base->stack_area_size = sizeof( stack_area );
    } else {
      size_t size;

      test_task_stack_get_last(
        &base->stack_area_begin,
        &base->stack_area_size
      );

      size = GetStackSize( ctx );

      if ( size < TEST_MINIMUM_STACK_SIZE ) {
        size = TEST_MINIMUM_STACK_SIZE;
      }

      T_ge_sz( GetAllocatedStackSize( ctx->thread ), size );
    }
  }

  return STATUS_BUILD( 0, eno );
}

static void DestroyThread( ThreadCreateContext *base )
{
  Context *ctx;

  ctx = RTEMS_CONTAINER_OF( base, Context, base );
  T_eq_int( pthread_join( ctx->thread, NULL ), 0 );

  /* The stack of a joined thread is free when the zombie thread is killed */
  KillZombies();
  ctx->given_stack_in_use = false;
}

static size_t GetFreeStacks( ThreadCreateContext *base )
{
  Context *ctx;

  ctx = RTEMS_CONTAINER_OF( base, Context, base );

  if ( ctx->stack_kind == STACK_GIVEN ) {
    /* The stack free handler shall not deallocate the given stack */
    T_eq_sz( test_task_stack_deallocate_count(), ctx->deallocate_count );
    return ctx->given_stack_in_use ? 0 : 1;
  }

  return test_task_stack_free_count();
}

static void Initialize( bool inherit, StackKind stack_kind )
{
  memset( &tc_ctx, 0, sizeof( tc_ctx ) );
  tc_ctx.inherit = inherit;
  tc_ctx.stack_kind = stack_kind;
  tc_ctx.deallocate_count = test_task_stack_deallocate_count();
  tc_ctx.base.create = Create;
  tc_ctx.base.destroy = DestroyThread;
  tc_ctx.base.get_free_stacks = GetFreeStacks;
  tc_ctx.base.convert_status = TQConvertStatusPOSIX;
  tc_ctx.base.can_disable_floating_point = false;
  tc_ctx.base.can_disable_preemption = false;
  tc_ctx.base.can_disable_interrupts = false;
  ThreadCreateInitialize( &tc_ctx.base );
  SetSelfPriority( PRIO_NORMAL );
}

static void Finalize( void )
{
  ThreadCreateDestroy( &tc_ctx.base );
  RestoreRunnerPriority();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the explicit
 *   scheduling, and an allocated stack for a thread stack size below the
 *   minimum.
 */
static void CPthreadValCreateThreadInitialize_Action_0( void )
{
  Initialize( false, STACK_ALLOCATED_SMALL );
  ScoreThreadReqInitialize_Run( &tc_ctx.base );
  Finalize();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the explicit
 *   scheduling, and an allocated stack for a thread stack size above the
 *   minimum.
 */
static void CPthreadValCreateThreadInitialize_Action_1( void )
{
  Initialize( false, STACK_ALLOCATED_LARGE );
  ScoreThreadReqInitialize_Run( &tc_ctx.base );
  Finalize();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the explicit
 *   scheduling, and the stack of the attributes object.
 */
static void CPthreadValCreateThreadInitialize_Action_2( void )
{
  Initialize( false, STACK_GIVEN );
  ScoreThreadReqInitialize_Run( &tc_ctx.base );
  Finalize();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the inherited
 *   scheduling, and an allocated stack for a thread stack size below the
 *   minimum.
 */
static void CPthreadValCreateThreadInitialize_Action_3( void )
{
  Initialize( true, STACK_ALLOCATED_SMALL );
  ScoreThreadReqInitialize_Run( &tc_ctx.base );
  Finalize();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the inherited
 *   scheduling, and an allocated stack for a thread stack size above the
 *   minimum.
 */
static void CPthreadValCreateThreadInitialize_Action_4( void )
{
  Initialize( true, STACK_ALLOCATED_LARGE );
  ScoreThreadReqInitialize_Run( &tc_ctx.base );
  Finalize();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create(), the inherited
 *   scheduling, and the stack of the attributes object.
 */
static void CPthreadValCreateThreadInitialize_Action_5( void )
{
  Initialize( true, STACK_GIVEN );
  ScoreThreadReqInitialize_Run( &tc_ctx.base );
  Finalize();
}

/**
 * @fn void T_case_body_CPthreadValCreateThreadInitialize( void )
 */
T_TEST_CASE( CPthreadValCreateThreadInitialize )
{
  CPthreadValCreateThreadInitialize_Action_0();
  CPthreadValCreateThreadInitialize_Action_1();
  CPthreadValCreateThreadInitialize_Action_2();
  CPthreadValCreateThreadInitialize_Action_3();
  CPthreadValCreateThreadInitialize_Action_4();
  CPthreadValCreateThreadInitialize_Action_5();
}

/** @} */
