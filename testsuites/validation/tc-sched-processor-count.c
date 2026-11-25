/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup NewlibReqSchedProcessorCount
 */

/*
 * Copyright (C) 2026 OHB System AG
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

#include <limits.h>
#include <rtems.h>
#include <sys/lock.h>

#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup NewlibReqSchedProcessorCount \
 *   spec:/newlib/req/sched-processor-count
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the action requirement of _Sched_Processor_count().
 *
 * @{
 */

typedef enum {
  NewlibReqSchedProcessorCount_Pre_Processors_None,
  NewlibReqSchedProcessorCount_Pre_Processors_One,
  NewlibReqSchedProcessorCount_Pre_Processors_Two,
  NewlibReqSchedProcessorCount_Pre_Processors_NA
} NewlibReqSchedProcessorCount_Pre_Processors;

typedef enum {
  NewlibReqSchedProcessorCount_Pre_Index_Valid,
  NewlibReqSchedProcessorCount_Pre_Index_Invalid,
  NewlibReqSchedProcessorCount_Pre_Index_Negative,
  NewlibReqSchedProcessorCount_Pre_Index_NA
} NewlibReqSchedProcessorCount_Pre_Index;

typedef enum {
  NewlibReqSchedProcessorCount_Post_Result_ProcessorCount,
  NewlibReqSchedProcessorCount_Post_Result_Zero,
  NewlibReqSchedProcessorCount_Post_Result_NA
} NewlibReqSchedProcessorCount_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Processors_NA : 1;
  uint8_t Pre_Index_NA : 1;
  uint8_t Post_Result : 2;
} NewlibReqSchedProcessorCount_Entry;

/**
 * @brief Test context for spec:/newlib/req/sched-processor-count test case.
 */
typedef struct {
  /**
   * @brief This member specifies the `index` parameter value.
   */
  int index;

  /**
   * @brief This member contains the return value of the
   *   _Sched_Processor_count() call.
   */
  int result;

  /**
   * @brief This member contains the expected count of processors owned by the
   *   scheduler instance specified by the `index` parameter.
   */
  int expected;

  /**
   * @brief This member contains the owner of each processor before the test
   *   moved it.
   */
  rtems_id owner[ 3 ];

  struct {
    /**
     * @brief This member defines the pre-condition indices for the next
     *   action.
     */
    size_t pci[ 2 ];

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
    NewlibReqSchedProcessorCount_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} NewlibReqSchedProcessorCount_Context;

static NewlibReqSchedProcessorCount_Context
  NewlibReqSchedProcessorCount_Instance;

static const char *const NewlibReqSchedProcessorCount_PreDesc_Processors[] =
  { "None", "One", "Two", "NA" };

static const char *const NewlibReqSchedProcessorCount_PreDesc_Index[] = {
  "ValidFirst",
  "ValidLast",
  "InvalidCount",
  "InvalidMax",
  "NegativeMinusOne",
  "NegativeMin",
  "NA"
};

static const char *const *const NewlibReqSchedProcessorCount_PreDesc[] = {
  NewlibReqSchedProcessorCount_PreDesc_Processors,
  NewlibReqSchedProcessorCount_PreDesc_Index,
  NULL
};

typedef enum {
  NewlibReqSchedProcessorCount_Pre_Index_Valid_First,
  NewlibReqSchedProcessorCount_Pre_Index_Valid_Last
} NewlibReqSchedProcessorCount_Pre_Index_Valid_Rep;

typedef enum {
  NewlibReqSchedProcessorCount_Pre_Index_Invalid_Count,
  NewlibReqSchedProcessorCount_Pre_Index_Invalid_Max
} NewlibReqSchedProcessorCount_Pre_Index_Invalid_Rep;

typedef enum {
  NewlibReqSchedProcessorCount_Pre_Index_Negative_MinusOne,
  NewlibReqSchedProcessorCount_Pre_Index_Negative_Min
} NewlibReqSchedProcessorCount_Pre_Index_Negative_Rep;

static const uint8_t NewlibReqSchedProcessorCount_PreRepOffset_Processors[] =
  { 0, 1, 2, 3, 4 };

static const uint8_t NewlibReqSchedProcessorCount_PreRepOffset_Index[] =
  { 0, 2, 4, 6, 7 };

static const uint8_t *const NewlibReqSchedProcessorCount_PreRepOffset[] = {
  NewlibReqSchedProcessorCount_PreRepOffset_Processors,
  NewlibReqSchedProcessorCount_PreRepOffset_Index
};

static size_t NewlibReqSchedProcessorCount_GetRepresentativeCountOf(
  const NewlibReqSchedProcessorCount_Context *ctx,
  size_t                                      index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = NewlibReqSchedProcessorCount_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t NewlibReqSchedProcessorCount_GetRepresentative(
  const NewlibReqSchedProcessorCount_Context *ctx,
  size_t                                      index
)
{
  size_t count;

  count = NewlibReqSchedProcessorCount_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t NewlibReqSchedProcessorCount_GetRepresentativeCount(
  const NewlibReqSchedProcessorCount_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 2; ++i ) {
    size_t count_of_condition;

    count_of_condition = NewlibReqSchedProcessorCount_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static NewlibReqSchedProcessorCount_Pre_Index_Valid_Rep
NewlibReqSchedProcessorCount_Pre_Index_Valid_GetRepresentative(
  const NewlibReqSchedProcessorCount_Context *ctx
)
{
  return (
    NewlibReqSchedProcessorCount_Pre_Index_Valid_Rep
  ) NewlibReqSchedProcessorCount_GetRepresentative( ctx, 1 );
}

static NewlibReqSchedProcessorCount_Pre_Index_Invalid_Rep
NewlibReqSchedProcessorCount_Pre_Index_Invalid_GetRepresentative(
  const NewlibReqSchedProcessorCount_Context *ctx
)
{
  return (
    NewlibReqSchedProcessorCount_Pre_Index_Invalid_Rep
  ) NewlibReqSchedProcessorCount_GetRepresentative( ctx, 1 );
}

static NewlibReqSchedProcessorCount_Pre_Index_Negative_Rep
NewlibReqSchedProcessorCount_Pre_Index_Negative_GetRepresentative(
  const NewlibReqSchedProcessorCount_Context *ctx
)
{
  return (
    NewlibReqSchedProcessorCount_Pre_Index_Negative_Rep
  ) NewlibReqSchedProcessorCount_GetRepresentative( ctx, 1 );
}

static const uint8_t NewlibReqSchedProcessorCount_PreRepBase[] = { 0, 4 };

static const uint8_t NewlibReqSchedProcessorCount_PreRepStates[] = { 3, 3 };

static void NewlibReqSchedProcessorCount_ResetRepresentatives(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 11; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void NewlibReqSchedProcessorCount_MarkRepresentatives(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 2; ++i ) {
    size_t rep;

    rep = NewlibReqSchedProcessorCount_PreRepBase[ i ] +
          NewlibReqSchedProcessorCount_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          NewlibReqSchedProcessorCount_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void NewlibReqSchedProcessorCount_CheckRepresentatives(
  const NewlibReqSchedProcessorCount_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 2; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = NewlibReqSchedProcessorCount_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ NewlibReqSchedProcessorCount_PreRepBase[ i ] ];

    for (
      state = 0; state < NewlibReqSchedProcessorCount_PreRepStates[ i ];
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
            NewlibReqSchedProcessorCount_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef NewlibReqSchedProcessorCount_Context Context;

#if defined( RTEMS_SMP )
#define SCHEDULER_COUNT 4

static const rtems_id scheduler_ids[ SCHEDULER_COUNT ] =
  { SCHEDULER_A_ID, SCHEDULER_B_ID, SCHEDULER_C_ID, SCHEDULER_D_ID };

static void MoveProcessor( Context *ctx, uint32_t cpu, rtems_id to )
{
  rtems_status_code sc;
  rtems_id          from;

  sc = rtems_scheduler_ident_by_processor( cpu, &from );
  T_quiet_rsc_success( sc );

  if ( from != to ) {
    RemoveProcessor( from, cpu );
    AddProcessor( to, cpu );
    ctx->owner[ cpu ] = from;
  }
}

static void RestoreProcessors( Context *ctx )
{
  uint32_t cpu;

  for ( cpu = 1; cpu < RTEMS_ARRAY_SIZE( ctx->owner ); ++cpu ) {
    if ( ctx->owner[ cpu ] != 0 ) {
      rtems_status_code sc;
      rtems_id          to;

      sc = rtems_scheduler_ident_by_processor( cpu, &to );
      T_quiet_rsc_success( sc );
      RemoveProcessor( to, cpu );
      AddProcessor( ctx->owner[ cpu ], cpu );
    }
  }
}

static bool SelectScheduler( Context *ctx, int index )
{
  rtems_id id;
  int      needed;
  uint32_t cpu;

  id = scheduler_ids[ index ];

  /* The scheduler A owns the processor 0 */
  needed = ctx->expected;

  if ( id == SCHEDULER_A_ID ) {
    --needed;
  }

  if (
    needed < 0 || (uint32_t) needed >= rtems_scheduler_get_processor_maximum()
  ) {
    return false;
  }

  for ( cpu = 1; cpu <= (uint32_t) needed; ++cpu ) {
    MoveProcessor( ctx, cpu, id );
  }

  ctx->index = index;
  return true;
}
#else
#define SCHEDULER_COUNT 1

static bool SelectScheduler( Context *ctx, int index )
{
  ctx->index = index;
  return ctx->expected == 1;
}
#endif

static void NewlibReqSchedProcessorCount_Pre_Processors_Prepare(
  NewlibReqSchedProcessorCount_Context       *ctx,
  NewlibReqSchedProcessorCount_Pre_Processors state
)
{
  switch ( state ) {
    case NewlibReqSchedProcessorCount_Pre_Processors_None: {
      /*
       * While the scheduler instance specified by the `index` parameter owns
       * no processor.
       */
      ctx->expected = 0;
      break;
    }

    case NewlibReqSchedProcessorCount_Pre_Processors_One: {
      /*
       * While the scheduler instance specified by the `index` parameter owns
       * exactly one processor.
       */
      ctx->expected = 1;
      break;
    }

    case NewlibReqSchedProcessorCount_Pre_Processors_Two: {
      /*
       * While the scheduler instance specified by the `index` parameter owns
       * exactly two processors.
       */
      ctx->expected = 2;
      break;
    }

    case NewlibReqSchedProcessorCount_Pre_Processors_NA:
      break;
  }
}

static void NewlibReqSchedProcessorCount_Pre_Index_Prepare(
  NewlibReqSchedProcessorCount_Context  *ctx,
  NewlibReqSchedProcessorCount_Pre_Index state
)
{
  switch ( state ) {
    case NewlibReqSchedProcessorCount_Pre_Index_Valid: {
      /*
       * While the `index` parameter is greater than or equal to zero and less
       * than the count of scheduler instances configured by the application.
       */
      switch (
        NewlibReqSchedProcessorCount_Pre_Index_Valid_GetRepresentative( ctx )
      ) {
        case NewlibReqSchedProcessorCount_Pre_Index_Valid_First: {
          if ( !SelectScheduler( ctx, 0 ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case NewlibReqSchedProcessorCount_Pre_Index_Valid_Last: {
          if ( !SelectScheduler( ctx, SCHEDULER_COUNT - 1 ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }
      }
      break;
    }

    case NewlibReqSchedProcessorCount_Pre_Index_Invalid: {
      /*
       * While the `index` parameter is greater than or equal to the count of
       * scheduler instances configured by the application.
       */
      switch (
        NewlibReqSchedProcessorCount_Pre_Index_Invalid_GetRepresentative( ctx )
      ) {
        case NewlibReqSchedProcessorCount_Pre_Index_Invalid_Count: {
          ctx->index = SCHEDULER_COUNT;
          break;
        }

        case NewlibReqSchedProcessorCount_Pre_Index_Invalid_Max: {
          ctx->index = INT_MAX;
          break;
        }
      }
      break;
    }

    case NewlibReqSchedProcessorCount_Pre_Index_Negative: {
      /*
       * While the `index` parameter is negative.
       */
      switch (
        NewlibReqSchedProcessorCount_Pre_Index_Negative_GetRepresentative(
          ctx
        )
      ) {
        case NewlibReqSchedProcessorCount_Pre_Index_Negative_MinusOne: {
          ctx->index = -1;
          break;
        }

        case NewlibReqSchedProcessorCount_Pre_Index_Negative_Min: {
          ctx->index = INT_MIN;
          break;
        }
      }
      break;
    }

    case NewlibReqSchedProcessorCount_Pre_Index_NA:
      break;
  }
}

static void NewlibReqSchedProcessorCount_Post_Result_Check(
  NewlibReqSchedProcessorCount_Context    *ctx,
  NewlibReqSchedProcessorCount_Post_Result state
)
{
  switch ( state ) {
    case NewlibReqSchedProcessorCount_Post_Result_ProcessorCount: {
      /*
       * The return value of _Sched_Processor_count() shall be the count of
       * processors owned by the scheduler instance specified by the `index`
       * parameter.
       */
      T_eq_int( ctx->result, ctx->expected );
      break;
    }

    case NewlibReqSchedProcessorCount_Post_Result_Zero: {
      /*
       * The return value of _Sched_Processor_count() shall be equal to zero.
       */
      T_eq_int( ctx->result, 0 );
      break;
    }

    case NewlibReqSchedProcessorCount_Post_Result_NA:
      break;
  }
}

static void NewlibReqSchedProcessorCount_Prepare(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  ctx->index = -2;
  ctx->result = -3;
  ctx->owner[ 0 ] = 0;
  ctx->owner[ 1 ] = 0;
  ctx->owner[ 2 ] = 0;
}

static void NewlibReqSchedProcessorCount_Action(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  ctx->result = _Sched_Processor_count( ctx->index );
}

static void NewlibReqSchedProcessorCount_Cleanup(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  #if defined( RTEMS_SMP )
  RestoreProcessors( ctx );
  #else
  (void) ctx;
  #endif
}

/* clang-format off */

static const NewlibReqSchedProcessorCount_Entry
NewlibReqSchedProcessorCount_Entries[] = {
  { 1, 0, 0, NewlibReqSchedProcessorCount_Post_Result_NA },
  { 0, 0, 0, NewlibReqSchedProcessorCount_Post_Result_ProcessorCount },
  { 0, 1, 0, NewlibReqSchedProcessorCount_Post_Result_Zero }
};

static const uint8_t
NewlibReqSchedProcessorCount_Map[] = {
  1, 2, 2, 1, 0, 0, 1, 0, 0
};

/* clang-format on */

static size_t NewlibReqSchedProcessorCount_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  NewlibReqSchedProcessorCount_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 2 ];
    size_t i;

    for ( i = 0; i < 2; ++i ) {
      pcd[ i ] =
        NewlibReqSchedProcessorCount_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
        NewlibReqSchedProcessorCount_GetRepresentative( ctx, i );
    }

    return T_get_scope( NewlibReqSchedProcessorCount_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture NewlibReqSchedProcessorCount_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = NewlibReqSchedProcessorCount_Scope,
  .initial_context = &NewlibReqSchedProcessorCount_Instance
};

static inline NewlibReqSchedProcessorCount_Entry
NewlibReqSchedProcessorCount_PopEntry(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return NewlibReqSchedProcessorCount_Entries
    [ NewlibReqSchedProcessorCount_Map[ index ] ];
}

static void NewlibReqSchedProcessorCount_SetPreConditionStates(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  if ( ctx->Map.entry.Pre_Processors_NA ) {
    ctx->Map.pcs[ 0 ] = NewlibReqSchedProcessorCount_Pre_Processors_NA;
  } else {
    ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];
  }

  ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];
}

static void NewlibReqSchedProcessorCount_TestVariant(
  NewlibReqSchedProcessorCount_Context *ctx
)
{
  NewlibReqSchedProcessorCount_Pre_Processors_Prepare(
    ctx,
    ctx->Map.pcs[ 0 ]
  );
  NewlibReqSchedProcessorCount_Pre_Index_Prepare( ctx, ctx->Map.pcs[ 1 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  NewlibReqSchedProcessorCount_Action( ctx );
  NewlibReqSchedProcessorCount_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_NewlibReqSchedProcessorCount( void )
 */
T_TEST_CASE_FIXTURE(
  NewlibReqSchedProcessorCount,
  &NewlibReqSchedProcessorCount_Fixture
)
{
  NewlibReqSchedProcessorCount_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  NewlibReqSchedProcessorCount_ResetRepresentatives( ctx );

  for (
    ctx->Map.pci[ 0 ] = NewlibReqSchedProcessorCount_Pre_Processors_None;
    ctx->Map.pci[ 0 ] < NewlibReqSchedProcessorCount_Pre_Processors_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] = NewlibReqSchedProcessorCount_Pre_Index_Valid;
      ctx->Map.pci[ 1 ] < NewlibReqSchedProcessorCount_Pre_Index_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      ctx->Map.entry = NewlibReqSchedProcessorCount_PopEntry( ctx );

      if ( ctx->Map.entry.Skip ) {
        continue;
      }

      NewlibReqSchedProcessorCount_SetPreConditionStates( ctx );

      for (
        ctx->Map.rep = 0;
        ctx->Map.rep <
        NewlibReqSchedProcessorCount_GetRepresentativeCount( ctx );
        ++ctx->Map.rep
      ) {
        ctx->Map.skip_rep = false;
        NewlibReqSchedProcessorCount_Prepare( ctx );
        NewlibReqSchedProcessorCount_TestVariant( ctx );
        NewlibReqSchedProcessorCount_Cleanup( ctx );

        NewlibReqSchedProcessorCount_MarkRepresentatives( ctx );
      }
    }
  }

  NewlibReqSchedProcessorCount_CheckRepresentatives( ctx );
}

/** @} */
