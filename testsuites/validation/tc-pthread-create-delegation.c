/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CPthreadValCreateDelegation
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
#include <string.h>
#include <rtems/test-thread-queue.h>
#include <rtems/posix/priorityimpl.h>
#include <rtems/posix/pthreadimpl.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/schedulerimpl.h>
#include <rtems/score/threadimpl.h>

#include "tr-thread-initialize.h"
#include "ts-config.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup CPthreadValCreateDelegation spec:/c/pthread/val/create-delegation
 *
 * @ingroup TestsuitesValidationPosixThreads0
 *
 * @brief Tests the delegations of the pthread_create() directive to the thread
 *   initialization.
 *
 * This test case performs the following actions:
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and the default
 *   attributes.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and an attributes
 *   object with the explicit scheduling and no stack address.
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and an attributes
 *   object with the explicit scheduling and a stack set by
 *   pthread_attr_setstack().
 *
 * - Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and an attributes
 *   object with the inherited scheduling and a stack set by
 *   pthread_attr_setstack().
 *
 * @{
 */

#if ( CPU_HARDWARE_FP == TRUE ) || ( CPU_SOFTWARE_FP == TRUE )
#define STACK_FP_SIZE CONTEXT_FP_SIZE
#else
#define STACK_FP_SIZE 0
#endif

#define STACK_SIZE \
  ( TEST_MAXIMUM_TLS_SIZE + TEST_MINIMUM_STACK_SIZE + STACK_FP_SIZE )

/*
 * This structure provides the context of the handlers which create threads
 * with pthread_create() for the thread initialization runner.
 */
typedef struct {
  /*
   * This member contains the thread creation test context.
   */
  ThreadCreateContext thread;

  /*
   * This member references the attributes object of the pthread_create()
   * calls, NULL for the default attributes.  The create handler replaces the
   * priority by the request, if the attributes object specifies the explicit
   * scheduling.
   */
  const pthread_attr_t *attr;

  /*
   * This member contains the identifier of the created thread.
   */
  pthread_t thread_id;

  /*
   * This member is true, if the created thread uses the stack buffer of the
   * attributes object.
   */
  bool stack_buffer_in_use;
} PthreadCreateContext;

#define EVENT_RELEASE RTEMS_EVENT_1

#define KILL_ZOMBIES_LIMIT 100000

#define MAX_POSIX_THREADS 1

static size_t CountInactiveThreads( void )
{
  const Chain_Control *inactive;
  const Chain_Node    *node;
  size_t               count;

  inactive = &_POSIX_Threads_Information.Objects.Inactive;
  node = _Chain_Immutable_first( inactive );
  count = 0;

  while ( node != _Chain_Immutable_tail( inactive ) ) {
    ++count;
    node = _Chain_Immutable_next( node );
  }

  return count;
}

/*
 * Waits until the system reclaimed the joined thread, so that the next
 * creation finds the only POSIX thread object inactive.
 */
static void ReclaimThreads( void )
{
  uint32_t i;

  for ( i = 0; CountInactiveThreads() < MAX_POSIX_THREADS; ++i ) {
    T_assert_lt_u32( i, KILL_ZOMBIES_LIMIT );
    KillZombies();
  }
}

static void *ThreadBody( void *arg )
{
  PthreadCreateContext *ctx;

  ctx = arg;
  ThreadCreateBody( &ctx->thread );
  ReceiveAllEvents( EVENT_RELEASE );

  return NULL;
}

static Status_Control CreateThread( ThreadCreateContext *base )
{
  PthreadCreateContext *ctx;
  ThreadCreateRequest  *request;
  pthread_attr_t        attr;
  const pthread_attr_t *call_attr;
  rtems_id              runner_scheduler_id;
  rtems_id              scheduler_id;
  rtems_task_priority   runner_priority;
  int                   eno;

  ctx = RTEMS_CONTAINER_OF( base, PthreadCreateContext, thread );
  request = &base->request;

  /*
   * The handler passes NULL for the default attributes.  It reads the default
   * values from an attributes object initialized for this purpose.
   */
  if ( ctx->attr != NULL ) {
    attr = *ctx->attr;
    call_attr = &attr;
  } else {
    T_eq_int( pthread_attr_init( &attr ), 0 );
    call_attr = NULL;
  }

  /*
   * The directive takes the home scheduler of the calling thread as the home
   * scheduler of the created thread.
   */
  runner_scheduler_id = GetSelfScheduler();
  runner_priority = GetSelfPriority();
  scheduler_id = _Scheduler_Build_id(
    _Scheduler_Get_index( request->scheduler )
  );

  if ( scheduler_id != runner_scheduler_id ) {
    SetSelfScheduler( scheduler_id, runner_priority );
  }

  if ( attr.inheritsched == PTHREAD_EXPLICIT_SCHED ) {
    attr.schedparam.sched_priority = _POSIX_Priority_From_core(
      request->scheduler,
      request->priority
    );
  } else {
    /* The directive takes the priority of the calling thread */
    request->priority = _Thread_Get_executing()->Real_priority.priority;
  }

  /* The directive cannot specify the object name */
  request->name = 0;

  if ( attr.stackaddr != NULL ) {
    base->stack_area_begin = attr.stackaddr;
    base->stack_area_size = attr.stacksize;
  }

  ctx->thread_id = 0;
  eno = pthread_create( &ctx->thread_id, call_attr, ThreadBody, ctx );

  if ( scheduler_id != runner_scheduler_id ) {
    SetSelfScheduler( runner_scheduler_id, runner_priority );
  }

  if ( eno == 0 ) {
    if ( attr.stackaddr != NULL ) {
      ctx->stack_buffer_in_use = true;
    } else {
      test_task_stack_get_last(
        &base->stack_area_begin,
        &base->stack_area_size
      );
    }
  }

  if ( ctx->attr == NULL ) {
    T_eq_int( pthread_attr_destroy( &attr ), 0 );
  }

  return STATUS_BUILD( 0, eno );
}

static void DestroyThread( ThreadCreateContext *base )
{
  PthreadCreateContext *ctx;

  ctx = RTEMS_CONTAINER_OF( base, PthreadCreateContext, thread );
  SendEvents( ctx->thread_id, EVENT_RELEASE );
  T_eq_int( pthread_join( ctx->thread_id, NULL ), 0 );

  ReclaimThreads();
  ctx->stack_buffer_in_use = false;
}

static size_t GetFreeStacks( ThreadCreateContext *base )
{
  PthreadCreateContext *ctx;
  size_t                count;

  ctx = RTEMS_CONTAINER_OF( base, PthreadCreateContext, thread );
  count = test_task_stack_free_count();

  if ( ctx->attr != NULL && ctx->attr->stackaddr != NULL ) {
    count += ctx->stack_buffer_in_use ? 0 : 1;
  }

  return count;
}

static void PthreadCreateInitialize( PthreadCreateContext *ctx )
{
  ctx->thread.create = CreateThread;
  ctx->thread.destroy = DestroyThread;
  ctx->thread.get_free_stacks = GetFreeStacks;
  ctx->thread.convert_status = TQConvertStatusPOSIX;
  ctx->thread.can_disable_floating_point = false;
  ctx->thread.can_disable_preemption = false;
  ctx->thread.can_disable_interrupts = false;
  ctx->attr = NULL;
  ctx->thread_id = 0;
  ctx->stack_buffer_in_use = false;
  ThreadCreateInitialize( &ctx->thread );
}

static PthreadCreateContext pc_ctx;

static pthread_attr_t attr;

static RTEMS_ALIGNED( CPU_STACK_ALIGNMENT ) char stack_buffer[ STACK_SIZE ];

static void PrepareAttr( bool explicit_scheduling, bool given_stack )
{
  T_eq_int( pthread_attr_init( &attr ), 0 );

  if ( explicit_scheduling ) {
    T_eq_int(
      pthread_attr_setinheritsched( &attr, PTHREAD_EXPLICIT_SCHED ),
      0
    );
    T_eq_int( pthread_attr_setschedpolicy( &attr, SCHED_FIFO ), 0 );
  } else {
    T_eq_int(
      pthread_attr_setinheritsched( &attr, PTHREAD_INHERIT_SCHED ),
      0
    );
  }

  if ( given_stack ) {
    T_eq_int(
      pthread_attr_setstack( &attr, stack_buffer, sizeof( stack_buffer ) ),
      0
    );
  }
}

static void Initialize( const pthread_attr_t *the_attr )
{
  memset( &pc_ctx, 0, sizeof( pc_ctx ) );
  PthreadCreateInitialize( &pc_ctx );
  pc_ctx.attr = the_attr;
  SetSelfPriority( PRIO_NORMAL );
}

static void Destroy( void )
{
  ThreadCreateDestroy( &pc_ctx.thread );
  RestoreRunnerPriority();

  if ( pc_ctx.attr != NULL ) {
    T_eq_int( pthread_attr_destroy( &attr ), 0 );
  }
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and the default
 *   attributes.
 */
static void CPthreadValCreateDelegation_Action_0( void )
{
  Initialize( NULL );
  ScoreThreadReqInitialize_Run( &pc_ctx.thread );
  Destroy();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and an attributes
 *   object with the explicit scheduling and no stack address.
 */
static void CPthreadValCreateDelegation_Action_1( void )
{
  PrepareAttr( true, false );
  Initialize( &attr );
  ScoreThreadReqInitialize_Run( &pc_ctx.thread );
  Destroy();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and an attributes
 *   object with the explicit scheduling and a stack set by
 *   pthread_attr_setstack().
 */
static void CPthreadValCreateDelegation_Action_2( void )
{
  PrepareAttr( true, true );
  Initialize( &attr );
  ScoreThreadReqInitialize_Run( &pc_ctx.thread );
  Destroy();
}

/**
 * @brief Run the thread initialization tests defined by
 *   spec:/score/thread/req/initialize with pthread_create() and an attributes
 *   object with the inherited scheduling and a stack set by
 *   pthread_attr_setstack().
 */
static void CPthreadValCreateDelegation_Action_3( void )
{
  PrepareAttr( false, true );
  Initialize( &attr );
  ScoreThreadReqInitialize_Run( &pc_ctx.thread );
  Destroy();
}

/**
 * @fn void T_case_body_CPthreadValCreateDelegation( void )
 */
T_TEST_CASE( CPthreadValCreateDelegation )
{
  CPthreadValCreateDelegation_Action_0();
  CPthreadValCreateDelegation_Action_1();
  CPthreadValCreateDelegation_Action_2();
  CPthreadValCreateDelegation_Action_3();
}

/** @} */
