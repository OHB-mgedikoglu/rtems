/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This source file contains the implementation of the Classic API task
 *   creation test framework.
 */

/*
 * Copyright (C) 2020, 2026 embedded brains GmbH & Co. KG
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

#include "tx-task-create.h"

#include <rtems/test.h>

#include <string.h>

#include <rtems/rtems/attrimpl.h>
#include <rtems/rtems/tasksimpl.h>
#include <rtems/score/schedulerimpl.h>
#include <rtems/score/threadimpl.h>

#include <rtems/test-thread-queue.h>

bool TaskCreateIsFloatingPoint( rtems_attribute attributes )
{
  attributes = _Attributes_Set( attributes, ATTRIBUTES_REQUIRED );
  attributes = _Attributes_Clear( attributes, ATTRIBUTES_NOT_SUPPORTED );

  return _Attributes_Is_floating_point( attributes );
}

static void TaskBody( rtems_task_argument arg )
{
  TaskCreateContext *ctx;

  ctx = (TaskCreateContext *) arg;
  ThreadCreateBody( &ctx->thread );
  SuspendSelf();
}

static Status_Control TaskCreateThread( ThreadCreateContext *base )
{
  TaskCreateContext         *ctx;
  const ThreadCreateRequest *request;
  rtems_task_config          config;
  rtems_status_code          sc;
  rtems_id                   runner_scheduler_id;
  rtems_id                   scheduler_id;
  rtems_task_priority        runner_priority;

  ctx = RTEMS_CONTAINER_OF( base, TaskCreateContext, thread );
  request = &base->request;

  if ( ctx->config != NULL ) {
    config = *ctx->config;
  } else {
    memset( &config, 0, sizeof( config ) );
  }

  config.name = request->name;
  config.initial_priority = _RTEMS_Priority_From_core(
    request->scheduler,
    request->priority
  );
  config.maximum_thread_local_storage_size = TEST_MAXIMUM_TLS_SIZE;
  config.initial_modes &= ~( RTEMS_PREEMPT_MASK | RTEMS_INTERRUPT_MASK );

  if ( request->preemptible ) {
    config.initial_modes |= RTEMS_PREEMPT;
  } else {
    config.initial_modes |= RTEMS_NO_PREEMPT;
  }

  if ( request->interrupts_disabled ) {
    config.initial_modes |= RTEMS_INTERRUPT_LEVEL( 1 );
  }

  config.attributes &= ~RTEMS_FLOATING_POINT;

  if ( request->floating_point ) {
    config.attributes |= RTEMS_FLOATING_POINT;
  }

  /*
   * The directives take the home scheduler of the calling task as the home
   * scheduler of the created task.
   */
  runner_scheduler_id = GetSelfScheduler();
  runner_priority = GetSelfPriority();
  scheduler_id = _Scheduler_Build_id(
    _Scheduler_Get_index( request->scheduler )
  );

  if ( scheduler_id != runner_scheduler_id ) {
    SetSelfScheduler( scheduler_id, runner_priority );
  }

  ctx->thread_id = INVALID_ID;
  sc = ( *ctx->create )( ctx, &config, &ctx->thread_id );

  if ( scheduler_id != runner_scheduler_id ) {
    SetSelfScheduler( runner_scheduler_id, runner_priority );
  }

  if ( sc == RTEMS_SUCCESSFUL ) {
    StartTask( ctx->thread_id, TaskBody, ctx );
  }

  return STATUS_BUILD( sc, 0 );
}

static void TaskDestroyThread( ThreadCreateContext *base )
{
  TaskCreateContext *ctx;

  ctx = RTEMS_CONTAINER_OF( base, TaskCreateContext, thread );
  DeleteTask( ctx->thread_id );
  ctx->thread_id = INVALID_ID;
}

static size_t TaskGetFreeStacks( ThreadCreateContext *base )
{
  (void) base;

  return test_task_stack_free_count();
}

void TaskCreateInitialize( TaskCreateContext *ctx )
{
  ctx->thread.get_free_stacks = TaskGetFreeStacks;
  ctx->thread.create = TaskCreateThread;
  ctx->thread.destroy = TaskDestroyThread;
  ctx->thread.convert_status = TQConvertStatusClassic;
#if CPU_ALL_TASKS_ARE_FP == TRUE
  ctx->thread.can_disable_floating_point = false;
#else
  ctx->thread.can_disable_floating_point = true;
#endif
  ctx->thread.can_disable_preemption = true;
  ctx->thread.can_disable_interrupts = true;
  ctx->config = NULL;
  ctx->thread_id = INVALID_ID;
  ctx->stack_rejected = false;
  ctx->stack_status = RTEMS_SUCCESSFUL;
  ThreadCreateInitialize( &ctx->thread );
}
