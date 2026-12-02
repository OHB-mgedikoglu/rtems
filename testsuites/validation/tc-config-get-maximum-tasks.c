/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsConfigReqGetMaximumTasks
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
#include <rtems/rtems/tasksdata.h>
#include <rtems/score/objectimpl.h>

#include "ts-config.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsConfigReqGetMaximumTasks \
 *   spec:/rtems/config/req/get-maximum-tasks
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement of
 *   rtems_configuration_get_maximum_tasks().
 *
 * The test suite configuration decides the state of the object class, so each
 * test suite reaches one state.
 *
 * @{
 */

typedef enum {
  RtemsConfigReqGetMaximumTasks_Pre_Mode_Unlimited,
  RtemsConfigReqGetMaximumTasks_Pre_Mode_Limited,
  RtemsConfigReqGetMaximumTasks_Pre_Mode_NA
} RtemsConfigReqGetMaximumTasks_Pre_Mode;

typedef enum {
  RtemsConfigReqGetMaximumTasks_Post_Result_Unlimited,
  RtemsConfigReqGetMaximumTasks_Post_Result_Limited,
  RtemsConfigReqGetMaximumTasks_Post_Result_NA
} RtemsConfigReqGetMaximumTasks_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Mode_NA : 1;
  uint8_t Post_Result : 2;
} RtemsConfigReqGetMaximumTasks_Entry;

/**
 * @brief Test context for spec:/rtems/config/req/get-maximum-tasks test case.
 */
typedef struct {
  /**
   * @brief This member contains the return value of the action.
   */
  uint32_t result;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 1 ];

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
    RtemsConfigReqGetMaximumTasks_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsConfigReqGetMaximumTasks_Context;

static RtemsConfigReqGetMaximumTasks_Context
  RtemsConfigReqGetMaximumTasks_Instance;

static const char *const RtemsConfigReqGetMaximumTasks_PreDesc_Mode[] =
  { "Unlimited", "Limited", "NA" };

static const char *const *const RtemsConfigReqGetMaximumTasks_PreDesc[] = {
  RtemsConfigReqGetMaximumTasks_PreDesc_Mode,
  NULL
};

static void RtemsConfigReqGetMaximumTasks_Pre_Mode_Prepare(
  RtemsConfigReqGetMaximumTasks_Context *ctx,
  RtemsConfigReqGetMaximumTasks_Pre_Mode state
)
{
  switch ( state ) {
    case RtemsConfigReqGetMaximumTasks_Pre_Mode_Unlimited: {
      /*
       * While the object class of the objects managed by the @ref
       * RTEMSAPIClassicTasks is in unlimited mode.
       */
      if ( !_Objects_Is_auto_extend( &_RTEMS_tasks_Information.Objects ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsConfigReqGetMaximumTasks_Pre_Mode_Limited: {
      /*
       * While the object class of the objects managed by the @ref
       * RTEMSAPIClassicTasks is not in unlimited mode.
       */
      if ( _Objects_Is_auto_extend( &_RTEMS_tasks_Information.Objects ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsConfigReqGetMaximumTasks_Pre_Mode_NA:
      break;
  }
}

static void RtemsConfigReqGetMaximumTasks_Post_Result_Check(
  RtemsConfigReqGetMaximumTasks_Context    *ctx,
  RtemsConfigReqGetMaximumTasks_Post_Result state
)
{
  switch ( state ) {
    case RtemsConfigReqGetMaximumTasks_Post_Result_Unlimited: {
      /*
       * The return value of rtems_configuration_get_maximum_tasks() shall
       * indicate an unlimited objects configuration with the object allocation
       * count which the application configuration specifies for the objects
       * managed by the @ref RTEMSAPIClassicTasks.
       */
      T_true( rtems_resource_is_unlimited( ctx->result ) );
      T_eq_u32(
        rtems_resource_maximum_per_allocation( ctx->result ),
        TEST_MAXIMUM_TASKS
      );
      break;
    }

    case RtemsConfigReqGetMaximumTasks_Post_Result_Limited: {
      /*
       * The return value of rtems_configuration_get_maximum_tasks() shall be
       * the maximum number of objects managed by the @ref RTEMSAPIClassicTasks
       * that can be concurrently active.
       */
      T_false( rtems_resource_is_unlimited( ctx->result ) );
      T_eq_u32( ctx->result, TEST_MAXIMUM_TASKS );
      break;
    }

    case RtemsConfigReqGetMaximumTasks_Post_Result_NA:
      break;
  }
}

static void RtemsConfigReqGetMaximumTasks_Action(
  RtemsConfigReqGetMaximumTasks_Context *ctx
)
{
  ctx->result = rtems_configuration_get_maximum_tasks();
}

/* clang-format off */

static const RtemsConfigReqGetMaximumTasks_Entry
RtemsConfigReqGetMaximumTasks_Entries[] = {
  { 0, 0, RtemsConfigReqGetMaximumTasks_Post_Result_Unlimited },
  { 0, 0, RtemsConfigReqGetMaximumTasks_Post_Result_Limited }
};

static const uint8_t
RtemsConfigReqGetMaximumTasks_Map[] = {
  0, 1
};

/* clang-format on */

static size_t RtemsConfigReqGetMaximumTasks_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  RtemsConfigReqGetMaximumTasks_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope(
      RtemsConfigReqGetMaximumTasks_PreDesc,
      buf,
      n,
      ctx->Map.pcs
    );
  }

  return 0;
}

static T_fixture RtemsConfigReqGetMaximumTasks_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = RtemsConfigReqGetMaximumTasks_Scope,
  .initial_context = &RtemsConfigReqGetMaximumTasks_Instance
};

static const uint8_t RtemsConfigReqGetMaximumTasks_Weights[] = { 1 };

static void RtemsConfigReqGetMaximumTasks_Skip(
  RtemsConfigReqGetMaximumTasks_Context *ctx,
  size_t                                 index
)
{
  (void) ctx;
  (void) index;
}

static inline RtemsConfigReqGetMaximumTasks_Entry
RtemsConfigReqGetMaximumTasks_PopEntry(
  RtemsConfigReqGetMaximumTasks_Context *ctx
)
{
  size_t index;

  if ( ctx->Map.skip ) {
    size_t i;

    ctx->Map.skip = false;
    index = 0;

    for ( i = 0; i < 1; ++i ) {
      index += RtemsConfigReqGetMaximumTasks_Weights[ i ] * ctx->Map.pcs[ i ];
    }
  } else {
    index = ctx->Map.index;
  }

  ctx->Map.index = index + 1;

  return RtemsConfigReqGetMaximumTasks_Entries
    [ RtemsConfigReqGetMaximumTasks_Map[ index ] ];
}

static void RtemsConfigReqGetMaximumTasks_TestVariant(
  RtemsConfigReqGetMaximumTasks_Context *ctx
)
{
  RtemsConfigReqGetMaximumTasks_Pre_Mode_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip ) {
    RtemsConfigReqGetMaximumTasks_Skip( ctx, 0 );
    return;
  }

  RtemsConfigReqGetMaximumTasks_Action( ctx );
  RtemsConfigReqGetMaximumTasks_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_RtemsConfigReqGetMaximumTasks( void )
 */
T_TEST_CASE_FIXTURE(
  RtemsConfigReqGetMaximumTasks,
  &RtemsConfigReqGetMaximumTasks_Fixture
)
{
  RtemsConfigReqGetMaximumTasks_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ctx->Map.skip = false;

  for (
    ctx->Map.pcs[ 0 ] = RtemsConfigReqGetMaximumTasks_Pre_Mode_Unlimited;
    ctx->Map.pcs[ 0 ] < RtemsConfigReqGetMaximumTasks_Pre_Mode_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = RtemsConfigReqGetMaximumTasks_PopEntry( ctx );
    RtemsConfigReqGetMaximumTasks_TestVariant( ctx );
  }
}

/** @} */
