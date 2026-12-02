/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsConfigReqResourceMaximumPerAllocation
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
 * @defgroup RtemsConfigReqResourceMaximumPerAllocation \
 *   spec:/rtems/config/req/resource-maximum-per-allocation
 *
 * @ingroup TestsuitesValidationNoClock0
 *
 * @brief Tests the action requirement of
 *   rtems_resource_maximum_per_allocation().
 *
 * @{
 */

typedef enum {
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_Unlimited,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_Limited,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_NA
} RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode;

typedef enum {
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_NA
} RtemsConfigReqResourceMaximumPerAllocation_Pre_Count;

typedef enum {
  RtemsConfigReqResourceMaximumPerAllocation_Post_Result_Count,
  RtemsConfigReqResourceMaximumPerAllocation_Post_Result_NA
} RtemsConfigReqResourceMaximumPerAllocation_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Mode_NA : 1;
  uint8_t Pre_Count_NA : 1;
  uint8_t Post_Result : 1;
} RtemsConfigReqResourceMaximumPerAllocation_Entry;

/**
 * @brief Test context for
 *   spec:/rtems/config/req/resource-maximum-per-allocation test case.
 */
typedef struct {
  /**
   * @brief This member is true, if the parameter indicates an unlimited
   *   objects configuration.
   */
  bool unlimited;

  /**
   * @brief This member specifies the object allocation count.
   */
  uint32_t count;

  /**
   * @brief This member specifies the parameter of the action.
   */
  uint32_t resource;

  /**
   * @brief This member contains the return value of the action.
   */
  uint32_t result;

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
    RtemsConfigReqResourceMaximumPerAllocation_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsConfigReqResourceMaximumPerAllocation_Context;

static RtemsConfigReqResourceMaximumPerAllocation_Context
  RtemsConfigReqResourceMaximumPerAllocation_Instance;

static const char *const
  RtemsConfigReqResourceMaximumPerAllocation_PreDesc_Mode[] =
    { "Unlimited", "Limited", "NA" };

static const char *const
  RtemsConfigReqResourceMaximumPerAllocation_PreDesc_Count[] =
    { "ValidZero", "ValidOne", "ValidFive", "ValidMax", "NA" };

static const char *const *const
  RtemsConfigReqResourceMaximumPerAllocation_PreDesc[] = {
    RtemsConfigReqResourceMaximumPerAllocation_PreDesc_Mode,
    RtemsConfigReqResourceMaximumPerAllocation_PreDesc_Count,
    NULL
};

typedef enum {
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Zero,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_One,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Five,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Max
} RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Rep;

static const uint8_t
  RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset_Mode[] =
    { 0, 1, 2, 3 };

static const uint8_t
  RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset_Count[] =
    { 0, 4, 5 };

static const uint8_t *const
  RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset[] = {
    RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset_Mode,
    RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset_Count
};

static size_t
RtemsConfigReqResourceMaximumPerAllocation_GetRepresentativeCountOf(
  const RtemsConfigReqResourceMaximumPerAllocation_Context *ctx,
  size_t                                                    index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t RtemsConfigReqResourceMaximumPerAllocation_GetRepresentative(
  const RtemsConfigReqResourceMaximumPerAllocation_Context *ctx,
  size_t                                                    index
)
{
  size_t count;

  count = RtemsConfigReqResourceMaximumPerAllocation_GetRepresentativeCountOf(
    ctx,
    index
  );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t
RtemsConfigReqResourceMaximumPerAllocation_GetRepresentativeCount(
  const RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 2; ++i ) {
    size_t count_of_condition;

    count_of_condition =
      RtemsConfigReqResourceMaximumPerAllocation_GetRepresentativeCountOf(
        ctx,
        i
      );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Rep
RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_GetRepresentative(
  const RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  return (
    RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Rep
  ) RtemsConfigReqResourceMaximumPerAllocation_GetRepresentative( ctx, 1 );
}

static const uint8_t RtemsConfigReqResourceMaximumPerAllocation_PreRepBase[] =
  { 0, 3 };

static const uint8_t
  RtemsConfigReqResourceMaximumPerAllocation_PreRepStates[] = { 2, 1 };

static void RtemsConfigReqResourceMaximumPerAllocation_ResetRepresentatives(
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 8; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void RtemsConfigReqResourceMaximumPerAllocation_MarkRepresentatives(
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 2; ++i ) {
    size_t rep;

    rep = RtemsConfigReqResourceMaximumPerAllocation_PreRepBase[ i ] +
          RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset
            [ i ][ ctx->Map.pcs[ i ] ] +
          RtemsConfigReqResourceMaximumPerAllocation_GetRepresentative(
            ctx,
            i
          );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void RtemsConfigReqResourceMaximumPerAllocation_CheckRepresentatives(
  const RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 2; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran
             [ RtemsConfigReqResourceMaximumPerAllocation_PreRepBase[ i ] ];

    for (
      state = 0;
      state < RtemsConfigReqResourceMaximumPerAllocation_PreRepStates[ i ];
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
            RtemsConfigReqResourceMaximumPerAllocation_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static void RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_Prepare(
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode state
)
{
  switch ( state ) {
    case RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_Unlimited: {
      /*
       * While the `_resource` parameter indicates an unlimited objects
       * configuration.
       */
      ctx->unlimited = true;
      break;
    }

    case RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_Limited: {
      /*
       * While the `_resource` parameter does not indicate an unlimited objects
       * configuration.
       */
      ctx->unlimited = false;
      break;
    }

    case RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_NA:
      break;
  }
}

static void RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Prepare(
  RtemsConfigReqResourceMaximumPerAllocation_Context  *ctx,
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count state
)
{
  switch ( state ) {
    case RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid: {
      /*
       * While the `_resource` parameter specifies a valid object allocation
       * count.
       */
      switch (
        RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_GetRepresentative(
          ctx
        )
      ) {
        case RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Zero: {
          if ( ctx->unlimited ) {
            /* Zero is no valid object allocation count in unlimited mode */
            ctx->Map.skip_rep = true;
          } else {
            ctx->count = 0;
          }
          break;
        }

        case RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_One: {
          ctx->count = 1;
          break;
        }

        case RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Five: {
          ctx->count = 5;
          break;
        }

        case RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid_Max: {
          ctx->count = 65535;
          break;
        }
      }
      break;
    }

    case RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_NA:
      break;
  }
}

static void RtemsConfigReqResourceMaximumPerAllocation_Post_Result_Check(
  RtemsConfigReqResourceMaximumPerAllocation_Context    *ctx,
  RtemsConfigReqResourceMaximumPerAllocation_Post_Result state
)
{
  switch ( state ) {
    case RtemsConfigReqResourceMaximumPerAllocation_Post_Result_Count: {
      /*
       * The return value of rtems_resource_maximum_per_allocation() shall be
       * the object allocation count which the `_resource` parameter specifies.
       */
      T_eq_u32( ctx->result, ctx->count );
      break;
    }

    case RtemsConfigReqResourceMaximumPerAllocation_Post_Result_NA:
      break;
  }
}

static void RtemsConfigReqResourceMaximumPerAllocation_Action(
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  if ( ctx->unlimited ) {
    ctx->resource = rtems_resource_unlimited( ctx->count );
  } else {
    ctx->resource = ctx->count;
  }

  ctx->result = rtems_resource_maximum_per_allocation( ctx->resource );
}

/* clang-format off */

static const RtemsConfigReqResourceMaximumPerAllocation_Entry
RtemsConfigReqResourceMaximumPerAllocation_Entries[] = {
  { 0, 0, 0, RtemsConfigReqResourceMaximumPerAllocation_Post_Result_Count }
};

static const uint8_t
RtemsConfigReqResourceMaximumPerAllocation_Map[] = {
  0, 0
};

/* clang-format on */

static size_t RtemsConfigReqResourceMaximumPerAllocation_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 2 ];
    size_t i;

    for ( i = 0; i < 2; ++i ) {
      pcd[ i ] = RtemsConfigReqResourceMaximumPerAllocation_PreRepOffset
                   [ i ][ ctx->Map.pcs[ i ] ] +
                 RtemsConfigReqResourceMaximumPerAllocation_GetRepresentative(
                   ctx,
                   i
                 );
    }

    return T_get_scope(
      RtemsConfigReqResourceMaximumPerAllocation_PreDesc,
      buf,
      n,
      pcd
    );
  }

  return 0;
}

static T_fixture RtemsConfigReqResourceMaximumPerAllocation_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = RtemsConfigReqResourceMaximumPerAllocation_Scope,
  .initial_context = &RtemsConfigReqResourceMaximumPerAllocation_Instance
};

static inline RtemsConfigReqResourceMaximumPerAllocation_Entry
RtemsConfigReqResourceMaximumPerAllocation_PopEntry(
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return RtemsConfigReqResourceMaximumPerAllocation_Entries
    [ RtemsConfigReqResourceMaximumPerAllocation_Map[ index ] ];
}

static void RtemsConfigReqResourceMaximumPerAllocation_TestVariant(
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx
)
{
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_Prepare(
    ctx,
    ctx->Map.pcs[ 0 ]
  );
  RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Prepare(
    ctx,
    ctx->Map.pcs[ 1 ]
  );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  RtemsConfigReqResourceMaximumPerAllocation_Action( ctx );
  RtemsConfigReqResourceMaximumPerAllocation_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_RtemsConfigReqResourceMaximumPerAllocation( void )
 */
T_TEST_CASE_FIXTURE(
  RtemsConfigReqResourceMaximumPerAllocation,
  &RtemsConfigReqResourceMaximumPerAllocation_Fixture
)
{
  RtemsConfigReqResourceMaximumPerAllocation_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  RtemsConfigReqResourceMaximumPerAllocation_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] =
      RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_Unlimited;
    ctx->Map.pcs[ 0 ] < RtemsConfigReqResourceMaximumPerAllocation_Pre_Mode_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] =
        RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_Valid;
      ctx->Map.pcs[ 1 ] <
      RtemsConfigReqResourceMaximumPerAllocation_Pre_Count_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      ctx->Map.entry = RtemsConfigReqResourceMaximumPerAllocation_PopEntry(
        ctx
      );

      for (
        ctx->Map.rep = 0;
        ctx->Map.rep <
        RtemsConfigReqResourceMaximumPerAllocation_GetRepresentativeCount(
          ctx
        );
        ++ctx->Map.rep
      ) {
        ctx->Map.skip_rep = false;
        RtemsConfigReqResourceMaximumPerAllocation_TestVariant( ctx );

        RtemsConfigReqResourceMaximumPerAllocation_MarkRepresentatives( ctx );
      }
    }
  }

  RtemsConfigReqResourceMaximumPerAllocation_CheckRepresentatives( ctx );
}

/** @} */
