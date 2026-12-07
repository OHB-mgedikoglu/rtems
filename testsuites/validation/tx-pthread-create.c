/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This source file contains the implementation of the POSIX thread
 *   creation test framework.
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

#include "tx-pthread-create.h"

#include <rtems/test.h>

#include <rtems/posix/priorityimpl.h>
#include <rtems/posix/pthreadimpl.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/schedulerimpl.h>
#include <rtems/score/threadimpl.h>

#include <rtems/test-thread-queue.h>

#include "tx-support.h"

#define EVENT_RELEASE RTEMS_EVENT_1

#define RECLAIM_LIMIT 100000

size_t PthreadCreateCountInactiveThreads( void )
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

void PthreadCreateReclaimThreads( void )
{
  size_t   maximum;
  uint32_t i;

  maximum = _Objects_Get_maximum_index( &_POSIX_Threads_Information.Objects );

  for ( i = 0; PthreadCreateCountInactiveThreads() < maximum; ++i ) {
    T_assert_lt_u32( i, RECLAIM_LIMIT );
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
  rtems_id              runner_scheduler_id;
  rtems_id              scheduler_id;
  rtems_task_priority   runner_priority;
  int                   eno;
  int                   detach;

  ctx = RTEMS_CONTAINER_OF( base, PthreadCreateContext, thread );
  request = &base->request;

  if ( ctx->attr != NULL ) {
    attr = *ctx->attr;
  } else {
    T_eq_int( pthread_attr_init( &attr ), 0 );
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

  T_eq_int( pthread_attr_getdetachstate( &attr, &detach ), 0 );
  ctx->detached = ( detach == PTHREAD_CREATE_DETACHED );

  if ( attr.stackaddr != NULL ) {
    base->stack_area_begin = attr.stackaddr;
    base->stack_area_size = attr.stacksize;
  }

  ctx->thread_id = 0;
  eno = pthread_create( &ctx->thread_id, &attr, ThreadBody, ctx );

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
  rtems_task_priority   priority;

  ctx = RTEMS_CONTAINER_OF( base, PthreadCreateContext, thread );
  SendEvents( ctx->thread_id, EVENT_RELEASE );

  if ( ctx->detached ) {
    /* A detached thread with a lower priority terminates only now */
    (void) rtems_task_set_priority( ctx->thread_id, PRIO_HIGH, &priority );
  } else {
    T_eq_int( pthread_join( ctx->thread_id, NULL ), 0 );
  }

  PthreadCreateReclaimThreads();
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

void PthreadCreateInitialize( PthreadCreateContext *ctx )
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
  ctx->detached = false;
  ctx->stack_buffer_in_use = false;
  ThreadCreateInitialize( &ctx->thread );
}
