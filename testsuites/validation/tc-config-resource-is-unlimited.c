/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsConfigReqResourceIsUnlimited
 */

/*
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

#include <rtems.h>

#include <rtems/test.h>

/**
 * @defgroup RtemsConfigReqResourceIsUnlimited \
 *   spec:/rtems/config/req/resource-is-unlimited
 *
 * @ingroup TestsuitesValidationNoClock0
 *
 * @brief Tests the action requirement of rtems_resource_is_unlimited().
 *
 * @{
 */

typedef enum {
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_NA
} RtemsConfigReqResourceIsUnlimited_Pre_Resource;

typedef enum {
  RtemsConfigReqResourceIsUnlimited_Post_Result_True,
  RtemsConfigReqResourceIsUnlimited_Post_Result_False,
  RtemsConfigReqResourceIsUnlimited_Post_Result_NA
} RtemsConfigReqResourceIsUnlimited_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Resource_NA : 1;
  uint8_t Post_Result : 2;
} RtemsConfigReqResourceIsUnlimited_Entry;

/**
 * @brief Test context for spec:/rtems/config/req/resource-is-unlimited test
 *   case.
 */
typedef struct {
  /**
   * @brief This member specifies the parameter of the action.
   */
  uint32_t resource;

  /**
   * @brief This member contains the return value of the action.
   */
  bool result;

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
    RtemsConfigReqResourceIsUnlimited_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsConfigReqResourceIsUnlimited_Context;

static RtemsConfigReqResourceIsUnlimited_Context
  RtemsConfigReqResourceIsUnlimited_Instance;

static const char *const RtemsConfigReqResourceIsUnlimited_PreDesc_Resource[] =
  { "UnlimitedOne",
    "UnlimitedFive",
    "UnlimitedMax",
    "LimitedZero",
    "LimitedOne",
    "LimitedFive",
    "LimitedMax",
    "NA" };

static const char *const *const RtemsConfigReqResourceIsUnlimited_PreDesc[] = {
  RtemsConfigReqResourceIsUnlimited_PreDesc_Resource,
  NULL
};

typedef enum {
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_One,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_Five,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_Max
} RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_Rep;

typedef enum {
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Zero,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_One,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Five,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Max
} RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Rep;

static const uint8_t
  RtemsConfigReqResourceIsUnlimited_PreRepOffset_Resource[] = { 0, 3, 7, 8 };

static const uint8_t *const RtemsConfigReqResourceIsUnlimited_PreRepOffset[] =
  { RtemsConfigReqResourceIsUnlimited_PreRepOffset_Resource };

static size_t RtemsConfigReqResourceIsUnlimited_GetRepresentativeCountOf(
  const RtemsConfigReqResourceIsUnlimited_Context *ctx,
  size_t                                           index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = RtemsConfigReqResourceIsUnlimited_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t RtemsConfigReqResourceIsUnlimited_GetRepresentative(
  const RtemsConfigReqResourceIsUnlimited_Context *ctx,
  size_t                                           index
)
{
  size_t count;

  count = RtemsConfigReqResourceIsUnlimited_GetRepresentativeCountOf(
    ctx,
    index
  );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t RtemsConfigReqResourceIsUnlimited_GetRepresentativeCount(
  const RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 1; ++i ) {
    size_t count_of_condition;

    count_of_condition =
      RtemsConfigReqResourceIsUnlimited_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_Rep
RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_GetRepresentative(
  const RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  return (
    RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_Rep
  ) RtemsConfigReqResourceIsUnlimited_GetRepresentative( ctx, 0 );
}

static RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Rep
RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_GetRepresentative(
  const RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  return (
    RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Rep
  ) RtemsConfigReqResourceIsUnlimited_GetRepresentative( ctx, 0 );
}

static const uint8_t RtemsConfigReqResourceIsUnlimited_PreRepBase[] = { 0 };

static const uint8_t RtemsConfigReqResourceIsUnlimited_PreRepStates[] = { 2 };

static void RtemsConfigReqResourceIsUnlimited_ResetRepresentatives(
  RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 8; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void RtemsConfigReqResourceIsUnlimited_MarkRepresentatives(
  RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 1; ++i ) {
    size_t rep;

    rep = RtemsConfigReqResourceIsUnlimited_PreRepBase[ i ] +
          RtemsConfigReqResourceIsUnlimited_PreRepOffset[ i ]
                                                        [ ctx->Map.pcs[ i ] ] +
          RtemsConfigReqResourceIsUnlimited_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void RtemsConfigReqResourceIsUnlimited_CheckRepresentatives(
  const RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 1; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = RtemsConfigReqResourceIsUnlimited_PreRepOffset[ i ];
    ran = &ctx->Map
             .rep_ran[ RtemsConfigReqResourceIsUnlimited_PreRepBase[ i ] ];

    for (
      state = 0; state < RtemsConfigReqResourceIsUnlimited_PreRepStates[ i ];
      ++state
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
            RtemsConfigReqResourceIsUnlimited_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static void RtemsConfigReqResourceIsUnlimited_Pre_Resource_Prepare(
  RtemsConfigReqResourceIsUnlimited_Context     *ctx,
  RtemsConfigReqResourceIsUnlimited_Pre_Resource state
)
{
  switch ( state ) {
    case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited: {
      /*
       * While the `_resource` parameter indicates an unlimited objects
       * configuration.
       */
      switch (
        RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_GetRepresentative(
          ctx
        )
      ) {
        case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_One: {
          ctx->resource = rtems_resource_unlimited( 1 );
          break;
        }

        case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_Five: {
          ctx->resource = rtems_resource_unlimited( 5 );
          break;
        }

        case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited_Max: {
          ctx->resource = rtems_resource_unlimited( 65535 );
          break;
        }
      }
      break;
    }

    case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited: {
      /*
       * While the `_resource` parameter does not indicate an unlimited objects
       * configuration.
       */
      switch (
        RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_GetRepresentative(
          ctx
        )
      ) {
        case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Zero: {
          ctx->resource = 0;
          break;
        }

        case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_One: {
          ctx->resource = 1;
          break;
        }

        case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Five: {
          ctx->resource = 5;
          break;
        }

        case RtemsConfigReqResourceIsUnlimited_Pre_Resource_Limited_Max: {
          ctx->resource = 65535;
          break;
        }
      }
      break;
    }

    case RtemsConfigReqResourceIsUnlimited_Pre_Resource_NA:
      break;
  }
}

static void RtemsConfigReqResourceIsUnlimited_Post_Result_Check(
  RtemsConfigReqResourceIsUnlimited_Context    *ctx,
  RtemsConfigReqResourceIsUnlimited_Post_Result state
)
{
  switch ( state ) {
    case RtemsConfigReqResourceIsUnlimited_Post_Result_True: {
      /*
       * The return value of rtems_resource_is_unlimited() shall be true.
       */
      T_true( ctx->result );
      break;
    }

    case RtemsConfigReqResourceIsUnlimited_Post_Result_False: {
      /*
       * The return value of rtems_resource_is_unlimited() shall be false.
       */
      T_false( ctx->result );
      break;
    }

    case RtemsConfigReqResourceIsUnlimited_Post_Result_NA:
      break;
  }
}

static void RtemsConfigReqResourceIsUnlimited_Action(
  RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  ctx->result = rtems_resource_is_unlimited( ctx->resource );
}

/* clang-format off */

static const RtemsConfigReqResourceIsUnlimited_Entry
RtemsConfigReqResourceIsUnlimited_Entries[] = {
  { 0, 0, RtemsConfigReqResourceIsUnlimited_Post_Result_True },
  { 0, 0, RtemsConfigReqResourceIsUnlimited_Post_Result_False }
};

static const uint8_t
RtemsConfigReqResourceIsUnlimited_Map[] = {
  0, 1
};

/* clang-format on */

static size_t RtemsConfigReqResourceIsUnlimited_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  RtemsConfigReqResourceIsUnlimited_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 1 ];
    size_t i;

    for ( i = 0; i < 1; ++i ) {
      pcd[ i ] = RtemsConfigReqResourceIsUnlimited_PreRepOffset
                   [ i ][ ctx->Map.pcs[ i ] ] +
                 RtemsConfigReqResourceIsUnlimited_GetRepresentative( ctx, i );
    }

    return T_get_scope(
      RtemsConfigReqResourceIsUnlimited_PreDesc,
      buf,
      n,
      pcd
    );
  }

  return 0;
}

static T_fixture RtemsConfigReqResourceIsUnlimited_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = RtemsConfigReqResourceIsUnlimited_Scope,
  .initial_context = &RtemsConfigReqResourceIsUnlimited_Instance
};

static inline RtemsConfigReqResourceIsUnlimited_Entry
RtemsConfigReqResourceIsUnlimited_PopEntry(
  RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return RtemsConfigReqResourceIsUnlimited_Entries
    [ RtemsConfigReqResourceIsUnlimited_Map[ index ] ];
}

static void RtemsConfigReqResourceIsUnlimited_TestVariant(
  RtemsConfigReqResourceIsUnlimited_Context *ctx
)
{
  RtemsConfigReqResourceIsUnlimited_Pre_Resource_Prepare(
    ctx,
    ctx->Map.pcs[ 0 ]
  );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  RtemsConfigReqResourceIsUnlimited_Action( ctx );
  RtemsConfigReqResourceIsUnlimited_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_RtemsConfigReqResourceIsUnlimited( void )
 */
T_TEST_CASE_FIXTURE(
  RtemsConfigReqResourceIsUnlimited,
  &RtemsConfigReqResourceIsUnlimited_Fixture
)
{
  RtemsConfigReqResourceIsUnlimited_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  RtemsConfigReqResourceIsUnlimited_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] =
      RtemsConfigReqResourceIsUnlimited_Pre_Resource_Unlimited;
    ctx->Map.pcs[ 0 ] < RtemsConfigReqResourceIsUnlimited_Pre_Resource_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = RtemsConfigReqResourceIsUnlimited_PopEntry( ctx );

    for (
      ctx->Map.rep = 0;
      ctx->Map.rep <
      RtemsConfigReqResourceIsUnlimited_GetRepresentativeCount( ctx );
      ++ctx->Map.rep
    ) {
      ctx->Map.skip_rep = false;
      RtemsConfigReqResourceIsUnlimited_TestVariant( ctx );

      RtemsConfigReqResourceIsUnlimited_MarkRepresentatives( ctx );
    }
  }

  RtemsConfigReqResourceIsUnlimited_CheckRepresentatives( ctx );
}

/** @} */
