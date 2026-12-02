/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CUnistdReqGetentropy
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
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include <rtems/test.h>

/**
 * @defgroup CUnistdReqGetentropy spec:/c/unistd/req/getentropy
 *
 * @ingroup TestsuitesValidationNoClock0
 *
 * @brief Tests the action requirement of getentropy().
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
  CUnistdReqGetentropy_Pre_Length_Zero,
  CUnistdReqGetentropy_Pre_Length_UpToMax,
  CUnistdReqGetentropy_Pre_Length_AboveMax,
  CUnistdReqGetentropy_Pre_Length_NA
} CUnistdReqGetentropy_Pre_Length;

typedef enum {
  CUnistdReqGetentropy_Post_Status_Zero,
  CUnistdReqGetentropy_Post_Status_NA
} CUnistdReqGetentropy_Post_Status;

typedef enum {
  CUnistdReqGetentropy_Post_Area_Filled,
  CUnistdReqGetentropy_Post_Area_NA
} CUnistdReqGetentropy_Post_Area;

typedef enum {
  CUnistdReqGetentropy_Post_Beyond_Unchanged,
  CUnistdReqGetentropy_Post_Beyond_NA
} CUnistdReqGetentropy_Post_Beyond;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Length_NA : 1;
  uint8_t Post_Status : 1;
  uint8_t Post_Area : 1;
  uint8_t Post_Beyond : 1;
} CUnistdReqGetentropy_Entry;

#define GETENTROPY_MAX 256

#define LENGTH_MAX 4096

#define GUARD 16

#define ROUNDS 4

#define PATTERN( round ) ( ( round ) % 2 == 0 ? 0x00 : 0xff )

/**
 * @brief Test context for spec:/c/unistd/req/getentropy test case.
 */
typedef struct {
  /**
   * @brief This member provides the memory area and the guard areas before and
   *   after it.
   */
  unsigned char area[ GUARD + LENGTH_MAX + GUARD ];

  /**
   * @brief This member specifies the `length` parameter value.
   */
  size_t length;

  /**
   * @brief This member contains the return value of the last getentropy()
   *   call.
   */
  int status;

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
    bool rep_ran[ 10 ];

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
    CUnistdReqGetentropy_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CUnistdReqGetentropy_Context;

static CUnistdReqGetentropy_Context CUnistdReqGetentropy_Instance;

static const char *const CUnistdReqGetentropy_PreDesc_Length[] = {
  "Zero",
  "UpToMaxOne",
  "UpToMaxWordMinusOne",
  "UpToMaxWord",
  "UpToMaxWordPlusOne",
  "UpToMaxMaxMinusOne",
  "UpToMaxMax",
  "AboveMaxMaxPlusOne",
  "AboveMaxLarge",
  "NA"
};

static const char *const *const CUnistdReqGetentropy_PreDesc[] = {
  CUnistdReqGetentropy_PreDesc_Length,
  NULL
};

typedef enum {
  CUnistdReqGetentropy_Pre_Length_UpToMax_One,
  CUnistdReqGetentropy_Pre_Length_UpToMax_WordMinusOne,
  CUnistdReqGetentropy_Pre_Length_UpToMax_Word,
  CUnistdReqGetentropy_Pre_Length_UpToMax_WordPlusOne,
  CUnistdReqGetentropy_Pre_Length_UpToMax_MaxMinusOne,
  CUnistdReqGetentropy_Pre_Length_UpToMax_Max
} CUnistdReqGetentropy_Pre_Length_UpToMax_Rep;

typedef enum {
  CUnistdReqGetentropy_Pre_Length_AboveMax_MaxPlusOne,
  CUnistdReqGetentropy_Pre_Length_AboveMax_Large
} CUnistdReqGetentropy_Pre_Length_AboveMax_Rep;

static const uint8_t CUnistdReqGetentropy_PreRepOffset_Length[] =
  { 0, 1, 7, 9, 10 };

static const uint8_t *const CUnistdReqGetentropy_PreRepOffset[] = {
  CUnistdReqGetentropy_PreRepOffset_Length
};

static size_t CUnistdReqGetentropy_GetRepresentativeCountOf(
  const CUnistdReqGetentropy_Context *ctx,
  size_t                              index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CUnistdReqGetentropy_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CUnistdReqGetentropy_GetRepresentative(
  const CUnistdReqGetentropy_Context *ctx,
  size_t                              index
)
{
  size_t count;

  count = CUnistdReqGetentropy_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CUnistdReqGetentropy_GetRepresentativeCount(
  const CUnistdReqGetentropy_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 1; ++i ) {
    size_t count_of_condition;

    count_of_condition = CUnistdReqGetentropy_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CUnistdReqGetentropy_Pre_Length_UpToMax_Rep
CUnistdReqGetentropy_Pre_Length_UpToMax_GetRepresentative(
  const CUnistdReqGetentropy_Context *ctx
)
{
  return (
    CUnistdReqGetentropy_Pre_Length_UpToMax_Rep
  ) CUnistdReqGetentropy_GetRepresentative( ctx, 0 );
}

static CUnistdReqGetentropy_Pre_Length_AboveMax_Rep
CUnistdReqGetentropy_Pre_Length_AboveMax_GetRepresentative(
  const CUnistdReqGetentropy_Context *ctx
)
{
  return (
    CUnistdReqGetentropy_Pre_Length_AboveMax_Rep
  ) CUnistdReqGetentropy_GetRepresentative( ctx, 0 );
}

static const uint8_t CUnistdReqGetentropy_PreRepBase[] = { 0 };

static const uint8_t CUnistdReqGetentropy_PreRepStates[] = { 3 };

static void CUnistdReqGetentropy_ResetRepresentatives(
  CUnistdReqGetentropy_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 10; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CUnistdReqGetentropy_MarkRepresentatives(
  CUnistdReqGetentropy_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 1; ++i ) {
    size_t rep;

    rep = CUnistdReqGetentropy_PreRepBase[ i ] +
          CUnistdReqGetentropy_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CUnistdReqGetentropy_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CUnistdReqGetentropy_CheckRepresentatives(
  const CUnistdReqGetentropy_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 1; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CUnistdReqGetentropy_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CUnistdReqGetentropy_PreRepBase[ i ] ];

    for (
      state = 0; state < CUnistdReqGetentropy_PreRepStates[ i ]; ++state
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
            CUnistdReqGetentropy_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static void CUnistdReqGetentropy_Pre_Length_Prepare(
  CUnistdReqGetentropy_Context   *ctx,
  CUnistdReqGetentropy_Pre_Length state
)
{
  switch ( state ) {
    case CUnistdReqGetentropy_Pre_Length_Zero: {
      /*
       * While the `length` parameter is equal to zero.
       */
      ctx->length = 0;
      break;
    }

    case CUnistdReqGetentropy_Pre_Length_UpToMax: {
      /*
       * While the `length` parameter is greater than zero, while the `length`
       * parameter is less than or equal to 256.
       */
      switch (
        CUnistdReqGetentropy_Pre_Length_UpToMax_GetRepresentative( ctx )
      ) {
        case CUnistdReqGetentropy_Pre_Length_UpToMax_One: {
          ctx->length = 1;
          break;
        }

        case CUnistdReqGetentropy_Pre_Length_UpToMax_WordMinusOne: {
          ctx->length = sizeof( uint32_t ) - 1;
          break;
        }

        case CUnistdReqGetentropy_Pre_Length_UpToMax_Word: {
          ctx->length = sizeof( uint32_t );
          break;
        }

        case CUnistdReqGetentropy_Pre_Length_UpToMax_WordPlusOne: {
          ctx->length = sizeof( uint32_t ) + 1;
          break;
        }

        case CUnistdReqGetentropy_Pre_Length_UpToMax_MaxMinusOne: {
          ctx->length = GETENTROPY_MAX - 1;
          break;
        }

        case CUnistdReqGetentropy_Pre_Length_UpToMax_Max: {
          ctx->length = GETENTROPY_MAX;
          break;
        }
      }
      break;
    }

    case CUnistdReqGetentropy_Pre_Length_AboveMax: {
      /*
       * While the `length` parameter is greater than 256.
       */
      switch (
        CUnistdReqGetentropy_Pre_Length_AboveMax_GetRepresentative( ctx )
      ) {
        case CUnistdReqGetentropy_Pre_Length_AboveMax_MaxPlusOne: {
          ctx->length = GETENTROPY_MAX + 1;
          break;
        }

        case CUnistdReqGetentropy_Pre_Length_AboveMax_Large: {
          ctx->length = LENGTH_MAX;
          break;
        }
      }
      break;
    }

    case CUnistdReqGetentropy_Pre_Length_NA:
      break;
  }
}

static void CUnistdReqGetentropy_Post_Status_Check(
  CUnistdReqGetentropy_Context    *ctx,
  CUnistdReqGetentropy_Post_Status state
)
{
  switch ( state ) {
    case CUnistdReqGetentropy_Post_Status_Zero: {
      /*
       * The return value of getentropy() shall be equal to zero.
       */
      T_eq_int( ctx->status, 0 );
      break;
    }

    case CUnistdReqGetentropy_Post_Status_NA:
      break;
  }
}

static void CUnistdReqGetentropy_Post_Area_Check(
  CUnistdReqGetentropy_Context  *ctx,
  CUnistdReqGetentropy_Post_Area state
)
{
  switch ( state ) {
    case CUnistdReqGetentropy_Post_Area_Filled: {
      /*
       * The memory area referenced by the `buffer` parameter shall be filled
       * as specified by spec:/dev/entropy/req/quality for the number of bytes
       * specified by the `length` parameter.
       */
      T_eq_sz( ctx->unfilled, 0 );
      break;
    }

    case CUnistdReqGetentropy_Post_Area_NA:
      break;
  }
}

static void CUnistdReqGetentropy_Post_Beyond_Check(
  CUnistdReqGetentropy_Context    *ctx,
  CUnistdReqGetentropy_Post_Beyond state
)
{
  switch ( state ) {
    case CUnistdReqGetentropy_Post_Beyond_Unchanged: {
      /*
       * The memory before and after the filled memory area shall not be
       * changed by the getentropy() call.
       */
      T_true( ctx->guards_unchanged );
      break;
    }

    case CUnistdReqGetentropy_Post_Beyond_NA:
      break;
  }
}

static void CUnistdReqGetentropy_Action( CUnistdReqGetentropy_Context *ctx )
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
    ctx->status = getentropy( &ctx->area[ GUARD ], ctx->length );

    if ( ctx->status != 0 ) {
      break;
    }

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

static const CUnistdReqGetentropy_Entry
CUnistdReqGetentropy_Entries[] = {
  { 0, 0, CUnistdReqGetentropy_Post_Status_Zero,
    CUnistdReqGetentropy_Post_Area_Filled,
    CUnistdReqGetentropy_Post_Beyond_Unchanged }
};

static const uint8_t
CUnistdReqGetentropy_Map[] = {
  0, 0, 0
};

/* clang-format on */

static size_t CUnistdReqGetentropy_Scope( void *arg, char *buf, size_t n )
{
  CUnistdReqGetentropy_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 1 ];
    size_t i;

    for ( i = 0; i < 1; ++i ) {
      pcd[ i ] = CUnistdReqGetentropy_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CUnistdReqGetentropy_GetRepresentative( ctx, i );
    }

    return T_get_scope( CUnistdReqGetentropy_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CUnistdReqGetentropy_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = CUnistdReqGetentropy_Scope,
  .initial_context = &CUnistdReqGetentropy_Instance
};

static inline CUnistdReqGetentropy_Entry CUnistdReqGetentropy_PopEntry(
  CUnistdReqGetentropy_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CUnistdReqGetentropy_Entries[ CUnistdReqGetentropy_Map[ index ] ];
}

static void CUnistdReqGetentropy_TestVariant(
  CUnistdReqGetentropy_Context *ctx
)
{
  CUnistdReqGetentropy_Pre_Length_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CUnistdReqGetentropy_Action( ctx );
  CUnistdReqGetentropy_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  CUnistdReqGetentropy_Post_Area_Check( ctx, ctx->Map.entry.Post_Area );
  CUnistdReqGetentropy_Post_Beyond_Check( ctx, ctx->Map.entry.Post_Beyond );
}

/**
 * @fn void T_case_body_CUnistdReqGetentropy( void )
 */
T_TEST_CASE_FIXTURE( CUnistdReqGetentropy, &CUnistdReqGetentropy_Fixture )
{
  CUnistdReqGetentropy_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CUnistdReqGetentropy_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CUnistdReqGetentropy_Pre_Length_Zero;
    ctx->Map.pcs[ 0 ] < CUnistdReqGetentropy_Pre_Length_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = CUnistdReqGetentropy_PopEntry( ctx );

    for (
      ctx->Map.rep = 0;
      ctx->Map.rep < CUnistdReqGetentropy_GetRepresentativeCount( ctx );
      ++ctx->Map.rep
    ) {
      ctx->Map.skip_rep = false;
      CUnistdReqGetentropy_TestVariant( ctx );

      CUnistdReqGetentropy_MarkRepresentatives( ctx );
    }
  }

  CUnistdReqGetentropy_CheckRepresentatives( ctx );
}

/** @} */
