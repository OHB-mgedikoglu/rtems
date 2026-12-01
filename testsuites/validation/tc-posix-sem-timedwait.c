/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CSemaphoreReqTimedwait
 */

/*
 * Copyright (C) 2026 OHB System AG
 * Copyright (C) 2026 embedded brains GmbH & Co. KG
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
#include <limits.h>
#include <semaphore.h>
#include <string.h>
#include <time.h>

#include "tr-sem-seize-wait.h"
#include "tx-support.h"
#include "tx-thread-queue.h"

#include <rtems/test.h>

/**
 * @defgroup CSemaphoreReqTimedwait spec:/c/semaphore/req/timedwait
 *
 * @ingroup TestsuitesValidationNoClock2
 *
 * @brief Tests the action requirement of sem_timedwait().
 *
 * @{
 */

typedef enum {
  CSemaphoreReqTimedwait_Pre_Sem_Null,
  CSemaphoreReqTimedwait_Pre_Sem_Invalid,
  CSemaphoreReqTimedwait_Pre_Sem_Init,
  CSemaphoreReqTimedwait_Pre_Sem_NA
} CSemaphoreReqTimedwait_Pre_Sem;

typedef enum {
  CSemaphoreReqTimedwait_Pre_Timeout_Future,
  CSemaphoreReqTimedwait_Pre_Timeout_Past,
  CSemaphoreReqTimedwait_Pre_Timeout_Invalid,
  CSemaphoreReqTimedwait_Pre_Timeout_Null,
  CSemaphoreReqTimedwait_Pre_Timeout_NA
} CSemaphoreReqTimedwait_Pre_Timeout;

typedef enum {
  CSemaphoreReqTimedwait_Pre_Value_Zero,
  CSemaphoreReqTimedwait_Pre_Value_One,
  CSemaphoreReqTimedwait_Pre_Value_AboveOne,
  CSemaphoreReqTimedwait_Pre_Value_NA
} CSemaphoreReqTimedwait_Pre_Value;

typedef enum {
  CSemaphoreReqTimedwait_Post_Status_Ok,
  CSemaphoreReqTimedwait_Post_Status_MinusOne,
  CSemaphoreReqTimedwait_Post_Status_NA
} CSemaphoreReqTimedwait_Post_Status;

typedef enum {
  CSemaphoreReqTimedwait_Post_Errno_Inval,
  CSemaphoreReqTimedwait_Post_Errno_TimedOut,
  CSemaphoreReqTimedwait_Post_Errno_Nop,
  CSemaphoreReqTimedwait_Post_Errno_NA
} CSemaphoreReqTimedwait_Post_Errno;

typedef enum {
  CSemaphoreReqTimedwait_Post_Object_Decremented,
  CSemaphoreReqTimedwait_Post_Object_Nop,
  CSemaphoreReqTimedwait_Post_Object_NA
} CSemaphoreReqTimedwait_Post_Object;

typedef enum {
  CSemaphoreReqTimedwait_Post_Action_SemSeizeWait,
  CSemaphoreReqTimedwait_Post_Action_NA
} CSemaphoreReqTimedwait_Post_Action;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Sem_NA : 1;
  uint16_t Pre_Timeout_NA : 1;
  uint16_t Pre_Value_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_Errno : 2;
  uint16_t Post_Object : 2;
  uint16_t Post_Action : 1;
} CSemaphoreReqTimedwait_Entry;

/**
 * @brief Test context for spec:/c/semaphore/req/timedwait test case.
 */
typedef struct {
  /**
   * @brief This member contains the thread queue test context.
   */
  TQSemContext tq_sem_ctx;

  /**
   * @brief This member specifies the `sem` parameter value.
   */
  sem_t *sem;

  /**
   * @brief This member specifies the `abs_timeout` parameter value.
   */
  const struct timespec *timeout;

  /**
   * @brief This member contains the value of the semaphore which the
   *   pre-condition arranges.
   */
  unsigned int value;

  /**
   * @brief This member contains the return value of the sem_timedwait() call.
   */
  int status;

  /**
   * @brief This member contains the value of errno after the sem_timedwait()
   *   call.
   */
  int errno_value;

  /**
   * @brief This member contains the semaphore object.
   */
  sem_t sem_obj;

  /**
   * @brief This member contains a copy of the semaphore object before the
   *   sem_timedwait() call.
   */
  sem_t sem_before;

  /**
   * @brief This member contains the object referenced by the `abs_timeout`
   *   parameter.
   */
  struct timespec timeout_obj;

  struct {
    /**
     * @brief This member defines the pre-condition indices for the next
     *   action.
     */
    size_t pci[ 3 ];

    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 3 ];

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
    CSemaphoreReqTimedwait_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CSemaphoreReqTimedwait_Context;

static CSemaphoreReqTimedwait_Context CSemaphoreReqTimedwait_Instance;

static const char *const CSemaphoreReqTimedwait_PreDesc_Sem[] =
  { "Null", "Invalid", "Init", "NA" };

static const char *const CSemaphoreReqTimedwait_PreDesc_Timeout[] =
  { "Future", "Past", "Invalid", "Null", "NA" };

static const char *const CSemaphoreReqTimedwait_PreDesc_Value[] =
  { "Zero", "One", "AboveOne", "NA" };

static const char *const *const CSemaphoreReqTimedwait_PreDesc[] = {
  CSemaphoreReqTimedwait_PreDesc_Sem,
  CSemaphoreReqTimedwait_PreDesc_Timeout,
  CSemaphoreReqTimedwait_PreDesc_Value,
  NULL
};

typedef CSemaphoreReqTimedwait_Context Context;

/*
 * In SMP configurations, the functions acquire and release the ticket lock of
 * the thread queue of the semaphore, which advances its counters.  The checks
 * of the semaphore object expect a released lock and take its counters from
 * the object.
 */
static void ExpectReleasedLock( const Context *ctx, sem_t *expected )
{
  const struct _Ticket_lock_Control *lock;

  lock = &ctx->sem_obj._Semaphore._Queue._Lock;
  T_eq_uint( lock->_next_ticket, lock->_now_serving );
  expected->_Semaphore._Queue._Lock = *lock;
}

#define ERRNO_POISON -1

static void CSemaphoreReqTimedwait_Pre_Sem_Prepare(
  CSemaphoreReqTimedwait_Context *ctx,
  CSemaphoreReqTimedwait_Pre_Sem  state
)
{
  switch ( state ) {
    case CSemaphoreReqTimedwait_Pre_Sem_Null: {
      /*
       * While the `sem` parameter is NULL.
       */
      ctx->sem = NULL;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Sem_Invalid: {
      /*
       * While the object referenced by the `sem` parameter is not an
       * initialized counting semaphore.
       */
      T_eq_int( sem_init( &ctx->sem_obj, 0, 1 ), 0 );
      T_eq_int( sem_destroy( &ctx->sem_obj ), 0 );
      ctx->sem = &ctx->sem_obj;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Sem_Init: {
      /*
       * While the object referenced by the `sem` parameter is an initialized
       * counting semaphore.
       */
      T_eq_int( sem_init( &ctx->sem_obj, 0, 1 ), 0 );
      ctx->sem = &ctx->sem_obj;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Sem_NA:
      break;
  }
}

static void CSemaphoreReqTimedwait_Pre_Timeout_Prepare(
  CSemaphoreReqTimedwait_Context    *ctx,
  CSemaphoreReqTimedwait_Pre_Timeout state
)
{
  switch ( state ) {
    case CSemaphoreReqTimedwait_Pre_Timeout_Future: {
      /*
       * While the `abs_timeout` parameter references a valid time point which
       * is later than the current time of CLOCK_REALTIME.
       */
      T_eq_int( clock_gettime( CLOCK_REALTIME, &ctx->timeout_obj ), 0 );
      ctx->timeout_obj.tv_sec += 3600;
      ctx->timeout_obj.tv_nsec = 0;
      ctx->timeout = &ctx->timeout_obj;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Timeout_Past: {
      /*
       * While the `abs_timeout` parameter references a valid time point which
       * is not later than the current time of CLOCK_REALTIME.
       */
      ctx->timeout_obj.tv_sec = 0;
      ctx->timeout_obj.tv_nsec = 0;
      ctx->timeout = &ctx->timeout_obj;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Timeout_Invalid: {
      /*
       * While the `abs_timeout` parameter references an object which is not a
       * valid time point.
       */
      ctx->timeout_obj.tv_sec = 0;
      ctx->timeout_obj.tv_nsec = 1000000000;
      ctx->timeout = &ctx->timeout_obj;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Timeout_Null: {
      /*
       * While the `abs_timeout` parameter is NULL.
       */
      ctx->timeout = NULL;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Timeout_NA:
      break;
  }
}

static void CSemaphoreReqTimedwait_Pre_Value_Prepare(
  CSemaphoreReqTimedwait_Context  *ctx,
  CSemaphoreReqTimedwait_Pre_Value state
)
{
  switch ( state ) {
    case CSemaphoreReqTimedwait_Pre_Value_Zero: {
      /*
       * While the value of the counting semaphore is zero.
       */
      ctx->value = 0;
      ctx->sem_obj._Semaphore._count = ctx->value;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Value_One: {
      /*
       * While the value of the counting semaphore is one.
       */
      ctx->value = 1;
      ctx->sem_obj._Semaphore._count = ctx->value;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Value_AboveOne: {
      /*
       * While the value of the counting semaphore is greater than one.
       */
      ctx->value = SEM_VALUE_MAX;
      ctx->sem_obj._Semaphore._count = ctx->value;
      break;
    }

    case CSemaphoreReqTimedwait_Pre_Value_NA:
      break;
  }
}

static void CSemaphoreReqTimedwait_Post_Status_Check(
  CSemaphoreReqTimedwait_Context    *ctx,
  CSemaphoreReqTimedwait_Post_Status state
)
{
  switch ( state ) {
    case CSemaphoreReqTimedwait_Post_Status_Ok: {
      /*
       * The return value of sem_timedwait() shall be zero.
       */
      T_eq_int( ctx->status, 0 );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Status_MinusOne: {
      /*
       * The return value of sem_timedwait() shall be minus one.
       */
      T_eq_int( ctx->status, -1 );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Status_NA:
      break;
  }
}

static void CSemaphoreReqTimedwait_Post_Errno_Check(
  CSemaphoreReqTimedwait_Context   *ctx,
  CSemaphoreReqTimedwait_Post_Errno state
)
{
  switch ( state ) {
    case CSemaphoreReqTimedwait_Post_Errno_Inval: {
      /*
       * The value of errno shall be EINVAL.
       */
      T_eq_int( ctx->errno_value, EINVAL );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Errno_TimedOut: {
      /*
       * The value of errno shall be ETIMEDOUT.
       */
      T_eq_int( ctx->errno_value, ETIMEDOUT );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Errno_Nop: {
      /*
       * The value of errno shall not be modified.
       */
      T_eq_int( ctx->errno_value, ERRNO_POISON );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Errno_NA:
      break;
  }
}

static void CSemaphoreReqTimedwait_Post_Object_Check(
  CSemaphoreReqTimedwait_Context    *ctx,
  CSemaphoreReqTimedwait_Post_Object state
)
{
  switch ( state ) {
    case CSemaphoreReqTimedwait_Post_Object_Decremented: {
      /*
       * The value of the counting semaphore referenced by the `sem` parameter
       * shall be one less than before the call.
       */
      T_eq_uint( ctx->sem_obj._Semaphore._count, ctx->value - 1 );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Object_Nop: {
      /*
       * The object referenced by the `sem` parameter shall not be modified.
       */
      sem_t expected;

      memcpy( &expected, &ctx->sem_before, sizeof( expected ) );
      ExpectReleasedLock( ctx, &expected );
      T_eq_mem( &ctx->sem_obj, &expected, sizeof( ctx->sem_obj ) );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Object_NA:
      break;
  }
}

static void CSemaphoreReqTimedwait_Post_Action_Check(
  CSemaphoreReqTimedwait_Context    *ctx,
  CSemaphoreReqTimedwait_Post_Action state
)
{
  switch ( state ) {
    case CSemaphoreReqTimedwait_Post_Action_SemSeizeWait: {
      /*
       * The calling thread shall wait to seize the counting semaphore
       * referenced by the `sem` parameter as specified by
       * spec:/score/sem/req/seize-wait where the thread queue of the semaphore
       * uses the priority discipline and the directive waits with a timeout at
       * a time point of CLOCK_REALTIME.
       */
      T_eq_int( ctx->status, 0 );
      T_eq_int( sem_post( ctx->sem ), 0 );
      ctx->tq_sem_ctx.base.thread_queue_object = ctx->sem;
      ctx->tq_sem_ctx.base.wait = TQ_WAIT_REALTIME;
      ctx->tq_sem_ctx.base.timeout_realtime = ctx->timeout_obj;
      ScoreSemReqSeizeWait_Run( &ctx->tq_sem_ctx );
      break;
    }

    case CSemaphoreReqTimedwait_Post_Action_NA:
      break;
  }
}

static void CSemaphoreReqTimedwait_Setup( CSemaphoreReqTimedwait_Context *ctx )
{
  SetSelfPriority( PRIO_NORMAL );
  memset( &ctx->tq_sem_ctx, 0, sizeof( ctx->tq_sem_ctx ) );
  ctx->tq_sem_ctx.base.enqueue_variant = TQ_ENQUEUE_BLOCKS;
  ctx->tq_sem_ctx.base.discipline = TQ_PRIORITY;
  ctx->tq_sem_ctx.base.deadlock = TQ_DEADLOCK_FATAL;
  ctx->tq_sem_ctx.base.convert_status = TQConvertStatusPOSIX;
  ctx->tq_sem_ctx.base.enqueue_prepare = TQEnqueuePrepareDefault;
  ctx->tq_sem_ctx.base.enqueue_done = TQEnqueueDoneDefault;
  ctx->tq_sem_ctx.base.enqueue = TQEnqueuePOSIXSem;
  ctx->tq_sem_ctx.base.surrender = TQSurrenderPOSIXSem;
  ctx->tq_sem_ctx.variant = TQ_SEM_COUNTING;
  ctx->tq_sem_ctx.get_count = TQSemGetCountPOSIX;
  ctx->tq_sem_ctx.set_count = TQSemSetCountPOSIX;
  TQInitialize( &ctx->tq_sem_ctx.base );
}

static void CSemaphoreReqTimedwait_Setup_Wrap( void *arg )
{
  CSemaphoreReqTimedwait_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CSemaphoreReqTimedwait_Setup( ctx );
}

static void CSemaphoreReqTimedwait_Teardown(
  CSemaphoreReqTimedwait_Context *ctx
)
{
  TQDestroy( &ctx->tq_sem_ctx.base );
  RestoreRunnerPriority();
}

static void CSemaphoreReqTimedwait_Teardown_Wrap( void *arg )
{
  CSemaphoreReqTimedwait_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CSemaphoreReqTimedwait_Teardown( ctx );
}

static void CSemaphoreReqTimedwait_Prepare(
  CSemaphoreReqTimedwait_Context *ctx
)
{
  memset( &ctx->sem_obj, 0, sizeof( ctx->sem_obj ) );
}

static void CSemaphoreReqTimedwait_Action(
  CSemaphoreReqTimedwait_Context *ctx
)
{
  memcpy( &ctx->sem_before, &ctx->sem_obj, sizeof( ctx->sem_before ) );
  errno = ERRNO_POISON;
  ctx->status = sem_timedwait( ctx->sem, ctx->timeout );
  ctx->errno_value = errno;
}

static void CSemaphoreReqTimedwait_Cleanup(
  CSemaphoreReqTimedwait_Context *ctx
)
{
  if ( ctx->sem_obj._flags != 0 ) {
    T_eq_int( sem_destroy( &ctx->sem_obj ), 0 );
  }
}

/* clang-format off */

static const CSemaphoreReqTimedwait_Entry
CSemaphoreReqTimedwait_Entries[] = {
  { 1, 0, 0, 0, CSemaphoreReqTimedwait_Post_Status_NA,
    CSemaphoreReqTimedwait_Post_Errno_NA,
    CSemaphoreReqTimedwait_Post_Object_NA,
    CSemaphoreReqTimedwait_Post_Action_NA },
  { 0, 0, 0, 0, CSemaphoreReqTimedwait_Post_Status_Ok,
    CSemaphoreReqTimedwait_Post_Errno_Nop,
    CSemaphoreReqTimedwait_Post_Object_Decremented,
    CSemaphoreReqTimedwait_Post_Action_NA },
  { 0, 0, 0, 0, CSemaphoreReqTimedwait_Post_Status_MinusOne,
    CSemaphoreReqTimedwait_Post_Errno_Inval,
    CSemaphoreReqTimedwait_Post_Object_Nop,
    CSemaphoreReqTimedwait_Post_Action_NA },
  { 0, 0, 1, 1, CSemaphoreReqTimedwait_Post_Status_MinusOne,
    CSemaphoreReqTimedwait_Post_Errno_Inval,
    CSemaphoreReqTimedwait_Post_Object_NA,
    CSemaphoreReqTimedwait_Post_Action_NA },
  { 0, 0, 1, 1, CSemaphoreReqTimedwait_Post_Status_MinusOne,
    CSemaphoreReqTimedwait_Post_Errno_Inval,
    CSemaphoreReqTimedwait_Post_Object_Nop,
    CSemaphoreReqTimedwait_Post_Action_NA },
  { 0, 0, 0, 1, CSemaphoreReqTimedwait_Post_Status_NA,
    CSemaphoreReqTimedwait_Post_Errno_NA,
    CSemaphoreReqTimedwait_Post_Object_NA,
    CSemaphoreReqTimedwait_Post_Action_SemSeizeWait },
  { 0, 0, 0, 0, CSemaphoreReqTimedwait_Post_Status_MinusOne,
    CSemaphoreReqTimedwait_Post_Errno_TimedOut,
    CSemaphoreReqTimedwait_Post_Object_Nop,
    CSemaphoreReqTimedwait_Post_Action_NA }
};

static const uint8_t
CSemaphoreReqTimedwait_Map[] = {
  3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0,
  0, 6, 1, 1, 2, 1, 1, 2, 1, 1
};

/* clang-format on */

static size_t CSemaphoreReqTimedwait_Scope( void *arg, char *buf, size_t n )
{
  CSemaphoreReqTimedwait_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope( CSemaphoreReqTimedwait_PreDesc, buf, n, ctx->Map.pcs );
  }

  return 0;
}

static T_fixture CSemaphoreReqTimedwait_Fixture = {
  .setup = CSemaphoreReqTimedwait_Setup_Wrap,
  .stop = NULL,
  .teardown = CSemaphoreReqTimedwait_Teardown_Wrap,
  .scope = CSemaphoreReqTimedwait_Scope,
  .initial_context = &CSemaphoreReqTimedwait_Instance
};

static inline CSemaphoreReqTimedwait_Entry CSemaphoreReqTimedwait_PopEntry(
  CSemaphoreReqTimedwait_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CSemaphoreReqTimedwait_Entries[ CSemaphoreReqTimedwait_Map[ index ] ];
}

static void CSemaphoreReqTimedwait_SetPreConditionStates(
  CSemaphoreReqTimedwait_Context *ctx
)
{
  ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];

  if ( ctx->Map.entry.Pre_Timeout_NA ) {
    ctx->Map.pcs[ 1 ] = CSemaphoreReqTimedwait_Pre_Timeout_NA;
  } else {
    ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];
  }

  if ( ctx->Map.entry.Pre_Value_NA ) {
    ctx->Map.pcs[ 2 ] = CSemaphoreReqTimedwait_Pre_Value_NA;
  } else {
    ctx->Map.pcs[ 2 ] = ctx->Map.pci[ 2 ];
  }
}

static void CSemaphoreReqTimedwait_TestVariant(
  CSemaphoreReqTimedwait_Context *ctx
)
{
  CSemaphoreReqTimedwait_Pre_Sem_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CSemaphoreReqTimedwait_Pre_Timeout_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CSemaphoreReqTimedwait_Pre_Value_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  CSemaphoreReqTimedwait_Action( ctx );
  CSemaphoreReqTimedwait_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  CSemaphoreReqTimedwait_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
  CSemaphoreReqTimedwait_Post_Object_Check( ctx, ctx->Map.entry.Post_Object );
  CSemaphoreReqTimedwait_Post_Action_Check( ctx, ctx->Map.entry.Post_Action );
}

/**
 * @fn void T_case_body_CSemaphoreReqTimedwait( void )
 */
T_TEST_CASE_FIXTURE( CSemaphoreReqTimedwait, &CSemaphoreReqTimedwait_Fixture )
{
  CSemaphoreReqTimedwait_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;

  for (
    ctx->Map.pci[ 0 ] = CSemaphoreReqTimedwait_Pre_Sem_Null;
    ctx->Map.pci[ 0 ] < CSemaphoreReqTimedwait_Pre_Sem_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] = CSemaphoreReqTimedwait_Pre_Timeout_Future;
      ctx->Map.pci[ 1 ] < CSemaphoreReqTimedwait_Pre_Timeout_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      for (
        ctx->Map.pci[ 2 ] = CSemaphoreReqTimedwait_Pre_Value_Zero;
        ctx->Map.pci[ 2 ] < CSemaphoreReqTimedwait_Pre_Value_NA;
        ++ctx->Map.pci[ 2 ]
      ) {
        ctx->Map.entry = CSemaphoreReqTimedwait_PopEntry( ctx );

        if ( ctx->Map.entry.Skip ) {
          continue;
        }

        CSemaphoreReqTimedwait_SetPreConditionStates( ctx );
        CSemaphoreReqTimedwait_Prepare( ctx );
        CSemaphoreReqTimedwait_TestVariant( ctx );
        CSemaphoreReqTimedwait_Cleanup( ctx );
      }
    }
  }
}

/** @} */
