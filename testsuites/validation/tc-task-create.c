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
  RtemsTaskReqCreate_Pre_FloatingPoint_Yes,
  RtemsTaskReqCreate_Pre_FloatingPoint_No,
  RtemsTaskReqCreate_Pre_FloatingPoint_NA
} RtemsTaskReqCreate_Pre_FloatingPoint;

typedef enum {
  RtemsTaskReqCreate_Pre_Stack_TooSmall,
  RtemsTaskReqCreate_Pre_Stack_Enough,
  RtemsTaskReqCreate_Pre_Stack_Huge,
  RtemsTaskReqCreate_Pre_Stack_NA
} RtemsTaskReqCreate_Pre_Stack;

typedef enum {
  RtemsTaskReqCreate_Post_StackPrep_Accepted,
  RtemsTaskReqCreate_Post_StackPrep_Rejected,
  RtemsTaskReqCreate_Post_StackPrep_NA
} RtemsTaskReqCreate_Post_StackPrep;

typedef enum {
  RtemsTaskReqCreate_Post_Stack_Minimum,
  RtemsTaskReqCreate_Post_Stack_Requested,
  RtemsTaskReqCreate_Post_Stack_NA
} RtemsTaskReqCreate_Post_Stack;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_FloatingPoint_NA : 1;
  uint8_t Pre_Stack_NA : 1;
  uint8_t Post_StackPrep : 2;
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
   * @brief This member contains the status of the directive call.
   */
  rtems_status_code status;

  /**
   * @brief This member contains the identifier of the created task.
   */
  rtems_id id;

  /**
   * @brief This member specifies the `attribute_set` parameter.
   */
  rtems_attribute attributes;

  /**
   * @brief This member specifies the kind of the `stack_size` parameter.
   */
  StackSize stack_size;

  /**
   * @brief This member contains the `stack_size` parameter of the directive
   *   call.
   */
  size_t requested_stack_size;

  /**
   * @brief This member contains the size of the task stack of the created
   *   task.
   */
  size_t actual_stack_size;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 2 ];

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
    bool rep_ran[ 11 ];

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

static const char *const RtemsTaskReqCreate_PreDesc_FloatingPoint[] =
  { "Yes", "No", "NA" };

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
  RtemsTaskReqCreate_PreDesc_FloatingPoint,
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

static const uint8_t RtemsTaskReqCreate_PreRepOffset_FloatingPoint[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqCreate_PreRepOffset_Stack[] =
  { 0, 2, 5, 7, 8 };

static const uint8_t *const RtemsTaskReqCreate_PreRepOffset[] = {
  RtemsTaskReqCreate_PreRepOffset_FloatingPoint,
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

  for ( i = 0; i < 2; ++i ) {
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
  ) RtemsTaskReqCreate_GetRepresentative( ctx, 1 );
}

static RtemsTaskReqCreate_Pre_Stack_Enough_Rep
RtemsTaskReqCreate_Pre_Stack_Enough_GetRepresentative(
  const RtemsTaskReqCreate_Context *ctx
)
{
  return (
    RtemsTaskReqCreate_Pre_Stack_Enough_Rep
  ) RtemsTaskReqCreate_GetRepresentative( ctx, 1 );
}

static RtemsTaskReqCreate_Pre_Stack_Huge_Rep
RtemsTaskReqCreate_Pre_Stack_Huge_GetRepresentative(
  const RtemsTaskReqCreate_Context *ctx
)
{
  return (
    RtemsTaskReqCreate_Pre_Stack_Huge_Rep
  ) RtemsTaskReqCreate_GetRepresentative( ctx, 1 );
}

static const uint8_t RtemsTaskReqCreate_PreRepBase[] = { 0, 3 };

static const uint8_t RtemsTaskReqCreate_PreRepStates[] = { 2, 3 };

static void RtemsTaskReqCreate_ResetRepresentatives(
  RtemsTaskReqCreate_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 11; ++i ) {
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

  for ( i = 0; i < 2; ++i ) {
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

  for ( i = 0; i < 2; ++i ) {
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

#define NAME rtems_build_name( 'T', 'E', 'S', 'T' )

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

static size_t GetStackSize( const Context *ctx )
{
  bool is_fp;

  is_fp = TaskCreateIsFloatingPoint( ctx->attributes );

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

static void RtemsTaskReqCreate_Pre_FloatingPoint_Prepare(
  RtemsTaskReqCreate_Context          *ctx,
  RtemsTaskReqCreate_Pre_FloatingPoint state
)
{
  switch ( state ) {
    case RtemsTaskReqCreate_Pre_FloatingPoint_Yes: {
      /*
       * While the `attribute_set` parameter specifies a floating-point task.
       */
      ctx->attributes = RTEMS_FLOATING_POINT;
      break;
    }

    case RtemsTaskReqCreate_Pre_FloatingPoint_No: {
      /*
       * While the `attribute_set` parameter specifies no floating-point task.
       */
      ctx->attributes = RTEMS_NO_FLOATING_POINT;
      break;
    }

    case RtemsTaskReqCreate_Pre_FloatingPoint_NA:
      break;
  }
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
          break;
        }

        case RtemsTaskReqCreate_Pre_Stack_Huge_SizeMax: {
          ctx->stack_size = STACK_SIZE_SIZE_MAX;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqCreate_Pre_Stack_NA:
      break;
  }
}

static void RtemsTaskReqCreate_Post_StackPrep_Check(
  RtemsTaskReqCreate_Context       *ctx,
  RtemsTaskReqCreate_Post_StackPrep state
)
{
  switch ( state ) {
    case RtemsTaskReqCreate_Post_StackPrep_Accepted: {
      /*
       * The task stack preparation of the rtems_task_create() call shall
       * accept the task stack.
       */
      T_rsc_success( ctx->status );
      break;
    }

    case RtemsTaskReqCreate_Post_StackPrep_Rejected: {
      /*
       * The task stack preparation of the rtems_task_create() call shall
       * reject the task stack with the status RTEMS_UNSATISFIED.
       */
      T_rsc( ctx->status, RTEMS_UNSATISFIED );
      break;
    }

    case RtemsTaskReqCreate_Post_StackPrep_NA:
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
      T_ge_sz( ctx->actual_stack_size, TEST_MINIMUM_STACK_SIZE );
      break;
    }

    case RtemsTaskReqCreate_Post_Stack_Requested: {
      /*
       * The task stack of the created task shall have at least the size
       * specified by the `stack_size` parameter.
       */
      T_ge_sz( ctx->actual_stack_size, ctx->requested_stack_size );
      break;
    }

    case RtemsTaskReqCreate_Post_Stack_NA:
      break;
  }
}

static void RtemsTaskReqCreate_Prepare( RtemsTaskReqCreate_Context *ctx )
{
  ctx->id = INVALID_ID;
  ctx->status = RTEMS_NOT_IMPLEMENTED;
  ctx->actual_stack_size = 0;
}

static void RtemsTaskReqCreate_Action( RtemsTaskReqCreate_Context *ctx )
{
  ctx->requested_stack_size = GetStackSize( ctx );
  ctx->status = rtems_task_create(
    NAME,
    PRIO_HIGH,
    ctx->requested_stack_size,
    RTEMS_DEFAULT_MODES,
    ctx->attributes,
    &ctx->id
  );

  if ( ctx->status == RTEMS_SUCCESSFUL ) {
    ctx->actual_stack_size = GetThread( ctx->id )->Start.Initial_stack.size;
  }
}

static void RtemsTaskReqCreate_Cleanup( RtemsTaskReqCreate_Context *ctx )
{
  if ( ctx->id != INVALID_ID ) {
    DeleteTask( ctx->id );
  }
}

/* clang-format off */

static const RtemsTaskReqCreate_Entry
RtemsTaskReqCreate_Entries[] = {
  { 0, 0, 0, RtemsTaskReqCreate_Post_StackPrep_Accepted,
    RtemsTaskReqCreate_Post_Stack_Minimum },
  { 0, 0, 0, RtemsTaskReqCreate_Post_StackPrep_Accepted,
    RtemsTaskReqCreate_Post_Stack_Requested },
  { 0, 0, 0, RtemsTaskReqCreate_Post_StackPrep_Rejected,
    RtemsTaskReqCreate_Post_Stack_NA }
};

static const uint8_t
RtemsTaskReqCreate_Map[] = {
  0, 1, 2, 0, 1, 2
};

/* clang-format on */

static size_t RtemsTaskReqCreate_Scope( void *arg, char *buf, size_t n )
{
  RtemsTaskReqCreate_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 2 ];
    size_t i;

    for ( i = 0; i < 2; ++i ) {
      pcd[ i ] = RtemsTaskReqCreate_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 RtemsTaskReqCreate_GetRepresentative( ctx, i );
    }

    return T_get_scope( RtemsTaskReqCreate_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture RtemsTaskReqCreate_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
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
  RtemsTaskReqCreate_Pre_FloatingPoint_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  RtemsTaskReqCreate_Pre_Stack_Prepare( ctx, ctx->Map.pcs[ 1 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  RtemsTaskReqCreate_Action( ctx );
  RtemsTaskReqCreate_Post_StackPrep_Check(
    ctx,
    ctx->Map.entry.Post_StackPrep
  );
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
    ctx->Map.pcs[ 0 ] = RtemsTaskReqCreate_Pre_FloatingPoint_Yes;
    ctx->Map.pcs[ 0 ] < RtemsTaskReqCreate_Pre_FloatingPoint_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = RtemsTaskReqCreate_Pre_Stack_TooSmall;
      ctx->Map.pcs[ 1 ] < RtemsTaskReqCreate_Pre_Stack_NA;
      ++ctx->Map.pcs[ 1 ]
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
        RtemsTaskReqCreate_Cleanup( ctx );

        RtemsTaskReqCreate_MarkRepresentatives( ctx );
      }
    }
  }

  RtemsTaskReqCreate_CheckRepresentatives( ctx );
}

/** @} */
