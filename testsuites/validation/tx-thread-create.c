/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This source file contains the implementation of the thread creation
 *   test framework.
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

#include "tx-thread-create.h"

#include <rtems/test.h>

#include <string.h>

#include <rtems/score/isrlevel.h>
#include <rtems/score/schedulerimpl.h>
#include <rtems/score/smpimpl.h>
#include <rtems/score/threadimpl.h>

#define TLS_DATA_VALUE 0x5a5a

static _Thread_local int tls_data = TLS_DATA_VALUE;

static _Thread_local int tls_bss;

static volatile double double_a = 3.0;

static volatile double double_b = 0.5;

static RTEMS_NO_INLINE double UseFloatingPointUnit( void )
{
  /* The operands and the result have an exact representation */
  return double_a * double_b + double_a / double_b;
}

void ThreadCreateInitialize( ThreadCreateContext *ctx )
{
  ctx->runner_id = rtems_task_self();
  ThreadCreateReset( ctx );
}

void ThreadCreateDestroy( ThreadCreateContext *ctx )
{
  (void) ctx;
}

void ThreadCreateReset( ThreadCreateContext *ctx )
{
  ctx->stack_area_begin = NULL;
  ctx->stack_area_size = 0;
  memset( &ctx->observation, 0, sizeof( ctx->observation ) );
}

void ThreadCreateBody( ThreadCreateContext *ctx )
{
  ThreadCreateObservation *obs;
  Thread_Control          *executing;
  volatile int             stack_object;

  obs = &ctx->observation;
  executing = _Thread_Get_executing();
  obs->isr_level = _ISR_Get_level();
  obs->priority = _Thread_Get_priority( executing );
  obs->home_scheduler = _Thread_Scheduler_get_home( executing );
  obs->home_scheduler_node = _Thread_Scheduler_get_home_node( executing ) ==
    _Thread_Scheduler_get_node_by_index(
      executing,
      _Scheduler_Get_index( obs->home_scheduler )
    );
  obs->floating_point = executing->is_fp;
  obs->preemptible = executing->is_preemptible;
  obs->tls_data = tls_data;
  obs->tls_bss = tls_bss;
  obs->stack_begin = executing->Start.Initial_stack.area;
  obs->stack_size = executing->Start.Initial_stack.size;
  stack_object = 0;
  obs->stack_object = RTEMS_DEVOLATILE( int *, &stack_object );
  obs->tls_object = &tls_data;
#if ( CPU_HARDWARE_FP == TRUE ) || ( CPU_SOFTWARE_FP == TRUE )
  obs->fp_context = executing->fp_context;
#endif

  /*
   * A thread which reuses the thread-local storage area of this thread
   * without an initialization observes these values.
   */
  tls_data = 0;
  tls_bss = TLS_DATA_VALUE;

  /*
   * The use of the floating-point unit by a thread without a floating-point
   * context may result in an unrecoverable fatal error.
   */
  if ( ctx->request.floating_point ) {
    obs->floating_point_result = UseFloatingPointUnit();
  }

  obs->ran = true;
  SendEvents( ctx->runner_id, RTEMS_EVENT_0 );
}

void ThreadCreateWait( ThreadCreateContext *ctx )
{
  ReceiveAllEvents( RTEMS_EVENT_0 );
  T_true( ctx->observation.ran );
}

int ThreadCreateExpectedTLSData( void )
{
  return TLS_DATA_VALUE;
}

bool ThreadCreateIsNonPreemptModeSupported( const Scheduler_Control *scheduler )
{
#if defined( RTEMS_SMP )
  return _Scheduler_Is_non_preempt_mode_supported( scheduler );
#else
  (void) scheduler;
  return true;
#endif
}

bool ThreadCreateNeedsIPIs( void )
{
#if defined( RTEMS_SMP )
  return _SMP_Need_inter_processor_interrupts();
#else
  return false;
#endif
}

bool ThreadCreateHasRobustDispatch( void )
{
#if CPU_ENABLE_ROBUST_THREAD_DISPATCH == TRUE
  return true;
#else
  return false;
#endif
}

bool ThreadCreateIsAccepted(
  const Scheduler_Control *scheduler,
  bool                     preemptible,
  bool                     interrupts_disabled
)
{
  if ( !preemptible && !ThreadCreateIsNonPreemptModeSupported( scheduler ) ) {
    return false;
  }

  if (
    interrupts_disabled &&
    ( ThreadCreateHasRobustDispatch() || ThreadCreateNeedsIPIs() )
  ) {
    return false;
  }

  return true;
}
