/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsTaskReqCreate
 */

/*
 * Copyright (C) 2021, 2026 embedded brains GmbH & Co. KG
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
#include <rtems/score/stackimpl.h>
#include <rtems/score/threadimpl.h>

#include "tr-task-create.h"
#include "ts-config.h"
#include "tx-support.h"
#include "tx-task-create.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsTaskReqCreate spec:/rtems/task/req/create
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationOneCpu0
 *
 * @brief Tests the action requirement of rtems_task_create().
 *
 * @{
 */

typedef enum {
  RtemsTaskReqCreate_Pre_Stack_TooSmall,
  RtemsTaskReqCreate_Pre_Stack_Enough,
  RtemsTaskReqCreate_Pre_Stack_Huge,
  RtemsTaskReqCreate_Pre_Stack_NA
} RtemsTaskReqCreate_Pre_Stack;

typedef enum {
  RtemsTaskReqCreate_Post_Status_TaskRejected,
  RtemsTaskReqCreate_Post_Status_TaskAccepted,
  RtemsTaskReqCreate_Post_Status_NA
} RtemsTaskReqCreate_Post_Status;

typedef enum {
  RtemsTaskReqCreate_Post_Stack_Minimum,
  RtemsTaskReqCreate_Post_Stack_Requested,
  RtemsTaskReqCreate_Post_Stack_NA
} RtemsTaskReqCreate_Post_Stack;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Stack_NA : 1;
  uint8_t Post_Status : 2;
  uint8_t Post_Stack : 2;
} RtemsTaskReqCreate_Entry;

typedef enum {
  STACK_SIZE_ZERO,
  STACK_SIZE_MIN_MINUS_ONE,
  STACK_SIZE_MIN,
  STACK_SIZE_MIN_PLUS_ONE,
  STACK_SIZE_MAX,
  STACK_SIZE_MAX_PLUS_ONE,
  STACK_SIZE_SIZE_MAX
} StackSize;

/**
 * @brief Test context for spec:/rtems/task/req/create test case.
 */
typedef struct {
  /**
   * @brief This member contains the Classic API task creation test context.
   */
  TaskCreateContext tc_ctx;

  /**
   * @brief This member specifies the kind of the `stack_size` parameter.
   */
  StackSize stack_size;

  /**
   * @brief This member counts the tasks created by the directive.
   */
  size_t stacks;

  /**
   * @brief This member counts the created tasks with a task stack size less
   *   than the configured minimum size.
   */
  size_t stacks_below_minimum;

  /**
   * @brief This member counts the created tasks with a task stack size less
   *   than the size specified by the `stack_size` parameter.
   */
  size_t stacks_below_request;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 1 ];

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
    bool rep_ran[ 8 ];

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
    RtemsTaskReqCreate_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsTaskReqCreate_Context;

static RtemsTaskReqCreate_Context RtemsTaskReqCreate_Instance;

static const char *const RtemsTaskReqCreate_PreDesc_Stack[] = {
  "TooSmallZero",
  "TooSmallMinMinusOne",
  "EnoughMin",
  "EnoughMinPlusOne",
  "EnoughMax",
  "HugeMaxPlusOne",
  "HugeSizeMax",
  "NA"
};

static const char *const *const RtemsTaskReqCreate_PreDesc[] = {
  RtemsTaskReqCreate_PreDesc_Stack,
  NULL
};

typedef enum {
  RtemsTaskReqCreate_Pre_Stack_TooSmall_Zero,
  RtemsTaskReqCreate_Pre_Stack_TooSmall_MinMinusOne
} RtemsTaskReqCreate_Pre_Stack_TooSmall_Rep;

typedef enum {
  RtemsTaskReqCreate_Pre_Stack_Enough_Min,
  RtemsTaskReqCreate_Pre_Stack_Enough_MinPlusOne,
  RtemsTaskReqCreate_Pre_Stack_Enough_Max
} RtemsTaskReqCreate_Pre_Stack_Enough_Rep;

typedef enum {
  RtemsTaskReqCreate_Pre_Stack_Huge_MaxPlusOne,
  RtemsTaskReqCreate_Pre_Stack_Huge_SizeMax
} RtemsTaskReqCreate_Pre_Stack_Huge_Rep;

static const uint8_t RtemsTaskReqCreate_PreRepOffset_Stack[] =
  { 0, 2, 5, 7, 8 };

static const uint8_t *const RtemsTaskReqCreate_PreRepOffset[] = {
  RtemsTaskReqCreate_PreRepOffset_Stack
};

static size_t RtemsTaskReqCreate_GetRepresentativeCountOf(
  const RtemsTaskReqCreate_Context *ctx,
  size_t                            index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = RtemsTaskReqCreate_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t RtemsTaskReqCreate_GetRepresentative(
  const RtemsTaskReqCreate_Context *ctx,
  size_t                            index
)
{
  size_t count;

  count = RtemsTaskReqCreate_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t RtemsTaskReqCreate_GetRepresentativeCount(
  const RtemsTaskReqCreate_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 1; ++i ) {
    size_t count_of_condition;

    count_of_condition = RtemsTaskReqCreate_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static RtemsTaskReqCreate_Pre_Stack_TooSmall_Rep
RtemsTaskReqCreate_Pre_Stack_TooSmall_GetRepresentative(
  const RtemsTaskReqCreate_Context *ctx
)
{
  return (
    RtemsTaskReqCreate_Pre_Stack_TooSmall_Rep
  ) RtemsTaskReqCreate_GetRepresentative( ctx, 0 );
}

static RtemsTaskReqCreate_Pre_Stack_Enough_Rep
RtemsTaskReqCreate_Pre_Stack_Enough_GetRepresentative(
  const RtemsTaskReqCreate_Context *ctx
)
{
  return (
    RtemsTaskReqCreate_Pre_Stack_Enough_Rep
  ) RtemsTaskReqCreate_GetRepresentative( ctx, 0 );
}

static RtemsTaskReqCreate_Pre_Stack_Huge_Rep
RtemsTaskReqCreate_Pre_Stack_Huge_GetRepresentative(
  const RtemsTaskReqCreate_Context *ctx
)
{
  return (
    RtemsTaskReqCreate_Pre_Stack_Huge_Rep
  ) RtemsTaskReqCreate_GetRepresentative( ctx, 0 );
}

static const uint8_t RtemsTaskReqCreate_PreRepBase[] = { 0 };

static const uint8_t RtemsTaskReqCreate_PreRepStates[] = { 3 };

static void RtemsTaskReqCreate_ResetRepresentatives(
  RtemsTaskReqCreate_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 8; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void RtemsTaskReqCreate_MarkRepresentatives(
  RtemsTaskReqCreate_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 1; ++i ) {
    size_t rep;

    rep = RtemsTaskReqCreate_PreRepBase[ i ] +
          RtemsTaskReqCreate_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          RtemsTaskReqCreate_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void RtemsTaskReqCreate_CheckRepresentatives(
  const RtemsTaskReqCreate_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 1; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = RtemsTaskReqCreate_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ RtemsTaskReqCreate_PreRepBase[ i ] ];

    for ( state = 0; state < RtemsTaskReqCreate_PreRepStates[ i ]; ++state ) {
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
            RtemsTaskReqCreate_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef RtemsTaskReqCreate_Context Context;

static size_t GetMaximumStackSize( bool is_fp )
{
  size_t size;

  size = test_task_storage_size;

  while ( _Stack_Extend_size( size, is_fp ) > test_task_storage_size ) {
    --size;
  }

  T_quiet_gt_sz( size, TEST_MINIMUM_STACK_SIZE + 1 );
  return size;
}

static size_t GetStackSize( const Context *ctx, rtems_attribute attributes )
{
  bool is_fp;

  is_fp = TaskCreateIsFloatingPoint( attributes );

  switch ( ctx->stack_size ) {
    case STACK_SIZE_ZERO:
      return 0;
    case STACK_SIZE_MIN_MINUS_ONE:
      return TEST_MINIMUM_STACK_SIZE - 1;
    case STACK_SIZE_MIN:
      return TEST_MINIMUM_STACK_SIZE;
    case STACK_SIZE_MIN_PLUS_ONE:
      return TEST_MINIMUM_STACK_SIZE + 1;
    case STACK_SIZE_MAX:
      return GetMaximumStackSize( is_fp );
    case STACK_SIZE_MAX_PLUS_ONE:
      return GetMaximumStackSize( is_fp ) + 1;
    default:
      return SIZE_MAX;
  }
}

static rtems_status_code Create(
  TaskCreateContext       *tc_ctx,
  const rtems_task_config *config,
  rtems_id                *id
)
{
  Context          *ctx;
  rtems_status_code sc;
  size_t            stack_size;
  size_t            actual_stack_size;

  ctx = RTEMS_CONTAINER_OF( tc_ctx, Context, tc_ctx );
  stack_size = GetStackSize( ctx, config->attributes );
  sc = rtems_task_create(
    config->name,
    config->initial_priority,
    stack_size,
    config->initial_modes,
    config->attributes,
    id
  );

  if ( sc == RTEMS_SUCCESSFUL ) {
    test_task_stack_get_last(
      &tc_ctx->thread.stack_area_begin,
      &tc_ctx->thread.stack_area_size
    );
    actual_stack_size = GetThread( *id )->Start.Initial_stack.size;
    ++ctx->stacks;

    if ( actual_stack_size < TEST_MINIMUM_STACK_SIZE ) {
      ++ctx->stacks_below_minimum;
    }

    if ( actual_stack_size < stack_size ) {
      ++ctx->stacks_below_request;
    }
  }

  return sc;
}

static void RtemsTaskReqCreate_Pre_Stack_Prepare(
  RtemsTaskReqCreate_Context  *ctx,
  RtemsTaskReqCreate_Pre_Stack state
)
{
  switch ( state ) {
    case RtemsTaskReqCreate_Pre_Stack_TooSmall: {
      /*
       * While the `stack_size` parameter is less than the configured minimum
       * size.
       */
      switch (
        RtemsTaskReqCreate_Pre_Stack_TooSmall_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqCreate_Pre_Stack_TooSmall_Zero: {
          ctx->stack_size = STACK_SIZE_ZERO;
          break;
        }

        case RtemsTaskReqCreate_Pre_Stack_TooSmall_MinMinusOne: {
          ctx->stack_size = STACK_SIZE_MIN_MINUS_ONE;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqCreate_Pre_Stack_Enough: {
      /*
       * While the `stack_size` parameter is greater than or equal to the
       * configured minimum size, while the task stack allocator can allocate a
       * task stack of this size.
       */
      switch ( RtemsTaskReqCreate_Pre_Stack_Enough_GetRepresentative( ctx ) ) {
        case RtemsTaskReqCreate_Pre_Stack_Enough_Min: {
          ctx->stack_size = STACK_SIZE_MIN;
          break;
        }

        case RtemsTaskReqCreate_Pre_Stack_Enough_MinPlusOne: {
          ctx->stack_size = STACK_SIZE_MIN_PLUS_ONE;
          break;
        }

        case RtemsTaskReqCreate_Pre_Stack_Enough_Max: {
          ctx->stack_size = STACK_SIZE_MAX;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqCreate_Pre_Stack_Huge: {
      /*
       * While the task stack allocator cannot allocate a task stack of the
       * size specified by the `stack_size` parameter.
       */
      switch ( RtemsTaskReqCreate_Pre_Stack_Huge_GetRepresentative( ctx ) ) {
        case RtemsTaskReqCreate_Pre_Stack_Huge_MaxPlusOne: {
          ctx->stack_size = STACK_SIZE_MAX_PLUS_ONE;
          ctx->tc_ctx.stack_rejected = true;
          break;
        }

        case RtemsTaskReqCreate_Pre_Stack_Huge_SizeMax: {
          ctx->stack_size = STACK_SIZE_SIZE_MAX;
          ctx->tc_ctx.stack_rejected = true;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqCreate_Pre_Stack_NA:
      break;
  }
}

static void RtemsTaskReqCreate_Post_Status_Check(
  RtemsTaskReqCreate_Context    *ctx,
  RtemsTaskReqCreate_Post_Status state
)
{
  switch ( state ) {
    case RtemsTaskReqCreate_Post_Status_TaskRejected: {
      /*
       * The rtems_task_create() call shall behave as specified by
       * spec:/rtems/task/req/create-task where the `name` parameter specifies
       * the name of the task configuration, where the `initial_priority`
       * parameter specifies the initial priority of the task configuration,
       * where the `initial_modes` parameter specifies the initial modes of the
       * task configuration, where the `attribute_set` parameter specifies the
       * attributes of the task configuration, where the `id` parameter
       * specifies the identifier parameter, and where the task stack
       * preparation rejects the task stack with the status RTEMS_UNSATISFIED.
       */
      RtemsTaskReqCreateTask_Run( &ctx->tc_ctx );
      break;
    }

    case RtemsTaskReqCreate_Post_Status_TaskAccepted: {
      /*
       * The rtems_task_create() call shall behave as specified by
       * spec:/rtems/task/req/create-task where the `name` parameter specifies
       * the name of the task configuration, where the `initial_priority`
       * parameter specifies the initial priority of the task configuration,
       * where the `initial_modes` parameter specifies the initial modes of the
       * task configuration, where the `attribute_set` parameter specifies the
       * attributes of the task configuration, where the `id` parameter
       * specifies the identifier parameter, and where the task stack
       * preparation accepts the task stack.
       */
      RtemsTaskReqCreateTask_Run( &ctx->tc_ctx );
      break;
    }

    case RtemsTaskReqCreate_Post_Status_NA:
      break;
  }
}

static void RtemsTaskReqCreate_Post_Stack_Check(
  RtemsTaskReqCreate_Context   *ctx,
  RtemsTaskReqCreate_Post_Stack state
)
{
  switch ( state ) {
    case RtemsTaskReqCreate_Post_Stack_Minimum: {
      /*
       * The task stack of the created task shall have at least the configured
       * minimum size.
       */
      T_gt_sz( ctx->stacks, 0 );
      T_eq_sz( ctx->stacks_below_minimum, 0 );
      break;
    }

    case RtemsTaskReqCreate_Post_Stack_Requested: {
      /*
       * The task stack of the created task shall have at least the size
       * specified by the `stack_size` parameter.
       */
      T_gt_sz( ctx->stacks, 0 );
      T_eq_sz( ctx->stacks_below_request, 0 );
      break;
    }

    case RtemsTaskReqCreate_Post_Stack_NA:
      break;
  }
}

static void RtemsTaskReqCreate_Setup( RtemsTaskReqCreate_Context *ctx )
{
  ctx->tc_ctx.create = Create;
  TaskCreateInitialize( &ctx->tc_ctx );
  SetSelfPriority( PRIO_NORMAL );
}

static void RtemsTaskReqCreate_Setup_Wrap( void *arg )
{
  RtemsTaskReqCreate_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  RtemsTaskReqCreate_Setup( ctx );
}

static void RtemsTaskReqCreate_Teardown( RtemsTaskReqCreate_Context *ctx )
{
  ThreadCreateDestroy( &ctx->tc_ctx.thread );
  RestoreRunnerPriority();
}

static void RtemsTaskReqCreate_Teardown_Wrap( void *arg )
{
  RtemsTaskReqCreate_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  RtemsTaskReqCreate_Teardown( ctx );
}

static void RtemsTaskReqCreate_Prepare( RtemsTaskReqCreate_Context *ctx )
{
  ctx->tc_ctx.stack_rejected = false;
  ctx->tc_ctx.stack_status = RTEMS_UNSATISFIED;
  ctx->stacks = 0;
  ctx->stacks_below_minimum = 0;
  ctx->stacks_below_request = 0;
}

static void RtemsTaskReqCreate_Action( void )
{
  /* The post-conditions call the directive through the runner */
}

/* clang-format off */

static const RtemsTaskReqCreate_Entry
RtemsTaskReqCreate_Entries[] = {
  { 0, 0, RtemsTaskReqCreate_Post_Status_TaskAccepted,
    RtemsTaskReqCreate_Post_Stack_Minimum },
  { 0, 0, RtemsTaskReqCreate_Post_Status_TaskAccepted,
    RtemsTaskReqCreate_Post_Stack_Requested },
  { 0, 0, RtemsTaskReqCreate_Post_Status_TaskRejected,
    RtemsTaskReqCreate_Post_Stack_NA }
};

static const uint8_t
RtemsTaskReqCreate_Map[] = {
  0, 1, 2
};

/* clang-format on */

static size_t RtemsTaskReqCreate_Scope( void *arg, char *buf, size_t n )
{
  RtemsTaskReqCreate_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 1 ];
    size_t i;

    for ( i = 0; i < 1; ++i ) {
      pcd[ i ] = RtemsTaskReqCreate_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 RtemsTaskReqCreate_GetRepresentative( ctx, i );
    }

    return T_get_scope( RtemsTaskReqCreate_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture RtemsTaskReqCreate_Fixture = {
  .setup = RtemsTaskReqCreate_Setup_Wrap,
  .stop = NULL,
  .teardown = RtemsTaskReqCreate_Teardown_Wrap,
  .scope = RtemsTaskReqCreate_Scope,
  .initial_context = &RtemsTaskReqCreate_Instance
};

static inline RtemsTaskReqCreate_Entry RtemsTaskReqCreate_PopEntry(
  RtemsTaskReqCreate_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return RtemsTaskReqCreate_Entries[ RtemsTaskReqCreate_Map[ index ] ];
}

static void RtemsTaskReqCreate_TestVariant( RtemsTaskReqCreate_Context *ctx )
{
  RtemsTaskReqCreate_Pre_Stack_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  RtemsTaskReqCreate_Action();
  RtemsTaskReqCreate_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  RtemsTaskReqCreate_Post_Stack_Check( ctx, ctx->Map.entry.Post_Stack );
}

/**
 * @fn void T_case_body_RtemsTaskReqCreate( void )
 */
T_TEST_CASE_FIXTURE( RtemsTaskReqCreate, &RtemsTaskReqCreate_Fixture )
{
  RtemsTaskReqCreate_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  RtemsTaskReqCreate_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = RtemsTaskReqCreate_Pre_Stack_TooSmall;
    ctx->Map.pcs[ 0 ] < RtemsTaskReqCreate_Pre_Stack_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = RtemsTaskReqCreate_PopEntry( ctx );

    for (
      ctx->Map.rep = 0;
      ctx->Map.rep < RtemsTaskReqCreate_GetRepresentativeCount( ctx );
      ++ctx->Map.rep
    ) {
      ctx->Map.skip_rep = false;
      RtemsTaskReqCreate_Prepare( ctx );
      RtemsTaskReqCreate_TestVariant( ctx );

      RtemsTaskReqCreate_MarkRepresentatives( ctx );
    }
  }

  RtemsTaskReqCreate_CheckRepresentatives( ctx );
}

/** @} */
