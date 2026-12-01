/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup ScoreThreadReqInitialize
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

#include <rtems/rtems/tasksimpl.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/context.h>
#include <rtems/score/objectimpl.h>
#include <rtems/score/schedulerimpl.h>
#include <rtems/score/threadimpl.h>
#include <rtems/score/tls.h>

#include "tr-thread-initialize.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup ScoreThreadReqInitialize spec:/score/thread/req/initialize
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationOneCpu0
 * @ingroup TestsuitesValidationPosixThreads0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement.
 *
 * @{
 */

typedef struct {
  uint64_t Skip : 1;
  uint64_t Pre_FPContext_NA : 1;
  uint64_t Pre_RobustDispatch_NA : 1;
  uint64_t Pre_IPI_NA : 1;
  uint64_t Pre_Scheduler_NA : 1;
  uint64_t Pre_NonPreempt_NA : 1;
  uint64_t Pre_FloatingPoint_NA : 1;
  uint64_t Pre_Preempt_NA : 1;
  uint64_t Pre_IntLvl_NA : 1;
  uint64_t Pre_CreateExt_NA : 1;
  uint64_t Post_Status : 2;
  uint64_t Post_Object : 2;
  uint64_t Post_Free : 2;
  uint64_t Post_Priority : 1;
  uint64_t Post_HomeScheduler : 1;
  uint64_t Post_FloatingPoint : 2;
  uint64_t Post_FPThread : 2;
  uint64_t Post_Preempt : 2;
  uint64_t Post_IntLvl : 2;
  uint64_t Post_TLS : 1;
  uint64_t Post_Stack : 2;
  uint64_t Post_CreateNew : 2;
  uint64_t Post_DeleteNew : 2;
} ScoreThreadReqInitialize_Entry;

/**
 * @brief Test context for spec:/score/thread/req/initialize test case.
 */
typedef struct {
  /**
   * @brief This member contains the status of the directive call.
   */
  Status_Control status;

  /**
   * @brief This member is true, while the user extensions count the calls.
   */
  bool active;

  /**
   * @brief This member specifies the return value of the first thread create
   *   user extension.
   */
  bool create_extension_status;

  /**
   * @brief This member references the thread which the first user extension
   *   call saw.
   */
  Thread_Control *thread;

  /**
   * @brief This member contains the object identifier of the thread which the
   *   first user extension call saw.
   */
  rtems_id thread_id;

  /**
   * @brief This member counts the thread create user extension calls.
   */
  uint32_t create_extension_calls;

  /**
   * @brief This member counts the thread delete user extension calls.
   */
  uint32_t delete_extension_calls;

  /**
   * @brief This member contains the count of free stack areas before the
   *   directive call.
   */
  size_t free_stacks_before;

  /**
   * @brief This member contains the count of free stack areas after the
   *   directive call.
   */
  size_t free_stacks_after;

  /**
   * @brief This member references a scheduler other than the first scheduler
   *   of the scheduler table which owns at least one processor, if one exists,
   *   otherwise it is NULL.
   */
  const Scheduler_Control *other_scheduler;

  /**
   * @brief This member contains the identifiers of the extension sets.
   */
  rtems_id extension_ids[ 2 ];

  /**
   * @brief This member contains a copy of the corresponding
   *   ScoreThreadReqInitialize_Run() parameter.
   */
  ThreadCreateContext *tc_ctx;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 9 ];

    /**
     * @brief If this member is true, then the test action loop is executed.
     */
    bool in_action_loop;

    /**
     * @brief This member contains the next transition map index.
     */
    size_t index;

    /**
     * @brief This member contains the current transition map entry.
     */
    ScoreThreadReqInitialize_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} ScoreThreadReqInitialize_Context;

static ScoreThreadReqInitialize_Context ScoreThreadReqInitialize_Instance;

static const char *const ScoreThreadReqInitialize_PreDesc_FPContext[] =
  { "Dedicated", "None", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_RobustDispatch[] =
  { "Yes", "No", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_IPI[] =
  { "Needed", "NotNeeded", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_Scheduler[] =
  { "First", "Other", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_NonPreempt[] =
  { "Supported", "Unsupported", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_FloatingPoint[] =
  { "Yes", "No", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_Preempt[] =
  { "Yes", "No", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_IntLvl[] =
  { "Zero", "Positive", "NA" };

static const char *const ScoreThreadReqInitialize_PreDesc_CreateExt[] =
  { "Ok", "Error", "NA" };

static const char *const *const ScoreThreadReqInitialize_PreDesc[] = {
  ScoreThreadReqInitialize_PreDesc_FPContext,
  ScoreThreadReqInitialize_PreDesc_RobustDispatch,
  ScoreThreadReqInitialize_PreDesc_IPI,
  ScoreThreadReqInitialize_PreDesc_Scheduler,
  ScoreThreadReqInitialize_PreDesc_NonPreempt,
  ScoreThreadReqInitialize_PreDesc_FloatingPoint,
  ScoreThreadReqInitialize_PreDesc_Preempt,
  ScoreThreadReqInitialize_PreDesc_IntLvl,
  ScoreThreadReqInitialize_PreDesc_CreateExt,
  NULL
};

typedef ScoreThreadReqInitialize_Context Context;

static void RecordThread( Context *ctx, Thread_Control *the_thread )
{
  if ( ctx->thread == NULL ) {
    ctx->thread = the_thread;
    ctx->thread_id = the_thread->Object.id;
  }
}

static bool IsInactive( const Context *ctx )
{
  const Objects_Information *information;
  const Chain_Node          *node;

  information = _Objects_Get_information_id( ctx->thread_id );
  node = _Chain_Immutable_first( &information->Inactive );

  while ( !_Chain_Is_tail( &information->Inactive, node ) ) {
    if ( node == &ctx->thread->Object.Node ) {
      return true;
    }

    node = _Chain_Immutable_next( node );
  }

  return false;
}

static uintptr_t GetStackAreaBegin( const Context *ctx )
{
  return (uintptr_t) ctx->tc_ctx->stack_area_begin;
}

static uintptr_t GetStackAreaEnd( const Context *ctx )
{
  return RTEMS_ALIGN_DOWN(
    GetStackAreaBegin( ctx ) + ctx->tc_ctx->stack_area_size,
    CPU_STACK_ALIGNMENT
  );
}

static void SetRequestScheduler(
  Context                 *ctx,
  const Scheduler_Control *scheduler
)
{
  bool valid;

  ctx->tc_ctx->request.scheduler = scheduler;
  ctx->tc_ctx->request.priority = _RTEMS_Priority_To_core(
    scheduler,
    PRIO_HIGH,
    &valid
  );
  T_quiet_true( valid );
}

static bool ThreadCreate( rtems_tcb *executing, rtems_tcb *created )
{
  Context *ctx;

  (void) executing;
  (void) created;

  ctx = &ScoreThreadReqInitialize_Instance;

  if ( !ctx->active ) {
    return true;
  }

  RecordThread( ctx, created );
  ++ctx->create_extension_calls;
  return ctx->create_extension_status;
}

static bool SecondThreadCreate( rtems_tcb *executing, rtems_tcb *created )
{
  Context *ctx;

  (void) executing;
  (void) created;

  ctx = &ScoreThreadReqInitialize_Instance;

  if ( ctx->active ) {
    ++ctx->create_extension_calls;
  }

  return true;
}

static void ThreadDelete( rtems_tcb *executing, rtems_tcb *deleted )
{
  Context *ctx;

  (void) executing;

  ctx = &ScoreThreadReqInitialize_Instance;

  if ( !ctx->active ) {
    return;
  }

  RecordThread( ctx, deleted );

  if ( deleted == ctx->thread ) {
    ++ctx->delete_extension_calls;
  }
}

static const rtems_extensions_table extensions[] = {
  { .thread_create = ThreadCreate, .thread_delete = ThreadDelete },
  { .thread_create = SecondThreadCreate, .thread_delete = ThreadDelete }
};

static void ScoreThreadReqInitialize_Pre_FPContext_Prepare(
  ScoreThreadReqInitialize_Context      *ctx,
  ScoreThreadReqInitialize_Pre_FPContext state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_FPContext_Dedicated: {
      /*
       * Where threads have a dedicated floating-point context.
       */
      if ( CONTEXT_FP_SIZE == 0 ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_FPContext_None: {
      /*
       * Where threads have no dedicated floating-point context.
       */
      if ( CONTEXT_FP_SIZE > 0 ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_FPContext_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_RobustDispatch_Prepare(
  ScoreThreadReqInitialize_Context           *ctx,
  ScoreThreadReqInitialize_Pre_RobustDispatch state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_RobustDispatch_Yes: {
      /*
       * Where the CPU port enables the robust thread dispatching.
       */
      if ( !ThreadCreateHasRobustDispatch() ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_RobustDispatch_No: {
      /*
       * Where the CPU port does not enable the robust thread dispatching.
       */
      if ( ThreadCreateHasRobustDispatch() ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_RobustDispatch_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_IPI_Prepare(
  ScoreThreadReqInitialize_Context *ctx,
  ScoreThreadReqInitialize_Pre_IPI  state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_IPI_Needed: {
      /*
       * Where the system needs inter-processor interrupts.
       */
      if ( !ThreadCreateNeedsIPIs() ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_IPI_NotNeeded: {
      /*
       * Where the system does not need inter-processor interrupts.
       */
      if ( ThreadCreateNeedsIPIs() ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_IPI_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_Scheduler_Prepare(
  ScoreThreadReqInitialize_Context      *ctx,
  ScoreThreadReqInitialize_Pre_Scheduler state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_Scheduler_First: {
      /*
       * While the home scheduler specified by the directive call is the first
       * scheduler of the scheduler table.
       */
      SetRequestScheduler( ctx, &_Scheduler_Table[ 0 ] );
      break;
    }

    case ScoreThreadReqInitialize_Pre_Scheduler_Other: {
      /*
       * While the home scheduler specified by the directive call is not the
       * first scheduler of the scheduler table.
       */
      if ( ctx->other_scheduler == NULL ) {
        ctx->Map.skip = true;
      } else {
        SetRequestScheduler( ctx, ctx->other_scheduler );
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_Scheduler_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_NonPreempt_Prepare(
  ScoreThreadReqInitialize_Context       *ctx,
  ScoreThreadReqInitialize_Pre_NonPreempt state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_NonPreempt_Supported: {
      /*
       * While the home scheduler specified by the directive call supports the
       * no-preempt mode.
       */
      if ( !ThreadCreateIsNonPreemptModeSupported(
             ctx->tc_ctx->request.scheduler
           ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_NonPreempt_Unsupported: {
      /*
       * While the home scheduler specified by the directive call does not
       * support the no-preempt mode.
       */
      if (
        ThreadCreateIsNonPreemptModeSupported( ctx->tc_ctx->request.scheduler )
      ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreThreadReqInitialize_Pre_NonPreempt_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_FloatingPoint_Prepare(
  ScoreThreadReqInitialize_Context          *ctx,
  ScoreThreadReqInitialize_Pre_FloatingPoint state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_FloatingPoint_Yes: {
      /*
       * While the thread is configured to be a floating-point thread.
       */
      ctx->tc_ctx->request.floating_point = true;
      break;
    }

    case ScoreThreadReqInitialize_Pre_FloatingPoint_No: {
      /*
       * While the thread is configured to be not a floating-point thread.
       */
      if ( !ctx->tc_ctx->can_disable_floating_point ) {
        ctx->Map.skip = true;
      }

      ctx->tc_ctx->request.floating_point = false;
      break;
    }

    case ScoreThreadReqInitialize_Pre_FloatingPoint_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_Preempt_Prepare(
  ScoreThreadReqInitialize_Context    *ctx,
  ScoreThreadReqInitialize_Pre_Preempt state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_Preempt_Yes: {
      /*
       * While the thread is configured to be preemptible.
       */
      ctx->tc_ctx->request.preemptible = true;
      break;
    }

    case ScoreThreadReqInitialize_Pre_Preempt_No: {
      /*
       * While the thread is configured to be not preemptible.
       */
      if ( !ctx->tc_ctx->can_disable_preemption ) {
        ctx->Map.skip = true;
      }

      ctx->tc_ctx->request.preemptible = false;
      break;
    }

    case ScoreThreadReqInitialize_Pre_Preempt_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_IntLvl_Prepare(
  ScoreThreadReqInitialize_Context   *ctx,
  ScoreThreadReqInitialize_Pre_IntLvl state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_IntLvl_Zero: {
      /*
       * While the thread is configured to start with an interrupt level of
       * zero.
       */
      ctx->tc_ctx->request.interrupts_disabled = false;
      break;
    }

    case ScoreThreadReqInitialize_Pre_IntLvl_Positive: {
      /*
       * While the thread is configured to start with a positive interrupt
       * level.
       */
      if ( !ctx->tc_ctx->can_disable_interrupts ) {
        ctx->Map.skip = true;
      }

      ctx->tc_ctx->request.interrupts_disabled = true;
      break;
    }

    case ScoreThreadReqInitialize_Pre_IntLvl_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Pre_CreateExt_Prepare(
  ScoreThreadReqInitialize_Context      *ctx,
  ScoreThreadReqInitialize_Pre_CreateExt state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Pre_CreateExt_Ok: {
      /*
       * While no thread create user extension returns false for the thread.
       */
      ctx->create_extension_status = true;
      break;
    }

    case ScoreThreadReqInitialize_Pre_CreateExt_Error: {
      /*
       * While a thread create user extension returns false for the thread.
       */
      ctx->create_extension_status = false;
      break;
    }

    case ScoreThreadReqInitialize_Pre_CreateExt_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_Status_Check(
  ScoreThreadReqInitialize_Context    *ctx,
  ScoreThreadReqInitialize_Post_Status state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_Status_Ok: {
      /*
       * The return status of the directive call shall be derived from
       * STATUS_SUCCESSFUL.
       */
      T_eq_int(
        ctx->status,
        ( *ctx->tc_ctx->convert_status )( STATUS_SUCCESSFUL )
      );
      break;
    }

    case ScoreThreadReqInitialize_Post_Status_Unsat: {
      /*
       * The return status of the directive call shall be derived from
       * STATUS_UNSATISFIED.
       */
      T_eq_int(
        ctx->status,
        ( *ctx->tc_ctx->convert_status )( STATUS_UNSATISFIED )
      );
      break;
    }

    case ScoreThreadReqInitialize_Post_Status_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_Object_Check(
  ScoreThreadReqInitialize_Context    *ctx,
  ScoreThreadReqInitialize_Post_Object state
)
{
  T_ne_u32( ctx->thread_id, 0 );
  T_not_null( ctx->thread );

  switch ( state ) {
    case ScoreThreadReqInitialize_Post_Object_Open: {
      /*
       * The object of the initialized thread shall be opened with the object
       * name specified by the directive call.
       */
      T_eq_ptr( GetThread( ctx->thread_id ), ctx->thread );
      T_eq_u32( ctx->thread->Object.name.name_u32, ctx->tc_ctx->request.name );
      break;
    }

    case ScoreThreadReqInitialize_Post_Object_Closed: {
      /*
       * The object of the thread shall be closed.
       */
      T_null( GetThread( ctx->thread_id ) );
      break;
    }

    case ScoreThreadReqInitialize_Post_Object_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_Free_Check(
  ScoreThreadReqInitialize_Context  *ctx,
  ScoreThreadReqInitialize_Post_Free state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_Free_Yes: {
      /*
       * The object of the thread shall be freed.
       */
      T_true( IsInactive( ctx ) );
      break;
    }

    case ScoreThreadReqInitialize_Post_Free_No: {
      /*
       * The object of the initialized thread shall not be freed.
       */
      T_false( IsInactive( ctx ) );
      break;
    }

    case ScoreThreadReqInitialize_Post_Free_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_Priority_Check(
  ScoreThreadReqInitialize_Context      *ctx,
  ScoreThreadReqInitialize_Post_Priority state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_Priority_Request: {
      /*
       * The priority of the initialized thread shall be the priority specified
       * by the directive call.
       */
      T_eq_u64(
        ctx->tc_ctx->observation.priority,
        ctx->tc_ctx->request.priority
      );
      break;
    }

    case ScoreThreadReqInitialize_Post_Priority_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_HomeScheduler_Check(
  ScoreThreadReqInitialize_Context           *ctx,
  ScoreThreadReqInitialize_Post_HomeScheduler state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_HomeScheduler_Request: {
      /*
       * The home scheduler of the initialized thread shall be the home
       * scheduler specified by the directive call.
       */
      T_eq_ptr(
        ctx->tc_ctx->observation.home_scheduler,
        ctx->tc_ctx->request.scheduler
      );
      T_true( ctx->tc_ctx->observation.home_scheduler_node );
      break;
    }

    case ScoreThreadReqInitialize_Post_HomeScheduler_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_FloatingPoint_Check(
  ScoreThreadReqInitialize_Context           *ctx,
  ScoreThreadReqInitialize_Post_FloatingPoint state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_FloatingPoint_Context: {
      /*
       * The thread initialization shall allocate the floating-point context of
       * the initialized thread at the end of the stack area which the
       * directive call provided.
       */
      T_eq_sz(
        ctx->tc_ctx->observation.stack_size,
        GetStackAreaEnd( ctx ) - GetStackAreaBegin( ctx ) - CONTEXT_FP_SIZE -
          _TLS_Get_allocation_size()
      );
      T_eq_uptr(
        (uintptr_t) ctx->tc_ctx->observation.fp_context,
        GetStackAreaEnd( ctx ) - CONTEXT_FP_SIZE
      );
      break;
    }

    case ScoreThreadReqInitialize_Post_FloatingPoint_None: {
      /*
       * The thread initialization shall not allocate a floating-point context
       * in the stack area which the directive call provided.
       */
      T_eq_sz(
        ctx->tc_ctx->observation.stack_size,
        GetStackAreaEnd( ctx ) - GetStackAreaBegin( ctx ) -
          _TLS_Get_allocation_size()
      );
      break;
    }

    case ScoreThreadReqInitialize_Post_FloatingPoint_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_FPThread_Check(
  ScoreThreadReqInitialize_Context      *ctx,
  ScoreThreadReqInitialize_Post_FPThread state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_FPThread_Yes: {
      /*
       * The initialized thread shall be a floating-point thread.
       */
      T_true( ctx->tc_ctx->observation.floating_point );
      T_true(
        ctx->tc_ctx->observation.floating_point_result ==
        THREAD_CREATE_FLOATING_POINT_RESULT
      );
      break;
    }

    case ScoreThreadReqInitialize_Post_FPThread_No: {
      /*
       * The initialized thread shall not be a floating-point thread.
       */
      T_false( ctx->tc_ctx->observation.floating_point );
      break;
    }

    case ScoreThreadReqInitialize_Post_FPThread_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_Preempt_Check(
  ScoreThreadReqInitialize_Context     *ctx,
  ScoreThreadReqInitialize_Post_Preempt state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_Preempt_Yes: {
      /*
       * The initialized thread shall be preemptible.
       */
      T_true( ctx->tc_ctx->observation.preemptible );
      break;
    }

    case ScoreThreadReqInitialize_Post_Preempt_No: {
      /*
       * The initialized thread shall not be preemptible.
       */
      T_false( ctx->tc_ctx->observation.preemptible );
      break;
    }

    case ScoreThreadReqInitialize_Post_Preempt_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_IntLvl_Check(
  ScoreThreadReqInitialize_Context    *ctx,
  ScoreThreadReqInitialize_Post_IntLvl state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_IntLvl_Zero: {
      /*
       * The initialized thread shall start with an interrupt level of zero.
       */
      T_eq_u32( ctx->tc_ctx->observation.isr_level, 0 );
      break;
    }

    case ScoreThreadReqInitialize_Post_IntLvl_Positive: {
      /*
       * The initialized thread shall start with a positive interrupt level.
       */
      T_ne_u32( ctx->tc_ctx->observation.isr_level, 0 );
      break;
    }

    case ScoreThreadReqInitialize_Post_IntLvl_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_TLS_Check(
  ScoreThreadReqInitialize_Context *ctx,
  ScoreThreadReqInitialize_Post_TLS state
)
{
  uintptr_t tls_begin;
  uintptr_t tls_object;

  switch ( state ) {
    case ScoreThreadReqInitialize_Post_TLS_Initialized: {
      /*
       * The TLS area of the initialized thread shall be in the stack area
       * which the directive call provided and the TLS objects of the thread
       * shall have their initial values when the thread begins execution.
       */
      tls_begin = GetStackAreaBegin( ctx ) +
                  ctx->tc_ctx->observation.stack_size;
      tls_object = (uintptr_t) ctx->tc_ctx->observation.tls_object;
      T_ge_uptr( tls_object, tls_begin );
      T_lt_uptr( tls_object, tls_begin + _TLS_Get_allocation_size() );
      T_eq_int(
        ctx->tc_ctx->observation.tls_data,
        ThreadCreateExpectedTLSData()
      );
      T_eq_int( ctx->tc_ctx->observation.tls_bss, 0 );
      break;
    }

    case ScoreThreadReqInitialize_Post_TLS_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_Stack_Check(
  ScoreThreadReqInitialize_Context   *ctx,
  ScoreThreadReqInitialize_Post_Stack state
)
{
  uintptr_t stack_object;

  switch ( state ) {
    case ScoreThreadReqInitialize_Post_Stack_Used: {
      /*
       * The initialized thread shall use the stack area which the directive
       * call provided.
       */
      T_eq_sz( ctx->free_stacks_after + 1, ctx->free_stacks_before );
      T_eq_uptr(
        (uintptr_t) ctx->tc_ctx->observation.stack_begin,
        GetStackAreaBegin( ctx )
      );
      stack_object = (uintptr_t) ctx->tc_ctx->observation.stack_object;
      T_ge_uptr( stack_object, GetStackAreaBegin( ctx ) );
      T_lt_uptr(
        stack_object,
        GetStackAreaBegin( ctx ) + ctx->tc_ctx->observation.stack_size
      );
      break;
    }

    case ScoreThreadReqInitialize_Post_Stack_Freed: {
      /*
       * The stack area which the directive call provided shall be freed by the
       * stack free handler of the directive.
       */
      T_eq_sz( ctx->free_stacks_after, ctx->free_stacks_before );
      break;
    }

    case ScoreThreadReqInitialize_Post_Stack_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_CreateNew_Check(
  ScoreThreadReqInitialize_Context       *ctx,
  ScoreThreadReqInitialize_Post_CreateNew state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_CreateNew_All: {
      /*
       * The thread create user extensions shall be invoked for the thread.
       */
      T_eq_u32( ctx->create_extension_calls, 2 );
      break;
    }

    case ScoreThreadReqInitialize_Post_CreateNew_UpToFailing: {
      /*
       * The thread create user extensions shall be invoked for the thread up
       * to the extension which returned false.
       */
      T_eq_u32( ctx->create_extension_calls, 1 );
      break;
    }

    case ScoreThreadReqInitialize_Post_CreateNew_Nop: {
      /*
       * The thread create user extensions shall not be invoked for the thread.
       */
      T_eq_u32( ctx->create_extension_calls, 0 );
      break;
    }

    case ScoreThreadReqInitialize_Post_CreateNew_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Post_DeleteNew_Check(
  ScoreThreadReqInitialize_Context       *ctx,
  ScoreThreadReqInitialize_Post_DeleteNew state
)
{
  switch ( state ) {
    case ScoreThreadReqInitialize_Post_DeleteNew_All: {
      /*
       * The thread delete user extensions shall be invoked for the thread.
       */
      T_eq_u32( ctx->delete_extension_calls, 2 );
      break;
    }

    case ScoreThreadReqInitialize_Post_DeleteNew_Nop: {
      /*
       * The thread delete user extensions shall not be invoked for the thread.
       */
      T_eq_u32( ctx->delete_extension_calls, 0 );
      break;
    }

    case ScoreThreadReqInitialize_Post_DeleteNew_NA:
      break;
  }
}

static void ScoreThreadReqInitialize_Setup(
  ScoreThreadReqInitialize_Context *ctx
)
{
  rtems_status_code sc;

  ctx->other_scheduler = NULL;

  #if defined( RTEMS_SMP )
  for ( size_t i = 1; i < _Scheduler_Count; ++i ) {
    if ( _Scheduler_Get_processor_count( &_Scheduler_Table[ i ] ) > 0 ) {
      ctx->other_scheduler = &_Scheduler_Table[ i ];
      break;
    }
  }
  #endif

  sc = rtems_extension_create(
    rtems_build_name( 'T', 'C', 'R', '1' ),
    &extensions[ 0 ],
    &ctx->extension_ids[ 0 ]
  );
  T_rsc_success( sc );

  sc = rtems_extension_create(
    rtems_build_name( 'T', 'C', 'R', '2' ),
    &extensions[ 1 ],
    &ctx->extension_ids[ 1 ]
  );
  T_rsc_success( sc );
}

static void ScoreThreadReqInitialize_Setup_Wrap( void *arg )
{
  ScoreThreadReqInitialize_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  ScoreThreadReqInitialize_Setup( ctx );
}

static void ScoreThreadReqInitialize_Teardown(
  ScoreThreadReqInitialize_Context *ctx
)
{
  rtems_status_code sc;

  sc = rtems_extension_delete( ctx->extension_ids[ 0 ] );
  T_rsc_success( sc );

  sc = rtems_extension_delete( ctx->extension_ids[ 1 ] );
  T_rsc_success( sc );
}

static void ScoreThreadReqInitialize_Teardown_Wrap( void *arg )
{
  ScoreThreadReqInitialize_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  ScoreThreadReqInitialize_Teardown( ctx );
}

static void ScoreThreadReqInitialize_Prepare(
  ScoreThreadReqInitialize_Context *ctx
)
{
  KillZombies();
  ctx->status = STATUS_UNSATISFIED;
  ThreadCreateReset( ctx->tc_ctx );
  ctx->tc_ctx->request.name = rtems_build_name( 'T', 'C', 'R', 'T' );
  ctx->active = true;
}

static void ScoreThreadReqInitialize_Action(
  ScoreThreadReqInitialize_Context *ctx
)
{
  ctx->thread = NULL;
  ctx->thread_id = 0;
  ctx->create_extension_calls = 0;
  ctx->delete_extension_calls = 0;
  ctx->free_stacks_before = ( *ctx->tc_ctx->get_free_stacks )( ctx->tc_ctx );
  ctx->status = ( *ctx->tc_ctx->create )( ctx->tc_ctx );
  ctx->free_stacks_after = ( *ctx->tc_ctx->get_free_stacks )( ctx->tc_ctx );
  ctx->active = false;

  if ( ctx->status == ( *ctx->tc_ctx->convert_status )( STATUS_SUCCESSFUL ) ) {
    ThreadCreateWait( ctx->tc_ctx );
  }
}

static void ScoreThreadReqInitialize_Cleanup(
  ScoreThreadReqInitialize_Context *ctx
)
{
  if ( ctx->status == ( *ctx->tc_ctx->convert_status )( STATUS_SUCCESSFUL ) ) {
    ( *ctx->tc_ctx->destroy )( ctx->tc_ctx );
  }
}

/* clang-format off */

static const ScoreThreadReqInitialize_Entry
ScoreThreadReqInitialize_Entries[] = {
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Unsat,
    ScoreThreadReqInitialize_Post_Object_Closed,
    ScoreThreadReqInitialize_Post_Free_Yes,
    ScoreThreadReqInitialize_Post_Priority_NA,
    ScoreThreadReqInitialize_Post_HomeScheduler_NA,
    ScoreThreadReqInitialize_Post_FloatingPoint_NA,
    ScoreThreadReqInitialize_Post_FPThread_NA,
    ScoreThreadReqInitialize_Post_Preempt_NA,
    ScoreThreadReqInitialize_Post_IntLvl_NA,
    ScoreThreadReqInitialize_Post_TLS_NA,
    ScoreThreadReqInitialize_Post_Stack_Freed,
    ScoreThreadReqInitialize_Post_CreateNew_Nop,
    ScoreThreadReqInitialize_Post_DeleteNew_All },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Unsat,
    ScoreThreadReqInitialize_Post_Object_Closed,
    ScoreThreadReqInitialize_Post_Free_Yes,
    ScoreThreadReqInitialize_Post_Priority_NA,
    ScoreThreadReqInitialize_Post_HomeScheduler_NA,
    ScoreThreadReqInitialize_Post_FloatingPoint_NA,
    ScoreThreadReqInitialize_Post_FPThread_NA,
    ScoreThreadReqInitialize_Post_Preempt_NA,
    ScoreThreadReqInitialize_Post_IntLvl_NA,
    ScoreThreadReqInitialize_Post_TLS_NA,
    ScoreThreadReqInitialize_Post_Stack_Freed,
    ScoreThreadReqInitialize_Post_CreateNew_UpToFailing,
    ScoreThreadReqInitialize_Post_DeleteNew_All },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_No,
    ScoreThreadReqInitialize_Post_Preempt_Yes,
    ScoreThreadReqInitialize_Post_IntLvl_Zero,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_Context,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_Yes,
    ScoreThreadReqInitialize_Post_IntLvl_Zero,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_No,
    ScoreThreadReqInitialize_Post_Preempt_No,
    ScoreThreadReqInitialize_Post_IntLvl_Zero,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_Yes,
    ScoreThreadReqInitialize_Post_IntLvl_Zero,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_Context,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_No,
    ScoreThreadReqInitialize_Post_IntLvl_Zero,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_No,
    ScoreThreadReqInitialize_Post_Preempt_Yes,
    ScoreThreadReqInitialize_Post_IntLvl_Positive,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_No,
    ScoreThreadReqInitialize_Post_IntLvl_Zero,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_Context,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_Yes,
    ScoreThreadReqInitialize_Post_IntLvl_Positive,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_No,
    ScoreThreadReqInitialize_Post_Preempt_No,
    ScoreThreadReqInitialize_Post_IntLvl_Positive,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_Yes,
    ScoreThreadReqInitialize_Post_IntLvl_Positive,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_Context,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_No,
    ScoreThreadReqInitialize_Post_IntLvl_Positive,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, ScoreThreadReqInitialize_Post_Status_Ok,
    ScoreThreadReqInitialize_Post_Object_Open,
    ScoreThreadReqInitialize_Post_Free_No,
    ScoreThreadReqInitialize_Post_Priority_Request,
    ScoreThreadReqInitialize_Post_HomeScheduler_Request,
    ScoreThreadReqInitialize_Post_FloatingPoint_None,
    ScoreThreadReqInitialize_Post_FPThread_Yes,
    ScoreThreadReqInitialize_Post_Preempt_No,
    ScoreThreadReqInitialize_Post_IntLvl_Positive,
    ScoreThreadReqInitialize_Post_TLS_Initialized,
    ScoreThreadReqInitialize_Post_Stack_Used,
    ScoreThreadReqInitialize_Post_CreateNew_All,
    ScoreThreadReqInitialize_Post_DeleteNew_Nop }
};

static const uint8_t
ScoreThreadReqInitialize_Map[] = {
  3, 1, 0, 0, 6, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 3, 1, 0, 0, 0, 0, 0, 0, 2, 1,
  0, 0, 0, 0, 0, 0, 3, 1, 0, 0, 6, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 3, 1, 0, 0,
  0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 0, 0, 6, 1, 0, 0, 2, 1, 0, 0, 4, 1,
  0, 0, 3, 1, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 0, 0, 6, 1, 0, 0,
  2, 1, 0, 0, 4, 1, 0, 0, 3, 1, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1,
  0, 0, 6, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 3, 1, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0,
  0, 0, 0, 0, 3, 1, 0, 0, 6, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 3, 1, 0, 0, 0, 0,
  0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 3, 1, 9, 1, 6, 1, 12, 1, 2, 1, 7, 1, 4, 1, 10,
  1, 3, 1, 9, 1, 0, 0, 0, 0, 2, 1, 7, 1, 0, 0, 0, 0, 3, 1, 9, 1, 6, 1, 12, 1,
  2, 1, 7, 1, 4, 1, 10, 1, 3, 1, 9, 1, 0, 0, 0, 0, 2, 1, 7, 1, 0, 0, 0, 0, 5,
  1, 0, 0, 8, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 5, 1, 0, 0, 0, 0, 0, 0, 2, 1, 0,
  0, 0, 0, 0, 0, 5, 1, 0, 0, 8, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 5, 1, 0, 0, 0,
  0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 5, 1, 0, 0, 8, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0,
  0, 5, 1, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 5, 1, 0, 0, 8, 1, 0, 0, 2,
  1, 0, 0, 4, 1, 0, 0, 5, 1, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 0, 0, 5, 1, 0,
  0, 8, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 5, 1, 0, 0, 0, 0, 0, 0, 2, 1, 0, 0, 0,
  0, 0, 0, 5, 1, 0, 0, 8, 1, 0, 0, 2, 1, 0, 0, 4, 1, 0, 0, 5, 1, 0, 0, 0, 0, 0,
  0, 2, 1, 0, 0, 0, 0, 0, 0, 5, 1, 11, 1, 8, 1, 13, 1, 2, 1, 7, 1, 4, 1, 10, 1,
  5, 1, 11, 1, 0, 0, 0, 0, 2, 1, 7, 1, 0, 0, 0, 0, 5, 1, 11, 1, 8, 1, 13, 1, 2,
  1, 7, 1, 4, 1, 10, 1, 5, 1, 11, 1, 0, 0, 0, 0, 2, 1, 7, 1, 0, 0, 0, 0
};

/* clang-format on */

static size_t ScoreThreadReqInitialize_Scope( void *arg, char *buf, size_t n )
{
  ScoreThreadReqInitialize_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope(
      ScoreThreadReqInitialize_PreDesc,
      buf,
      n,
      ctx->Map.pcs
    );
  }

  return 0;
}

static T_fixture ScoreThreadReqInitialize_Fixture = {
  .setup = ScoreThreadReqInitialize_Setup_Wrap,
  .stop = NULL,
  .teardown = ScoreThreadReqInitialize_Teardown_Wrap,
  .scope = ScoreThreadReqInitialize_Scope,
  .initial_context = &ScoreThreadReqInitialize_Instance
};

static const uint16_t ScoreThreadReqInitialize_Weights[] =
  { 256, 128, 64, 32, 16, 8, 4, 2, 1 };

static void ScoreThreadReqInitialize_Skip(
  ScoreThreadReqInitialize_Context *ctx,
  size_t                            index
)
{
  switch ( index + 1 ) {
    case 1:
      ctx->Map.pcs[ 1 ] = ScoreThreadReqInitialize_Pre_RobustDispatch_NA - 1;
      /* Fall through */
    case 2:
      ctx->Map.pcs[ 2 ] = ScoreThreadReqInitialize_Pre_IPI_NA - 1;
      /* Fall through */
    case 3:
      ctx->Map.pcs[ 3 ] = ScoreThreadReqInitialize_Pre_Scheduler_NA - 1;
      /* Fall through */
    case 4:
      ctx->Map.pcs[ 4 ] = ScoreThreadReqInitialize_Pre_NonPreempt_NA - 1;
      /* Fall through */
    case 5:
      ctx->Map.pcs[ 5 ] = ScoreThreadReqInitialize_Pre_FloatingPoint_NA - 1;
      /* Fall through */
    case 6:
      ctx->Map.pcs[ 6 ] = ScoreThreadReqInitialize_Pre_Preempt_NA - 1;
      /* Fall through */
    case 7:
      ctx->Map.pcs[ 7 ] = ScoreThreadReqInitialize_Pre_IntLvl_NA - 1;
      /* Fall through */
    case 8:
      ctx->Map.pcs[ 8 ] = ScoreThreadReqInitialize_Pre_CreateExt_NA - 1;
      break;
  }
}

static inline ScoreThreadReqInitialize_Entry ScoreThreadReqInitialize_PopEntry(
  ScoreThreadReqInitialize_Context *ctx
)
{
  size_t index;

  if ( ctx->Map.skip ) {
    size_t i;

    ctx->Map.skip = false;
    index = 0;

    for ( i = 0; i < 9; ++i ) {
      index += ScoreThreadReqInitialize_Weights[ i ] * ctx->Map.pcs[ i ];
    }
  } else {
    index = ctx->Map.index;
  }

  ctx->Map.index = index + 1;

  return ScoreThreadReqInitialize_Entries
    [ ScoreThreadReqInitialize_Map[ index ] ];
}

static void ScoreThreadReqInitialize_TestVariant(
  ScoreThreadReqInitialize_Context *ctx
)
{
  ScoreThreadReqInitialize_Pre_FPContext_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 0 );
    return;
  }

  ScoreThreadReqInitialize_Pre_RobustDispatch_Prepare(
    ctx,
    ctx->Map.pcs[ 1 ]
  );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 1 );
    return;
  }

  ScoreThreadReqInitialize_Pre_IPI_Prepare( ctx, ctx->Map.pcs[ 2 ] );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 2 );
    return;
  }

  ScoreThreadReqInitialize_Pre_Scheduler_Prepare( ctx, ctx->Map.pcs[ 3 ] );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 3 );
    return;
  }

  ScoreThreadReqInitialize_Pre_NonPreempt_Prepare( ctx, ctx->Map.pcs[ 4 ] );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 4 );
    return;
  }

  ScoreThreadReqInitialize_Pre_FloatingPoint_Prepare( ctx, ctx->Map.pcs[ 5 ] );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 5 );
    return;
  }

  ScoreThreadReqInitialize_Pre_Preempt_Prepare( ctx, ctx->Map.pcs[ 6 ] );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 6 );
    return;
  }

  ScoreThreadReqInitialize_Pre_IntLvl_Prepare( ctx, ctx->Map.pcs[ 7 ] );

  if ( ctx->Map.skip ) {
    ScoreThreadReqInitialize_Skip( ctx, 7 );
    return;
  }

  ScoreThreadReqInitialize_Pre_CreateExt_Prepare( ctx, ctx->Map.pcs[ 8 ] );
  ScoreThreadReqInitialize_Action( ctx );
  ScoreThreadReqInitialize_Post_Status_Check(
    ctx,
    ctx->Map.entry.Post_Status
  );
  ScoreThreadReqInitialize_Post_Object_Check(
    ctx,
    ctx->Map.entry.Post_Object
  );
  ScoreThreadReqInitialize_Post_Free_Check( ctx, ctx->Map.entry.Post_Free );
  ScoreThreadReqInitialize_Post_Priority_Check(
    ctx,
    ctx->Map.entry.Post_Priority
  );
  ScoreThreadReqInitialize_Post_HomeScheduler_Check(
    ctx,
    ctx->Map.entry.Post_HomeScheduler
  );
  ScoreThreadReqInitialize_Post_FloatingPoint_Check(
    ctx,
    ctx->Map.entry.Post_FloatingPoint
  );
  ScoreThreadReqInitialize_Post_FPThread_Check(
    ctx,
    ctx->Map.entry.Post_FPThread
  );
  ScoreThreadReqInitialize_Post_Preempt_Check(
    ctx,
    ctx->Map.entry.Post_Preempt
  );
  ScoreThreadReqInitialize_Post_IntLvl_Check(
    ctx,
    ctx->Map.entry.Post_IntLvl
  );
  ScoreThreadReqInitialize_Post_TLS_Check( ctx, ctx->Map.entry.Post_TLS );
  ScoreThreadReqInitialize_Post_Stack_Check( ctx, ctx->Map.entry.Post_Stack );
  ScoreThreadReqInitialize_Post_CreateNew_Check(
    ctx,
    ctx->Map.entry.Post_CreateNew
  );
  ScoreThreadReqInitialize_Post_DeleteNew_Check(
    ctx,
    ctx->Map.entry.Post_DeleteNew
  );
}

static T_fixture_node ScoreThreadReqInitialize_Node;

static T_remark ScoreThreadReqInitialize_Remark = {
  .next = NULL,
  .remark = "ScoreThreadReqInitialize"
};

void ScoreThreadReqInitialize_Run( ThreadCreateContext *tc_ctx )
{
  ScoreThreadReqInitialize_Context *ctx;

  ctx = &ScoreThreadReqInitialize_Instance;
  ctx->tc_ctx = tc_ctx;

  ctx = T_push_fixture(
    &ScoreThreadReqInitialize_Node,
    &ScoreThreadReqInitialize_Fixture
  );
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ctx->Map.skip = false;

  for (
    ctx->Map.pcs[ 0 ] = ScoreThreadReqInitialize_Pre_FPContext_Dedicated;
    ctx->Map.pcs[ 0 ] < ScoreThreadReqInitialize_Pre_FPContext_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = ScoreThreadReqInitialize_Pre_RobustDispatch_Yes;
      ctx->Map.pcs[ 1 ] < ScoreThreadReqInitialize_Pre_RobustDispatch_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = ScoreThreadReqInitialize_Pre_IPI_Needed;
        ctx->Map.pcs[ 2 ] < ScoreThreadReqInitialize_Pre_IPI_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        for (
          ctx->Map.pcs[ 3 ] = ScoreThreadReqInitialize_Pre_Scheduler_First;
          ctx->Map.pcs[ 3 ] < ScoreThreadReqInitialize_Pre_Scheduler_NA;
          ++ctx->Map.pcs[ 3 ]
        ) {
          for (
            ctx->Map.pcs[ 4 ] =
              ScoreThreadReqInitialize_Pre_NonPreempt_Supported;
            ctx->Map.pcs[ 4 ] < ScoreThreadReqInitialize_Pre_NonPreempt_NA;
            ++ctx->Map.pcs[ 4 ]
          ) {
            for (
              ctx->Map.pcs[ 5 ] =
                ScoreThreadReqInitialize_Pre_FloatingPoint_Yes;
              ctx->Map.pcs[ 5 ] <
              ScoreThreadReqInitialize_Pre_FloatingPoint_NA;
              ++ctx->Map.pcs[ 5 ]
            ) {
              for (
                ctx->Map.pcs[ 6 ] = ScoreThreadReqInitialize_Pre_Preempt_Yes;
                ctx->Map.pcs[ 6 ] < ScoreThreadReqInitialize_Pre_Preempt_NA;
                ++ctx->Map.pcs[ 6 ]
              ) {
                for (
                  ctx->Map.pcs[ 7 ] = ScoreThreadReqInitialize_Pre_IntLvl_Zero;
                  ctx->Map.pcs[ 7 ] < ScoreThreadReqInitialize_Pre_IntLvl_NA;
                  ++ctx->Map.pcs[ 7 ]
                ) {
                  for (
                    ctx->Map.pcs[ 8 ] =
                      ScoreThreadReqInitialize_Pre_CreateExt_Ok;
                    ctx->Map.pcs[ 8 ] <
                    ScoreThreadReqInitialize_Pre_CreateExt_NA;
                    ++ctx->Map.pcs[ 8 ]
                  ) {
                    ctx->Map.entry = ScoreThreadReqInitialize_PopEntry( ctx );
                    ScoreThreadReqInitialize_Prepare( ctx );
                    ScoreThreadReqInitialize_TestVariant( ctx );
                    ScoreThreadReqInitialize_Cleanup( ctx );
                  }
                }
              }
            }
          }
        }
      }
    }
  }

  T_add_remark( &ScoreThreadReqInitialize_Remark );
  T_pop_fixture();
}

/** @} */
