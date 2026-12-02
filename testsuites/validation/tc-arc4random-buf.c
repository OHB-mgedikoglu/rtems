/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqArc4randomBuf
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

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <rtems/test.h>

/**
 * @defgroup CStdlibReqArc4randomBuf spec:/c/stdlib/req/arc4random-buf
 *
 * @ingroup TestsuitesValidationNoClock0
 *
 * @brief Tests the action requirement of arc4random_buf().
 *
 * The action calls the function four times with the same parameters. Before
 * each call, it fills the memory area and the guard areas with a pattern which
 * alternates between 0x00 and 0xff. A byte which has the pattern after each of
 * the four calls counts as not filled. A filled byte has the pattern after
 * each call with a probability of 2 to the power of minus 32.
 *
 * @{
 */

typedef enum {
  CStdlibReqArc4randomBuf_Pre_Length_Zero,
  CStdlibReqArc4randomBuf_Pre_Length_NonZero,
  CStdlibReqArc4randomBuf_Pre_Length_NA
} CStdlibReqArc4randomBuf_Pre_Length;

typedef enum {
  CStdlibReqArc4randomBuf_Post_Area_Filled,
  CStdlibReqArc4randomBuf_Post_Area_NA
} CStdlibReqArc4randomBuf_Post_Area;

typedef enum {
  CStdlibReqArc4randomBuf_Post_Beyond_Unchanged,
  CStdlibReqArc4randomBuf_Post_Beyond_NA
} CStdlibReqArc4randomBuf_Post_Beyond;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Length_NA : 1;
  uint8_t Post_Area : 1;
  uint8_t Post_Beyond : 1;
} CStdlibReqArc4randomBuf_Entry;

#define KEY_STREAM_SIZE 984

#define LENGTH_MAX 4096

#define GUARD 16

#define ROUNDS 4

#define PATTERN( round ) ( ( round ) % 2 == 0 ? 0x00 : 0xff )

/**
 * @brief Test context for spec:/c/stdlib/req/arc4random-buf test case.
 */
typedef struct {
  /**
   * @brief This member provides the memory area and the guard areas before and
   *   after it.
   */
  unsigned char area[ GUARD + LENGTH_MAX + GUARD ];

  /**
   * @brief This member specifies the `nbytes` parameter value.
   */
  size_t length;

  /**
   * @brief If an element of this member is true, then the corresponding byte
   *   of the memory area had the fill pattern after each call.
   */
  bool kept[ LENGTH_MAX ];

  /**
   * @brief This member contains the count of bytes which had the fill pattern
   *   after each call.
   */
  size_t unfilled;

  /**
   * @brief This member is true, if no call changed a byte of the guard areas.
   */
  bool guards_unchanged;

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
    bool rep_ran[ 7 ];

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
    CStdlibReqArc4randomBuf_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqArc4randomBuf_Context;

static CStdlibReqArc4randomBuf_Context CStdlibReqArc4randomBuf_Instance;

static const char *const CStdlibReqArc4randomBuf_PreDesc_Length[] = {
  "Zero",
  "NonZeroOne",
  "NonZeroStreamMinusOne",
  "NonZeroStream",
  "NonZeroStreamPlusOne",
  "NonZeroLarge",
  "NA"
};

static const char *const *const CStdlibReqArc4randomBuf_PreDesc[] = {
  CStdlibReqArc4randomBuf_PreDesc_Length,
  NULL
};

typedef enum {
  CStdlibReqArc4randomBuf_Pre_Length_NonZero_One,
  CStdlibReqArc4randomBuf_Pre_Length_NonZero_StreamMinusOne,
  CStdlibReqArc4randomBuf_Pre_Length_NonZero_Stream,
  CStdlibReqArc4randomBuf_Pre_Length_NonZero_StreamPlusOne,
  CStdlibReqArc4randomBuf_Pre_Length_NonZero_Large
} CStdlibReqArc4randomBuf_Pre_Length_NonZero_Rep;

static const uint8_t CStdlibReqArc4randomBuf_PreRepOffset_Length[] =
  { 0, 1, 6, 7 };

static const uint8_t *const CStdlibReqArc4randomBuf_PreRepOffset[] = {
  CStdlibReqArc4randomBuf_PreRepOffset_Length
};

static size_t CStdlibReqArc4randomBuf_GetRepresentativeCountOf(
  const CStdlibReqArc4randomBuf_Context *ctx,
  size_t                                 index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqArc4randomBuf_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqArc4randomBuf_GetRepresentative(
  const CStdlibReqArc4randomBuf_Context *ctx,
  size_t                                 index
)
{
  size_t count;

  count = CStdlibReqArc4randomBuf_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CStdlibReqArc4randomBuf_GetRepresentativeCount(
  const CStdlibReqArc4randomBuf_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 1; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqArc4randomBuf_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CStdlibReqArc4randomBuf_Pre_Length_NonZero_Rep
CStdlibReqArc4randomBuf_Pre_Length_NonZero_GetRepresentative(
  const CStdlibReqArc4randomBuf_Context *ctx
)
{
  return (
    CStdlibReqArc4randomBuf_Pre_Length_NonZero_Rep
  ) CStdlibReqArc4randomBuf_GetRepresentative( ctx, 0 );
}

static const uint8_t CStdlibReqArc4randomBuf_PreRepBase[] = { 0 };

static const uint8_t CStdlibReqArc4randomBuf_PreRepStates[] = { 2 };

static void CStdlibReqArc4randomBuf_ResetRepresentatives(
  CStdlibReqArc4randomBuf_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 7; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqArc4randomBuf_MarkRepresentatives(
  CStdlibReqArc4randomBuf_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 1; ++i ) {
    size_t rep;

    rep = CStdlibReqArc4randomBuf_PreRepBase[ i ] +
          CStdlibReqArc4randomBuf_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqArc4randomBuf_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqArc4randomBuf_CheckRepresentatives(
  const CStdlibReqArc4randomBuf_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 1; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqArc4randomBuf_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqArc4randomBuf_PreRepBase[ i ] ];

    for (
      state = 0; state < CStdlibReqArc4randomBuf_PreRepStates[ i ]; ++state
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
            CStdlibReqArc4randomBuf_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static void CStdlibReqArc4randomBuf_Pre_Length_Prepare(
  CStdlibReqArc4randomBuf_Context   *ctx,
  CStdlibReqArc4randomBuf_Pre_Length state
)
{
  switch ( state ) {
    case CStdlibReqArc4randomBuf_Pre_Length_Zero: {
      /*
       * While the `nbytes` parameter is equal to zero.
       */
      ctx->length = 0;
      break;
    }

    case CStdlibReqArc4randomBuf_Pre_Length_NonZero: {
      /*
       * While the `nbytes` parameter is greater than zero.
       */
      switch (
        CStdlibReqArc4randomBuf_Pre_Length_NonZero_GetRepresentative( ctx )
      ) {
        case CStdlibReqArc4randomBuf_Pre_Length_NonZero_One: {
          ctx->length = 1;
          break;
        }

        case CStdlibReqArc4randomBuf_Pre_Length_NonZero_StreamMinusOne: {
          ctx->length = KEY_STREAM_SIZE - 1;
          break;
        }

        case CStdlibReqArc4randomBuf_Pre_Length_NonZero_Stream: {
          ctx->length = KEY_STREAM_SIZE;
          break;
        }

        case CStdlibReqArc4randomBuf_Pre_Length_NonZero_StreamPlusOne: {
          ctx->length = KEY_STREAM_SIZE + 1;
          break;
        }

        case CStdlibReqArc4randomBuf_Pre_Length_NonZero_Large: {
          ctx->length = LENGTH_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqArc4randomBuf_Pre_Length_NA:
      break;
  }
}

static void CStdlibReqArc4randomBuf_Post_Area_Check(
  CStdlibReqArc4randomBuf_Context  *ctx,
  CStdlibReqArc4randomBuf_Post_Area state
)
{
  switch ( state ) {
    case CStdlibReqArc4randomBuf_Post_Area_Filled: {
      /*
       * The memory area referenced by the `buf` parameter shall be filled with
       * pseudo-random numbers for the number of bytes specified by the
       * `nbytes` parameter.
       */
      T_eq_sz( ctx->unfilled, 0 );
      break;
    }

    case CStdlibReqArc4randomBuf_Post_Area_NA:
      break;
  }
}

static void CStdlibReqArc4randomBuf_Post_Beyond_Check(
  CStdlibReqArc4randomBuf_Context    *ctx,
  CStdlibReqArc4randomBuf_Post_Beyond state
)
{
  switch ( state ) {
    case CStdlibReqArc4randomBuf_Post_Beyond_Unchanged: {
      /*
       * The memory before and after the filled memory area shall not be
       * changed by the arc4random_buf() call.
       */
      T_true( ctx->guards_unchanged );
      break;
    }

    case CStdlibReqArc4randomBuf_Post_Beyond_NA:
      break;
  }
}

static void CStdlibReqArc4randomBuf_Action(
  CStdlibReqArc4randomBuf_Context *ctx
)
{
  size_t round;
  size_t i;

  ctx->unfilled = ctx->length;
  ctx->guards_unchanged = true;

  for ( i = 0; i < ctx->length; ++i ) {
    ctx->kept[ i ] = true;
  }

  for ( round = 0; round < ROUNDS; ++round ) {
    unsigned char pattern;

    pattern = PATTERN( round );
    memset( ctx->area, pattern, sizeof( ctx->area ) );
    arc4random_buf( &ctx->area[ GUARD ], ctx->length );

    for ( i = 0; i < GUARD; ++i ) {
      if (
        ctx->area[ i ] != pattern ||
        ctx->area[ GUARD + ctx->length + i ] != pattern
      ) {
        ctx->guards_unchanged = false;
      }
    }

    for ( i = 0; i < ctx->length; ++i ) {
      if ( ctx->area[ GUARD + i ] != pattern && ctx->kept[ i ] ) {
        ctx->kept[ i ] = false;
        --ctx->unfilled;
      }
    }
  }
}

/* clang-format off */

static const CStdlibReqArc4randomBuf_Entry
CStdlibReqArc4randomBuf_Entries[] = {
  { 0, 0, CStdlibReqArc4randomBuf_Post_Area_Filled,
    CStdlibReqArc4randomBuf_Post_Beyond_Unchanged }
};

static const uint8_t
CStdlibReqArc4randomBuf_Map[] = {
  0, 0
};

/* clang-format on */

static size_t CStdlibReqArc4randomBuf_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqArc4randomBuf_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 1 ];
    size_t i;

    for ( i = 0; i < 1; ++i ) {
      pcd[ i ] = CStdlibReqArc4randomBuf_PreRepOffset[ i ]
                                                     [ ctx->Map.pcs[ i ] ] +
                 CStdlibReqArc4randomBuf_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqArc4randomBuf_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqArc4randomBuf_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = CStdlibReqArc4randomBuf_Scope,
  .initial_context = &CStdlibReqArc4randomBuf_Instance
};

static inline CStdlibReqArc4randomBuf_Entry CStdlibReqArc4randomBuf_PopEntry(
  CStdlibReqArc4randomBuf_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqArc4randomBuf_Entries
    [ CStdlibReqArc4randomBuf_Map[ index ] ];
}

static void CStdlibReqArc4randomBuf_TestVariant(
  CStdlibReqArc4randomBuf_Context *ctx
)
{
  CStdlibReqArc4randomBuf_Pre_Length_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqArc4randomBuf_Action( ctx );
  CStdlibReqArc4randomBuf_Post_Area_Check( ctx, ctx->Map.entry.Post_Area );
  CStdlibReqArc4randomBuf_Post_Beyond_Check( ctx, ctx->Map.entry.Post_Beyond );
}

/**
 * @fn void T_case_body_CStdlibReqArc4randomBuf( void )
 */
T_TEST_CASE_FIXTURE(
  CStdlibReqArc4randomBuf,
  &CStdlibReqArc4randomBuf_Fixture
)
{
  CStdlibReqArc4randomBuf_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqArc4randomBuf_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStdlibReqArc4randomBuf_Pre_Length_Zero;
    ctx->Map.pcs[ 0 ] < CStdlibReqArc4randomBuf_Pre_Length_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = CStdlibReqArc4randomBuf_PopEntry( ctx );

    for (
      ctx->Map.rep = 0;
      ctx->Map.rep < CStdlibReqArc4randomBuf_GetRepresentativeCount( ctx );
      ++ctx->Map.rep
    ) {
      ctx->Map.skip_rep = false;
      CStdlibReqArc4randomBuf_TestVariant( ctx );

      CStdlibReqArc4randomBuf_MarkRepresentatives( ctx );
    }
  }

  CStdlibReqArc4randomBuf_CheckRepresentatives( ctx );
}

/** @} */
