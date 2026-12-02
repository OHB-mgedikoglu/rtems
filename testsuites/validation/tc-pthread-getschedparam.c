/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CPthreadReqGetschedparam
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

#include <errno.h>
#include <pthread.h>
#include <rtems.h>
#include <sched.h>
#include <string.h>

#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup CPthreadReqGetschedparam spec:/c/pthread/req/getschedparam
 *
 * @ingroup TestsuitesValidationPosixThreads0
 *
 * @brief Tests the action requirement of pthread_getschedparam().
 *
 * @{
 */

typedef enum {
  CPthreadReqGetschedparam_Pre_Thread_Executing,
  CPthreadReqGetschedparam_Pre_Thread_Other,
  CPthreadReqGetschedparam_Pre_Thread_Invalid,
  CPthreadReqGetschedparam_Pre_Thread_NA
} CPthreadReqGetschedparam_Pre_Thread;

typedef enum {
  CPthreadReqGetschedparam_Pre_Policy_Valid,
  CPthreadReqGetschedparam_Pre_Policy_Null,
  CPthreadReqGetschedparam_Pre_Policy_NA
} CPthreadReqGetschedparam_Pre_Policy;

typedef enum {
  CPthreadReqGetschedparam_Pre_Param_Valid,
  CPthreadReqGetschedparam_Pre_Param_Null,
  CPthreadReqGetschedparam_Pre_Param_NA
} CPthreadReqGetschedparam_Pre_Param;

typedef enum {
  CPthreadReqGetschedparam_Pre_Budget_Fifo,
  CPthreadReqGetschedparam_Pre_Budget_RoundRobin,
  CPthreadReqGetschedparam_Pre_Budget_Other,
  CPthreadReqGetschedparam_Pre_Budget_NA
} CPthreadReqGetschedparam_Pre_Budget;

typedef enum {
  CPthreadReqGetschedparam_Pre_Priority_Equal,
  CPthreadReqGetschedparam_Pre_Priority_Differs,
  CPthreadReqGetschedparam_Pre_Priority_NA
} CPthreadReqGetschedparam_Pre_Priority;

typedef enum {
  CPthreadReqGetschedparam_Post_Status_Ok,
  CPthreadReqGetschedparam_Post_Status_Inval,
  CPthreadReqGetschedparam_Post_Status_Srch,
  CPthreadReqGetschedparam_Post_Status_NA
} CPthreadReqGetschedparam_Post_Status;

typedef enum {
  CPthreadReqGetschedparam_Post_Policy_Fifo,
  CPthreadReqGetschedparam_Post_Policy_RoundRobin,
  CPthreadReqGetschedparam_Post_Policy_Other,
  CPthreadReqGetschedparam_Post_Policy_Nop,
  CPthreadReqGetschedparam_Post_Policy_NA
} CPthreadReqGetschedparam_Post_Policy;

typedef enum {
  CPthreadReqGetschedparam_Post_Priority_Set,
  CPthreadReqGetschedparam_Post_Priority_Nop,
  CPthreadReqGetschedparam_Post_Priority_NA
} CPthreadReqGetschedparam_Post_Priority;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Thread_NA : 1;
  uint16_t Pre_Policy_NA : 1;
  uint16_t Pre_Param_NA : 1;
  uint16_t Pre_Budget_NA : 1;
  uint16_t Pre_Priority_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_Policy : 3;
  uint16_t Post_Priority : 2;
} CPthreadReqGetschedparam_Entry;

typedef enum {
  THREAD_SELF,
  THREAD_ZERO,
  THREAD_OTHER,
  THREAD_INVALID
} ThreadKind;

typedef enum {
  BUDGET_NONE,
  BUDGET_TASK_NO_TIMESLICE,
  BUDGET_TASK_TIMESLICE,
  BUDGET_THREAD_FIFO,
  BUDGET_THREAD_RR,
  BUDGET_THREAD_OTHER
} BudgetKind;

/**
 * @brief Test context for spec:/c/pthread/req/getschedparam test case.
 */
typedef struct {
  /**
   * @brief This member contains the identifier of the runner task.
   */
  rtems_id runner_id;

  /**
   * @brief This member contains the identifier of the priority ceiling mutex.
   */
  rtems_id mutex_id;

  /**
   * @brief This member contains the identifier of a deleted task.
   */
  rtems_id deleted_id;

  /**
   * @brief This member contains the identifier of the thread under test.
   */
  rtems_id worker_id;

  /**
   * @brief This member is true, if the thread under test is a POSIX thread.
   */
  bool worker_is_posix;

  /**
   * @brief This member is true, if the thread under test owns the mutex.
   */
  bool worker_owns_mutex;

  /**
   * @brief This member specifies the thread of the call.
   */
  ThreadKind thread_kind;

  /**
   * @brief This member specifies how the thread under test gets its CPU budget
   *   algorithm.
   */
  BudgetKind budget;

  /**
   * @brief This member specifies the real task priority of the thread under
   *   test.
   */
  rtems_task_priority priority;

  /**
   * @brief This member is true, if the thread under test shall own the
   *   priority ceiling mutex during the call.
   */
  bool ceiling;

  /**
   * @brief This member provides the object referenced by the policy parameter.
   */
  int policy_obj;

  /**
   * @brief This member provides the object referenced by the param parameter.
   */
  struct sched_param param_obj;

  /**
   * @brief This member contains the initial value of the object referenced by
   *   the param parameter.
   */
  struct sched_param param_initial;

  /**
   * @brief This member contains the return value of the call.
   */
  int status;

  /**
   * @brief This member specifies the `thread` parameter.
   */
  pthread_t thread;

  /**
   * @brief This member specifies the `policy` parameter.
   */
  int *policy;

  /**
   * @brief This member specifies the `param` parameter.
   */
  struct sched_param *param;

  struct {
    /**
     * @brief This member defines the pre-condition indices for the next
     *   action.
     */
    size_t pci[ 5 ];

    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 5 ];

    /**
     * @brief This member defines the representative index for the next action.
     */
    size_t rep;

    /**
     * @brief If this member is true, then the current run of the
     *   representatives should be skipped.
     */
    bool skip_rep;

    /**
     * @brief This member records the representatives which ran.
     */
    bool rep_ran[ 23 ];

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
    CPthreadReqGetschedparam_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CPthreadReqGetschedparam_Context;

static CPthreadReqGetschedparam_Context CPthreadReqGetschedparam_Instance;

static const char *const CPthreadReqGetschedparam_PreDesc_Thread[] = {
  "ExecutingSelf",
  "ExecutingZero",
  "Other",
  "InvalidNoObj",
  "InvalidOtherClass",
  "InvalidDeleted",
  "NA"
};

static const char *const CPthreadReqGetschedparam_PreDesc_Policy[] =
  { "Valid", "Null", "NA" };

static const char *const CPthreadReqGetschedparam_PreDesc_Param[] =
  { "Valid", "Null", "NA" };

static const char *const CPthreadReqGetschedparam_PreDesc_Budget[] =
  { "FifoTask", "FifoThread", "RoundRobin", "OtherTask", "OtherThread", "NA" };

static const char *const CPthreadReqGetschedparam_PreDesc_Priority[] =
  { "EqualHighest", "EqualLowest", "Differs", "NA" };

static const char *const *const CPthreadReqGetschedparam_PreDesc[] = {
  CPthreadReqGetschedparam_PreDesc_Thread,
  CPthreadReqGetschedparam_PreDesc_Policy,
  CPthreadReqGetschedparam_PreDesc_Param,
  CPthreadReqGetschedparam_PreDesc_Budget,
  CPthreadReqGetschedparam_PreDesc_Priority,
  NULL
};

typedef enum {
  CPthreadReqGetschedparam_Pre_Thread_Executing_Self,
  CPthreadReqGetschedparam_Pre_Thread_Executing_Zero
} CPthreadReqGetschedparam_Pre_Thread_Executing_Rep;

typedef enum {
  CPthreadReqGetschedparam_Pre_Thread_Invalid_NoObj,
  CPthreadReqGetschedparam_Pre_Thread_Invalid_OtherClass,
  CPthreadReqGetschedparam_Pre_Thread_Invalid_Deleted
} CPthreadReqGetschedparam_Pre_Thread_Invalid_Rep;

typedef enum {
  CPthreadReqGetschedparam_Pre_Budget_Fifo_Task,
  CPthreadReqGetschedparam_Pre_Budget_Fifo_Thread
} CPthreadReqGetschedparam_Pre_Budget_Fifo_Rep;

typedef enum {
  CPthreadReqGetschedparam_Pre_Budget_Other_Task,
  CPthreadReqGetschedparam_Pre_Budget_Other_Thread
} CPthreadReqGetschedparam_Pre_Budget_Other_Rep;

typedef enum {
  CPthreadReqGetschedparam_Pre_Priority_Equal_Highest,
  CPthreadReqGetschedparam_Pre_Priority_Equal_Lowest
} CPthreadReqGetschedparam_Pre_Priority_Equal_Rep;

static const uint8_t CPthreadReqGetschedparam_PreRepOffset_Thread[] =
  { 0, 2, 3, 6, 7 };

static const uint8_t CPthreadReqGetschedparam_PreRepOffset_Policy[] =
  { 0, 1, 2, 3 };

static const uint8_t CPthreadReqGetschedparam_PreRepOffset_Param[] =
  { 0, 1, 2, 3 };

static const uint8_t CPthreadReqGetschedparam_PreRepOffset_Budget[] =
  { 0, 2, 3, 5, 6 };

static const uint8_t CPthreadReqGetschedparam_PreRepOffset_Priority[] =
  { 0, 2, 3, 4 };

static const uint8_t *const CPthreadReqGetschedparam_PreRepOffset[] = {
  CPthreadReqGetschedparam_PreRepOffset_Thread,
  CPthreadReqGetschedparam_PreRepOffset_Policy,
  CPthreadReqGetschedparam_PreRepOffset_Param,
  CPthreadReqGetschedparam_PreRepOffset_Budget,
  CPthreadReqGetschedparam_PreRepOffset_Priority
};

static size_t CPthreadReqGetschedparam_GetRepresentativeCountOf(
  const CPthreadReqGetschedparam_Context *ctx,
  size_t                                  index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CPthreadReqGetschedparam_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CPthreadReqGetschedparam_GetRepresentative(
  const CPthreadReqGetschedparam_Context *ctx,
  size_t                                  index
)
{
  size_t count;

  count = CPthreadReqGetschedparam_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CPthreadReqGetschedparam_GetRepresentativeCount(
  const CPthreadReqGetschedparam_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 5; ++i ) {
    size_t count_of_condition;

    count_of_condition = CPthreadReqGetschedparam_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CPthreadReqGetschedparam_Pre_Thread_Executing_Rep
CPthreadReqGetschedparam_Pre_Thread_Executing_GetRepresentative(
  const CPthreadReqGetschedparam_Context *ctx
)
{
  return (
    CPthreadReqGetschedparam_Pre_Thread_Executing_Rep
  ) CPthreadReqGetschedparam_GetRepresentative( ctx, 0 );
}

static CPthreadReqGetschedparam_Pre_Thread_Invalid_Rep
CPthreadReqGetschedparam_Pre_Thread_Invalid_GetRepresentative(
  const CPthreadReqGetschedparam_Context *ctx
)
{
  return (
    CPthreadReqGetschedparam_Pre_Thread_Invalid_Rep
  ) CPthreadReqGetschedparam_GetRepresentative( ctx, 0 );
}

static CPthreadReqGetschedparam_Pre_Budget_Fifo_Rep
CPthreadReqGetschedparam_Pre_Budget_Fifo_GetRepresentative(
  const CPthreadReqGetschedparam_Context *ctx
)
{
  return (
    CPthreadReqGetschedparam_Pre_Budget_Fifo_Rep
  ) CPthreadReqGetschedparam_GetRepresentative( ctx, 3 );
}

static CPthreadReqGetschedparam_Pre_Budget_Other_Rep
CPthreadReqGetschedparam_Pre_Budget_Other_GetRepresentative(
  const CPthreadReqGetschedparam_Context *ctx
)
{
  return (
    CPthreadReqGetschedparam_Pre_Budget_Other_Rep
  ) CPthreadReqGetschedparam_GetRepresentative( ctx, 3 );
}

static CPthreadReqGetschedparam_Pre_Priority_Equal_Rep
CPthreadReqGetschedparam_Pre_Priority_Equal_GetRepresentative(
  const CPthreadReqGetschedparam_Context *ctx
)
{
  return (
    CPthreadReqGetschedparam_Pre_Priority_Equal_Rep
  ) CPthreadReqGetschedparam_GetRepresentative( ctx, 4 );
}

static const uint8_t CPthreadReqGetschedparam_PreRepBase[] =
  { 0, 7, 10, 13, 19 };

static const uint8_t CPthreadReqGetschedparam_PreRepStates[] =
  { 3, 2, 2, 3, 2 };

static void CPthreadReqGetschedparam_ResetRepresentatives(
  CPthreadReqGetschedparam_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 23; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CPthreadReqGetschedparam_MarkRepresentatives(
  CPthreadReqGetschedparam_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 5; ++i ) {
    size_t rep;

    rep = CPthreadReqGetschedparam_PreRepBase[ i ] +
          CPthreadReqGetschedparam_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CPthreadReqGetschedparam_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CPthreadReqGetschedparam_CheckRepresentatives(
  const CPthreadReqGetschedparam_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 5; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CPthreadReqGetschedparam_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CPthreadReqGetschedparam_PreRepBase[ i ] ];

    for (
      state = 0; state < CPthreadReqGetschedparam_PreRepStates[ i ]; ++state
    ) {
      size_t k;
      bool   any;

      any = false;

      for ( k = offsets[ state ]; k < offsets[ state + 1 ]; ++k ) {
        any = any || ran[ k ];
      }

      if ( any ) {
        for ( k = offsets[ state ]; k < offsets[ state + 1 ]; ++k ) {
          T_quiet_true(
            ran[ k ],
            "representative %s did not run",
            CPthreadReqGetschedparam_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

#define INITIAL_POLICY 0x5a5a5a5a

#define EVENT_CALL RTEMS_EVENT_0

#define EVENT_OBTAIN RTEMS_EVENT_1

#define EVENT_RELEASE RTEMS_EVENT_2

#define EVENT_END RTEMS_EVENT_3

#define EVENT_DONE RTEMS_EVENT_4

typedef CPthreadReqGetschedparam_Context Context;

static rtems_task_priority ToTaskPriority( int priority )
{
  return (rtems_task_priority) ( GetPOSIXPriorityMaximum() + 1 - priority );
}

static void SendAndWait( Context *ctx, rtems_event_set event )
{
  SendEvents( ctx->worker_id, event );
  ReceiveAllEvents( EVENT_DONE );
}

static void Worker( Context *ctx )
{
  if ( ctx->budget == BUDGET_TASK_TIMESLICE ) {
    (void) SetMode( RTEMS_TIMESLICE, RTEMS_TIMESLICE_MASK );
  }

  SendEvents( ctx->runner_id, EVENT_DONE );

  while ( true ) {
    rtems_event_set events;

    events = ReceiveAnyEvents();

    if ( ( events & EVENT_OBTAIN ) != 0 ) {
      ObtainMutex( ctx->mutex_id );
    }

    if ( ( events & EVENT_CALL ) != 0 ) {
      if ( ctx->thread_kind == THREAD_SELF ) {
        ctx->thread = pthread_self();
      } else {
        ctx->thread = 0;
      }

      ctx->status = pthread_getschedparam(
        ctx->thread,
        ctx->policy,
        ctx->param
      );
    }

    if ( ( events & EVENT_RELEASE ) != 0 ) {
      ReleaseMutex( ctx->mutex_id );
    }

    SendEvents( ctx->runner_id, EVENT_DONE );

    if ( ( events & EVENT_END ) != 0 ) {
      break;
    }
  }
}

static void TaskWorker( rtems_task_argument arg )
{
  Worker( (Context *) arg );
  SuspendSelf();
}

static void *ThreadWorker( void *arg )
{
  Worker( arg );

  return NULL;
}

static void StartWorker( Context *ctx )
{
  if ( ctx->budget >= BUDGET_THREAD_FIFO ) {
    pthread_attr_t     attr;
    struct sched_param param;
    pthread_t          id;
    int                policy;

    if ( ctx->budget == BUDGET_THREAD_FIFO ) {
      policy = SCHED_FIFO;
    } else if ( ctx->budget == BUDGET_THREAD_RR ) {
      policy = SCHED_RR;
    } else {
      policy = SCHED_OTHER;
    }

    T_eq_int( pthread_attr_init( &attr ), 0 );
    T_eq_int(
      pthread_attr_setinheritsched( &attr, PTHREAD_EXPLICIT_SCHED ),
      0
    );
    T_eq_int( pthread_attr_setschedpolicy( &attr, policy ), 0 );
    memset( &param, 0, sizeof( param ) );
    param.sched_priority = ToPOSIXPriority( ctx->priority );
    T_eq_int( pthread_attr_setschedparam( &attr, &param ), 0 );
    T_assert_eq_int( pthread_create( &id, &attr, ThreadWorker, ctx ), 0 );
    T_eq_int( pthread_attr_destroy( &attr ), 0 );
    ctx->worker_id = id;
    ctx->worker_is_posix = true;
  } else {
    ctx->worker_id = CreateTask( "WORK", ctx->priority );
    StartTask( ctx->worker_id, TaskWorker, ctx );
    ctx->worker_is_posix = false;
  }

  ReceiveAllEvents( EVENT_DONE );

  if ( ctx->ceiling ) {
    SendAndWait( ctx, EVENT_OBTAIN );
    ctx->worker_owns_mutex = true;
  }
}

static void StopWorker( Context *ctx )
{
  if ( ctx->worker_id == INVALID_ID ) {
    return;
  }

  if ( ctx->worker_owns_mutex ) {
    SendAndWait( ctx, EVENT_RELEASE );
    ctx->worker_owns_mutex = false;
  }

  if ( ctx->worker_is_posix ) {
    SendAndWait( ctx, EVENT_END );
    T_eq_int( pthread_join( ctx->worker_id, NULL ), 0 );
  } else {
    DeleteTask( ctx->worker_id );
  }

  KillZombies();
  ctx->worker_id = INVALID_ID;
}

static void CPthreadReqGetschedparam_Pre_Thread_Prepare(
  CPthreadReqGetschedparam_Context   *ctx,
  CPthreadReqGetschedparam_Pre_Thread state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Pre_Thread_Executing: {
      /*
       * While the `thread` parameter is associated with the calling thread.
       */
      switch (
        CPthreadReqGetschedparam_Pre_Thread_Executing_GetRepresentative( ctx )
      ) {
        case CPthreadReqGetschedparam_Pre_Thread_Executing_Self: {
          ctx->thread_kind = THREAD_SELF;
          break;
        }

        case CPthreadReqGetschedparam_Pre_Thread_Executing_Zero: {
          ctx->thread_kind = THREAD_ZERO;
          break;
        }
      }
      break;
    }

    case CPthreadReqGetschedparam_Pre_Thread_Other: {
      /*
       * While the `thread` parameter is associated with a thread other than
       * the calling thread.
       */
      ctx->thread_kind = THREAD_OTHER;
      break;
    }

    case CPthreadReqGetschedparam_Pre_Thread_Invalid: {
      /*
       * While the `thread` parameter is not associated with a thread.
       */
      switch (
        CPthreadReqGetschedparam_Pre_Thread_Invalid_GetRepresentative( ctx )
      ) {
        case CPthreadReqGetschedparam_Pre_Thread_Invalid_NoObj: {
          ctx->thread_kind = THREAD_INVALID;
          ctx->thread = INVALID_ID;
          break;
        }

        case CPthreadReqGetschedparam_Pre_Thread_Invalid_OtherClass: {
          ctx->thread_kind = THREAD_INVALID;
          ctx->thread = ctx->mutex_id;
          break;
        }

        case CPthreadReqGetschedparam_Pre_Thread_Invalid_Deleted: {
          ctx->thread_kind = THREAD_INVALID;
          ctx->thread = ctx->deleted_id;
          break;
        }
      }
      break;
    }

    case CPthreadReqGetschedparam_Pre_Thread_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Pre_Policy_Prepare(
  CPthreadReqGetschedparam_Context   *ctx,
  CPthreadReqGetschedparam_Pre_Policy state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Pre_Policy_Valid: {
      /*
       * While the `policy` parameter references an object of type int.
       */
      ctx->policy = &ctx->policy_obj;
      break;
    }

    case CPthreadReqGetschedparam_Pre_Policy_Null: {
      /*
       * While the `policy` parameter is equal to NULL.
       */
      ctx->policy = NULL;
      break;
    }

    case CPthreadReqGetschedparam_Pre_Policy_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Pre_Param_Prepare(
  CPthreadReqGetschedparam_Context  *ctx,
  CPthreadReqGetschedparam_Pre_Param state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Pre_Param_Valid: {
      /*
       * While the `param` parameter references an object of type struct
       * sched_param.
       */
      ctx->param = &ctx->param_obj;
      break;
    }

    case CPthreadReqGetschedparam_Pre_Param_Null: {
      /*
       * While the `param` parameter is equal to NULL.
       */
      ctx->param = NULL;
      break;
    }

    case CPthreadReqGetschedparam_Pre_Param_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Pre_Budget_Prepare(
  CPthreadReqGetschedparam_Context   *ctx,
  CPthreadReqGetschedparam_Pre_Budget state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Pre_Budget_Fifo: {
      /*
       * While the thread specified by the `thread` parameter has no CPU budget
       * algorithm.
       */
      switch (
        CPthreadReqGetschedparam_Pre_Budget_Fifo_GetRepresentative( ctx )
      ) {
        case CPthreadReqGetschedparam_Pre_Budget_Fifo_Task: {
          ctx->budget = BUDGET_TASK_NO_TIMESLICE;
          break;
        }

        case CPthreadReqGetschedparam_Pre_Budget_Fifo_Thread: {
          ctx->budget = BUDGET_THREAD_FIFO;
          break;
        }
      }
      break;
    }

    case CPthreadReqGetschedparam_Pre_Budget_RoundRobin: {
      /*
       * While the CPU budget algorithm of the thread specified by the `thread`
       * parameter exhausts the timeslice.
       */
      ctx->budget = BUDGET_THREAD_RR;
      break;
    }

    case CPthreadReqGetschedparam_Pre_Budget_Other: {
      /*
       * While the CPU budget algorithm of the thread specified by the `thread`
       * parameter resets the timeslice.
       */
      switch (
        CPthreadReqGetschedparam_Pre_Budget_Other_GetRepresentative( ctx )
      ) {
        case CPthreadReqGetschedparam_Pre_Budget_Other_Task: {
          ctx->budget = BUDGET_TASK_TIMESLICE;
          break;
        }

        case CPthreadReqGetschedparam_Pre_Budget_Other_Thread: {
          ctx->budget = BUDGET_THREAD_OTHER;
          break;
        }
      }
      break;
    }

    case CPthreadReqGetschedparam_Pre_Budget_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Pre_Priority_Prepare(
  CPthreadReqGetschedparam_Context     *ctx,
  CPthreadReqGetschedparam_Pre_Priority state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Pre_Priority_Equal: {
      /*
       * While the current priority of the thread specified by the `thread`
       * parameter is equal to its real priority.
       */
      switch (
        CPthreadReqGetschedparam_Pre_Priority_Equal_GetRepresentative( ctx )
      ) {
        case CPthreadReqGetschedparam_Pre_Priority_Equal_Highest: {
          ctx->priority = ToTaskPriority( GetPOSIXPriorityMaximum() );
          ctx->ceiling = false;
          break;
        }

        case CPthreadReqGetschedparam_Pre_Priority_Equal_Lowest: {
          ctx->priority = ToTaskPriority( GetPOSIXPriorityMinimum() );
          ctx->ceiling = false;
          break;
        }
      }
      break;
    }

    case CPthreadReqGetschedparam_Pre_Priority_Differs: {
      /*
       * While the current priority of the thread specified by the `thread`
       * parameter differs from its real priority.
       */
      ctx->priority = PRIO_LOW;
      ctx->ceiling = true;
      break;
    }

    case CPthreadReqGetschedparam_Pre_Priority_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Post_Status_Check(
  CPthreadReqGetschedparam_Context    *ctx,
  CPthreadReqGetschedparam_Post_Status state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Post_Status_Ok: {
      /*
       * The return value of pthread_getschedparam() shall be zero.
       */
      T_eq_int( ctx->status, 0 );
      break;
    }

    case CPthreadReqGetschedparam_Post_Status_Inval: {
      /*
       * The return value of pthread_getschedparam() shall be EINVAL.
       */
      T_eq_int( ctx->status, EINVAL );
      break;
    }

    case CPthreadReqGetschedparam_Post_Status_Srch: {
      /*
       * The return value of pthread_getschedparam() shall be ESRCH.
       */
      T_eq_int( ctx->status, ESRCH );
      break;
    }

    case CPthreadReqGetschedparam_Post_Status_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Post_Policy_Check(
  CPthreadReqGetschedparam_Context    *ctx,
  CPthreadReqGetschedparam_Post_Policy state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Post_Policy_Fifo: {
      /*
       * The value of the object referenced by the `policy` parameter shall be
       * SCHED_FIFO.
       */
      T_eq_int( ctx->policy_obj, SCHED_FIFO );
      break;
    }

    case CPthreadReqGetschedparam_Post_Policy_RoundRobin: {
      /*
       * The value of the object referenced by the `policy` parameter shall be
       * SCHED_RR.
       */
      T_eq_int( ctx->policy_obj, SCHED_RR );
      break;
    }

    case CPthreadReqGetschedparam_Post_Policy_Other: {
      /*
       * The value of the object referenced by the `policy` parameter shall be
       * SCHED_OTHER.
       */
      T_eq_int( ctx->policy_obj, SCHED_OTHER );
      break;
    }

    case CPthreadReqGetschedparam_Post_Policy_Nop: {
      /*
       * The object referenced by the `policy` parameter shall not be modified.
       */
      T_eq_int( ctx->policy_obj, INITIAL_POLICY );
      break;
    }

    case CPthreadReqGetschedparam_Post_Policy_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Post_Priority_Check(
  CPthreadReqGetschedparam_Context      *ctx,
  CPthreadReqGetschedparam_Post_Priority state
)
{
  switch ( state ) {
    case CPthreadReqGetschedparam_Post_Priority_Set: {
      /*
       * The sched_priority member of the object referenced by the `param`
       * parameter shall be the POSIX priority which corresponds to the real
       * priority of the thread specified by the `thread` parameter.
       */
      T_eq_int(
        ctx->param_obj.sched_priority,
        ToPOSIXPriority( ctx->priority )
      );
      break;
    }

    case CPthreadReqGetschedparam_Post_Priority_Nop: {
      /*
       * The object referenced by the `param` parameter shall not be modified.
       */
      T_eq_mem(
        &ctx->param_obj,
        &ctx->param_initial,
        sizeof( ctx->param_obj )
      );
      break;
    }

    case CPthreadReqGetschedparam_Post_Priority_NA:
      break;
  }
}

static void CPthreadReqGetschedparam_Setup(
  CPthreadReqGetschedparam_Context *ctx
)
{
  rtems_status_code sc;

  ctx->runner_id = rtems_task_self();
  (void) SetSelfPriority( PRIO_NORMAL );

  sc = rtems_semaphore_create(
    rtems_build_name( 'M', 'U', 'T', 'X' ),
    1,
    RTEMS_BINARY_SEMAPHORE | RTEMS_PRIORITY | RTEMS_PRIORITY_CEILING,
    PRIO_HIGH,
    &ctx->mutex_id
  );
  T_rsc_success( sc );

  ctx->deleted_id = CreateTask( "DELE", PRIO_LOW );
  DeleteTask( ctx->deleted_id );
  KillZombies();
}

static void CPthreadReqGetschedparam_Setup_Wrap( void *arg )
{
  CPthreadReqGetschedparam_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CPthreadReqGetschedparam_Setup( ctx );
}

static void CPthreadReqGetschedparam_Teardown(
  CPthreadReqGetschedparam_Context *ctx
)
{
  DeleteMutex( ctx->mutex_id );
  RestoreRunnerPriority();
}

static void CPthreadReqGetschedparam_Teardown_Wrap( void *arg )
{
  CPthreadReqGetschedparam_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CPthreadReqGetschedparam_Teardown( ctx );
}

static void CPthreadReqGetschedparam_Prepare(
  CPthreadReqGetschedparam_Context *ctx
)
{
  ctx->budget = BUDGET_NONE;
  ctx->priority = PRIO_NORMAL;
  ctx->ceiling = false;
  ctx->worker_id = INVALID_ID;
  ctx->worker_owns_mutex = false;
  ctx->thread = INVALID_ID;
  ctx->policy_obj = INITIAL_POLICY;
  memset( &ctx->param_obj, 0xa5, sizeof( ctx->param_obj ) );
  ctx->param_initial = ctx->param_obj;
  ctx->status = -1;
}

static void CPthreadReqGetschedparam_Action(
  CPthreadReqGetschedparam_Context *ctx
)
{
  if ( ctx->budget != BUDGET_NONE ) {
    StartWorker( ctx );
  }

  switch ( ctx->thread_kind ) {
    case THREAD_SELF:
    case THREAD_ZERO:
      SendAndWait( ctx, EVENT_CALL );
      break;
    case THREAD_OTHER:
      ctx->thread = ctx->worker_id;
      ctx->status = pthread_getschedparam(
        ctx->thread,
        ctx->policy,
        ctx->param
      );
      break;
    default:
      ctx->status = pthread_getschedparam(
        ctx->thread,
        ctx->policy,
        ctx->param
      );
      break;
  }
}

static void CPthreadReqGetschedparam_Cleanup(
  CPthreadReqGetschedparam_Context *ctx
)
{
  StopWorker( ctx );
}

/* clang-format off */

static const CPthreadReqGetschedparam_Entry
CPthreadReqGetschedparam_Entries[] = {
  { 1, 0, 0, 0, 0, 0, CPthreadReqGetschedparam_Post_Status_NA,
    CPthreadReqGetschedparam_Post_Policy_NA,
    CPthreadReqGetschedparam_Post_Priority_NA },
  { 0, 0, 0, 0, 0, 0, CPthreadReqGetschedparam_Post_Status_Inval,
    CPthreadReqGetschedparam_Post_Policy_Nop,
    CPthreadReqGetschedparam_Post_Priority_NA },
  { 0, 0, 0, 0, 0, 0, CPthreadReqGetschedparam_Post_Status_Inval,
    CPthreadReqGetschedparam_Post_Policy_NA,
    CPthreadReqGetschedparam_Post_Priority_Nop },
  { 0, 0, 0, 0, 0, 0, CPthreadReqGetschedparam_Post_Status_Inval,
    CPthreadReqGetschedparam_Post_Policy_NA,
    CPthreadReqGetschedparam_Post_Priority_NA },
  { 0, 0, 0, 0, 0, 0, CPthreadReqGetschedparam_Post_Status_Ok,
    CPthreadReqGetschedparam_Post_Policy_Fifo,
    CPthreadReqGetschedparam_Post_Priority_Set },
  { 0, 0, 0, 0, 0, 0, CPthreadReqGetschedparam_Post_Status_Ok,
    CPthreadReqGetschedparam_Post_Policy_RoundRobin,
    CPthreadReqGetschedparam_Post_Priority_Set },
  { 0, 0, 0, 0, 0, 0, CPthreadReqGetschedparam_Post_Status_Ok,
    CPthreadReqGetschedparam_Post_Policy_Other,
    CPthreadReqGetschedparam_Post_Priority_Set },
  { 0, 0, 0, 0, 1, 1, CPthreadReqGetschedparam_Post_Status_Srch,
    CPthreadReqGetschedparam_Post_Policy_Nop,
    CPthreadReqGetschedparam_Post_Priority_Nop },
  { 0, 0, 0, 0, 1, 1, CPthreadReqGetschedparam_Post_Status_Inval,
    CPthreadReqGetschedparam_Post_Policy_Nop,
    CPthreadReqGetschedparam_Post_Priority_NA },
  { 0, 0, 0, 0, 1, 1, CPthreadReqGetschedparam_Post_Status_Inval,
    CPthreadReqGetschedparam_Post_Policy_NA,
    CPthreadReqGetschedparam_Post_Priority_Nop },
  { 0, 0, 0, 0, 1, 1, CPthreadReqGetschedparam_Post_Status_Inval,
    CPthreadReqGetschedparam_Post_Policy_NA,
    CPthreadReqGetschedparam_Post_Priority_NA }
};

static const uint8_t
CPthreadReqGetschedparam_Map[] = {
  4, 4, 5, 5, 6, 6, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4,
  5, 5, 6, 6, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 7, 0, 0, 0,
  0, 0, 8, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t CPthreadReqGetschedparam_Scope( void *arg, char *buf, size_t n )
{
  CPthreadReqGetschedparam_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 5 ];
    size_t i;

    for ( i = 0; i < 5; ++i ) {
      pcd[ i ] = CPthreadReqGetschedparam_PreRepOffset[ i ]
                                                      [ ctx->Map.pcs[ i ] ] +
                 CPthreadReqGetschedparam_GetRepresentative( ctx, i );
    }

    return T_get_scope( CPthreadReqGetschedparam_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CPthreadReqGetschedparam_Fixture = {
  .setup = CPthreadReqGetschedparam_Setup_Wrap,
  .stop = NULL,
  .teardown = CPthreadReqGetschedparam_Teardown_Wrap,
  .scope = CPthreadReqGetschedparam_Scope,
  .initial_context = &CPthreadReqGetschedparam_Instance
};

static inline CPthreadReqGetschedparam_Entry CPthreadReqGetschedparam_PopEntry(
  CPthreadReqGetschedparam_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CPthreadReqGetschedparam_Entries
    [ CPthreadReqGetschedparam_Map[ index ] ];
}

static void CPthreadReqGetschedparam_SetPreConditionStates(
  CPthreadReqGetschedparam_Context *ctx
)
{
  ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];
  ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];
  ctx->Map.pcs[ 2 ] = ctx->Map.pci[ 2 ];

  if ( ctx->Map.entry.Pre_Budget_NA ) {
    ctx->Map.pcs[ 3 ] = CPthreadReqGetschedparam_Pre_Budget_NA;
  } else {
    ctx->Map.pcs[ 3 ] = ctx->Map.pci[ 3 ];
  }

  if ( ctx->Map.entry.Pre_Priority_NA ) {
    ctx->Map.pcs[ 4 ] = CPthreadReqGetschedparam_Pre_Priority_NA;
  } else {
    ctx->Map.pcs[ 4 ] = ctx->Map.pci[ 4 ];
  }
}

static void CPthreadReqGetschedparam_TestVariant(
  CPthreadReqGetschedparam_Context *ctx
)
{
  CPthreadReqGetschedparam_Pre_Thread_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CPthreadReqGetschedparam_Pre_Policy_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CPthreadReqGetschedparam_Pre_Param_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  CPthreadReqGetschedparam_Pre_Budget_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  CPthreadReqGetschedparam_Pre_Priority_Prepare( ctx, ctx->Map.pcs[ 4 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CPthreadReqGetschedparam_Action( ctx );
  CPthreadReqGetschedparam_Post_Status_Check(
    ctx,
    ctx->Map.entry.Post_Status
  );
  CPthreadReqGetschedparam_Post_Policy_Check(
    ctx,
    ctx->Map.entry.Post_Policy
  );
  CPthreadReqGetschedparam_Post_Priority_Check(
    ctx,
    ctx->Map.entry.Post_Priority
  );
}

/**
 * @fn void T_case_body_CPthreadReqGetschedparam( void )
 */
T_TEST_CASE_FIXTURE(
  CPthreadReqGetschedparam,
  &CPthreadReqGetschedparam_Fixture
)
{
  CPthreadReqGetschedparam_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CPthreadReqGetschedparam_ResetRepresentatives( ctx );

  for (
    ctx->Map.pci[ 0 ] = CPthreadReqGetschedparam_Pre_Thread_Executing;
    ctx->Map.pci[ 0 ] < CPthreadReqGetschedparam_Pre_Thread_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] = CPthreadReqGetschedparam_Pre_Policy_Valid;
      ctx->Map.pci[ 1 ] < CPthreadReqGetschedparam_Pre_Policy_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      for (
        ctx->Map.pci[ 2 ] = CPthreadReqGetschedparam_Pre_Param_Valid;
        ctx->Map.pci[ 2 ] < CPthreadReqGetschedparam_Pre_Param_NA;
        ++ctx->Map.pci[ 2 ]
      ) {
        for (
          ctx->Map.pci[ 3 ] = CPthreadReqGetschedparam_Pre_Budget_Fifo;
          ctx->Map.pci[ 3 ] < CPthreadReqGetschedparam_Pre_Budget_NA;
          ++ctx->Map.pci[ 3 ]
        ) {
          for (
            ctx->Map.pci[ 4 ] = CPthreadReqGetschedparam_Pre_Priority_Equal;
            ctx->Map.pci[ 4 ] < CPthreadReqGetschedparam_Pre_Priority_NA;
            ++ctx->Map.pci[ 4 ]
          ) {
            ctx->Map.entry = CPthreadReqGetschedparam_PopEntry( ctx );

            if ( ctx->Map.entry.Skip ) {
              continue;
            }

            CPthreadReqGetschedparam_SetPreConditionStates( ctx );

            for (
              ctx->Map.rep = 0;
              ctx->Map.rep <
              CPthreadReqGetschedparam_GetRepresentativeCount( ctx );
              ++ctx->Map.rep
            ) {
              ctx->Map.skip_rep = false;
              CPthreadReqGetschedparam_Prepare( ctx );
              CPthreadReqGetschedparam_TestVariant( ctx );
              CPthreadReqGetschedparam_Cleanup( ctx );

              CPthreadReqGetschedparam_MarkRepresentatives( ctx );
            }
          }
        }
      }
    }
  }

  CPthreadReqGetschedparam_CheckRepresentatives( ctx );
}

/** @} */
