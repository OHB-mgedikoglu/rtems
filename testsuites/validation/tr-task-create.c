/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsTaskReqCreateTask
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

#include <rtems.h>
#include <string.h>
#include <rtems/rtems/modesimpl.h>
#include <rtems/rtems/tasksimpl.h>
#include <rtems/score/atomic.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/objectimpl.h>
#include <rtems/score/percpu.h>
#include <rtems/score/statesimpl.h>
#include <rtems/score/threadimpl.h>

#include "tr-task-create.h"
#include "ts-config.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsTaskReqCreateTask spec:/rtems/task/req/create-task
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationOneCpu0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement.
 *
 * @{
 */

typedef struct {
  uint32_t Skip : 1;
  uint32_t Pre_HomeScheduler_NA : 1;
  uint32_t Pre_Free_NA : 1;
  uint32_t Pre_Zombie_NA : 1;
  uint32_t Pre_Name_NA : 1;
  uint32_t Pre_Id_NA : 1;
  uint32_t Pre_SystemTask_NA : 1;
  uint32_t Pre_Priority_NA : 1;
  uint32_t Pre_StackPrep_NA : 1;
  uint32_t Pre_Timeslice_NA : 1;
  uint32_t Pre_ASR_NA : 1;
  uint32_t Pre_IntLvl_NA : 1;
  uint32_t Pre_ThreadInit_NA : 1;
  uint32_t Post_Status : 3;
  uint32_t Post_Name : 2;
  uint32_t Post_IdObj : 2;
  uint32_t Post_Priority : 1;
  uint32_t Post_KillZombies : 2;
  uint32_t Post_Timeslice : 2;
  uint32_t Post_ASR : 2;
  uint32_t Post_IntLvl : 1;
  uint32_t Post_StackFree : 1;
} RtemsTaskReqCreateTask_Entry;

/**
 * @brief Test context for spec:/rtems/task/req/create-task test case.
 */
typedef struct {
  /**
   * @brief This member contains the identifier of the runner task.
   */
  rtems_id runner_id;

  /**
   * @brief This member contains the scheduler A identifier.
   */
  rtems_id scheduler_a_id;

  /**
   * @brief This member contains the scheduler B identifier.
   */
  rtems_id scheduler_b_id;

  /**
   * @brief This member contains the thread zombie registry ticket right before
   *   the task exit of the zombie task.
   */
  unsigned int thread_zombie_ticket;

  /**
   * @brief If this member is true, then the zombie thread is ready to get
   *   killed.
   */
  volatile bool zombie_ready;

  /**
   * @brief This member contains the identifier of the zombie task.
   */
  rtems_id zombie_id;

  /**
   * @brief This member contains the actual modes of the created task.
   */
  rtems_mode actual_modes;

  /**
   * @brief This member contains the priority of the created task directly
   *   after the directive call.
   */
  rtems_task_priority actual_priority;

  /**
   * @brief This member contains the status of the directive call.
   */
  rtems_status_code status;

  /**
   * @brief This member provides the task configuration of the directive call.
   */
  rtems_task_config config;

  /**
   * @brief This member specifies the identifier parameter of the directive
   *   call.
   */
  rtems_id *id;

  /**
   * @brief This member provides the object referenced by the identifier
   *   parameter.
   */
  rtems_id id_obj;

  /**
   * @brief This member counts the thread delete user extension calls for the
   *   zombie task.
   */
  uint32_t delete_zombie_extension_calls;

  /**
   * @brief This member counts the thread delete user extension calls during
   *   the create handler call.
   */
  size_t delete_extension_calls;

  /**
   * @brief If this member is true, then the thread delete user extension
   *   counts its calls.
   */
  bool count_delete_extension_calls;

  /**
   * @brief This member contains the identifier of the extension set.
   */
  rtems_id extension_id;

  /**
   * @brief This member references the seized task objects.
   */
  void *seized_objects;

  /**
   * @brief This member is true, if the variant can allocate a task object.
   */
  bool free;

  /**
   * @brief This member is true, if the variant needs a registered zombie
   *   thread.
   */
  bool zombie;

  /**
   * @brief This member contains a copy of the corresponding
   *   RtemsTaskReqCreateTask_Run() parameter.
   */
  TaskCreateContext *tc_ctx;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 12 ];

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
    bool rep_ran[ 41 ];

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
    RtemsTaskReqCreateTask_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsTaskReqCreateTask_Context;

static RtemsTaskReqCreateTask_Context RtemsTaskReqCreateTask_Instance;

static const char *const RtemsTaskReqCreateTask_PreDesc_HomeScheduler[] =
  { "First", "Other", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_Free[] =
  { "Yes", "No", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_Zombie[] =
  { "Task", "None", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_Name[] =
  { "Valid", "Invalid", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_Id[] =
  { "Valid", "Null", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_SystemTask[] =
  { "Yes", "No", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_Priority[] = {
  "ValidOne",
  "ValidHigh",
  "ValidMax",
  "Zero",
  "InvalidMaxPlusOne",
  "InvalidHuge",
  "NA"
};

static const char *const RtemsTaskReqCreateTask_PreDesc_StackPrep[] =
  { "Accepted", "Rejected", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_Timeslice[] =
  { "Yes", "No", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_ASR[] =
  { "Yes", "No", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_IntLvl[] =
  { "Zero", "PositiveOne", "PositiveMax", "NA" };

static const char *const RtemsTaskReqCreateTask_PreDesc_ThreadInit[] =
  { "Accepted", "Rejected", "NA" };

static const char *const *const RtemsTaskReqCreateTask_PreDesc[] = {
  RtemsTaskReqCreateTask_PreDesc_HomeScheduler,
  RtemsTaskReqCreateTask_PreDesc_Free,
  RtemsTaskReqCreateTask_PreDesc_Zombie,
  RtemsTaskReqCreateTask_PreDesc_Name,
  RtemsTaskReqCreateTask_PreDesc_Id,
  RtemsTaskReqCreateTask_PreDesc_SystemTask,
  RtemsTaskReqCreateTask_PreDesc_Priority,
  RtemsTaskReqCreateTask_PreDesc_StackPrep,
  RtemsTaskReqCreateTask_PreDesc_Timeslice,
  RtemsTaskReqCreateTask_PreDesc_ASR,
  RtemsTaskReqCreateTask_PreDesc_IntLvl,
  RtemsTaskReqCreateTask_PreDesc_ThreadInit,
  NULL
};

typedef enum {
  RtemsTaskReqCreateTask_Pre_Priority_Valid_One,
  RtemsTaskReqCreateTask_Pre_Priority_Valid_High,
  RtemsTaskReqCreateTask_Pre_Priority_Valid_Max
} RtemsTaskReqCreateTask_Pre_Priority_Valid_Rep;

typedef enum {
  RtemsTaskReqCreateTask_Pre_Priority_Invalid_MaxPlusOne,
  RtemsTaskReqCreateTask_Pre_Priority_Invalid_Huge
} RtemsTaskReqCreateTask_Pre_Priority_Invalid_Rep;

typedef enum {
  RtemsTaskReqCreateTask_Pre_IntLvl_Positive_One,
  RtemsTaskReqCreateTask_Pre_IntLvl_Positive_Max
} RtemsTaskReqCreateTask_Pre_IntLvl_Positive_Rep;

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_HomeScheduler[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_Free[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_Zombie[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_Name[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_Id[] = { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_SystemTask[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_Priority[] =
  { 0, 3, 4, 6, 7 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_StackPrep[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_Timeslice[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_ASR[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_IntLvl[] =
  { 0, 1, 3, 4 };

static const uint8_t RtemsTaskReqCreateTask_PreRepOffset_ThreadInit[] =
  { 0, 1, 2, 3 };

static const uint8_t *const RtemsTaskReqCreateTask_PreRepOffset[] = {
  RtemsTaskReqCreateTask_PreRepOffset_HomeScheduler,
  RtemsTaskReqCreateTask_PreRepOffset_Free,
  RtemsTaskReqCreateTask_PreRepOffset_Zombie,
  RtemsTaskReqCreateTask_PreRepOffset_Name,
  RtemsTaskReqCreateTask_PreRepOffset_Id,
  RtemsTaskReqCreateTask_PreRepOffset_SystemTask,
  RtemsTaskReqCreateTask_PreRepOffset_Priority,
  RtemsTaskReqCreateTask_PreRepOffset_StackPrep,
  RtemsTaskReqCreateTask_PreRepOffset_Timeslice,
  RtemsTaskReqCreateTask_PreRepOffset_ASR,
  RtemsTaskReqCreateTask_PreRepOffset_IntLvl,
  RtemsTaskReqCreateTask_PreRepOffset_ThreadInit
};

static size_t RtemsTaskReqCreateTask_GetRepresentativeCountOf(
  const RtemsTaskReqCreateTask_Context *ctx,
  size_t                                index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = RtemsTaskReqCreateTask_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t RtemsTaskReqCreateTask_GetRepresentative(
  const RtemsTaskReqCreateTask_Context *ctx,
  size_t                                index
)
{
  size_t count;

  count = RtemsTaskReqCreateTask_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t RtemsTaskReqCreateTask_GetRepresentativeCount(
  const RtemsTaskReqCreateTask_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 12; ++i ) {
    size_t count_of_condition;

    count_of_condition = RtemsTaskReqCreateTask_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static RtemsTaskReqCreateTask_Pre_Priority_Valid_Rep
RtemsTaskReqCreateTask_Pre_Priority_Valid_GetRepresentative(
  const RtemsTaskReqCreateTask_Context *ctx
)
{
  return (
    RtemsTaskReqCreateTask_Pre_Priority_Valid_Rep
  ) RtemsTaskReqCreateTask_GetRepresentative( ctx, 6 );
}

static RtemsTaskReqCreateTask_Pre_Priority_Invalid_Rep
RtemsTaskReqCreateTask_Pre_Priority_Invalid_GetRepresentative(
  const RtemsTaskReqCreateTask_Context *ctx
)
{
  return (
    RtemsTaskReqCreateTask_Pre_Priority_Invalid_Rep
  ) RtemsTaskReqCreateTask_GetRepresentative( ctx, 6 );
}

static RtemsTaskReqCreateTask_Pre_IntLvl_Positive_Rep
RtemsTaskReqCreateTask_Pre_IntLvl_Positive_GetRepresentative(
  const RtemsTaskReqCreateTask_Context *ctx
)
{
  return (
    RtemsTaskReqCreateTask_Pre_IntLvl_Positive_Rep
  ) RtemsTaskReqCreateTask_GetRepresentative( ctx, 10 );
}

static const uint8_t RtemsTaskReqCreateTask_PreRepBase[] =
  { 0, 3, 6, 9, 12, 15, 18, 25, 28, 31, 34, 38 };

static const uint8_t RtemsTaskReqCreateTask_PreRepStates[] =
  { 2, 2, 2, 2, 2, 2, 3, 2, 2, 2, 2, 2 };

static void RtemsTaskReqCreateTask_ResetRepresentatives(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 41; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void RtemsTaskReqCreateTask_MarkRepresentatives(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 12; ++i ) {
    size_t rep;

    rep = RtemsTaskReqCreateTask_PreRepBase[ i ] +
          RtemsTaskReqCreateTask_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          RtemsTaskReqCreateTask_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void RtemsTaskReqCreateTask_CheckRepresentatives(
  const RtemsTaskReqCreateTask_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 12; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = RtemsTaskReqCreateTask_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ RtemsTaskReqCreateTask_PreRepBase[ i ] ];

    for (
      state = 0; state < RtemsTaskReqCreateTask_PreRepStates[ i ]; ++state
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
            RtemsTaskReqCreateTask_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

#define NAME rtems_build_name( 'T', 'E', 'S', 'T' )

#define EVENT_WORKER_RAN RTEMS_EVENT_0

typedef RtemsTaskReqCreateTask_Context Context;

static rtems_task_priority MaximumPriority( void )
{
  rtems_status_code   sc;
  rtems_id            scheduler_id;
  rtems_task_priority priority;

  sc = rtems_task_get_scheduler( RTEMS_SELF, &scheduler_id );
  T_rsc_success( sc );

  sc = rtems_scheduler_get_maximum_priority( scheduler_id, &priority );
  T_rsc_success( sc );

  return priority;
}

static rtems_status_code SeizeTask( void *arg, uint32_t *id )
{
  (void) arg;

  return rtems_task_create(
    rtems_build_name( 'S', 'I', 'Z', 'E' ),
    PRIO_HIGH,
    TEST_MINIMUM_STACK_SIZE,
    RTEMS_DEFAULT_MODES,
    RTEMS_DEFAULT_ATTRIBUTES,
    id
  );
}

static void ThreadDelete( rtems_tcb *executing, rtems_tcb *deleted )
{
  Context *ctx;

  (void) executing;

  ctx = &RtemsTaskReqCreateTask_Instance;

  if ( ctx->count_delete_extension_calls ) {
    ++ctx->delete_extension_calls;
  }

  if (
    deleted->Object.id == ctx->zombie_id &&
    ( deleted->current_state & STATES_ZOMBIE ) != 0
  ) {
    ++ctx->delete_zombie_extension_calls;
  }
}

#if defined( RTEMS_SMP )
static void PreemptionIntervention( void *arg )
{
  Context     *ctx;
  unsigned int ticket;

  ctx = arg;
  T_false( ctx->zombie_ready );
  ctx->zombie_ready = true;

  do {
    ticket = _Atomic_Load_uint(
      &_Thread_Zombies.Lock.Lock.Ticket_lock.now_serving,
      ATOMIC_ORDER_RELAXED
    );
  } while ( ( ticket - ctx->thread_zombie_ticket ) < 2 );

  T_busy( 100 );
}

static void ThreadTerminate( rtems_tcb *executing )
{
  Context *ctx;

  ctx = &RtemsTaskReqCreateTask_Instance;

  /*
   * The object identifier of the zombie may identify a task created after
   * the zombie was killed.
   */
  if (
    ctx->scheduler_b_id != INVALID_ID && !ctx->zombie_ready &&
    ctx->zombie_id == executing->Object.id
  ) {
    /*
     * The ticket lock of the thread zombie registry delays the thread
     * dispatch and provokes an executing thread in _Thread_Kill_zombies().
     * The rtems_task_exit() below does the first acquire.
     * _Thread_Kill_zombies() does the second acquire.
     */
    ctx->thread_zombie_ticket = _Atomic_Fetch_add_uint(
      &_Thread_Zombies.Lock.Lock.Ticket_lock.now_serving,
      0,
      ATOMIC_ORDER_RELAXED
    );
    SetPreemptionIntervention(
      _Per_CPU_Get_snapshot(),
      PreemptionIntervention,
      ctx
    );
  }
}
#endif

static const rtems_extensions_table extensions = {
#if defined( RTEMS_SMP )
  .thread_terminate = ThreadTerminate,
#endif
  .thread_delete = ThreadDelete
};

static void ZombieTask( rtems_task_argument arg )
{
  (void) arg;
  rtems_task_exit();
}

static void SetHomeScheduler( rtems_id scheduler_id )
{
  if ( GetSelfScheduler() != scheduler_id ) {
    SetSelfScheduler( scheduler_id, GetSelfPriority() );
  }
}

/*
 * The zombie task runs on a processor other than the processor of the
 * runner.
 */
static void CreateZombie( Context *ctx )
{
  ctx->zombie_id = CreateTask( "ZOMB", PRIO_HIGH );
#if defined( RTEMS_SMP )
  if ( ctx->scheduler_b_id != INVALID_ID ) {
    if ( GetSelfScheduler() == ctx->scheduler_b_id ) {
      SetScheduler( ctx->zombie_id, ctx->scheduler_a_id, PRIO_NORMAL );
    } else {
      SetScheduler( ctx->zombie_id, ctx->scheduler_b_id, PRIO_NORMAL );
    }
  }
#endif
}

/*
 * The task creation kills the zombie threads, so the task of the zombie
 * starts after the seizing of the task objects.
 */
static void StartZombie( Context *ctx )
{
#if defined( RTEMS_SMP )
  if ( ctx->scheduler_b_id != INVALID_ID ) {
    ctx->zombie_ready = false;
  }
#endif
  StartTask( ctx->zombie_id, ZombieTask, ctx );
#if defined( RTEMS_SMP )
  while ( !ctx->zombie_ready ) {
    /* Wait */
  }
#endif
}

/*
 * The seized task objects stay seized across the variants.  This function
 * seizes the task objects which a previous variant made inactive.  The task
 * object class cannot extend while task objects are seized.
 */
static void SeizeTasks( Context *ctx )
{
  Objects_Control *objects;
  Objects_Control *last;

  objects = SeizeObjects( SeizeTask, ctx );

  if ( objects == NULL ) {
    return;
  }

  last = objects;

  while ( last->Node.next != NULL ) {
    last = (Objects_Control *) last->Node.next;
  }

  last->Node.next = ctx->seized_objects;
  ctx->seized_objects = objects;
}

static void SurrenderOneTask( Context *ctx )
{
  Objects_Control *object;

  object = ctx->seized_objects;
  T_quiet_assert_not_null( object );
  ctx->seized_objects = object->Node.next;
  _Chain_Set_off_chain( &object->Node );
  DeleteTask( object->id );
}

static size_t CountInactiveTasks( void )
{
  const Chain_Control *inactive;
  const Chain_Node    *node;
  size_t               count;

  inactive = &_RTEMS_tasks_Information.Objects.Inactive;
  node = _Chain_Immutable_first( inactive );
  count = 0;

  while ( !_Chain_Is_tail( inactive, node ) ) {
    ++count;
    node = _Chain_Immutable_next( node );
  }

  return count;
}

/*
 * The seized task objects and a registered zombie thread stay across the
 * variants.  This function changes them only where the variant needs
 * another state.  It returns true, if it created a task for the zombie
 * thread.
 */
static bool PrepareTaskObjects( Context *ctx )
{
  bool   keep_zombie;
  size_t inactive;
  size_t needed;

  keep_zombie = ctx->zombie && ctx->zombie_id != INVALID_ID;

  if ( !keep_zombie ) {
    KillZombies();
    ctx->zombie_id = INVALID_ID;
  }

  if ( ctx->free ) {
    SurrenderObjects( &ctx->seized_objects, rtems_task_delete );
  } else if ( keep_zombie ) {
    T_quiet_eq_sz( CountInactiveTasks(), 0 );
  } else {
    inactive = CountInactiveTasks();
    needed = ctx->zombie ? 1 : 0;

    if ( inactive >= needed ) {
      SeizeTasks( ctx );
      inactive = 0;
    }

    if ( inactive < needed ) {
      SurrenderOneTask( ctx );
    }
  }

  if ( ctx->zombie && !keep_zombie ) {
    CreateZombie( ctx );
    return true;
  }

  return false;
}

static bool IsThreadAccepted( const Context *ctx )
{
  return ThreadCreateIsAccepted(
    _Thread_Scheduler_get_home( _Thread_Get_executing() ),
    _Modes_Is_preempt( ctx->config.initial_modes ),
    _Modes_Get_interrupt_level( ctx->config.initial_modes ) != 0
  );
}

static void Worker( rtems_task_argument arg )
{
  Context *ctx;

  ctx = (Context *) arg;
  ctx->actual_modes = GetMode();
  SendEvents( ctx->runner_id, EVENT_WORKER_RAN );
  SuspendSelf();
}

static void RtemsTaskReqCreateTask_Pre_HomeScheduler_Prepare(
  RtemsTaskReqCreateTask_Context          *ctx,
  RtemsTaskReqCreateTask_Pre_HomeScheduler state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_HomeScheduler_First: {
      /*
       * While the home scheduler of the calling task is the first scheduler of
       * the scheduler table.
       */
      SetHomeScheduler( ctx->scheduler_a_id );
      break;
    }

    case RtemsTaskReqCreateTask_Pre_HomeScheduler_Other: {
      /*
       * While the home scheduler of the calling task is not the first
       * scheduler of the scheduler table.
       */
      if ( ctx->scheduler_b_id == INVALID_ID ) {
        ctx->Map.skip = true;
      } else {
        SetHomeScheduler( ctx->scheduler_b_id );
      }
      break;
    }

    case RtemsTaskReqCreateTask_Pre_HomeScheduler_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_Free_Prepare(
  RtemsTaskReqCreateTask_Context *ctx,
  RtemsTaskReqCreateTask_Pre_Free state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_Free_Yes: {
      /*
       * While the system can allocate a task object as specified by
       * spec:/score/object/req/allocate.
       */
      ctx->free = true;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Free_No: {
      /*
       * While the system cannot allocate a task object as specified by
       * spec:/score/object/req/allocate.
       */
      ctx->free = false;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Free_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_Zombie_Prepare(
  RtemsTaskReqCreateTask_Context   *ctx,
  RtemsTaskReqCreateTask_Pre_Zombie state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_Zombie_Task: {
      /*
       * While a zombie thread is registered.
       */
      ctx->zombie = true;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Zombie_None: {
      /*
       * While no zombie thread is registered.
       */
      ctx->zombie = false;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Zombie_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_Name_Prepare(
  RtemsTaskReqCreateTask_Context *ctx,
  RtemsTaskReqCreateTask_Pre_Name state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_Name_Valid: {
      /*
       * While the name of the task configuration is valid.
       */
      ctx->config.name = NAME;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Name_Invalid: {
      /*
       * While the name of the task configuration is invalid.
       */
      ctx->config.name = 0;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Name_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_Id_Prepare(
  RtemsTaskReqCreateTask_Context *ctx,
  RtemsTaskReqCreateTask_Pre_Id   state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_Id_Valid: {
      /*
       * While the identifier parameter of the directive references an object
       * of type rtems_id.
       */
      ctx->id = &ctx->id_obj;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Id_Null: {
      /*
       * While the identifier parameter of the directive is NULL.
       */
      ctx->id = NULL;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Id_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_SystemTask_Prepare(
  RtemsTaskReqCreateTask_Context       *ctx,
  RtemsTaskReqCreateTask_Pre_SystemTask state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_SystemTask_Yes: {
      /*
       * While the attributes of the task configuration specify a system task.
       */
      ctx->config.attributes |= RTEMS_SYSTEM_TASK;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_SystemTask_No: {
      /*
       * While the attributes of the task configuration specify an application
       * task.
       */
      ctx->config.attributes |= RTEMS_APPLICATION_TASK;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_SystemTask_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_Priority_Prepare(
  RtemsTaskReqCreateTask_Context     *ctx,
  RtemsTaskReqCreateTask_Pre_Priority state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_Priority_Valid: {
      /*
       * While the initial priority of the task configuration is a valid task
       * priority, while the initial priority is not zero.
       */
      switch (
        RtemsTaskReqCreateTask_Pre_Priority_Valid_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqCreateTask_Pre_Priority_Valid_One: {
          ctx->config.initial_priority = 1;
          break;
        }

        case RtemsTaskReqCreateTask_Pre_Priority_Valid_High: {
          ctx->config.initial_priority = PRIO_HIGH;
          break;
        }

        case RtemsTaskReqCreateTask_Pre_Priority_Valid_Max: {
          ctx->config.initial_priority = MaximumPriority();
          break;
        }
      }
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Priority_Zero: {
      /*
       * While the initial priority of the task configuration is zero.
       */
      ctx->config.initial_priority = 0;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Priority_Invalid: {
      /*
       * While the initial priority of the task configuration is not a valid
       * task priority.
       */
      switch (
        RtemsTaskReqCreateTask_Pre_Priority_Invalid_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqCreateTask_Pre_Priority_Invalid_MaxPlusOne: {
          ctx->config.initial_priority = MaximumPriority() + 1;
          break;
        }

        case RtemsTaskReqCreateTask_Pre_Priority_Invalid_Huge: {
          ctx->config.initial_priority = UINT32_MAX;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Priority_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_StackPrep_Prepare(
  RtemsTaskReqCreateTask_Context      *ctx,
  RtemsTaskReqCreateTask_Pre_StackPrep state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_StackPrep_Accepted: {
      /*
       * While the task stack preparation of the directive accepts the task
       * stack.
       */
      ctx->tc_ctx->reject_stack = false;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_StackPrep_Rejected: {
      /*
       * While the task stack preparation of the directive rejects the task
       * stack.
       */
      ctx->tc_ctx->reject_stack = true;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_StackPrep_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_Timeslice_Prepare(
  RtemsTaskReqCreateTask_Context      *ctx,
  RtemsTaskReqCreateTask_Pre_Timeslice state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_Timeslice_Yes: {
      /*
       * While the initial modes of the task configuration enable timeslicing.
       */
      ctx->config.initial_modes |= RTEMS_TIMESLICE;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Timeslice_No: {
      /*
       * While the initial modes of the task configuration disable timeslicing.
       */
      ctx->config.initial_modes |= RTEMS_NO_TIMESLICE;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_Timeslice_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_ASR_Prepare(
  RtemsTaskReqCreateTask_Context *ctx,
  RtemsTaskReqCreateTask_Pre_ASR  state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_ASR_Yes: {
      /*
       * While the initial modes of the task configuration enable ASR
       * processing.
       */
      ctx->config.initial_modes |= RTEMS_ASR;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_ASR_No: {
      /*
       * While the initial modes of the task configuration disable ASR
       * processing.
       */
      ctx->config.initial_modes |= RTEMS_NO_ASR;
      break;
    }

    case RtemsTaskReqCreateTask_Pre_ASR_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_IntLvl_Prepare(
  RtemsTaskReqCreateTask_Context   *ctx,
  RtemsTaskReqCreateTask_Pre_IntLvl state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_IntLvl_Zero: {
      /*
       * While the initial modes of the task configuration specify an interrupt
       * level of zero.
       */
      ctx->config.initial_modes |= RTEMS_INTERRUPT_LEVEL( 0 );
      break;
    }

    case RtemsTaskReqCreateTask_Pre_IntLvl_Positive: {
      /*
       * While the initial modes of the task configuration specify a positive
       * interrupt level.
       */
      switch (
        RtemsTaskReqCreateTask_Pre_IntLvl_Positive_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqCreateTask_Pre_IntLvl_Positive_One: {
          ctx->config.initial_modes |= RTEMS_INTERRUPT_LEVEL( 1 );
          break;
        }

        case RtemsTaskReqCreateTask_Pre_IntLvl_Positive_Max: {
          ctx->config.initial_modes |= RTEMS_INTERRUPT_MASK;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqCreateTask_Pre_IntLvl_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Pre_ThreadInit_Prepare(
  RtemsTaskReqCreateTask_Context       *ctx,
  RtemsTaskReqCreateTask_Pre_ThreadInit state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Pre_ThreadInit_Accepted: {
      /*
       * While the thread initialization of the directive accepts the thread.
       */
      if ( !IsThreadAccepted( ctx ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsTaskReqCreateTask_Pre_ThreadInit_Rejected: {
      /*
       * While the thread initialization of the directive rejects the thread.
       */
      if ( IsThreadAccepted( ctx ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsTaskReqCreateTask_Pre_ThreadInit_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_Status_Check(
  RtemsTaskReqCreateTask_Context    *ctx,
  RtemsTaskReqCreateTask_Post_Status state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_Status_Ok: {
      /*
       * The return status of the directive call shall be RTEMS_SUCCESSFUL.
       */
      T_rsc_success( ctx->status );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Status_InvAddr: {
      /*
       * The return status of the directive call shall be
       * RTEMS_INVALID_ADDRESS.
       */
      T_rsc( ctx->status, RTEMS_INVALID_ADDRESS );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Status_InvName: {
      /*
       * The return status of the directive call shall be RTEMS_INVALID_NAME.
       */
      T_rsc( ctx->status, RTEMS_INVALID_NAME );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Status_InvPrio: {
      /*
       * The return status of the directive call shall be
       * RTEMS_INVALID_PRIORITY.
       */
      T_rsc( ctx->status, RTEMS_INVALID_PRIORITY );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Status_TooMany: {
      /*
       * The return status of the directive call shall be RTEMS_TOO_MANY.
       */
      T_rsc( ctx->status, RTEMS_TOO_MANY );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Status_Rejected: {
      /*
       * The return status of the directive call shall be the status of the
       * task stack preparation of the directive.
       */
      T_rsc( ctx->status, ctx->tc_ctx->stack_status );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Status_Unsat: {
      /*
       * The return status of the directive call shall be the status of the
       * failed thread initialization.
       */
      T_eq_int(
        STATUS_BUILD( ctx->status, 0 ),
        ( *ctx->tc_ctx->thread.convert_status )( STATUS_UNSATISFIED )
      );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Status_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_Name_Check(
  RtemsTaskReqCreateTask_Context  *ctx,
  RtemsTaskReqCreateTask_Post_Name state
)
{
  rtems_status_code sc;
  rtems_id          id;

  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_Name_Valid: {
      /*
       * The unique object name shall identify the task created by the
       * directive call.
       */
      id = 0;
      sc = rtems_task_ident( NAME, RTEMS_SEARCH_LOCAL_NODE, &id );
      T_rsc_success( sc );
      T_eq_u32( id, ctx->id_obj );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Name_Invalid: {
      /*
       * The unique object name shall not identify a task.
       */
      sc = rtems_task_ident( NAME, RTEMS_SEARCH_LOCAL_NODE, &id );
      T_rsc( sc, RTEMS_INVALID_NAME );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Name_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_IdObj_Check(
  RtemsTaskReqCreateTask_Context   *ctx,
  RtemsTaskReqCreateTask_Post_IdObj state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_IdObj_Set: {
      /*
       * The value of the object referenced by the identifier parameter of the
       * directive call shall be set to the object identifier of the created
       * task after the return of the directive call.
       */
      T_eq_ptr( ctx->id, &ctx->id_obj );
      T_ne_u32( ctx->id_obj, INVALID_ID );
      break;
    }

    case RtemsTaskReqCreateTask_Post_IdObj_Nop: {
      /*
       * Objects referenced by the identifier parameter in past calls to the
       * directive shall not be accessed by the directive call.
       */
      T_eq_u32( ctx->id_obj, INVALID_ID );
      break;
    }

    case RtemsTaskReqCreateTask_Post_IdObj_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_Priority_Check(
  RtemsTaskReqCreateTask_Context      *ctx,
  RtemsTaskReqCreateTask_Post_Priority state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_Priority_Config: {
      /*
       * The real priority of the created task shall be the initial priority of
       * the task configuration.
       */
      T_eq_u32( ctx->actual_priority, ctx->config.initial_priority );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Priority_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_KillZombies_Check(
  RtemsTaskReqCreateTask_Context         *ctx,
  RtemsTaskReqCreateTask_Post_KillZombies state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_KillZombies_Yes: {
      /*
       * The registered zombie threads shall be killed before an attempt to
       * allocate a TCB is made by the directive call.
       */
      if ( ctx->zombie_id != INVALID_ID ) {
        T_eq_u32( ctx->delete_zombie_extension_calls, 1 );
      } else {
        T_eq_u32( ctx->delete_zombie_extension_calls, 0 );
      }
      break;
    }

    case RtemsTaskReqCreateTask_Post_KillZombies_No: {
      /*
       * The registered zombie threads shall not be killed by the directive
       * call.
       */
      T_eq_u32( ctx->delete_zombie_extension_calls, 0 );
      break;
    }

    case RtemsTaskReqCreateTask_Post_KillZombies_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_Timeslice_Check(
  RtemsTaskReqCreateTask_Context       *ctx,
  RtemsTaskReqCreateTask_Post_Timeslice state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_Timeslice_Yes: {
      /*
       * Timeslicing in the initial modes of the created task shall be enabled.
       */
      T_eq_u32( ctx->actual_modes & RTEMS_TIMESLICE, RTEMS_TIMESLICE );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Timeslice_No: {
      /*
       * Timeslicing in the initial modes of the created task shall be
       * disabled.
       */
      T_eq_u32( ctx->actual_modes & RTEMS_TIMESLICE, 0 );
      break;
    }

    case RtemsTaskReqCreateTask_Post_Timeslice_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_ASR_Check(
  RtemsTaskReqCreateTask_Context *ctx,
  RtemsTaskReqCreateTask_Post_ASR state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_ASR_Yes: {
      /*
       * ASR processing in the initial modes of the created task shall be
       * enabled.
       */
      T_eq_u32( ctx->actual_modes & RTEMS_ASR_MASK, RTEMS_ASR );
      break;
    }

    case RtemsTaskReqCreateTask_Post_ASR_No: {
      /*
       * ASR processing in the initial modes of the created task shall be
       * disabled.
       */
      T_eq_u32( ctx->actual_modes & RTEMS_ASR_MASK, RTEMS_NO_ASR );
      break;
    }

    case RtemsTaskReqCreateTask_Post_ASR_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_IntLvl_Check(
  RtemsTaskReqCreateTask_Context    *ctx,
  RtemsTaskReqCreateTask_Post_IntLvl state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_IntLvl_Config: {
      /*
       * The interrupt level in the initial modes of the created task shall be
       * the interrupt level in the initial modes of the task configuration.
       */
      T_eq_u32(
        ctx->actual_modes & RTEMS_INTERRUPT_MASK,
        ctx->config.initial_modes & RTEMS_INTERRUPT_MASK
      );
      break;
    }

    case RtemsTaskReqCreateTask_Post_IntLvl_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Post_StackFree_Check(
  RtemsTaskReqCreateTask_Context       *ctx,
  RtemsTaskReqCreateTask_Post_StackFree state
)
{
  switch ( state ) {
    case RtemsTaskReqCreateTask_Post_StackFree_No: {
      /*
       * The stack free handler of the task stack preparation of the directive
       * shall not be invoked by the directive call.
       */
      /* Each zombie thread which the directive call kills frees its stack */
      T_eq_sz( ctx->tc_ctx->stack_free_calls, ctx->delete_extension_calls );
      break;
    }

    case RtemsTaskReqCreateTask_Post_StackFree_NA:
      break;
  }
}

static void RtemsTaskReqCreateTask_Setup( RtemsTaskReqCreateTask_Context *ctx )
{
  rtems_status_code sc;

  ctx->runner_id = rtems_task_self();
  ctx->zombie_id = INVALID_ID;
  ctx->scheduler_a_id = GetSelfScheduler();
  ctx->scheduler_b_id = INVALID_ID;
  #if defined( RTEMS_SMP )
  ctx->zombie_ready = true;
  if ( rtems_scheduler_get_processor_maximum() > 1 ) {
    sc = rtems_scheduler_ident( TEST_SCHEDULER_B_NAME, &ctx->scheduler_b_id );
    T_rsc_success( sc );
  }
  #endif

  sc = rtems_extension_create(
    rtems_build_name( 'Z', 'O', 'M', 'B' ),
    &extensions,
    &ctx->extension_id
  );
  T_rsc_success( sc );
}

static void RtemsTaskReqCreateTask_Setup_Wrap( void *arg )
{
  RtemsTaskReqCreateTask_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  RtemsTaskReqCreateTask_Setup( ctx );
}

static void RtemsTaskReqCreateTask_Teardown(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  rtems_status_code sc;

  KillZombies();
  SurrenderObjects( &ctx->seized_objects, rtems_task_delete );
  SetHomeScheduler( ctx->scheduler_a_id );

  sc = rtems_extension_delete( ctx->extension_id );
  T_rsc_success( sc );
}

static void RtemsTaskReqCreateTask_Teardown_Wrap( void *arg )
{
  RtemsTaskReqCreateTask_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  RtemsTaskReqCreateTask_Teardown( ctx );
}

static void RtemsTaskReqCreateTask_Prepare(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  ctx->id_obj = INVALID_ID;
  memset( &ctx->config, 0, sizeof( ctx->config ) );
}

static void RtemsTaskReqCreateTask_Action(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  if ( PrepareTaskObjects( ctx ) ) {
    StartZombie( ctx );
  }

  ctx->actual_modes = UINT32_MAX;
  ctx->actual_priority = UINT32_MAX;
  ctx->delete_zombie_extension_calls = 0;
  ctx->delete_extension_calls = 0;
  ctx->count_delete_extension_calls = true;
  ctx->status = ( *ctx->tc_ctx->create )( ctx->tc_ctx, &ctx->config, ctx->id );
  ctx->count_delete_extension_calls = false;

  if ( ctx->status == RTEMS_SUCCESSFUL ) {
    ctx->actual_priority = GetPriority( ctx->id_obj );

    /*
     * The worker shall run before the runner checks the post-conditions.
     * The initial priority may be lower than the priority of the runner.
     */
    SetPriority( ctx->id_obj, PRIO_HIGH );
    StartTask( ctx->id_obj, Worker, ctx );
    ReceiveAllEvents( EVENT_WORKER_RAN );
  }
}

static void RtemsTaskReqCreateTask_Cleanup(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  if ( ctx->id_obj != INVALID_ID ) {
    DeleteTask( ctx->id_obj );
    ctx->id_obj = INVALID_ID;
  }

  if ( ctx->delete_zombie_extension_calls > 0 ) {
    ctx->zombie_id = INVALID_ID;
  }
}

/* clang-format off */

static const RtemsTaskReqCreateTask_Entry
RtemsTaskReqCreateTask_Entries[] = {
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_InvName,
    RtemsTaskReqCreateTask_Post_Name_Invalid,
    RtemsTaskReqCreateTask_Post_IdObj_Nop,
    RtemsTaskReqCreateTask_Post_Priority_NA,
    RtemsTaskReqCreateTask_Post_KillZombies_No,
    RtemsTaskReqCreateTask_Post_Timeslice_NA,
    RtemsTaskReqCreateTask_Post_ASR_NA, RtemsTaskReqCreateTask_Post_IntLvl_NA,
    RtemsTaskReqCreateTask_Post_StackFree_No },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_InvAddr,
    RtemsTaskReqCreateTask_Post_Name_Invalid,
    RtemsTaskReqCreateTask_Post_IdObj_Nop,
    RtemsTaskReqCreateTask_Post_Priority_NA,
    RtemsTaskReqCreateTask_Post_KillZombies_No,
    RtemsTaskReqCreateTask_Post_Timeslice_NA,
    RtemsTaskReqCreateTask_Post_ASR_NA, RtemsTaskReqCreateTask_Post_IntLvl_NA,
    RtemsTaskReqCreateTask_Post_StackFree_No },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_InvPrio,
    RtemsTaskReqCreateTask_Post_Name_Invalid,
    RtemsTaskReqCreateTask_Post_IdObj_Nop,
    RtemsTaskReqCreateTask_Post_Priority_NA,
    RtemsTaskReqCreateTask_Post_KillZombies_No,
    RtemsTaskReqCreateTask_Post_Timeslice_NA,
    RtemsTaskReqCreateTask_Post_ASR_NA, RtemsTaskReqCreateTask_Post_IntLvl_NA,
    RtemsTaskReqCreateTask_Post_StackFree_No },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_Rejected,
    RtemsTaskReqCreateTask_Post_Name_Invalid,
    RtemsTaskReqCreateTask_Post_IdObj_Nop,
    RtemsTaskReqCreateTask_Post_Priority_NA,
    RtemsTaskReqCreateTask_Post_KillZombies_Yes,
    RtemsTaskReqCreateTask_Post_Timeslice_NA,
    RtemsTaskReqCreateTask_Post_ASR_NA, RtemsTaskReqCreateTask_Post_IntLvl_NA,
    RtemsTaskReqCreateTask_Post_StackFree_No },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_TooMany,
    RtemsTaskReqCreateTask_Post_Name_Invalid,
    RtemsTaskReqCreateTask_Post_IdObj_Nop,
    RtemsTaskReqCreateTask_Post_Priority_NA,
    RtemsTaskReqCreateTask_Post_KillZombies_Yes,
    RtemsTaskReqCreateTask_Post_Timeslice_NA,
    RtemsTaskReqCreateTask_Post_ASR_NA, RtemsTaskReqCreateTask_Post_IntLvl_NA,
    RtemsTaskReqCreateTask_Post_StackFree_No },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_Unsat,
    RtemsTaskReqCreateTask_Post_Name_Invalid,
    RtemsTaskReqCreateTask_Post_IdObj_Nop,
    RtemsTaskReqCreateTask_Post_Priority_NA,
    RtemsTaskReqCreateTask_Post_KillZombies_Yes,
    RtemsTaskReqCreateTask_Post_Timeslice_NA,
    RtemsTaskReqCreateTask_Post_ASR_NA, RtemsTaskReqCreateTask_Post_IntLvl_NA,
    RtemsTaskReqCreateTask_Post_StackFree_NA },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_Ok,
    RtemsTaskReqCreateTask_Post_Name_Valid,
    RtemsTaskReqCreateTask_Post_IdObj_Set,
    RtemsTaskReqCreateTask_Post_Priority_Config,
    RtemsTaskReqCreateTask_Post_KillZombies_Yes,
    RtemsTaskReqCreateTask_Post_Timeslice_Yes,
    RtemsTaskReqCreateTask_Post_ASR_Yes,
    RtemsTaskReqCreateTask_Post_IntLvl_Config,
    RtemsTaskReqCreateTask_Post_StackFree_NA },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_Ok,
    RtemsTaskReqCreateTask_Post_Name_Valid,
    RtemsTaskReqCreateTask_Post_IdObj_Set,
    RtemsTaskReqCreateTask_Post_Priority_Config,
    RtemsTaskReqCreateTask_Post_KillZombies_Yes,
    RtemsTaskReqCreateTask_Post_Timeslice_Yes,
    RtemsTaskReqCreateTask_Post_ASR_No,
    RtemsTaskReqCreateTask_Post_IntLvl_Config,
    RtemsTaskReqCreateTask_Post_StackFree_NA },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_Ok,
    RtemsTaskReqCreateTask_Post_Name_Valid,
    RtemsTaskReqCreateTask_Post_IdObj_Set,
    RtemsTaskReqCreateTask_Post_Priority_Config,
    RtemsTaskReqCreateTask_Post_KillZombies_Yes,
    RtemsTaskReqCreateTask_Post_Timeslice_No,
    RtemsTaskReqCreateTask_Post_ASR_Yes,
    RtemsTaskReqCreateTask_Post_IntLvl_Config,
    RtemsTaskReqCreateTask_Post_StackFree_NA },
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    RtemsTaskReqCreateTask_Post_Status_Ok,
    RtemsTaskReqCreateTask_Post_Name_Valid,
    RtemsTaskReqCreateTask_Post_IdObj_Set,
    RtemsTaskReqCreateTask_Post_Priority_Config,
    RtemsTaskReqCreateTask_Post_KillZombies_Yes,
    RtemsTaskReqCreateTask_Post_Timeslice_No,
    RtemsTaskReqCreateTask_Post_ASR_No,
    RtemsTaskReqCreateTask_Post_IntLvl_Config,
    RtemsTaskReqCreateTask_Post_StackFree_NA }
};

static const uint8_t
RtemsTaskReqCreateTask_Map[] = {
  6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6, 5, 6, 5, 7, 5, 7, 5,
  8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5,
  9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 6, 5, 6, 5, 7, 5,
  7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6, 5, 6, 5, 7, 5,
  7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6, 5, 6, 5,
  7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 6, 5, 6, 5, 7, 5, 7, 5,
  8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 6, 5,
  6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 6, 5, 6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5,
  9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 6, 5,
  6, 5, 7, 5, 7, 5, 8, 5, 8, 5, 9, 5, 9, 5, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t RtemsTaskReqCreateTask_Scope( void *arg, char *buf, size_t n )
{
  RtemsTaskReqCreateTask_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 12 ];
    size_t i;

    for ( i = 0; i < 12; ++i ) {
      pcd[ i ] = RtemsTaskReqCreateTask_PreRepOffset[ i ]
                                                    [ ctx->Map.pcs[ i ] ] +
                 RtemsTaskReqCreateTask_GetRepresentative( ctx, i );
    }

    return T_get_scope( RtemsTaskReqCreateTask_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture RtemsTaskReqCreateTask_Fixture = {
  .setup = RtemsTaskReqCreateTask_Setup_Wrap,
  .stop = NULL,
  .teardown = RtemsTaskReqCreateTask_Teardown_Wrap,
  .scope = RtemsTaskReqCreateTask_Scope,
  .initial_context = &RtemsTaskReqCreateTask_Instance
};

static const uint16_t RtemsTaskReqCreateTask_Weights[] =
  { 3072, 1536, 768, 384, 192, 96, 32, 16, 8, 4, 2, 1 };

static void RtemsTaskReqCreateTask_Skip(
  RtemsTaskReqCreateTask_Context *ctx,
  size_t                          index
)
{
  switch ( index + 1 ) {
    case 1:
      ctx->Map.pcs[ 1 ] = RtemsTaskReqCreateTask_Pre_Free_NA - 1;
      /* Fall through */
    case 2:
      ctx->Map.pcs[ 2 ] = RtemsTaskReqCreateTask_Pre_Zombie_NA - 1;
      /* Fall through */
    case 3:
      ctx->Map.pcs[ 3 ] = RtemsTaskReqCreateTask_Pre_Name_NA - 1;
      /* Fall through */
    case 4:
      ctx->Map.pcs[ 4 ] = RtemsTaskReqCreateTask_Pre_Id_NA - 1;
      /* Fall through */
    case 5:
      ctx->Map.pcs[ 5 ] = RtemsTaskReqCreateTask_Pre_SystemTask_NA - 1;
      /* Fall through */
    case 6:
      ctx->Map.pcs[ 6 ] = RtemsTaskReqCreateTask_Pre_Priority_NA - 1;
      /* Fall through */
    case 7:
      ctx->Map.pcs[ 7 ] = RtemsTaskReqCreateTask_Pre_StackPrep_NA - 1;
      /* Fall through */
    case 8:
      ctx->Map.pcs[ 8 ] = RtemsTaskReqCreateTask_Pre_Timeslice_NA - 1;
      /* Fall through */
    case 9:
      ctx->Map.pcs[ 9 ] = RtemsTaskReqCreateTask_Pre_ASR_NA - 1;
      /* Fall through */
    case 10:
      ctx->Map.pcs[ 10 ] = RtemsTaskReqCreateTask_Pre_IntLvl_NA - 1;
      /* Fall through */
    case 11:
      ctx->Map.pcs[ 11 ] = RtemsTaskReqCreateTask_Pre_ThreadInit_NA - 1;
      break;
  }
}

static inline RtemsTaskReqCreateTask_Entry RtemsTaskReqCreateTask_PopEntry(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  size_t index;

  if ( ctx->Map.skip ) {
    size_t i;

    ctx->Map.skip = false;
    index = 0;

    for ( i = 0; i < 12; ++i ) {
      index += RtemsTaskReqCreateTask_Weights[ i ] * ctx->Map.pcs[ i ];
    }
  } else {
    index = ctx->Map.index;
  }

  ctx->Map.index = index + 1;

  return RtemsTaskReqCreateTask_Entries[ RtemsTaskReqCreateTask_Map[ index ] ];
}

static void RtemsTaskReqCreateTask_TestVariant(
  RtemsTaskReqCreateTask_Context *ctx
)
{
  RtemsTaskReqCreateTask_Pre_HomeScheduler_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip ) {
    RtemsTaskReqCreateTask_Skip( ctx, 0 );
    return;
  }

  RtemsTaskReqCreateTask_Pre_Free_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  RtemsTaskReqCreateTask_Pre_Zombie_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  RtemsTaskReqCreateTask_Pre_Name_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  RtemsTaskReqCreateTask_Pre_Id_Prepare( ctx, ctx->Map.pcs[ 4 ] );
  RtemsTaskReqCreateTask_Pre_SystemTask_Prepare( ctx, ctx->Map.pcs[ 5 ] );
  RtemsTaskReqCreateTask_Pre_Priority_Prepare( ctx, ctx->Map.pcs[ 6 ] );
  RtemsTaskReqCreateTask_Pre_StackPrep_Prepare( ctx, ctx->Map.pcs[ 7 ] );
  RtemsTaskReqCreateTask_Pre_Timeslice_Prepare( ctx, ctx->Map.pcs[ 8 ] );
  RtemsTaskReqCreateTask_Pre_ASR_Prepare( ctx, ctx->Map.pcs[ 9 ] );
  RtemsTaskReqCreateTask_Pre_IntLvl_Prepare( ctx, ctx->Map.pcs[ 10 ] );
  RtemsTaskReqCreateTask_Pre_ThreadInit_Prepare( ctx, ctx->Map.pcs[ 11 ] );

  if ( ctx->Map.skip ) {
    RtemsTaskReqCreateTask_Skip( ctx, 11 );
    return;
  }

  if ( ctx->Map.skip_rep ) {
    return;
  }

  RtemsTaskReqCreateTask_Action( ctx );
  RtemsTaskReqCreateTask_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  RtemsTaskReqCreateTask_Post_Name_Check( ctx, ctx->Map.entry.Post_Name );
  RtemsTaskReqCreateTask_Post_IdObj_Check( ctx, ctx->Map.entry.Post_IdObj );
  RtemsTaskReqCreateTask_Post_Priority_Check(
    ctx,
    ctx->Map.entry.Post_Priority
  );
  RtemsTaskReqCreateTask_Post_KillZombies_Check(
    ctx,
    ctx->Map.entry.Post_KillZombies
  );
  RtemsTaskReqCreateTask_Post_Timeslice_Check(
    ctx,
    ctx->Map.entry.Post_Timeslice
  );
  RtemsTaskReqCreateTask_Post_ASR_Check( ctx, ctx->Map.entry.Post_ASR );
  RtemsTaskReqCreateTask_Post_IntLvl_Check( ctx, ctx->Map.entry.Post_IntLvl );
  RtemsTaskReqCreateTask_Post_StackFree_Check(
    ctx,
    ctx->Map.entry.Post_StackFree
  );
}

static T_fixture_node RtemsTaskReqCreateTask_Node;

static T_remark RtemsTaskReqCreateTask_Remark = {
  .next = NULL,
  .remark = "RtemsTaskReqCreateTask"
};

void RtemsTaskReqCreateTask_Run( TaskCreateContext *tc_ctx )
{
  RtemsTaskReqCreateTask_Context *ctx;

  ctx = &RtemsTaskReqCreateTask_Instance;
  ctx->tc_ctx = tc_ctx;

  ctx = T_push_fixture(
    &RtemsTaskReqCreateTask_Node,
    &RtemsTaskReqCreateTask_Fixture
  );
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ctx->Map.skip = false;
  RtemsTaskReqCreateTask_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = RtemsTaskReqCreateTask_Pre_HomeScheduler_First;
    ctx->Map.pcs[ 0 ] < RtemsTaskReqCreateTask_Pre_HomeScheduler_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = RtemsTaskReqCreateTask_Pre_Free_Yes;
      ctx->Map.pcs[ 1 ] < RtemsTaskReqCreateTask_Pre_Free_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = RtemsTaskReqCreateTask_Pre_Zombie_Task;
        ctx->Map.pcs[ 2 ] < RtemsTaskReqCreateTask_Pre_Zombie_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        for (
          ctx->Map.pcs[ 3 ] = RtemsTaskReqCreateTask_Pre_Name_Valid;
          ctx->Map.pcs[ 3 ] < RtemsTaskReqCreateTask_Pre_Name_NA;
          ++ctx->Map.pcs[ 3 ]
        ) {
          for (
            ctx->Map.pcs[ 4 ] = RtemsTaskReqCreateTask_Pre_Id_Valid;
            ctx->Map.pcs[ 4 ] < RtemsTaskReqCreateTask_Pre_Id_NA;
            ++ctx->Map.pcs[ 4 ]
          ) {
            for (
              ctx->Map.pcs[ 5 ] = RtemsTaskReqCreateTask_Pre_SystemTask_Yes;
              ctx->Map.pcs[ 5 ] < RtemsTaskReqCreateTask_Pre_SystemTask_NA;
              ++ctx->Map.pcs[ 5 ]
            ) {
              for (
                ctx->Map.pcs[ 6 ] = RtemsTaskReqCreateTask_Pre_Priority_Valid;
                ctx->Map.pcs[ 6 ] < RtemsTaskReqCreateTask_Pre_Priority_NA;
                ++ctx->Map.pcs[ 6 ]
              ) {
                for (
                  ctx->Map.pcs[ 7 ] =
                    RtemsTaskReqCreateTask_Pre_StackPrep_Accepted;
                  ctx->Map.pcs[ 7 ] < RtemsTaskReqCreateTask_Pre_StackPrep_NA;
                  ++ctx->Map.pcs[ 7 ]
                ) {
                  for (
                    ctx->Map.pcs[ 8 ] =
                      RtemsTaskReqCreateTask_Pre_Timeslice_Yes;
                    ctx->Map.pcs[ 8 ] <
                    RtemsTaskReqCreateTask_Pre_Timeslice_NA;
                    ++ctx->Map.pcs[ 8 ]
                  ) {
                    for (
                      ctx->Map.pcs[ 9 ] = RtemsTaskReqCreateTask_Pre_ASR_Yes;
                      ctx->Map.pcs[ 9 ] < RtemsTaskReqCreateTask_Pre_ASR_NA;
                      ++ctx->Map.pcs[ 9 ]
                    ) {
                      for (
                        ctx->Map.pcs[ 10 ] =
                          RtemsTaskReqCreateTask_Pre_IntLvl_Zero;
                        ctx->Map.pcs[ 10 ] <
                        RtemsTaskReqCreateTask_Pre_IntLvl_NA;
                        ++ctx->Map.pcs[ 10 ]
                      ) {
                        for (
                          ctx->Map.pcs[ 11 ] =
                            RtemsTaskReqCreateTask_Pre_ThreadInit_Accepted;
                          ctx->Map.pcs[ 11 ] <
                          RtemsTaskReqCreateTask_Pre_ThreadInit_NA;
                          ++ctx->Map.pcs[ 11 ]
                        ) {
                          ctx->Map.entry = RtemsTaskReqCreateTask_PopEntry(
                            ctx
                          );

                          for (
                            ctx->Map.rep = 0;
                            ctx->Map.rep <
                            RtemsTaskReqCreateTask_GetRepresentativeCount(
                              ctx
                            );
                            ++ctx->Map.rep
                          ) {
                            ctx->Map.skip_rep = false;
                            RtemsTaskReqCreateTask_Prepare( ctx );
                            RtemsTaskReqCreateTask_TestVariant( ctx );
                            RtemsTaskReqCreateTask_Cleanup( ctx );

                            if ( ctx->Map.skip ) {
                              break;
                            }

                            RtemsTaskReqCreateTask_MarkRepresentatives( ctx );
                          }
                        }
                      }
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }

  RtemsTaskReqCreateTask_CheckRepresentatives( ctx );

  T_add_remark( &RtemsTaskReqCreateTask_Remark );
  T_pop_fixture();
}

/** @} */
