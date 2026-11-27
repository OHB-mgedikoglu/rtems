/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqStrtoull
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
#include <rtems.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <rtems/test.h>

/**
 * @defgroup CStdlibReqStrtoull spec:/c/stdlib/req/strtoull
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the action requirement of strtoull().
 *
 * The pre-conditions append the parts of the string in the order of the
 * dimensions. The state Value appends the digit one, the largest digit of the
 * base, and the letter A for a base greater than ten. The states Max and
 * AboveMax append the digits of the maximum value of the type `unsigned long
 * long` in the base, so the test works for each size of the type. Each state
 * records the expected end of the subject sequence.
 *
 * @{
 */

typedef enum {
  CStdlibReqStrtoull_Pre_Base_Zero,
  CStdlibReqStrtoull_Pre_Base_XNoDigit,
  CStdlibReqStrtoull_Pre_Base_Sixteen,
  CStdlibReqStrtoull_Pre_Base_XDigit,
  CStdlibReqStrtoull_Pre_Base_Invalid,
  CStdlibReqStrtoull_Pre_Base_NA
} CStdlibReqStrtoull_Pre_Base;

typedef enum {
  CStdlibReqStrtoull_Pre_Space_None,
  CStdlibReqStrtoull_Pre_Space_Leading,
  CStdlibReqStrtoull_Pre_Space_NA
} CStdlibReqStrtoull_Pre_Space;

typedef enum {
  CStdlibReqStrtoull_Pre_Sign_None,
  CStdlibReqStrtoull_Pre_Sign_Plus,
  CStdlibReqStrtoull_Pre_Sign_Minus,
  CStdlibReqStrtoull_Pre_Sign_NA
} CStdlibReqStrtoull_Pre_Sign;

typedef enum {
  CStdlibReqStrtoull_Pre_Prefix_None,
  CStdlibReqStrtoull_Pre_Prefix_Zero,
  CStdlibReqStrtoull_Pre_Prefix_HexLower,
  CStdlibReqStrtoull_Pre_Prefix_HexUpper,
  CStdlibReqStrtoull_Pre_Prefix_NA
} CStdlibReqStrtoull_Pre_Prefix;

typedef enum {
  CStdlibReqStrtoull_Pre_Digits_None,
  CStdlibReqStrtoull_Pre_Digits_Value,
  CStdlibReqStrtoull_Pre_Digits_Max,
  CStdlibReqStrtoull_Pre_Digits_AboveMax,
  CStdlibReqStrtoull_Pre_Digits_NA
} CStdlibReqStrtoull_Pre_Digits;

typedef enum {
  CStdlibReqStrtoull_Pre_EndPtr_Null,
  CStdlibReqStrtoull_Pre_EndPtr_Valid,
  CStdlibReqStrtoull_Pre_EndPtr_NA
} CStdlibReqStrtoull_Pre_EndPtr;

typedef enum {
  CStdlibReqStrtoull_Post_Result_Converted,
  CStdlibReqStrtoull_Post_Result_Negated,
  CStdlibReqStrtoull_Post_Result_Zero,
  CStdlibReqStrtoull_Post_Result_Max,
  CStdlibReqStrtoull_Post_Result_NA
} CStdlibReqStrtoull_Post_Result;

typedef enum {
  CStdlibReqStrtoull_Post_Errno_Nop,
  CStdlibReqStrtoull_Post_Errno_ERANGE,
  CStdlibReqStrtoull_Post_Errno_EINVAL,
  CStdlibReqStrtoull_Post_Errno_NA
} CStdlibReqStrtoull_Post_Errno;

typedef enum {
  CStdlibReqStrtoull_Post_EndPtr_Subject,
  CStdlibReqStrtoull_Post_EndPtr_Nptr,
  CStdlibReqStrtoull_Post_EndPtr_Nop,
  CStdlibReqStrtoull_Post_EndPtr_NA
} CStdlibReqStrtoull_Post_EndPtr;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Base_NA : 1;
  uint16_t Pre_Space_NA : 1;
  uint16_t Pre_Sign_NA : 1;
  uint16_t Pre_Prefix_NA : 1;
  uint16_t Pre_Digits_NA : 1;
  uint16_t Pre_EndPtr_NA : 1;
  uint16_t Post_Result : 3;
  uint16_t Post_Errno : 2;
  uint16_t Post_EndPtr : 2;
} CStdlibReqStrtoull_Entry;

/**
 * @brief Test context for spec:/c/stdlib/req/strtoull test case.
 */
typedef struct {
  /**
   * @brief This member contains the string to convert.
   */
  char buf[ 3 * sizeof( unsigned long long ) * CHAR_BIT ];

  /**
   * @brief This member contains the length of the string.
   */
  size_t len;

  /**
   * @brief This member specifies the `base` parameter value.
   */
  int base;

  /**
   * @brief This member contains the base of the digits of the subject
   *   sequence.
   */
  int radix;

  /**
   * @brief If this member is true, then the string has a minus sign.
   */
  bool negative;

  /**
   * @brief This member contains the index of the `x` or `X` of the prefix, or
   *   `SIZE_MAX` if the string has no such prefix.
   */
  size_t x_index;

  /**
   * @brief If this member is true, then the `x` or `X` of the prefix is a
   *   digit.
   */
  bool x_digit;

  /**
   * @brief This member specifies the `endptr` parameter value.
   */
  char **endptr;

  /**
   * @brief This member provides the object referenced by the `endptr`
   *   parameter.
   */
  char *end_obj;

  /**
   * @brief This member contains the return value of the call.
   */
  unsigned long long result;

  /**
   * @brief This member contains the value of errno after the call.
   */
  int errno_value;

  /**
   * @brief This member contains the expected return value for the state
   *   Converted.
   */
  unsigned long long expected;

  /**
   * @brief This member contains the expected end of the subject sequence.
   */
  const char *expected_end;

  struct {
    /**
     * @brief This member defines the pre-condition indices for the next
     *   action.
     */
    size_t pci[ 6 ];

    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 6 ];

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
    bool rep_ran[ 39 ];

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
    CStdlibReqStrtoull_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqStrtoull_Context;

static CStdlibReqStrtoull_Context CStdlibReqStrtoull_Instance;

static const char *const CStdlibReqStrtoull_PreDesc_Base[] = {
  "Zero",
  "XNoDigitTwo",
  "XNoDigitTen",
  "XNoDigitFifteen",
  "XNoDigitSeventeen",
  "XNoDigitThirtyThree",
  "Sixteen",
  "XDigitThirtyFour",
  "XDigitThirtySix",
  "InvalidMin",
  "InvalidMinusOne",
  "InvalidOne",
  "InvalidThirtySeven",
  "InvalidMax",
  "NA"
};

static const char *const CStdlibReqStrtoull_PreDesc_Space[] =
  { "None", "LeadingOne", "LeadingEach", "NA" };

static const char *const CStdlibReqStrtoull_PreDesc_Sign[] =
  { "None", "Plus", "Minus", "NA" };

static const char *const CStdlibReqStrtoull_PreDesc_Prefix[] =
  { "None", "Zero", "HexLower", "HexUpper", "NA" };

static const char *const CStdlibReqStrtoull_PreDesc_Digits[] = {
  "NoneSymbol",
  "NoneHighBit",
  "ValueSmall",
  "ValueBelowMax",
  "Max",
  "AboveMaxPlusOne",
  "AboveMaxTwoMoreDigits",
  "NA"
};

static const char *const CStdlibReqStrtoull_PreDesc_EndPtr[] =
  { "Null", "Valid", "NA" };

static const char *const *const CStdlibReqStrtoull_PreDesc[] = {
  CStdlibReqStrtoull_PreDesc_Base,
  CStdlibReqStrtoull_PreDesc_Space,
  CStdlibReqStrtoull_PreDesc_Sign,
  CStdlibReqStrtoull_PreDesc_Prefix,
  CStdlibReqStrtoull_PreDesc_Digits,
  CStdlibReqStrtoull_PreDesc_EndPtr,
  NULL
};

typedef enum {
  CStdlibReqStrtoull_Pre_Base_XNoDigit_Two,
  CStdlibReqStrtoull_Pre_Base_XNoDigit_Ten,
  CStdlibReqStrtoull_Pre_Base_XNoDigit_Fifteen,
  CStdlibReqStrtoull_Pre_Base_XNoDigit_Seventeen,
  CStdlibReqStrtoull_Pre_Base_XNoDigit_ThirtyThree
} CStdlibReqStrtoull_Pre_Base_XNoDigit_Rep;

typedef enum {
  CStdlibReqStrtoull_Pre_Base_XDigit_ThirtyFour,
  CStdlibReqStrtoull_Pre_Base_XDigit_ThirtySix
} CStdlibReqStrtoull_Pre_Base_XDigit_Rep;

typedef enum {
  CStdlibReqStrtoull_Pre_Base_Invalid_Min,
  CStdlibReqStrtoull_Pre_Base_Invalid_MinusOne,
  CStdlibReqStrtoull_Pre_Base_Invalid_One,
  CStdlibReqStrtoull_Pre_Base_Invalid_ThirtySeven,
  CStdlibReqStrtoull_Pre_Base_Invalid_Max
} CStdlibReqStrtoull_Pre_Base_Invalid_Rep;

typedef enum {
  CStdlibReqStrtoull_Pre_Space_Leading_One,
  CStdlibReqStrtoull_Pre_Space_Leading_Each
} CStdlibReqStrtoull_Pre_Space_Leading_Rep;

typedef enum {
  CStdlibReqStrtoull_Pre_Digits_None_Symbol,
  CStdlibReqStrtoull_Pre_Digits_None_HighBit
} CStdlibReqStrtoull_Pre_Digits_None_Rep;

typedef enum {
  CStdlibReqStrtoull_Pre_Digits_Value_Small,
  CStdlibReqStrtoull_Pre_Digits_Value_BelowMax
} CStdlibReqStrtoull_Pre_Digits_Value_Rep;

typedef enum {
  CStdlibReqStrtoull_Pre_Digits_AboveMax_PlusOne,
  CStdlibReqStrtoull_Pre_Digits_AboveMax_TwoMoreDigits
} CStdlibReqStrtoull_Pre_Digits_AboveMax_Rep;

static const uint8_t CStdlibReqStrtoull_PreRepOffset_Base[] =
  { 0, 1, 6, 7, 9, 14, 15 };

static const uint8_t CStdlibReqStrtoull_PreRepOffset_Space[] = { 0, 1, 3, 4 };

static const uint8_t CStdlibReqStrtoull_PreRepOffset_Sign[] =
  { 0, 1, 2, 3, 4 };

static const uint8_t CStdlibReqStrtoull_PreRepOffset_Prefix[] =
  { 0, 1, 2, 3, 4, 5 };

static const uint8_t CStdlibReqStrtoull_PreRepOffset_Digits[] =
  { 0, 2, 4, 5, 7, 8 };

static const uint8_t CStdlibReqStrtoull_PreRepOffset_EndPtr[] = { 0, 1, 2, 3 };

static const uint8_t *const CStdlibReqStrtoull_PreRepOffset[] = {
  CStdlibReqStrtoull_PreRepOffset_Base,
  CStdlibReqStrtoull_PreRepOffset_Space,
  CStdlibReqStrtoull_PreRepOffset_Sign,
  CStdlibReqStrtoull_PreRepOffset_Prefix,
  CStdlibReqStrtoull_PreRepOffset_Digits,
  CStdlibReqStrtoull_PreRepOffset_EndPtr
};

static size_t CStdlibReqStrtoull_GetRepresentativeCountOf(
  const CStdlibReqStrtoull_Context *ctx,
  size_t                            index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqStrtoull_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqStrtoull_GetProductCount_0(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return CStdlibReqStrtoull_GetRepresentativeCountOf( ctx, 0 ) *
         CStdlibReqStrtoull_GetRepresentativeCountOf( ctx, 4 );
}

static size_t CStdlibReqStrtoull_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx,
  size_t                            index
)
{
  size_t rep;
  size_t count;

  rep = ctx->Map.rep;

  switch ( index ) {
    case 0:
      count = CStdlibReqStrtoull_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep / CStdlibReqStrtoull_GetRepresentativeCountOf( ctx, 4 );

    case 4:
      count = CStdlibReqStrtoull_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep % CStdlibReqStrtoull_GetRepresentativeCountOf( ctx, 4 );

    default:
      break;
  }

  count = CStdlibReqStrtoull_GetRepresentativeCountOf( ctx, index );

  if ( rep < count ) {
    return rep;
  }

  return count - 1;
}

static size_t CStdlibReqStrtoull_GetRepresentativeCount(
  const CStdlibReqStrtoull_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 6; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqStrtoull_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  if ( CStdlibReqStrtoull_GetProductCount_0( ctx ) > count ) {
    count = CStdlibReqStrtoull_GetProductCount_0( ctx );
  }

  return count;
}

static CStdlibReqStrtoull_Pre_Base_XNoDigit_Rep
CStdlibReqStrtoull_Pre_Base_XNoDigit_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return (
    CStdlibReqStrtoull_Pre_Base_XNoDigit_Rep
  ) CStdlibReqStrtoull_GetRepresentative( ctx, 0 );
}

static CStdlibReqStrtoull_Pre_Base_XDigit_Rep
CStdlibReqStrtoull_Pre_Base_XDigit_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return (
    CStdlibReqStrtoull_Pre_Base_XDigit_Rep
  ) CStdlibReqStrtoull_GetRepresentative( ctx, 0 );
}

static CStdlibReqStrtoull_Pre_Base_Invalid_Rep
CStdlibReqStrtoull_Pre_Base_Invalid_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return (
    CStdlibReqStrtoull_Pre_Base_Invalid_Rep
  ) CStdlibReqStrtoull_GetRepresentative( ctx, 0 );
}

static CStdlibReqStrtoull_Pre_Space_Leading_Rep
CStdlibReqStrtoull_Pre_Space_Leading_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return (
    CStdlibReqStrtoull_Pre_Space_Leading_Rep
  ) CStdlibReqStrtoull_GetRepresentative( ctx, 1 );
}

static CStdlibReqStrtoull_Pre_Digits_None_Rep
CStdlibReqStrtoull_Pre_Digits_None_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return (
    CStdlibReqStrtoull_Pre_Digits_None_Rep
  ) CStdlibReqStrtoull_GetRepresentative( ctx, 4 );
}

static CStdlibReqStrtoull_Pre_Digits_Value_Rep
CStdlibReqStrtoull_Pre_Digits_Value_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return (
    CStdlibReqStrtoull_Pre_Digits_Value_Rep
  ) CStdlibReqStrtoull_GetRepresentative( ctx, 4 );
}

static CStdlibReqStrtoull_Pre_Digits_AboveMax_Rep
CStdlibReqStrtoull_Pre_Digits_AboveMax_GetRepresentative(
  const CStdlibReqStrtoull_Context *ctx
)
{
  return (
    CStdlibReqStrtoull_Pre_Digits_AboveMax_Rep
  ) CStdlibReqStrtoull_GetRepresentative( ctx, 4 );
}

static const uint8_t CStdlibReqStrtoull_PreRepBase[] =
  { 0, 15, 19, 23, 28, 36 };

static const uint8_t CStdlibReqStrtoull_PreRepStates[] = { 5, 2, 3, 4, 4, 2 };

static void CStdlibReqStrtoull_ResetRepresentatives(
  CStdlibReqStrtoull_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 39; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqStrtoull_MarkRepresentatives(
  CStdlibReqStrtoull_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 6; ++i ) {
    size_t rep;

    rep = CStdlibReqStrtoull_PreRepBase[ i ] +
          CStdlibReqStrtoull_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqStrtoull_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqStrtoull_CheckRepresentatives(
  const CStdlibReqStrtoull_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 6; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqStrtoull_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqStrtoull_PreRepBase[ i ] ];

    for ( state = 0; state < CStdlibReqStrtoull_PreRepStates[ i ]; ++state ) {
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
            CStdlibReqStrtoull_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef CStdlibReqStrtoull_Context Context;

static const char digit_chars[] = "0123456789abcdefghijklmnopqrstuvwxyz";

static void Append( Context *ctx, const char *s )
{
  size_t n;

  n = strlen( s );
  T_quiet_lt_sz( ctx->len + n, sizeof( ctx->buf ) );
  memcpy( &ctx->buf[ ctx->len ], s, n + 1 );
  ctx->len += n;
}

static void SetHex( Context *ctx )
{
  ctx->x_index = ctx->len - 1;

  if ( ctx->base == 0 || ctx->base == 16 ) {
    ctx->radix = 16;
  } else {
    ctx->radix = ctx->base;
    ctx->x_digit = ctx->radix > 33;
  }
}

static bool StopsAtX( const Context *ctx )
{
  return ctx->x_index != SIZE_MAX && ctx->radix != 16 && !ctx->x_digit;
}

static void AppendNone( Context *ctx, const char *stop )
{
  if ( ctx->x_index != SIZE_MAX && !ctx->x_digit ) {
    /* The subject sequence is the digit zero before the x or X */
    ctx->expected_end = &ctx->buf[ ctx->x_index ];
  } else {
    ctx->expected_end = &ctx->buf[ ctx->len ];
  }

  ctx->expected = ctx->x_digit ? 33 : 0;
  Append( ctx, stop );
}

static int DigitValue( char c )
{
  const char *d;

  if ( c >= 'A' && c <= 'Z' ) {
    c = (char) ( c - 'A' + 'a' );
  }

  d = strchr( digit_chars, c );
  T_quiet_not_null( d );

  return (int) ( d - digit_chars );
}

/*
 * The digits use each kind of digit which the base permits: the digit one,
 * the largest digit of the base, and the uppercase letter A if the base is
 * greater than ten.  The stop character is the digit character with the value
 * of the base, or a character above the lowercase letters for the base 36.
 * It is no digit of the base.
 */
static void AppendValue( Context *ctx )
{
  char               digits[ 4 ];
  char               stop[ 2 ];
  unsigned long long value;
  size_t             i;

  digits[ 0 ] = '1';
  digits[ 1 ] = digit_chars[ ctx->radix - 1 ];

  if ( ctx->radix > 10 ) {
    digits[ 2 ] = 'A';
    digits[ 3 ] = '\0';
  } else {
    digits[ 2 ] = '\0';
  }

  if ( ctx->radix < 36 ) {
    stop[ 0 ] = digit_chars[ ctx->radix ];
  } else {
    stop[ 0 ] = '~';
  }

  stop[ 1 ] = '\0';

  /* If the x or X is a digit, then the digits follow the value 33 */
  value = ctx->x_digit ? 33 : 0;

  for ( i = 0; digits[ i ] != '\0'; ++i ) {
    value = value * (unsigned long long) ctx->radix +
            (unsigned long long) DigitValue( digits[ i ] );
  }

  Append( ctx, digits );

  if ( StopsAtX( ctx ) ) {
    ctx->expected_end = &ctx->buf[ ctx->x_index ];
  } else {
    ctx->expected_end = &ctx->buf[ ctx->len ];
    ctx->expected = value;
  }

  Append( ctx, stop );
}

static void IncrementDigits( Context *ctx, size_t begin )
{
  size_t i;

  i = ctx->len;

  while ( i > begin ) {
    const char *d;

    --i;
    d = strchr( digit_chars, ctx->buf[ i ] );
    T_quiet_not_null( d );

    if ( d[ 1 ] != '\0' && d - digit_chars + 1 < ctx->radix ) {
      ctx->buf[ i ] = d[ 1 ];
      return;
    }

    ctx->buf[ i ] = '0';
  }

  T_quiet_lt_sz( ctx->len + 1, sizeof( ctx->buf ) );
  memmove( &ctx->buf[ begin + 1 ], &ctx->buf[ begin ], ctx->len - begin + 1 );
  ctx->buf[ begin ] = '1';
  ++ctx->len;
}

static void AppendLimit( Context *ctx, int delta, const char *more )
{
  char               digits[ sizeof( unsigned long long ) * CHAR_BIT + 1 ];
  unsigned long long limit;
  size_t             begin;
  size_t             i;

  limit = ULLONG_MAX;

  if ( delta < 0 ) {
    --limit;
  }

  ctx->expected = limit;

  i = sizeof( digits ) - 1;
  digits[ i ] = '\0';

  do {
    --i;
    digits[ i ] = digit_chars[ limit % (unsigned long long) ctx->radix ];
    limit /= (unsigned long long) ctx->radix;
  } while ( limit != 0 );

  begin = ctx->len;
  Append( ctx, &digits[ i ] );

  if ( delta > 0 ) {
    IncrementDigits( ctx, begin );
  }

  Append( ctx, more );

  if ( StopsAtX( ctx ) ) {
    ctx->expected_end = &ctx->buf[ ctx->x_index ];
  } else {
    ctx->expected_end = &ctx->buf[ ctx->len ];
  }

  Append( ctx, "!" );
}

static void CStdlibReqStrtoull_Pre_Base_Prepare(
  CStdlibReqStrtoull_Context *ctx,
  CStdlibReqStrtoull_Pre_Base state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Pre_Base_Zero: {
      /*
       * While the `base` parameter is equal to zero.
       */
      ctx->base = 0;
      break;
    }

    case CStdlibReqStrtoull_Pre_Base_XNoDigit: {
      /*
       * While the `base` parameter is greater than or equal to two and less
       * than or equal to 33, while the `base` parameter is not equal to
       * sixteen.
       */
      switch (
        CStdlibReqStrtoull_Pre_Base_XNoDigit_GetRepresentative( ctx )
      ) {
        case CStdlibReqStrtoull_Pre_Base_XNoDigit_Two: {
          ctx->base = 2;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_XNoDigit_Ten: {
          ctx->base = 10;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_XNoDigit_Fifteen: {
          ctx->base = 15;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_XNoDigit_Seventeen: {
          ctx->base = 17;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_XNoDigit_ThirtyThree: {
          ctx->base = 33;
          break;
        }
      }
      break;
    }

    case CStdlibReqStrtoull_Pre_Base_Sixteen: {
      /*
       * While the `base` parameter is equal to sixteen.
       */
      ctx->base = 16;
      break;
    }

    case CStdlibReqStrtoull_Pre_Base_XDigit: {
      /*
       * While the `base` parameter is greater than or equal to 34 and less
       * than or equal to 36.
       */
      switch ( CStdlibReqStrtoull_Pre_Base_XDigit_GetRepresentative( ctx ) ) {
        case CStdlibReqStrtoull_Pre_Base_XDigit_ThirtyFour: {
          ctx->base = 34;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_XDigit_ThirtySix: {
          ctx->base = 36;
          break;
        }
      }
      break;
    }

    case CStdlibReqStrtoull_Pre_Base_Invalid: {
      /*
       * While the `base` parameter is less than zero, equal to one, or greater
       * than 36.
       */
      switch ( CStdlibReqStrtoull_Pre_Base_Invalid_GetRepresentative( ctx ) ) {
        case CStdlibReqStrtoull_Pre_Base_Invalid_Min: {
          ctx->base = INT_MIN;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_Invalid_MinusOne: {
          ctx->base = -1;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_Invalid_One: {
          ctx->base = 1;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_Invalid_ThirtySeven: {
          ctx->base = 37;
          break;
        }

        case CStdlibReqStrtoull_Pre_Base_Invalid_Max: {
          ctx->base = INT_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqStrtoull_Pre_Base_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Pre_Space_Prepare(
  CStdlibReqStrtoull_Context  *ctx,
  CStdlibReqStrtoull_Pre_Space state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Pre_Space_None: {
      /*
       * While the string referenced by the `nptr` parameter does not begin
       * with a white-space character.
       */
      /* The string begins with the next part */
      break;
    }

    case CStdlibReqStrtoull_Pre_Space_Leading: {
      /*
       * While the string referenced by the `nptr` parameter begins with one or
       * more white-space characters.
       */
      switch (
        CStdlibReqStrtoull_Pre_Space_Leading_GetRepresentative( ctx )
      ) {
        case CStdlibReqStrtoull_Pre_Space_Leading_One: {
          Append( ctx, " " );
          break;
        }

        case CStdlibReqStrtoull_Pre_Space_Leading_Each: {
          Append( ctx, " \f\n\r\t\v" );
          break;
        }
      }
      break;
    }

    case CStdlibReqStrtoull_Pre_Space_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Pre_Sign_Prepare(
  CStdlibReqStrtoull_Context *ctx,
  CStdlibReqStrtoull_Pre_Sign state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Pre_Sign_None: {
      /*
       * While the first character after the leading white-space characters of
       * the string referenced by the `nptr` parameter is neither a plus sign
       * nor a minus sign.
       */
      ctx->negative = false;
      break;
    }

    case CStdlibReqStrtoull_Pre_Sign_Plus: {
      /*
       * While the first character after the leading white-space characters of
       * the string referenced by the `nptr` parameter is a plus sign.
       */
      Append( ctx, "+" );
      ctx->negative = false;
      break;
    }

    case CStdlibReqStrtoull_Pre_Sign_Minus: {
      /*
       * While the first character after the leading white-space characters of
       * the string referenced by the `nptr` parameter is a minus sign.
       */
      Append( ctx, "-" );
      ctx->negative = true;
      break;
    }

    case CStdlibReqStrtoull_Pre_Sign_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Pre_Prefix_Prepare(
  CStdlibReqStrtoull_Context   *ctx,
  CStdlibReqStrtoull_Pre_Prefix state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Pre_Prefix_None: {
      /*
       * While the characters after the optional sign do not begin with the
       * digit zero.
       */
      ctx->radix = ctx->base == 0 ? 10 : ctx->base;
      break;
    }

    case CStdlibReqStrtoull_Pre_Prefix_Zero: {
      /*
       * While the characters after the optional sign begin with the digit zero
       * which is followed by a character other than `x` and `X`.
       */
      Append( ctx, "0" );
      ctx->radix = ctx->base == 0 ? 8 : ctx->base;
      break;
    }

    case CStdlibReqStrtoull_Pre_Prefix_HexLower: {
      /*
       * While the characters after the optional sign begin with `0x`.
       */
      Append( ctx, "0x" );
      SetHex( ctx );
      break;
    }

    case CStdlibReqStrtoull_Pre_Prefix_HexUpper: {
      /*
       * While the characters after the optional sign begin with `0X`.
       */
      Append( ctx, "0X" );
      SetHex( ctx );
      break;
    }

    case CStdlibReqStrtoull_Pre_Prefix_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Pre_Digits_Prepare(
  CStdlibReqStrtoull_Context   *ctx,
  CStdlibReqStrtoull_Pre_Digits state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Pre_Digits_None: {
      /*
       * While the characters after the optional prefix do not begin with a
       * digit of the conversion base.
       */
      switch ( CStdlibReqStrtoull_Pre_Digits_None_GetRepresentative( ctx ) ) {
        case CStdlibReqStrtoull_Pre_Digits_None_Symbol: {
          AppendNone( ctx, "!" );
          break;
        }

        case CStdlibReqStrtoull_Pre_Digits_None_HighBit: {
          AppendNone( ctx, "\xe9" );
          break;
        }
      }
      break;
    }

    case CStdlibReqStrtoull_Pre_Digits_Value: {
      /*
       * While the characters after the optional prefix begin with a sequence
       * of digits of the conversion base, while the value of the sequence is
       * less than the magnitude of the limit of the type `long` in the
       * direction of the sign.
       */
      switch ( CStdlibReqStrtoull_Pre_Digits_Value_GetRepresentative( ctx ) ) {
        case CStdlibReqStrtoull_Pre_Digits_Value_Small: {
          AppendValue( ctx );
          break;
        }

        case CStdlibReqStrtoull_Pre_Digits_Value_BelowMax: {
          if ( ctx->x_digit ) {
            ctx->Map.skip_rep = true;
          } else {
            AppendLimit( ctx, -1, "" );
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqStrtoull_Pre_Digits_Max: {
      /*
       * While the characters after the optional prefix begin with a sequence
       * of digits of the conversion base, while the value of the sequence is
       * equal to the magnitude of the limit of the type `long` in the
       * direction of the sign.
       */
      AppendLimit( ctx, 0, "" );
      break;
    }

    case CStdlibReqStrtoull_Pre_Digits_AboveMax: {
      /*
       * While the characters after the optional prefix begin with a sequence
       * of digits of the conversion base, while the value of the sequence is
       * greater than the magnitude of the limit of the type `long` in the
       * direction of the sign.
       */
      switch (
        CStdlibReqStrtoull_Pre_Digits_AboveMax_GetRepresentative( ctx )
      ) {
        case CStdlibReqStrtoull_Pre_Digits_AboveMax_PlusOne: {
          AppendLimit( ctx, 1, "" );
          break;
        }

        case CStdlibReqStrtoull_Pre_Digits_AboveMax_TwoMoreDigits: {
          AppendLimit( ctx, 0, "00" );
          break;
        }
      }
      break;
    }

    case CStdlibReqStrtoull_Pre_Digits_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Pre_EndPtr_Prepare(
  CStdlibReqStrtoull_Context   *ctx,
  CStdlibReqStrtoull_Pre_EndPtr state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Pre_EndPtr_Null: {
      /*
       * While the `endptr` parameter is equal to NULL.
       */
      ctx->endptr = NULL;
      break;
    }

    case CStdlibReqStrtoull_Pre_EndPtr_Valid: {
      /*
       * While the `endptr` parameter references an object of type `char *`.
       */
      ctx->endptr = &ctx->end_obj;
      break;
    }

    case CStdlibReqStrtoull_Pre_EndPtr_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Post_Result_Check(
  CStdlibReqStrtoull_Context    *ctx,
  CStdlibReqStrtoull_Post_Result state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Post_Result_Converted: {
      /*
       * The return value of strtoull() shall be the value which the digits of
       * the subject sequence of the string referenced by the `nptr` parameter
       * express in the conversion base.
       */
      T_eq_ull( ctx->result, ctx->expected );
      break;
    }

    case CStdlibReqStrtoull_Post_Result_Negated: {
      /*
       * The return value of strtoull() shall be the negation of the value
       * which the digits of the subject sequence of the string referenced by
       * the `nptr` parameter express in the conversion base.
       */
      T_eq_ull( ctx->result, -ctx->expected );
      break;
    }

    case CStdlibReqStrtoull_Post_Result_Zero: {
      /*
       * The return value of strtoull() shall be zero.
       */
      T_eq_ull( ctx->result, 0 );
      break;
    }

    case CStdlibReqStrtoull_Post_Result_Max: {
      /*
       * The return value of strtoull() shall be equal to ULLONG_MAX.
       */
      T_eq_ull( ctx->result, ULLONG_MAX );
      break;
    }

    case CStdlibReqStrtoull_Post_Result_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Post_Errno_Check(
  CStdlibReqStrtoull_Context   *ctx,
  CStdlibReqStrtoull_Post_Errno state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Post_Errno_Nop: {
      /*
       * The value of errno shall not be modified.
       */
      T_eq_int( ctx->errno_value, -1 );
      break;
    }

    case CStdlibReqStrtoull_Post_Errno_ERANGE: {
      /*
       * The value of errno shall be equal to ERANGE.
       */
      T_eq_int( ctx->errno_value, ERANGE );
      break;
    }

    case CStdlibReqStrtoull_Post_Errno_EINVAL: {
      /*
       * The value of errno shall be equal to EINVAL.
       */
      T_eq_int( ctx->errno_value, EINVAL );
      break;
    }

    case CStdlibReqStrtoull_Post_Errno_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Post_EndPtr_Check(
  CStdlibReqStrtoull_Context    *ctx,
  CStdlibReqStrtoull_Post_EndPtr state
)
{
  switch ( state ) {
    case CStdlibReqStrtoull_Post_EndPtr_Subject: {
      /*
       * The value of the object referenced by the `endptr` parameter shall be
       * the address of the first character after the subject sequence.
       */
      T_eq_ptr( ctx->end_obj, ctx->expected_end );
      break;
    }

    case CStdlibReqStrtoull_Post_EndPtr_Nptr: {
      /*
       * The value of the object referenced by the `endptr` parameter shall be
       * equal to the value of the `nptr` parameter.
       */
      T_eq_ptr( ctx->end_obj, ctx->buf );
      break;
    }

    case CStdlibReqStrtoull_Post_EndPtr_Nop: {
      /*
       * The value of the object referenced by the `endptr` parameter shall not
       * be modified.
       */
      T_null( ctx->end_obj );
      break;
    }

    case CStdlibReqStrtoull_Post_EndPtr_NA:
      break;
  }
}

static void CStdlibReqStrtoull_Prepare( CStdlibReqStrtoull_Context *ctx )
{
  ctx->len = 0;
  ctx->buf[ 0 ] = '\0';
  ctx->radix = 0;
  ctx->negative = false;
  ctx->x_index = SIZE_MAX;
  ctx->x_digit = false;
  ctx->end_obj = NULL;
  ctx->expected = 0;
  ctx->expected_end = NULL;
}

static void CStdlibReqStrtoull_Action( CStdlibReqStrtoull_Context *ctx )
{
  errno = -1;
  ctx->result = strtoull( ctx->buf, ctx->endptr, ctx->base );
  ctx->errno_value = errno;
}

/* clang-format off */

static const CStdlibReqStrtoull_Entry
CStdlibReqStrtoull_Entries[] = {
  { 1, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_NA,
    CStdlibReqStrtoull_Post_Errno_NA, CStdlibReqStrtoull_Post_EndPtr_NA },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Zero,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_NA },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Converted,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_NA },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Converted,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_Subject },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Max,
    CStdlibReqStrtoull_Post_Errno_ERANGE, CStdlibReqStrtoull_Post_EndPtr_NA },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Max,
    CStdlibReqStrtoull_Post_Errno_ERANGE,
    CStdlibReqStrtoull_Post_EndPtr_Subject },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Zero,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_Subject },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Negated,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_NA },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Negated,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_Subject },
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Zero,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_Nptr },
#if !defined(RTEMS_QUAL)
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Zero,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_Nptr },
#else
  { 0, 0, 0, 0, 0, 0, 0, CStdlibReqStrtoull_Post_Result_Zero,
    CStdlibReqStrtoull_Post_Errno_Nop, CStdlibReqStrtoull_Post_EndPtr_Subject },
#endif
#if defined(RTEMS_QUAL)
  { 0, 0, 1, 1, 1, 1, 0, CStdlibReqStrtoull_Post_Result_Zero,
    CStdlibReqStrtoull_Post_Errno_EINVAL, CStdlibReqStrtoull_Post_EndPtr_NA },
#else
  { 1, 0, 1, 1, 1, 1, 1, CStdlibReqStrtoull_Post_Result_NA,
    CStdlibReqStrtoull_Post_Errno_NA, CStdlibReqStrtoull_Post_EndPtr_NA },
#endif
#if defined(RTEMS_QUAL)
  { 0, 0, 1, 1, 1, 1, 0, CStdlibReqStrtoull_Post_Result_Zero,
    CStdlibReqStrtoull_Post_Errno_EINVAL, CStdlibReqStrtoull_Post_EndPtr_Nptr }
#else
  { 1, 0, 1, 1, 1, 1, 1, CStdlibReqStrtoull_Post_Result_NA,
    CStdlibReqStrtoull_Post_Errno_NA, CStdlibReqStrtoull_Post_EndPtr_NA }
#endif
};

static const uint8_t
CStdlibReqStrtoull_Map[] = {
  1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2, 3, 4, 5, 1,
  10, 2, 3, 2, 3, 4, 5, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 10,
  2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2, 3, 4, 5, 1, 9, 7, 8, 7, 8, 4, 5, 1, 6, 7,
  8, 7, 8, 4, 5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 9, 2, 3,
  2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2,
  3, 4, 5, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2, 3,
  4, 5, 1, 10, 2, 3, 2, 3, 4, 5, 1, 9, 7, 8, 7, 8, 4, 5, 1, 6, 7, 8, 7, 8, 4,
  5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 9, 2, 3, 2, 3, 4, 5,
  1, 6, 2, 3, 2, 3, 4, 5, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 9,
  2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6,
  1, 6, 1, 6, 1, 9, 7, 8, 7, 8, 4, 5, 1, 6, 7, 8, 7, 8, 4, 5, 1, 6, 1, 6, 1, 6,
  1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5,
  1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6,
  2, 3, 2, 3, 4, 5, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 9, 7, 8,
  7, 8, 4, 5, 1, 6, 7, 8, 7, 8, 4, 5, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6, 1, 6,
  1, 6, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2, 3, 4,
  5, 1, 10, 2, 3, 2, 3, 4, 5, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5,
  1, 10, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2, 3, 4, 5, 1, 9, 7, 8, 7, 8, 4, 5, 1,
  6, 7, 8, 7, 8, 4, 5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 9,
  2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3, 2, 3, 4, 5, 1, 10, 2,
  3, 2, 3, 4, 5, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 1, 10, 2, 3,
  2, 3, 4, 5, 1, 10, 2, 3, 2, 3, 4, 5, 1, 9, 7, 8, 7, 8, 4, 5, 1, 6, 7, 8, 7,
  8, 4, 5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 10, 7, 8, 7, 8, 4, 5, 1, 9, 2, 3, 2, 3,
  4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 2, 3, 2, 3, 4, 5, 4, 5, 2, 3, 2, 3, 4, 5, 4, 5,
  1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3, 4, 5, 2, 3, 2, 3, 4, 5, 4, 5, 2, 3,
  2, 3, 4, 5, 4, 5, 1, 9, 7, 8, 7, 8, 4, 5, 1, 6, 7, 8, 7, 8, 4, 5, 7, 8, 7, 8,
  4, 5, 4, 5, 7, 8, 7, 8, 4, 5, 4, 5, 1, 9, 2, 3, 2, 3, 4, 5, 1, 6, 2, 3, 2, 3,
  4, 5, 2, 3, 2, 3, 4, 5, 4, 5, 2, 3, 2, 3, 4, 5, 4, 5, 1, 9, 2, 3, 2, 3, 4, 5,
  1, 6, 2, 3, 2, 3, 4, 5, 2, 3, 2, 3, 4, 5, 4, 5, 2, 3, 2, 3, 4, 5, 4, 5, 1, 9,
  7, 8, 7, 8, 4, 5, 1, 6, 7, 8, 7, 8, 4, 5, 7, 8, 7, 8, 4, 5, 4, 5, 7, 8, 7, 8,
  4, 5, 4, 5, 11, 12, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t CStdlibReqStrtoull_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqStrtoull_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 6 ];
    size_t i;

    for ( i = 0; i < 6; ++i ) {
      pcd[ i ] = CStdlibReqStrtoull_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CStdlibReqStrtoull_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqStrtoull_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqStrtoull_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = CStdlibReqStrtoull_Scope,
  .initial_context = &CStdlibReqStrtoull_Instance
};

static inline CStdlibReqStrtoull_Entry CStdlibReqStrtoull_PopEntry(
  CStdlibReqStrtoull_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqStrtoull_Entries[ CStdlibReqStrtoull_Map[ index ] ];
}

static void CStdlibReqStrtoull_SetPreConditionStates(
  CStdlibReqStrtoull_Context *ctx
)
{
  ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];

  if ( ctx->Map.entry.Pre_Space_NA ) {
    ctx->Map.pcs[ 1 ] = CStdlibReqStrtoull_Pre_Space_NA;
  } else {
    ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];
  }

  if ( ctx->Map.entry.Pre_Sign_NA ) {
    ctx->Map.pcs[ 2 ] = CStdlibReqStrtoull_Pre_Sign_NA;
  } else {
    ctx->Map.pcs[ 2 ] = ctx->Map.pci[ 2 ];
  }

  if ( ctx->Map.entry.Pre_Prefix_NA ) {
    ctx->Map.pcs[ 3 ] = CStdlibReqStrtoull_Pre_Prefix_NA;
  } else {
    ctx->Map.pcs[ 3 ] = ctx->Map.pci[ 3 ];
  }

  if ( ctx->Map.entry.Pre_Digits_NA ) {
    ctx->Map.pcs[ 4 ] = CStdlibReqStrtoull_Pre_Digits_NA;
  } else {
    ctx->Map.pcs[ 4 ] = ctx->Map.pci[ 4 ];
  }

  if ( ctx->Map.entry.Pre_EndPtr_NA ) {
    ctx->Map.pcs[ 5 ] = CStdlibReqStrtoull_Pre_EndPtr_NA;
  } else {
    ctx->Map.pcs[ 5 ] = ctx->Map.pci[ 5 ];
  }
}

static void CStdlibReqStrtoull_TestVariant( CStdlibReqStrtoull_Context *ctx )
{
  CStdlibReqStrtoull_Pre_Base_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqStrtoull_Pre_Space_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStdlibReqStrtoull_Pre_Sign_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  CStdlibReqStrtoull_Pre_Prefix_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  CStdlibReqStrtoull_Pre_Digits_Prepare( ctx, ctx->Map.pcs[ 4 ] );
  CStdlibReqStrtoull_Pre_EndPtr_Prepare( ctx, ctx->Map.pcs[ 5 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqStrtoull_Action( ctx );
  CStdlibReqStrtoull_Post_Result_Check( ctx, ctx->Map.entry.Post_Result );
  CStdlibReqStrtoull_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
  CStdlibReqStrtoull_Post_EndPtr_Check( ctx, ctx->Map.entry.Post_EndPtr );
}

/**
 * @fn void T_case_body_CStdlibReqStrtoull( void )
 */
T_TEST_CASE_FIXTURE( CStdlibReqStrtoull, &CStdlibReqStrtoull_Fixture )
{
  CStdlibReqStrtoull_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqStrtoull_ResetRepresentatives( ctx );

  for (
    ctx->Map.pci[ 0 ] = CStdlibReqStrtoull_Pre_Base_Zero;
    ctx->Map.pci[ 0 ] < CStdlibReqStrtoull_Pre_Base_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] = CStdlibReqStrtoull_Pre_Space_None;
      ctx->Map.pci[ 1 ] < CStdlibReqStrtoull_Pre_Space_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      for (
        ctx->Map.pci[ 2 ] = CStdlibReqStrtoull_Pre_Sign_None;
        ctx->Map.pci[ 2 ] < CStdlibReqStrtoull_Pre_Sign_NA;
        ++ctx->Map.pci[ 2 ]
      ) {
        for (
          ctx->Map.pci[ 3 ] = CStdlibReqStrtoull_Pre_Prefix_None;
          ctx->Map.pci[ 3 ] < CStdlibReqStrtoull_Pre_Prefix_NA;
          ++ctx->Map.pci[ 3 ]
        ) {
          for (
            ctx->Map.pci[ 4 ] = CStdlibReqStrtoull_Pre_Digits_None;
            ctx->Map.pci[ 4 ] < CStdlibReqStrtoull_Pre_Digits_NA;
            ++ctx->Map.pci[ 4 ]
          ) {
            for (
              ctx->Map.pci[ 5 ] = CStdlibReqStrtoull_Pre_EndPtr_Null;
              ctx->Map.pci[ 5 ] < CStdlibReqStrtoull_Pre_EndPtr_NA;
              ++ctx->Map.pci[ 5 ]
            ) {
              ctx->Map.entry = CStdlibReqStrtoull_PopEntry( ctx );

              if ( ctx->Map.entry.Skip ) {
                continue;
              }

              CStdlibReqStrtoull_SetPreConditionStates( ctx );

              for (
                ctx->Map.rep = 0;
                ctx->Map.rep <
                CStdlibReqStrtoull_GetRepresentativeCount( ctx );
                ++ctx->Map.rep
              ) {
                ctx->Map.skip_rep = false;
                CStdlibReqStrtoull_Prepare( ctx );
                CStdlibReqStrtoull_TestVariant( ctx );

                CStdlibReqStrtoull_MarkRepresentatives( ctx );
              }
            }
          }
        }
      }
    }
  }

  CStdlibReqStrtoull_CheckRepresentatives( ctx );
}

/** @} */
