/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsConfigReqGetMaximumTimers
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
#include <rtems/rtems/timerdata.h>
#include <rtems/score/objectimpl.h>

#include "ts-config.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsConfigReqGetMaximumTimers \
 *   spec:/rtems/config/req/get-maximum-timers
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement of
 *   rtems_configuration_get_maximum_timers().
 *
 * The test suite configuration decides the state of the object class, so each
 * test suite reaches one state.
 *
 * @{
 */

typedef enum {
  RtemsConfigReqGetMaximumTimers_Pre_Mode_Unlimited,
  RtemsConfigReqGetMaximumTimers_Pre_Mode_Limited,
  RtemsConfigReqGetMaximumTimers_Pre_Mode_NA
} RtemsConfigReqGetMaximumTimers_Pre_Mode;

typedef enum {
  RtemsConfigReqGetMaximumTimers_Post_Result_Unlimited,
  RtemsConfigReqGetMaximumTimers_Post_Result_Limited,
  RtemsConfigReqGetMaximumTimers_Post_Result_NA
} RtemsConfigReqGetMaximumTimers_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Mode_NA : 1;
  uint8_t Post_Result : 2;
} RtemsConfigReqGetMaximumTimers_Entry;

/**
 * @brief Test context for spec:/rtems/config/req/get-maximum-timers test case.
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
    RtemsConfigReqGetMaximumTimers_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsConfigReqGetMaximumTimers_Context;

static RtemsConfigReqGetMaximumTimers_Context
  RtemsConfigReqGetMaximumTimers_Instance;

static const char *const RtemsConfigReqGetMaximumTimers_PreDesc_Mode[] =
  { "Unlimited", "Limited", "NA" };

static const char *const *const RtemsConfigReqGetMaximumTimers_PreDesc[] = {
  RtemsConfigReqGetMaximumTimers_PreDesc_Mode,
  NULL
};

static void RtemsConfigReqGetMaximumTimers_Pre_Mode_Prepare(
  RtemsConfigReqGetMaximumTimers_Context *ctx,
  RtemsConfigReqGetMaximumTimers_Pre_Mode state
)
{
  switch ( state ) {
    case RtemsConfigReqGetMaximumTimers_Pre_Mode_Unlimited: {
      /*
       * While the object class of the objects managed by the @ref
       * RTEMSAPIClassicTimer is in unlimited mode.
       */
      if ( !_Objects_Is_auto_extend( &_Timer_Information ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsConfigReqGetMaximumTimers_Pre_Mode_Limited: {
      /*
       * While the object class of the objects managed by the @ref
       * RTEMSAPIClassicTimer is not in unlimited mode.
       */
      if ( _Objects_Is_auto_extend( &_Timer_Information ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsConfigReqGetMaximumTimers_Pre_Mode_NA:
      break;
  }
}

static void RtemsConfigReqGetMaximumTimers_Post_Result_Check(
  RtemsConfigReqGetMaximumTimers_Context    *ctx,
  RtemsConfigReqGetMaximumTimers_Post_Result state
)
{
  switch ( state ) {
    case RtemsConfigReqGetMaximumTimers_Post_Result_Unlimited: {
      /*
       * The return value of rtems_configuration_get_maximum_timers() shall
       * indicate an unlimited objects configuration with the object allocation
       * count which the application configuration specifies for the objects
       * managed by the @ref RTEMSAPIClassicTimer.
       */
      T_true( rtems_resource_is_unlimited( ctx->result ) );
      T_eq_u32(
        rtems_resource_maximum_per_allocation( ctx->result ),
        TEST_MAXIMUM_TIMERS
      );
      break;
    }

    case RtemsConfigReqGetMaximumTimers_Post_Result_Limited: {
      /*
       * The return value of rtems_configuration_get_maximum_timers() shall be
       * the maximum number of objects managed by the @ref RTEMSAPIClassicTimer
       * that can be concurrently active.
       */
      T_false( rtems_resource_is_unlimited( ctx->result ) );
      T_eq_u32( ctx->result, TEST_MAXIMUM_TIMERS );
      break;
    }

    case RtemsConfigReqGetMaximumTimers_Post_Result_NA:
      break;
  }
}

static void RtemsConfigReqGetMaximumTimers_Action(
  RtemsConfigReqGetMaximumTimers_Context *ctx
)
{
  ctx->result = rtems_configuration_get_maximum_timers();
}

/* clang-format off */

static const RtemsConfigReqGetMaximumTimers_Entry
RtemsConfigReqGetMaximumTimers_Entries[] = {
  { 0, 0, RtemsConfigReqGetMaximumTimers_Post_Result_Unlimited },
  { 0, 0, RtemsConfigReqGetMaximumTimers_Post_Result_Limited }
};

static const uint8_t
RtemsConfigReqGetMaximumTimers_Map[] = {
  0, 1
};

/* clang-format on */

static size_t RtemsConfigReqGetMaximumTimers_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  RtemsConfigReqGetMaximumTimers_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope(
      RtemsConfigReqGetMaximumTimers_PreDesc,
      buf,
      n,
      ctx->Map.pcs
    );
  }

  return 0;
}

static T_fixture RtemsConfigReqGetMaximumTimers_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = RtemsConfigReqGetMaximumTimers_Scope,
  .initial_context = &RtemsConfigReqGetMaximumTimers_Instance
};

static const uint8_t RtemsConfigReqGetMaximumTimers_Weights[] = { 1 };

static void RtemsConfigReqGetMaximumTimers_Skip(
  RtemsConfigReqGetMaximumTimers_Context *ctx,
  size_t                                  index
)
{
  (void) ctx;
  (void) index;
}

static inline RtemsConfigReqGetMaximumTimers_Entry
RtemsConfigReqGetMaximumTimers_PopEntry(
  RtemsConfigReqGetMaximumTimers_Context *ctx
)
{
  size_t index;

  if ( ctx->Map.skip ) {
    size_t i;

    ctx->Map.skip = false;
    index = 0;

    for ( i = 0; i < 1; ++i ) {
      index += RtemsConfigReqGetMaximumTimers_Weights[ i ] * ctx->Map.pcs[ i ];
    }
  } else {
    index = ctx->Map.index;
  }

  ctx->Map.index = index + 1;

  return RtemsConfigReqGetMaximumTimers_Entries
    [ RtemsConfigReqGetMaximumTimers_Map[ index ] ];
}

static void RtemsConfigReqGetMaximumTimers_TestVariant(
  RtemsConfigReqGetMaximumTimers_Context *ctx
)
{
  RtemsConfigReqGetMaximumTimers_Pre_Mode_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip ) {
    RtemsConfigReqGetMaximumTimers_Skip( ctx, 0 );
    return;
  }

  RtemsConfigReqGetMaximumTimers_Action( ctx );
  RtemsConfigReqGetMaximumTimers_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_RtemsConfigReqGetMaximumTimers( void )
 */
T_TEST_CASE_FIXTURE(
  RtemsConfigReqGetMaximumTimers,
  &RtemsConfigReqGetMaximumTimers_Fixture
)
{
  RtemsConfigReqGetMaximumTimers_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ctx->Map.skip = false;

  for (
    ctx->Map.pcs[ 0 ] = RtemsConfigReqGetMaximumTimers_Pre_Mode_Unlimited;
    ctx->Map.pcs[ 0 ] < RtemsConfigReqGetMaximumTimers_Pre_Mode_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = RtemsConfigReqGetMaximumTimers_PopEntry( ctx );
    RtemsConfigReqGetMaximumTimers_TestVariant( ctx );
  }
}

/** @} */
