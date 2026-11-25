/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup NewlibReqSchedNameToIndex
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

#include <rtems.h>
#include <stdint.h>
#include <string.h>
#include <sys/lock.h>

#include "ts-config.h"

#include <rtems/test.h>

/**
 * @defgroup NewlibReqSchedNameToIndex spec:/newlib/req/sched-name-to-index
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the action requirement of _Sched_Name_to_index().
 *
 * @{
 */

typedef enum {
  NewlibReqSchedNameToIndex_Pre_SchedulerName_NoZeroByte,
  NewlibReqSchedNameToIndex_Pre_SchedulerName_ZeroByte,
  NewlibReqSchedNameToIndex_Pre_SchedulerName_NA
} NewlibReqSchedNameToIndex_Pre_SchedulerName;

typedef enum {
  NewlibReqSchedNameToIndex_Pre_Len_Zero,
  NewlibReqSchedNameToIndex_Pre_Len_Short,
  NewlibReqSchedNameToIndex_Pre_Len_Four,
  NewlibReqSchedNameToIndex_Pre_Len_Long,
  NewlibReqSchedNameToIndex_Pre_Len_NA
} NewlibReqSchedNameToIndex_Pre_Len;

typedef enum {
  NewlibReqSchedNameToIndex_Pre_Name_Match,
  NewlibReqSchedNameToIndex_Pre_Name_Other,
  NewlibReqSchedNameToIndex_Pre_Name_NA
} NewlibReqSchedNameToIndex_Pre_Name;

typedef enum {
  NewlibReqSchedNameToIndex_Post_Result_Index,
  NewlibReqSchedNameToIndex_Post_Result_None,
  NewlibReqSchedNameToIndex_Post_Result_NA
} NewlibReqSchedNameToIndex_Post_Result;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_SchedulerName_NA : 1;
  uint8_t Pre_Len_NA : 1;
  uint8_t Pre_Name_NA : 1;
  uint8_t Post_Result : 2;
} NewlibReqSchedNameToIndex_Entry;

/**
 * @brief Test context for spec:/newlib/req/sched-name-to-index test case.
 */
typedef struct {
  /**
   * @brief This member contains the return value of the _Sched_Name_to_index()
   *   call.
   */
  int result;

  /**
   * @brief This member contains the index which the call shall return for a
   *   match.
   */
  int expected_index;

  /**
   * @brief This member provides the characters of the string.
   */
  char text[ 8 ];

  /**
   * @brief This member specifies the `name` parameter value.
   */
  const char *name;

  /**
   * @brief This member specifies the `len` parameter value.
   */
  size_t len;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 3 ];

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
    bool rep_ran[ 16 ];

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
    NewlibReqSchedNameToIndex_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} NewlibReqSchedNameToIndex_Context;

static NewlibReqSchedNameToIndex_Context NewlibReqSchedNameToIndex_Instance;

static const char *const NewlibReqSchedNameToIndex_PreDesc_SchedulerName[] =
  { "NoZeroByte", "ZeroByte", "NA" };

static const char *const NewlibReqSchedNameToIndex_PreDesc_Len[] =
  { "Zero", "ShortOne", "ShortThree", "Four", "LongFive", "LongMax", "NA" };

static const char *const NewlibReqSchedNameToIndex_PreDesc_Name[] = {
  "MatchFirst",
  "MatchLast",
  "OtherLetter",
  "OtherReversed",
  "OtherLastCharacter",
  "NA"
};

static const char *const *const NewlibReqSchedNameToIndex_PreDesc[] = {
  NewlibReqSchedNameToIndex_PreDesc_SchedulerName,
  NewlibReqSchedNameToIndex_PreDesc_Len,
  NewlibReqSchedNameToIndex_PreDesc_Name,
  NULL
};

typedef enum {
  NewlibReqSchedNameToIndex_Pre_Len_Short_One,
  NewlibReqSchedNameToIndex_Pre_Len_Short_Three
} NewlibReqSchedNameToIndex_Pre_Len_Short_Rep;

typedef enum {
  NewlibReqSchedNameToIndex_Pre_Len_Long_Five,
  NewlibReqSchedNameToIndex_Pre_Len_Long_Max
} NewlibReqSchedNameToIndex_Pre_Len_Long_Rep;

typedef enum {
  NewlibReqSchedNameToIndex_Pre_Name_Match_First,
  NewlibReqSchedNameToIndex_Pre_Name_Match_Last
} NewlibReqSchedNameToIndex_Pre_Name_Match_Rep;

typedef enum {
  NewlibReqSchedNameToIndex_Pre_Name_Other_Letter,
  NewlibReqSchedNameToIndex_Pre_Name_Other_Reversed,
  NewlibReqSchedNameToIndex_Pre_Name_Other_LastCharacter
} NewlibReqSchedNameToIndex_Pre_Name_Other_Rep;

static const uint8_t NewlibReqSchedNameToIndex_PreRepOffset_SchedulerName[] =
  { 0, 1, 2, 3 };

static const uint8_t NewlibReqSchedNameToIndex_PreRepOffset_Len[] =
  { 0, 1, 3, 4, 6, 7 };

static const uint8_t NewlibReqSchedNameToIndex_PreRepOffset_Name[] =
  { 0, 2, 5, 6 };

static const uint8_t *const NewlibReqSchedNameToIndex_PreRepOffset[] = {
  NewlibReqSchedNameToIndex_PreRepOffset_SchedulerName,
  NewlibReqSchedNameToIndex_PreRepOffset_Len,
  NewlibReqSchedNameToIndex_PreRepOffset_Name
};

static size_t NewlibReqSchedNameToIndex_GetRepresentativeCountOf(
  const NewlibReqSchedNameToIndex_Context *ctx,
  size_t                                   index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = NewlibReqSchedNameToIndex_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t NewlibReqSchedNameToIndex_GetProductCount_0(
  const NewlibReqSchedNameToIndex_Context *ctx
)
{
  return NewlibReqSchedNameToIndex_GetRepresentativeCountOf( ctx, 1 ) *
         NewlibReqSchedNameToIndex_GetRepresentativeCountOf( ctx, 2 );
}

static size_t NewlibReqSchedNameToIndex_GetRepresentative(
  const NewlibReqSchedNameToIndex_Context *ctx,
  size_t                                   index
)
{
  size_t rep;
  size_t count;

  rep = ctx->Map.rep;

  switch ( index ) {
    case 1:
      count = NewlibReqSchedNameToIndex_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep /
             NewlibReqSchedNameToIndex_GetRepresentativeCountOf( ctx, 2 );

    case 2:
      count = NewlibReqSchedNameToIndex_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep %
             NewlibReqSchedNameToIndex_GetRepresentativeCountOf( ctx, 2 );

    default:
      break;
  }

  count = NewlibReqSchedNameToIndex_GetRepresentativeCountOf( ctx, index );

  if ( rep < count ) {
    return rep;
  }

  return count - 1;
}

static size_t NewlibReqSchedNameToIndex_GetRepresentativeCount(
  const NewlibReqSchedNameToIndex_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 3; ++i ) {
    size_t count_of_condition;

    count_of_condition = NewlibReqSchedNameToIndex_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  if ( NewlibReqSchedNameToIndex_GetProductCount_0( ctx ) > count ) {
    count = NewlibReqSchedNameToIndex_GetProductCount_0( ctx );
  }

  return count;
}

static NewlibReqSchedNameToIndex_Pre_Len_Short_Rep
NewlibReqSchedNameToIndex_Pre_Len_Short_GetRepresentative(
  const NewlibReqSchedNameToIndex_Context *ctx
)
{
  return (
    NewlibReqSchedNameToIndex_Pre_Len_Short_Rep
  ) NewlibReqSchedNameToIndex_GetRepresentative( ctx, 1 );
}

static NewlibReqSchedNameToIndex_Pre_Len_Long_Rep
NewlibReqSchedNameToIndex_Pre_Len_Long_GetRepresentative(
  const NewlibReqSchedNameToIndex_Context *ctx
)
{
  return (
    NewlibReqSchedNameToIndex_Pre_Len_Long_Rep
  ) NewlibReqSchedNameToIndex_GetRepresentative( ctx, 1 );
}

static NewlibReqSchedNameToIndex_Pre_Name_Match_Rep
NewlibReqSchedNameToIndex_Pre_Name_Match_GetRepresentative(
  const NewlibReqSchedNameToIndex_Context *ctx
)
{
  return (
    NewlibReqSchedNameToIndex_Pre_Name_Match_Rep
  ) NewlibReqSchedNameToIndex_GetRepresentative( ctx, 2 );
}

static NewlibReqSchedNameToIndex_Pre_Name_Other_Rep
NewlibReqSchedNameToIndex_Pre_Name_Other_GetRepresentative(
  const NewlibReqSchedNameToIndex_Context *ctx
)
{
  return (
    NewlibReqSchedNameToIndex_Pre_Name_Other_Rep
  ) NewlibReqSchedNameToIndex_GetRepresentative( ctx, 2 );
}

static const uint8_t NewlibReqSchedNameToIndex_PreRepBase[] = { 0, 3, 10 };

static const uint8_t NewlibReqSchedNameToIndex_PreRepStates[] = { 2, 4, 2 };

static void NewlibReqSchedNameToIndex_ResetRepresentatives(
  NewlibReqSchedNameToIndex_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 16; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void NewlibReqSchedNameToIndex_MarkRepresentatives(
  NewlibReqSchedNameToIndex_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 3; ++i ) {
    size_t rep;

    rep = NewlibReqSchedNameToIndex_PreRepBase[ i ] +
          NewlibReqSchedNameToIndex_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          NewlibReqSchedNameToIndex_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void NewlibReqSchedNameToIndex_CheckRepresentatives(
  const NewlibReqSchedNameToIndex_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 3; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = NewlibReqSchedNameToIndex_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ NewlibReqSchedNameToIndex_PreRepBase[ i ] ];

    for (
      state = 0; state < NewlibReqSchedNameToIndex_PreRepStates[ i ]; ++state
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
            NewlibReqSchedNameToIndex_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef NewlibReqSchedNameToIndex_Context Context;

#if defined( RTEMS_SMP )
#define SCHEDULER_COUNT 4
#else
#define SCHEDULER_COUNT 1
#endif

static const rtems_name names[ SCHEDULER_COUNT ] = {
  TEST_SCHEDULER_A_NAME,
#if defined( RTEMS_SMP )
  TEST_SCHEDULER_B_NAME,
  TEST_SCHEDULER_C_NAME,
  TEST_SCHEDULER_D_NAME
#endif
};

static void SetText( Context *ctx, rtems_name name )
{
  ctx->text[ 0 ] = (char) ( name >> 24 );
  ctx->text[ 1 ] = (char) ( name >> 16 );
  ctx->text[ 2 ] = (char) ( name >> 8 );
  ctx->text[ 3 ] = (char) name;
}

static void NewlibReqSchedNameToIndex_Pre_SchedulerName_Prepare(
  NewlibReqSchedNameToIndex_Context          *ctx,
  NewlibReqSchedNameToIndex_Pre_SchedulerName state
)
{
  switch ( state ) {
    case NewlibReqSchedNameToIndex_Pre_SchedulerName_NoZeroByte: {
      /*
       * Where no name of a scheduler instance of the scheduler table
       * configured by the application contains a zero byte.
       */
      ctx->expected_index = -3;
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_SchedulerName_ZeroByte: {
      /*
       * Where the name of a scheduler instance of the scheduler table
       * configured by the application contains a zero byte.
       */
      ctx->expected_index = -3;
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_SchedulerName_NA:
      break;
  }
}

static void NewlibReqSchedNameToIndex_Pre_Len_Prepare(
  NewlibReqSchedNameToIndex_Context *ctx,
  NewlibReqSchedNameToIndex_Pre_Len  state
)
{
  switch ( state ) {
    case NewlibReqSchedNameToIndex_Pre_Len_Zero: {
      /*
       * While the `len` parameter is equal to zero.
       */
      ctx->len = 0;
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_Len_Short: {
      /*
       * While the `len` parameter is greater than zero and less than four.
       */
      switch (
        NewlibReqSchedNameToIndex_Pre_Len_Short_GetRepresentative( ctx )
      ) {
        case NewlibReqSchedNameToIndex_Pre_Len_Short_One: {
          ctx->len = 1;
          break;
        }

        case NewlibReqSchedNameToIndex_Pre_Len_Short_Three: {
          ctx->len = 3;
          break;
        }
      }
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_Len_Four: {
      /*
       * While the `len` parameter is equal to four.
       */
      ctx->len = 4;
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_Len_Long: {
      /*
       * While the `len` parameter is greater than four.
       */
      switch (
        NewlibReqSchedNameToIndex_Pre_Len_Long_GetRepresentative( ctx )
      ) {
        case NewlibReqSchedNameToIndex_Pre_Len_Long_Five: {
          ctx->len = 5;
          break;
        }

        case NewlibReqSchedNameToIndex_Pre_Len_Long_Max: {
          ctx->len = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_Len_NA:
      break;
  }
}

static void NewlibReqSchedNameToIndex_Pre_Name_Prepare(
  NewlibReqSchedNameToIndex_Context *ctx,
  NewlibReqSchedNameToIndex_Pre_Name state
)
{
  switch ( state ) {
    case NewlibReqSchedNameToIndex_Pre_Name_Match: {
      /*
       * While the string prefix of at most four characters of the character
       * array referenced by the `name` parameter is a scheduler name string
       * representation of the name of a scheduler instance of the scheduler
       * table configured by the application.
       */
      switch (
        NewlibReqSchedNameToIndex_Pre_Name_Match_GetRepresentative( ctx )
      ) {
        case NewlibReqSchedNameToIndex_Pre_Name_Match_First: {
          SetText( ctx, names[ 0 ] );
          ctx->expected_index = 0;
          break;
        }

        case NewlibReqSchedNameToIndex_Pre_Name_Match_Last: {
          SetText( ctx, names[ SCHEDULER_COUNT - 1 ] );
          ctx->expected_index = SCHEDULER_COUNT - 1;
          break;
        }
      }
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_Name_Other: {
      /*
       * While the string prefix of at most four characters of the character
       * array referenced by the `name` parameter is no scheduler name string
       * representation of the name of a scheduler instance of the scheduler
       * table configured by the application.
       */
      switch (
        NewlibReqSchedNameToIndex_Pre_Name_Other_GetRepresentative( ctx )
      ) {
        case NewlibReqSchedNameToIndex_Pre_Name_Other_Letter: {
          SetText( ctx, rtems_build_name( 'Z', ' ', ' ', ' ' ) );
          break;
        }

        case NewlibReqSchedNameToIndex_Pre_Name_Other_Reversed: {
          SetText( ctx, __builtin_bswap32( names[ 0 ] ) );
          break;
        }

        case NewlibReqSchedNameToIndex_Pre_Name_Other_LastCharacter: {
          SetText( ctx, ( names[ 0 ] & ~UINT32_C( 0xff ) ) | 'Z' );
          break;
        }
      }
      break;
    }

    case NewlibReqSchedNameToIndex_Pre_Name_NA:
      break;
  }
}

static void NewlibReqSchedNameToIndex_Post_Result_Check(
  NewlibReqSchedNameToIndex_Context    *ctx,
  NewlibReqSchedNameToIndex_Post_Result state
)
{
  switch ( state ) {
    case NewlibReqSchedNameToIndex_Post_Result_Index: {
      /*
       * The return value of _Sched_Name_to_index() shall be the lowest index
       * of the scheduler instances of the scheduler table configured by the
       * application whose name has a scheduler name string representation
       * equal to the string prefix of at most the lesser of the `len`
       * parameter and four characters of the character array referenced by the
       * `name` parameter.
       */
      T_eq_int( ctx->result, ctx->expected_index );
      break;
    }

    case NewlibReqSchedNameToIndex_Post_Result_None: {
      /*
       * The return value of _Sched_Name_to_index() shall be -1.
       */
      T_eq_int( ctx->result, -1 );
      break;
    }

    case NewlibReqSchedNameToIndex_Post_Result_NA:
      break;
  }
}

static void NewlibReqSchedNameToIndex_Prepare(
  NewlibReqSchedNameToIndex_Context *ctx
)
{
  memset( ctx->text, 0, sizeof( ctx->text ) );
  ctx->text[ 4 ] = 'X';
  ctx->result = -2;
  ctx->expected_index = -3;
  ctx->name = ctx->text;
}

static void NewlibReqSchedNameToIndex_Action(
  NewlibReqSchedNameToIndex_Context *ctx
)
{
  ctx->result = _Sched_Name_to_index( ctx->name, ctx->len );
}

/* clang-format off */

static const NewlibReqSchedNameToIndex_Entry
NewlibReqSchedNameToIndex_Entries[] = {
  { 1, 0, 0, 0, NewlibReqSchedNameToIndex_Post_Result_NA },
  { 0, 0, 0, 0, NewlibReqSchedNameToIndex_Post_Result_None },
  { 0, 0, 0, 0, NewlibReqSchedNameToIndex_Post_Result_Index }
};

static const uint8_t
NewlibReqSchedNameToIndex_Map[] = {
  1, 1, 1, 1, 2, 1, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t NewlibReqSchedNameToIndex_Scope( void *arg, char *buf, size_t n )
{
  NewlibReqSchedNameToIndex_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 3 ];
    size_t i;

    for ( i = 0; i < 3; ++i ) {
      pcd[ i ] = NewlibReqSchedNameToIndex_PreRepOffset[ i ]
                                                       [ ctx->Map.pcs[ i ] ] +
                 NewlibReqSchedNameToIndex_GetRepresentative( ctx, i );
    }

    return T_get_scope( NewlibReqSchedNameToIndex_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture NewlibReqSchedNameToIndex_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = NewlibReqSchedNameToIndex_Scope,
  .initial_context = &NewlibReqSchedNameToIndex_Instance
};

static inline NewlibReqSchedNameToIndex_Entry
NewlibReqSchedNameToIndex_PopEntry( NewlibReqSchedNameToIndex_Context *ctx )
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return NewlibReqSchedNameToIndex_Entries
    [ NewlibReqSchedNameToIndex_Map[ index ] ];
}

static void NewlibReqSchedNameToIndex_TestVariant(
  NewlibReqSchedNameToIndex_Context *ctx
)
{
  NewlibReqSchedNameToIndex_Pre_SchedulerName_Prepare(
    ctx,
    ctx->Map.pcs[ 0 ]
  );
  NewlibReqSchedNameToIndex_Pre_Len_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  NewlibReqSchedNameToIndex_Pre_Name_Prepare( ctx, ctx->Map.pcs[ 2 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  NewlibReqSchedNameToIndex_Action( ctx );
  NewlibReqSchedNameToIndex_Post_Result_Check(
    ctx,
    ctx->Map.entry.Post_Result
  );
}

/**
 * @fn void T_case_body_NewlibReqSchedNameToIndex( void )
 */
T_TEST_CASE_FIXTURE(
  NewlibReqSchedNameToIndex,
  &NewlibReqSchedNameToIndex_Fixture
)
{
  NewlibReqSchedNameToIndex_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  NewlibReqSchedNameToIndex_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = NewlibReqSchedNameToIndex_Pre_SchedulerName_NoZeroByte;
    ctx->Map.pcs[ 0 ] < NewlibReqSchedNameToIndex_Pre_SchedulerName_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = NewlibReqSchedNameToIndex_Pre_Len_Zero;
      ctx->Map.pcs[ 1 ] < NewlibReqSchedNameToIndex_Pre_Len_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = NewlibReqSchedNameToIndex_Pre_Name_Match;
        ctx->Map.pcs[ 2 ] < NewlibReqSchedNameToIndex_Pre_Name_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        ctx->Map.entry = NewlibReqSchedNameToIndex_PopEntry( ctx );

        if ( ctx->Map.entry.Skip ) {
          continue;
        }

        for (
          ctx->Map.rep = 0;
          ctx->Map.rep <
          NewlibReqSchedNameToIndex_GetRepresentativeCount( ctx );
          ++ctx->Map.rep
        ) {
          ctx->Map.skip_rep = false;
          NewlibReqSchedNameToIndex_Prepare( ctx );
          NewlibReqSchedNameToIndex_TestVariant( ctx );

          NewlibReqSchedNameToIndex_MarkRepresentatives( ctx );
        }
      }
    }
  }

  NewlibReqSchedNameToIndex_CheckRepresentatives( ctx );
}

/** @} */
