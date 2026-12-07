/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsTaskReqConstruct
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
#include <rtems/score/context.h>
#include <rtems/score/stackimpl.h>
#include <rtems/score/threadimpl.h>
#include <rtems/score/tls.h>

#include "tr-task-create.h"
#include "ts-config.h"
#include "tx-support.h"
#include "tx-task-create.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsTaskReqConstruct spec:/rtems/task/req/construct
 *
 * @ingroup TestsuitesValidation1
 * @ingroup TestsuitesValidationOneCpu1
 *
 * @brief Tests the action requirement of rtems_task_construct().
 *
 * @{
 */

typedef enum {
  RtemsTaskReqConstruct_Pre_Config_Valid,
  RtemsTaskReqConstruct_Pre_Config_Null,
  RtemsTaskReqConstruct_Pre_Config_NA
} RtemsTaskReqConstruct_Pre_Config;

typedef enum {
  RtemsTaskReqConstruct_Pre_StorageFree_Handler,
  RtemsTaskReqConstruct_Pre_StorageFree_Null,
  RtemsTaskReqConstruct_Pre_StorageFree_NA
} RtemsTaskReqConstruct_Pre_StorageFree;

typedef enum {
  RtemsTaskReqConstruct_Pre_TLS_Enough,
  RtemsTaskReqConstruct_Pre_TLS_TooSmall,
  RtemsTaskReqConstruct_Pre_TLS_NA
} RtemsTaskReqConstruct_Pre_TLS;

typedef enum {
  RtemsTaskReqConstruct_Pre_Stack_Enough,
  RtemsTaskReqConstruct_Pre_Stack_TooSmall,
  RtemsTaskReqConstruct_Pre_Stack_NA
} RtemsTaskReqConstruct_Pre_Stack;

typedef enum {
  RtemsTaskReqConstruct_Post_Status_InvAddr,
  RtemsTaskReqConstruct_Post_Status_TaskAccepted,
  RtemsTaskReqConstruct_Post_Status_TaskRejected,
  RtemsTaskReqConstruct_Post_Status_NA
} RtemsTaskReqConstruct_Post_Status;

typedef enum {
  RtemsTaskReqConstruct_Post_StorageFree_No,
  RtemsTaskReqConstruct_Post_StorageFree_NA
} RtemsTaskReqConstruct_Post_StorageFree;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Config_NA : 1;
  uint8_t Pre_StorageFree_NA : 1;
  uint8_t Pre_TLS_NA : 1;
  uint8_t Pre_Stack_NA : 1;
  uint8_t Post_Status : 2;
  uint8_t Post_StorageFree : 1;
} RtemsTaskReqConstruct_Entry;

#define STORAGE_COUNT 4

typedef enum {
  SIZE_ZERO,
  SIZE_EXACT_MINUS_ONE,
  SIZE_EXACT,
  SIZE_EXACT_PLUS_ONE,
  SIZE_MAX_TLS
} Size;

/**
 * @brief Test context for spec:/rtems/task/req/construct test case.
 */
typedef struct {
  /**
   * @brief This member contains the Classic API task creation test context.
   */
  TaskCreateContext tc_ctx;

  /**
   * @brief This member contains the status of the directive call.
   */
  rtems_status_code status;

  /**
   * @brief This member specifies the `config` parameter.
   */
  const rtems_task_config *config;

  /**
   * @brief This member provides the task configuration of the directive call.
   */
  rtems_task_config config_obj;

  /**
   * @brief This member provides the object referenced by the `id` parameter.
   */
  rtems_id id_obj;

  /**
   * @brief This member specifies the storage free handler of the task
   *   configuration.
   */
  void ( *storage_free )( void * );

  /**
   * @brief This member specifies the kind of the maximum thread-local storage
   *   size of the task configuration.
   */
  Size tls_size;

  /**
   * @brief This member specifies the kind of the task storage size of the task
   *   configuration.
   */
  Size storage_size;

  /**
   * @brief This member counts the storage free handler calls.
   */
  uint32_t storage_free_calls;

  /**
   * @brief This member counts the directive calls which rejected the task
   *   stack.
   */
  uint32_t rejected_calls;

  /**
   * @brief This member counts the storage free handler calls during directive
   *   calls which rejected the task stack.
   */
  uint32_t rejected_storage_free_calls;

  /**
   * @brief This member contains the in use indicator of each task storage area
   *   which the storage free handler has to free.
   */
  bool storage_in_use[ STORAGE_COUNT ];

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 4 ];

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
    bool rep_ran[ 17 ];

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
    RtemsTaskReqConstruct_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsTaskReqConstruct_Context;

static RtemsTaskReqConstruct_Context RtemsTaskReqConstruct_Instance;

static const char *const RtemsTaskReqConstruct_PreDesc_Config[] =
  { "Valid", "Null", "NA" };

static const char *const RtemsTaskReqConstruct_PreDesc_StorageFree[] =
  { "Handler", "Null", "NA" };

static const char *const RtemsTaskReqConstruct_PreDesc_TLS[] = {
  "EnoughExact",
  "EnoughExactPlusOne",
  "EnoughMax",
  "TooSmallZero",
  "TooSmallExactMinusOne",
  "NA"
};

static const char *const RtemsTaskReqConstruct_PreDesc_Stack[] = {
  "EnoughExact",
  "EnoughExactPlusOne",
  "TooSmallZero",
  "TooSmallExactMinusOne",
  "NA"
};

static const char *const *const RtemsTaskReqConstruct_PreDesc[] = {
  RtemsTaskReqConstruct_PreDesc_Config,
  RtemsTaskReqConstruct_PreDesc_StorageFree,
  RtemsTaskReqConstruct_PreDesc_TLS,
  RtemsTaskReqConstruct_PreDesc_Stack,
  NULL
};

typedef enum {
  RtemsTaskReqConstruct_Pre_TLS_Enough_Exact,
  RtemsTaskReqConstruct_Pre_TLS_Enough_ExactPlusOne,
  RtemsTaskReqConstruct_Pre_TLS_Enough_Max
} RtemsTaskReqConstruct_Pre_TLS_Enough_Rep;

typedef enum {
  RtemsTaskReqConstruct_Pre_TLS_TooSmall_Zero,
  RtemsTaskReqConstruct_Pre_TLS_TooSmall_ExactMinusOne
} RtemsTaskReqConstruct_Pre_TLS_TooSmall_Rep;

typedef enum {
  RtemsTaskReqConstruct_Pre_Stack_Enough_Exact,
  RtemsTaskReqConstruct_Pre_Stack_Enough_ExactPlusOne
} RtemsTaskReqConstruct_Pre_Stack_Enough_Rep;

typedef enum {
  RtemsTaskReqConstruct_Pre_Stack_TooSmall_Zero,
  RtemsTaskReqConstruct_Pre_Stack_TooSmall_ExactMinusOne
} RtemsTaskReqConstruct_Pre_Stack_TooSmall_Rep;

static const uint8_t RtemsTaskReqConstruct_PreRepOffset_Config[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqConstruct_PreRepOffset_StorageFree[] =
  { 0, 1, 2, 3 };

static const uint8_t RtemsTaskReqConstruct_PreRepOffset_TLS[] = { 0, 3, 5, 6 };

static const uint8_t RtemsTaskReqConstruct_PreRepOffset_Stack[] =
  { 0, 2, 4, 5 };

static const uint8_t *const RtemsTaskReqConstruct_PreRepOffset[] = {
  RtemsTaskReqConstruct_PreRepOffset_Config,
  RtemsTaskReqConstruct_PreRepOffset_StorageFree,
  RtemsTaskReqConstruct_PreRepOffset_TLS,
  RtemsTaskReqConstruct_PreRepOffset_Stack
};

static size_t RtemsTaskReqConstruct_GetRepresentativeCountOf(
  const RtemsTaskReqConstruct_Context *ctx,
  size_t                               index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = RtemsTaskReqConstruct_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t RtemsTaskReqConstruct_GetRepresentative(
  const RtemsTaskReqConstruct_Context *ctx,
  size_t                               index
)
{
  size_t count;

  count = RtemsTaskReqConstruct_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t RtemsTaskReqConstruct_GetRepresentativeCount(
  const RtemsTaskReqConstruct_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 4; ++i ) {
    size_t count_of_condition;

    count_of_condition = RtemsTaskReqConstruct_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static RtemsTaskReqConstruct_Pre_TLS_Enough_Rep
RtemsTaskReqConstruct_Pre_TLS_Enough_GetRepresentative(
  const RtemsTaskReqConstruct_Context *ctx
)
{
  return (
    RtemsTaskReqConstruct_Pre_TLS_Enough_Rep
  ) RtemsTaskReqConstruct_GetRepresentative( ctx, 2 );
}

static RtemsTaskReqConstruct_Pre_TLS_TooSmall_Rep
RtemsTaskReqConstruct_Pre_TLS_TooSmall_GetRepresentative(
  const RtemsTaskReqConstruct_Context *ctx
)
{
  return (
    RtemsTaskReqConstruct_Pre_TLS_TooSmall_Rep
  ) RtemsTaskReqConstruct_GetRepresentative( ctx, 2 );
}

static RtemsTaskReqConstruct_Pre_Stack_Enough_Rep
RtemsTaskReqConstruct_Pre_Stack_Enough_GetRepresentative(
  const RtemsTaskReqConstruct_Context *ctx
)
{
  return (
    RtemsTaskReqConstruct_Pre_Stack_Enough_Rep
  ) RtemsTaskReqConstruct_GetRepresentative( ctx, 3 );
}

static RtemsTaskReqConstruct_Pre_Stack_TooSmall_Rep
RtemsTaskReqConstruct_Pre_Stack_TooSmall_GetRepresentative(
  const RtemsTaskReqConstruct_Context *ctx
)
{
  return (
    RtemsTaskReqConstruct_Pre_Stack_TooSmall_Rep
  ) RtemsTaskReqConstruct_GetRepresentative( ctx, 3 );
}

static const uint8_t RtemsTaskReqConstruct_PreRepBase[] = { 0, 3, 6, 12 };

static const uint8_t RtemsTaskReqConstruct_PreRepStates[] = { 2, 2, 2, 2 };

static void RtemsTaskReqConstruct_ResetRepresentatives(
  RtemsTaskReqConstruct_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 17; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void RtemsTaskReqConstruct_MarkRepresentatives(
  RtemsTaskReqConstruct_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 4; ++i ) {
    size_t rep;

    rep = RtemsTaskReqConstruct_PreRepBase[ i ] +
          RtemsTaskReqConstruct_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          RtemsTaskReqConstruct_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void RtemsTaskReqConstruct_CheckRepresentatives(
  const RtemsTaskReqConstruct_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 4; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = RtemsTaskReqConstruct_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ RtemsTaskReqConstruct_PreRepBase[ i ] ];

    for (
      state = 0; state < RtemsTaskReqConstruct_PreRepStates[ i ]; ++state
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
            RtemsTaskReqConstruct_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

#define NAME rtems_build_name( 'T', 'E', 'S', 'T' )

typedef RtemsTaskReqConstruct_Context Context;

static _Thread_local volatile int tls_object;

#define TASK_STORAGE_SIZE                                \
  RTEMS_TASK_STORAGE_SIZE(                               \
    TEST_MAXIMUM_TLS_SIZE + TEST_MINIMUM_STACK_SIZE + 1, \
    RTEMS_FLOATING_POINT                                 \
  )

RTEMS_ALIGNED( RTEMS_TASK_STORAGE_ALIGNMENT )
static char task_storage[ STORAGE_COUNT ][ TASK_STORAGE_SIZE ];

static void StorageFree( void *ptr )
{
  Context *ctx;
  size_t   i;

  ctx = &RtemsTaskReqConstruct_Instance;
  ++ctx->storage_free_calls;

  for ( i = 0; i < STORAGE_COUNT; ++i ) {
    if ( ptr == task_storage[ i ] ) {
      T_true( ctx->storage_in_use[ i ] );
      ctx->storage_in_use[ i ] = false;
      return;
    }
  }

  T_unreachable();
}

static size_t GetSize( Size kind, size_t exact )
{
  switch ( kind ) {
    case SIZE_ZERO:
      return 0;
    case SIZE_EXACT_MINUS_ONE:
      return exact - 1;
    case SIZE_EXACT:
      return exact;
    case SIZE_EXACT_PLUS_ONE:
      return exact + 1;
    default:
      T_quiet_eq_int( kind, SIZE_MAX_TLS );
      return TEST_MAXIMUM_TLS_SIZE;
  }
}

typedef struct {
  const void *area;
  bool        used;
} IsUsedContext;

static bool IsUsedVisitor( rtems_tcb *tcb, void *arg )
{
  IsUsedContext *is_used;

  is_used = arg;

  if ( tcb->Start.Initial_stack.area == is_used->area ) {
    is_used->used = true;
  }

  return is_used->used;
}

/*
 * A storage area is in use while a thread uses it as its task stack, while
 * a zombie thread owns it, and while the storage free handler has to free
 * it.
 */
static bool IsStorageInUse( const Context *ctx, size_t i )
{
  IsUsedContext     is_used;
  const Chain_Node *node;

  if ( ctx->storage_in_use[ i ] ) {
    return true;
  }

  is_used.area = task_storage[ i ];
  is_used.used = false;
  rtems_task_iterate( IsUsedVisitor, &is_used );

  if ( is_used.used ) {
    return true;
  }

  node = _Chain_Immutable_first( &_Thread_Zombies.Chain );

  while ( !_Chain_Is_tail( &_Thread_Zombies.Chain, node ) ) {
    const Thread_Control *zombie;

    zombie = RTEMS_CONTAINER_OF( node, Thread_Control, Object.Node );

    if ( zombie->Start.Initial_stack.area == task_storage[ i ] ) {
      return true;
    }

    node = _Chain_Immutable_next( node );
  }

  return false;
}

static rtems_status_code Construct(
  Context                 *ctx,
  const rtems_task_config *config,
  rtems_id                *id
)
{
  rtems_task_config storage_config;
  rtems_status_code sc;
  size_t            required;
  size_t            i;
  uint32_t          storage_free_calls;

  for ( i = 0; i < STORAGE_COUNT; ++i ) {
    if ( !IsStorageInUse( ctx, i ) ) {
      break;
    }
  }

  T_quiet_lt_sz( i, STORAGE_COUNT );
  required = _TLS_Get_allocation_size() + _Stack_Minimum();

  if ( TaskCreateIsFloatingPoint( config->attributes ) ) {
    required += CONTEXT_FP_SIZE;
  }

  storage_config = *config;
  storage_config.storage_area = task_storage[ i ];
  storage_config.storage_free = ctx->storage_free;
  storage_config.maximum_thread_local_storage_size = GetSize(
    ctx->tls_size,
    _TLS_Get_allocation_size()
  );
  storage_config.storage_size = GetSize( ctx->storage_size, required );
  T_quiet_le_sz( storage_config.storage_size, TASK_STORAGE_SIZE );
  ctx->storage_in_use[ i ] = ( ctx->storage_free != NULL );
  ctx->tc_ctx.thread.stack_area_begin = storage_config.storage_area;
  ctx->tc_ctx.thread.stack_area_size = storage_config.storage_size;
  storage_free_calls = ctx->storage_free_calls;
  sc = rtems_task_construct( &storage_config, id );

  if ( sc == RTEMS_INVALID_SIZE ) {
    ++ctx->rejected_calls;
    ctx->rejected_storage_free_calls += ctx->storage_free_calls -
                                        storage_free_calls;
  }

  /*
   * The directive invokes the storage free handler only after a failed
   * thread initialization.  Other errors leave the storage area unused.
   */
  if ( sc != RTEMS_SUCCESSFUL && sc != RTEMS_UNSATISFIED ) {
    ctx->storage_in_use[ i ] = false;
  }

  return sc;
}

static size_t GetFreeStacks( ThreadCreateContext *base )
{
  Context *ctx;
  size_t   count;
  size_t   i;

  ctx = RTEMS_CONTAINER_OF( base, Context, tc_ctx.thread );
  count = 0;

  for ( i = 0; i < STORAGE_COUNT; ++i ) {
    if ( !IsStorageInUse( ctx, i ) ) {
      ++count;
    }
  }

  return count;
}

static rtems_status_code Create(
  TaskCreateContext       *tc_ctx,
  const rtems_task_config *config,
  rtems_id                *id
)
{
  Context *ctx;

  ctx = RTEMS_CONTAINER_OF( tc_ctx, Context, tc_ctx );

  return Construct( ctx, config, id );
}

static void RtemsTaskReqConstruct_Pre_Config_Prepare(
  RtemsTaskReqConstruct_Context   *ctx,
  RtemsTaskReqConstruct_Pre_Config state
)
{
  switch ( state ) {
    case RtemsTaskReqConstruct_Pre_Config_Valid: {
      /*
       * While the `config` parameter references an object of type
       * rtems_task_config.
       */
      ctx->config = &ctx->config_obj;
      break;
    }

    case RtemsTaskReqConstruct_Pre_Config_Null: {
      /*
       * While the `config` parameter is NULL.
       */
      ctx->config = NULL;
      break;
    }

    case RtemsTaskReqConstruct_Pre_Config_NA:
      break;
  }
}

static void RtemsTaskReqConstruct_Pre_StorageFree_Prepare(
  RtemsTaskReqConstruct_Context        *ctx,
  RtemsTaskReqConstruct_Pre_StorageFree state
)
{
  switch ( state ) {
    case RtemsTaskReqConstruct_Pre_StorageFree_Handler: {
      /*
       * While the storage free handler of the task configuration is not NULL.
       */
      ctx->storage_free = StorageFree;
      break;
    }

    case RtemsTaskReqConstruct_Pre_StorageFree_Null: {
      /*
       * While the storage free handler of the task configuration is NULL.
       */
      ctx->storage_free = NULL;
      break;
    }

    case RtemsTaskReqConstruct_Pre_StorageFree_NA:
      break;
  }
}

static void RtemsTaskReqConstruct_Pre_TLS_Prepare(
  RtemsTaskReqConstruct_Context *ctx,
  RtemsTaskReqConstruct_Pre_TLS  state
)
{
  switch ( state ) {
    case RtemsTaskReqConstruct_Pre_TLS_Enough: {
      /*
       * While the maximum thread-local storage size of the task configuration
       * is greater than or equal to the thread-local storage size.
       */
      switch (
        RtemsTaskReqConstruct_Pre_TLS_Enough_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqConstruct_Pre_TLS_Enough_Exact: {
          ctx->tls_size = SIZE_EXACT;
          break;
        }

        case RtemsTaskReqConstruct_Pre_TLS_Enough_ExactPlusOne: {
          ctx->tls_size = SIZE_EXACT_PLUS_ONE;
          break;
        }

        case RtemsTaskReqConstruct_Pre_TLS_Enough_Max: {
          ctx->tls_size = SIZE_MAX_TLS;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqConstruct_Pre_TLS_TooSmall: {
      /*
       * While the maximum thread-local storage size of the task configuration
       * is less than the thread-local storage size.
       */
      switch (
        RtemsTaskReqConstruct_Pre_TLS_TooSmall_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqConstruct_Pre_TLS_TooSmall_Zero: {
          ctx->tls_size = SIZE_ZERO;
          ctx->tc_ctx.stack_rejected = true;
          break;
        }

        case RtemsTaskReqConstruct_Pre_TLS_TooSmall_ExactMinusOne: {
          ctx->tls_size = SIZE_EXACT_MINUS_ONE;
          ctx->tc_ctx.stack_rejected = true;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqConstruct_Pre_TLS_NA:
      break;
  }
}

static void RtemsTaskReqConstruct_Pre_Stack_Prepare(
  RtemsTaskReqConstruct_Context  *ctx,
  RtemsTaskReqConstruct_Pre_Stack state
)
{
  switch ( state ) {
    case RtemsTaskReqConstruct_Pre_Stack_Enough: {
      /*
       * While the task storage size of the task configuration is greater than
       * or equal to the task storage size required by the thread-local storage
       * size, the floating-point context of the task, and the configured
       * minimum task stack size.
       */
      switch (
        RtemsTaskReqConstruct_Pre_Stack_Enough_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqConstruct_Pre_Stack_Enough_Exact: {
          ctx->storage_size = SIZE_EXACT;
          break;
        }

        case RtemsTaskReqConstruct_Pre_Stack_Enough_ExactPlusOne: {
          ctx->storage_size = SIZE_EXACT_PLUS_ONE;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqConstruct_Pre_Stack_TooSmall: {
      /*
       * While the task storage size of the task configuration is less than the
       * task storage size required by the thread-local storage size, the
       * floating-point context of the task, and the configured minimum task
       * stack size.
       */
      switch (
        RtemsTaskReqConstruct_Pre_Stack_TooSmall_GetRepresentative( ctx )
      ) {
        case RtemsTaskReqConstruct_Pre_Stack_TooSmall_Zero: {
          ctx->storage_size = SIZE_ZERO;
          ctx->tc_ctx.stack_rejected = true;
          break;
        }

        case RtemsTaskReqConstruct_Pre_Stack_TooSmall_ExactMinusOne: {
          ctx->storage_size = SIZE_EXACT_MINUS_ONE;
          ctx->tc_ctx.stack_rejected = true;
          break;
        }
      }
      break;
    }

    case RtemsTaskReqConstruct_Pre_Stack_NA:
      break;
  }
}

static void RtemsTaskReqConstruct_Post_Status_Check(
  RtemsTaskReqConstruct_Context    *ctx,
  RtemsTaskReqConstruct_Post_Status state
)
{
  switch ( state ) {
    case RtemsTaskReqConstruct_Post_Status_InvAddr: {
      /*
       * The return status of rtems_task_construct() shall be
       * RTEMS_INVALID_ADDRESS.
       */
      T_rsc( ctx->status, RTEMS_INVALID_ADDRESS );
      break;
    }

    case RtemsTaskReqConstruct_Post_Status_TaskAccepted: {
      /*
       * The rtems_task_construct() call shall behave as specified by
       * spec:/rtems/task/req/create-task where the `config` parameter
       * specifies the task configuration, where the `id` parameter specifies
       * the identifier parameter, where the task storage area of the task
       * configuration provides the task stack and the TLS area, and where the
       * task stack preparation accepts the task stack.
       */
      RtemsTaskReqCreateTask_Run( &ctx->tc_ctx );
      break;
    }

    case RtemsTaskReqConstruct_Post_Status_TaskRejected: {
      /*
       * The rtems_task_construct() call shall behave as specified by
       * spec:/rtems/task/req/create-task where the `config` parameter
       * specifies the task configuration, where the `id` parameter specifies
       * the identifier parameter, where the task storage area of the task
       * configuration provides the task stack and the TLS area, and where the
       * task stack preparation rejects the task stack with the status
       * RTEMS_INVALID_SIZE.
       */
      RtemsTaskReqCreateTask_Run( &ctx->tc_ctx );
      break;
    }

    case RtemsTaskReqConstruct_Post_Status_NA:
      break;
  }
}

static void RtemsTaskReqConstruct_Post_StorageFree_Check(
  RtemsTaskReqConstruct_Context         *ctx,
  RtemsTaskReqConstruct_Post_StorageFree state
)
{
  switch ( state ) {
    case RtemsTaskReqConstruct_Post_StorageFree_No: {
      /*
       * The storage free handler of the task configuration shall not be
       * invoked during the rtems_task_construct() call.
       */
      T_gt_u32( ctx->rejected_calls, 0 );
      T_eq_u32( ctx->rejected_storage_free_calls, 0 );
      break;
    }

    case RtemsTaskReqConstruct_Post_StorageFree_NA:
      break;
  }
}

static void RtemsTaskReqConstruct_Setup( RtemsTaskReqConstruct_Context *ctx )
{
  int var;

  var = tls_object;
  RTEMS_OBFUSCATE_VARIABLE( var );
  tls_object = var;

  ctx->tc_ctx.create = Create;
  TaskCreateInitialize( &ctx->tc_ctx );
  ctx->tc_ctx.thread.get_free_stacks = GetFreeStacks;
  SetSelfPriority( PRIO_NORMAL );
}

static void RtemsTaskReqConstruct_Setup_Wrap( void *arg )
{
  RtemsTaskReqConstruct_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  RtemsTaskReqConstruct_Setup( ctx );
}

static void RtemsTaskReqConstruct_Teardown(
  RtemsTaskReqConstruct_Context *ctx
)
{
  ThreadCreateDestroy( &ctx->tc_ctx.thread );
  RestoreRunnerPriority();
}

static void RtemsTaskReqConstruct_Teardown_Wrap( void *arg )
{
  RtemsTaskReqConstruct_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  RtemsTaskReqConstruct_Teardown( ctx );
}

static void RtemsTaskReqConstruct_Prepare( RtemsTaskReqConstruct_Context *ctx )
{
  ctx->tc_ctx.stack_rejected = false;
  ctx->tc_ctx.stack_status = RTEMS_INVALID_SIZE;
  memset( &ctx->config_obj, 0, sizeof( ctx->config_obj ) );
  ctx->config_obj.name = NAME;
  ctx->config_obj.initial_priority = PRIO_HIGH;
  ctx->config_obj.initial_modes = RTEMS_DEFAULT_MODES;
  ctx->config_obj.attributes = RTEMS_DEFAULT_ATTRIBUTES;
  ctx->id_obj = INVALID_ID;
  ctx->status = RTEMS_NOT_IMPLEMENTED;
  ctx->rejected_calls = 0;
  ctx->rejected_storage_free_calls = 0;
}

static void RtemsTaskReqConstruct_Action( RtemsTaskReqConstruct_Context *ctx )
{
  if ( ctx->config == NULL ) {
    ctx->status = rtems_task_construct( NULL, &ctx->id_obj );
  }
}

/* clang-format off */

static const RtemsTaskReqConstruct_Entry
RtemsTaskReqConstruct_Entries[] = {
  { 0, 0, 0, 0, 0, RtemsTaskReqConstruct_Post_Status_InvAddr,
    RtemsTaskReqConstruct_Post_StorageFree_NA },
  { 0, 0, 0, 0, 0, RtemsTaskReqConstruct_Post_Status_TaskRejected,
    RtemsTaskReqConstruct_Post_StorageFree_No },
  { 0, 0, 0, 0, 0, RtemsTaskReqConstruct_Post_Status_TaskRejected,
    RtemsTaskReqConstruct_Post_StorageFree_NA },
  { 0, 0, 0, 0, 0, RtemsTaskReqConstruct_Post_Status_TaskAccepted,
    RtemsTaskReqConstruct_Post_StorageFree_NA }
};

static const uint8_t
RtemsTaskReqConstruct_Map[] = {
  3, 1, 1, 1, 3, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t RtemsTaskReqConstruct_Scope( void *arg, char *buf, size_t n )
{
  RtemsTaskReqConstruct_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 4 ];
    size_t i;

    for ( i = 0; i < 4; ++i ) {
      pcd[ i ] = RtemsTaskReqConstruct_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 RtemsTaskReqConstruct_GetRepresentative( ctx, i );
    }

    return T_get_scope( RtemsTaskReqConstruct_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture RtemsTaskReqConstruct_Fixture = {
  .setup = RtemsTaskReqConstruct_Setup_Wrap,
  .stop = NULL,
  .teardown = RtemsTaskReqConstruct_Teardown_Wrap,
  .scope = RtemsTaskReqConstruct_Scope,
  .initial_context = &RtemsTaskReqConstruct_Instance
};

static inline RtemsTaskReqConstruct_Entry RtemsTaskReqConstruct_PopEntry(
  RtemsTaskReqConstruct_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return RtemsTaskReqConstruct_Entries[ RtemsTaskReqConstruct_Map[ index ] ];
}

static void RtemsTaskReqConstruct_TestVariant(
  RtemsTaskReqConstruct_Context *ctx
)
{
  RtemsTaskReqConstruct_Pre_Config_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  RtemsTaskReqConstruct_Pre_StorageFree_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  RtemsTaskReqConstruct_Pre_TLS_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  RtemsTaskReqConstruct_Pre_Stack_Prepare( ctx, ctx->Map.pcs[ 3 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  RtemsTaskReqConstruct_Action( ctx );
  RtemsTaskReqConstruct_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  RtemsTaskReqConstruct_Post_StorageFree_Check(
    ctx,
    ctx->Map.entry.Post_StorageFree
  );
}

/**
 * @fn void T_case_body_RtemsTaskReqConstruct( void )
 */
T_TEST_CASE_FIXTURE( RtemsTaskReqConstruct, &RtemsTaskReqConstruct_Fixture )
{
  RtemsTaskReqConstruct_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  RtemsTaskReqConstruct_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = RtemsTaskReqConstruct_Pre_Config_Valid;
    ctx->Map.pcs[ 0 ] < RtemsTaskReqConstruct_Pre_Config_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = RtemsTaskReqConstruct_Pre_StorageFree_Handler;
      ctx->Map.pcs[ 1 ] < RtemsTaskReqConstruct_Pre_StorageFree_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = RtemsTaskReqConstruct_Pre_TLS_Enough;
        ctx->Map.pcs[ 2 ] < RtemsTaskReqConstruct_Pre_TLS_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        for (
          ctx->Map.pcs[ 3 ] = RtemsTaskReqConstruct_Pre_Stack_Enough;
          ctx->Map.pcs[ 3 ] < RtemsTaskReqConstruct_Pre_Stack_NA;
          ++ctx->Map.pcs[ 3 ]
        ) {
          ctx->Map.entry = RtemsTaskReqConstruct_PopEntry( ctx );

          for (
            ctx->Map.rep = 0;
            ctx->Map.rep < RtemsTaskReqConstruct_GetRepresentativeCount( ctx );
            ++ctx->Map.rep
          ) {
            ctx->Map.skip_rep = false;
            RtemsTaskReqConstruct_Prepare( ctx );
            RtemsTaskReqConstruct_TestVariant( ctx );

            RtemsTaskReqConstruct_MarkRepresentatives( ctx );
          }
        }
      }
    }
  }

  RtemsTaskReqConstruct_CheckRepresentatives( ctx );
}

/** @} */
