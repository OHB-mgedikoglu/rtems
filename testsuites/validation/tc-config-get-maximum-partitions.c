/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsConfigReqGetMaximumPartitions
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
#include <rtems/rtems/partdata.h>
#include <rtems/score/objectimpl.h>

#include "ts-config.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsConfigReqGetMaximumPartitions \
 *   spec:/rtems/config/req/get-maximum-partitions
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement of
 *   rtems_configuration_get_maximum_partitions().
 *
 * The test suite configuration decides the state of the object class, so each
 * test suite reaches one state.
 *
 * @{
 */

typedef enum {
  RtemsConfigReqGetMaximumPartitions_Pre_Mode_Unlimited,
  RtemsConfigReqGetMaximumPartitions_Pre_Mode_Limited,
  RtemsConfigReqGetMaximumPartitions_Pre_Mode_NA
} RtemsConfigReqGetMaximumPartitions_Pre_Mode;

typedef enum {
  RtemsConfigReqGetMaximumPartitions_Post_Result_Unlimited,
  RtemsConfigReqGetMaximumPartitions_Post_Result_Limited,
  RtemsConfigReqGetMaximumPartitions_Post_Result_NA
} RtemsConfigReqGetMaximumPartitions_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Mode_NA : 1;
  uint8_t Post_Result : 2;
} RtemsConfigReqGetMaximumPartitions_Entry;

/**
 * @brief Test context for spec:/rtems/config/req/get-maximum-partitions test
 *   case.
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
    RtemsConfigReqGetMaximumPartitions_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsConfigReqGetMaximumPartitions_Context;

static RtemsConfigReqGetMaximumPartitions_Context
  RtemsConfigReqGetMaximumPartitions_Instance;

static const char *const RtemsConfigReqGetMaximumPartitions_PreDesc_Mode[] =
  { "Unlimited", "Limited", "NA" };

static const char *const *const RtemsConfigReqGetMaximumPartitions_PreDesc[] =
  { RtemsConfigReqGetMaximumPartitions_PreDesc_Mode, NULL };

static void RtemsConfigReqGetMaximumPartitions_Pre_Mode_Prepare(
  RtemsConfigReqGetMaximumPartitions_Context *ctx,
  RtemsConfigReqGetMaximumPartitions_Pre_Mode state
)
{
  switch ( state ) {
    case RtemsConfigReqGetMaximumPartitions_Pre_Mode_Unlimited: {
      /*
       * While the object class of the objects managed by the @ref
       * RTEMSAPIClassicPart is in unlimited mode.
       */
      if ( !_Objects_Is_auto_extend( &_Partition_Information ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsConfigReqGetMaximumPartitions_Pre_Mode_Limited: {
      /*
       * While the object class of the objects managed by the @ref
       * RTEMSAPIClassicPart is not in unlimited mode.
       */
      if ( _Objects_Is_auto_extend( &_Partition_Information ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsConfigReqGetMaximumPartitions_Pre_Mode_NA:
      break;
  }
}

static void RtemsConfigReqGetMaximumPartitions_Post_Result_Check(
  RtemsConfigReqGetMaximumPartitions_Context    *ctx,
  RtemsConfigReqGetMaximumPartitions_Post_Result state
)
{
  switch ( state ) {
    case RtemsConfigReqGetMaximumPartitions_Post_Result_Unlimited: {
      /*
       * The return value of rtems_configuration_get_maximum_partitions() shall
       * indicate an unlimited objects configuration with the object allocation
       * count which the application configuration specifies for the objects
       * managed by the @ref RTEMSAPIClassicPart.
       */
      T_true( rtems_resource_is_unlimited( ctx->result ) );
      T_eq_u32(
        rtems_resource_maximum_per_allocation( ctx->result ),
        TEST_MAXIMUM_PARTITIONS
      );
      break;
    }

    case RtemsConfigReqGetMaximumPartitions_Post_Result_Limited: {
      /*
       * The return value of rtems_configuration_get_maximum_partitions() shall
       * be the maximum number of objects managed by the @ref
       * RTEMSAPIClassicPart that can be concurrently active.
       */
      T_false( rtems_resource_is_unlimited( ctx->result ) );
      T_eq_u32( ctx->result, TEST_MAXIMUM_PARTITIONS );
      break;
    }

    case RtemsConfigReqGetMaximumPartitions_Post_Result_NA:
      break;
  }
}

static void RtemsConfigReqGetMaximumPartitions_Action(
  RtemsConfigReqGetMaximumPartitions_Context *ctx
)
{
  ctx->result = rtems_configuration_get_maximum_partitions();
}

/* clang-format off */

static const RtemsConfigReqGetMaximumPartitions_Entry
RtemsConfigReqGetMaximumPartitions_Entries[] = {
  { 0, 0, RtemsConfigReqGetMaximumPartitions_Post_Result_Unlimited },
  { 0, 0, RtemsConfigReqGetMaximumPartitions_Post_Result_Limited }
};

static const uint8_t
RtemsConfigReqGetMaximumPartitions_Map[] = {
  0, 1
};

/* clang-format on */

static size_t RtemsConfigReqGetMaximumPartitions_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  RtemsConfigReqGetMaximumPartitions_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope(
      RtemsConfigReqGetMaximumPartitions_PreDesc,
      buf,
      n,
      ctx->Map.pcs
    );
  }

  return 0;
}

static T_fixture RtemsConfigReqGetMaximumPartitions_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = RtemsConfigReqGetMaximumPartitions_Scope,
  .initial_context = &RtemsConfigReqGetMaximumPartitions_Instance
};

static const uint8_t RtemsConfigReqGetMaximumPartitions_Weights[] = { 1 };

static void RtemsConfigReqGetMaximumPartitions_Skip(
  RtemsConfigReqGetMaximumPartitions_Context *ctx,
  size_t                                      index
)
{
  (void) ctx;
  (void) index;
}

static inline RtemsConfigReqGetMaximumPartitions_Entry
RtemsConfigReqGetMaximumPartitions_PopEntry(
  RtemsConfigReqGetMaximumPartitions_Context *ctx
)
{
  size_t index;

  if ( ctx->Map.skip ) {
    size_t i;

    ctx->Map.skip = false;
    index = 0;

    for ( i = 0; i < 1; ++i ) {
      index += RtemsConfigReqGetMaximumPartitions_Weights[ i ] *
               ctx->Map.pcs[ i ];
    }
  } else {
    index = ctx->Map.index;
  }

  ctx->Map.index = index + 1;

  return RtemsConfigReqGetMaximumPartitions_Entries
    [ RtemsConfigReqGetMaximumPartitions_Map[ index ] ];
}

static void RtemsConfigReqGetMaximumPartitions_TestVariant(
  RtemsConfigReqGetMaximumPartitions_Context *ctx
)
{
  RtemsConfigReqGetMaximumPartitions_Pre_Mode_Prepare(
    ctx,
    ctx->Map.pcs[ 0 ]
  );

  if ( ctx->Map.skip ) {
    RtemsConfigReqGetMaximumPartitions_Skip( ctx, 0 );
    return;
  }

  RtemsConfigReqGetMaximumPartitions_Action( ctx );
  RtemsConfigReqGetMaximumPartitions_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_RtemsConfigReqGetMaximumPartitions( void )
 */
T_TEST_CASE_FIXTURE(
  RtemsConfigReqGetMaximumPartitions,
  &RtemsConfigReqGetMaximumPartitions_Fixture
)
{
  RtemsConfigReqGetMaximumPartitions_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ctx->Map.skip = false;

  for (
    ctx->Map.pcs[ 0 ] = RtemsConfigReqGetMaximumPartitions_Pre_Mode_Unlimited;
    ctx->Map.pcs[ 0 ] < RtemsConfigReqGetMaximumPartitions_Pre_Mode_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = RtemsConfigReqGetMaximumPartitions_PopEntry( ctx );
    RtemsConfigReqGetMaximumPartitions_TestVariant( ctx );
  }
}

/** @} */
