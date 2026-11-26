/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqGetenv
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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <rtems/test.h>

/**
 * @defgroup CStdlibReqGetenv spec:/c/stdlib/req/getenv
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the action requirement of getenv().
 *
 * @{
 */

typedef enum {
  CStdlibReqGetenv_Pre_Environ_Null,
  CStdlibReqGetenv_Pre_Environ_Empty,
  CStdlibReqGetenv_Pre_Environ_Entries,
  CStdlibReqGetenv_Pre_Environ_NA
} CStdlibReqGetenv_Pre_Environ;

typedef enum {
  CStdlibReqGetenv_Pre_Key_Found,
  CStdlibReqGetenv_Pre_Key_NotFound,
  CStdlibReqGetenv_Pre_Key_NA
} CStdlibReqGetenv_Pre_Key;

typedef enum {
  CStdlibReqGetenv_Pre_EqualsSign_No,
  CStdlibReqGetenv_Pre_EqualsSign_Yes,
  CStdlibReqGetenv_Pre_EqualsSign_NA
} CStdlibReqGetenv_Pre_EqualsSign;

typedef enum {
  CStdlibReqGetenv_Post_Result_Value,
  CStdlibReqGetenv_Post_Result_Null,
  CStdlibReqGetenv_Post_Result_NA
} CStdlibReqGetenv_Post_Result;

typedef enum {
  CStdlibReqGetenv_Post_Environment_Nop,
  CStdlibReqGetenv_Post_Environment_NA
} CStdlibReqGetenv_Post_Environment;

typedef enum {
  CStdlibReqGetenv_Post_Errno_Nop,
  CStdlibReqGetenv_Post_Errno_NA
} CStdlibReqGetenv_Post_Errno;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Environ_NA : 1;
  uint8_t Pre_Key_NA : 1;
  uint8_t Pre_EqualsSign_NA : 1;
  uint8_t Post_Result : 2;
  uint8_t Post_Environment : 1;
  uint8_t Post_Errno : 1;
} CStdlibReqGetenv_Entry;

/**
 * @brief Test context for spec:/c/stdlib/req/getenv test case.
 */
typedef struct {
  /**
   * @brief This member specifies the search name.
   */
  const char *key;

  /**
   * @brief This member specifies the `name` parameter value.
   */
  const char *name;

  /**
   * @brief This member provides the storage of a name which contains an equals
   *   sign.
   */
  char name_with_value[ 16 ];

  /**
   * @brief This member contains the return value.
   */
  char *retval;

  /**
   * @brief This member specifies the kind of the array which environ
   *   references.
   */
  int kind;

  /**
   * @brief This member specifies the index of the environment entry which the
   *   function shall find, or the number of entries, if it shall find none.
   */
  size_t expected_entry;

  /**
   * @brief This member contains the expected return value.
   */
  char *expected;

  /**
   * @brief This member contains the value which environ has during the call.
   */
  char **environ_value;

  /**
   * @brief This member contains the value which environ had before the test
   *   case.
   */
  char **saved_environ;

  /**
   * @brief This member provides the array of the pointers to the environment
   *   entries.
   */
  char *env[ 9 ];

  /**
   * @brief This member contains the array of the pointers to the environment
   *   entries before the call.
   */
  char *env_before[ 9 ];

  /**
   * @brief This member provides the strings of the environment entries.
   */
  char storage[ 8 ][ 16 ];

  /**
   * @brief This member contains the strings of the environment entries before
   *   the call.
   */
  char storage_before[ 8 ][ 16 ];

  /**
   * @brief This member contains the value of errno after the getenv() call.
   */
  int errno_value;

  struct {
    /**
     * @brief This member defines the pre-condition indices for the next
     *   action.
     */
    size_t pci[ 3 ];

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
    bool rep_ran[ 20 ];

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
    CStdlibReqGetenv_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqGetenv_Context;

static CStdlibReqGetenv_Context CStdlibReqGetenv_Instance;

static const char *const CStdlibReqGetenv_PreDesc_Environ[] =
  { "Null", "Empty", "Entries", "NA" };

static const char *const CStdlibReqGetenv_PreDesc_Key[] = {
  "FoundMatch",
  "FoundEmptyValue",
  "FoundDuplicate",
  "FoundEmptyName",
  "NotFoundAbsent",
  "NotFoundMismatch",
  "NotFoundPrefix",
  "NotFoundLonger",
  "NotFoundNoEquals",
  "NotFoundUnterminated",
  "NA"
};

static const char *const CStdlibReqGetenv_PreDesc_EqualsSign[] =
  { "No", "YesValue", "YesEmptyValue", "YesSecondEqualsSign", "NA" };

static const char *const *const CStdlibReqGetenv_PreDesc[] = {
  CStdlibReqGetenv_PreDesc_Environ,
  CStdlibReqGetenv_PreDesc_Key,
  CStdlibReqGetenv_PreDesc_EqualsSign,
  NULL
};

typedef enum {
  CStdlibReqGetenv_Pre_Key_Found_Match,
  CStdlibReqGetenv_Pre_Key_Found_EmptyValue,
  CStdlibReqGetenv_Pre_Key_Found_Duplicate,
  CStdlibReqGetenv_Pre_Key_Found_EmptyName
} CStdlibReqGetenv_Pre_Key_Found_Rep;

typedef enum {
  CStdlibReqGetenv_Pre_Key_NotFound_Absent,
  CStdlibReqGetenv_Pre_Key_NotFound_Mismatch,
  CStdlibReqGetenv_Pre_Key_NotFound_Prefix,
  CStdlibReqGetenv_Pre_Key_NotFound_Longer,
  CStdlibReqGetenv_Pre_Key_NotFound_NoEquals,
  CStdlibReqGetenv_Pre_Key_NotFound_Unterminated
} CStdlibReqGetenv_Pre_Key_NotFound_Rep;

typedef enum {
  CStdlibReqGetenv_Pre_EqualsSign_Yes_Value,
  CStdlibReqGetenv_Pre_EqualsSign_Yes_EmptyValue,
  CStdlibReqGetenv_Pre_EqualsSign_Yes_SecondEqualsSign
} CStdlibReqGetenv_Pre_EqualsSign_Yes_Rep;

static const uint8_t CStdlibReqGetenv_PreRepOffset_Environ[] =
  { 0, 1, 2, 3, 4 };

static const uint8_t CStdlibReqGetenv_PreRepOffset_Key[] = { 0, 4, 10, 11 };

static const uint8_t CStdlibReqGetenv_PreRepOffset_EqualsSign[] =
  { 0, 1, 4, 5 };

static const uint8_t *const CStdlibReqGetenv_PreRepOffset[] = {
  CStdlibReqGetenv_PreRepOffset_Environ,
  CStdlibReqGetenv_PreRepOffset_Key,
  CStdlibReqGetenv_PreRepOffset_EqualsSign
};

static size_t CStdlibReqGetenv_GetRepresentativeCountOf(
  const CStdlibReqGetenv_Context *ctx,
  size_t                          index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqGetenv_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqGetenv_GetProductCount_0(
  const CStdlibReqGetenv_Context *ctx
)
{
  return CStdlibReqGetenv_GetRepresentativeCountOf( ctx, 1 ) *
         CStdlibReqGetenv_GetRepresentativeCountOf( ctx, 2 );
}

static size_t CStdlibReqGetenv_GetRepresentative(
  const CStdlibReqGetenv_Context *ctx,
  size_t                          index
)
{
  size_t rep;
  size_t count;

  rep = ctx->Map.rep;

  switch ( index ) {
    case 1:
      count = CStdlibReqGetenv_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep / CStdlibReqGetenv_GetRepresentativeCountOf( ctx, 2 );

    case 2:
      count = CStdlibReqGetenv_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep % CStdlibReqGetenv_GetRepresentativeCountOf( ctx, 2 );

    default:
      break;
  }

  count = CStdlibReqGetenv_GetRepresentativeCountOf( ctx, index );

  if ( rep < count ) {
    return rep;
  }

  return count - 1;
}

static size_t CStdlibReqGetenv_GetRepresentativeCount(
  const CStdlibReqGetenv_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 3; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqGetenv_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  if ( CStdlibReqGetenv_GetProductCount_0( ctx ) > count ) {
    count = CStdlibReqGetenv_GetProductCount_0( ctx );
  }

  return count;
}

static CStdlibReqGetenv_Pre_Key_Found_Rep
CStdlibReqGetenv_Pre_Key_Found_GetRepresentative(
  const CStdlibReqGetenv_Context *ctx
)
{
  return (
    CStdlibReqGetenv_Pre_Key_Found_Rep
  ) CStdlibReqGetenv_GetRepresentative( ctx, 1 );
}

static CStdlibReqGetenv_Pre_Key_NotFound_Rep
CStdlibReqGetenv_Pre_Key_NotFound_GetRepresentative(
  const CStdlibReqGetenv_Context *ctx
)
{
  return (
    CStdlibReqGetenv_Pre_Key_NotFound_Rep
  ) CStdlibReqGetenv_GetRepresentative( ctx, 1 );
}

static CStdlibReqGetenv_Pre_EqualsSign_Yes_Rep
CStdlibReqGetenv_Pre_EqualsSign_Yes_GetRepresentative(
  const CStdlibReqGetenv_Context *ctx
)
{
  return (
    CStdlibReqGetenv_Pre_EqualsSign_Yes_Rep
  ) CStdlibReqGetenv_GetRepresentative( ctx, 2 );
}

static const uint8_t CStdlibReqGetenv_PreRepBase[] = { 0, 4, 15 };

static const uint8_t CStdlibReqGetenv_PreRepStates[] = { 3, 2, 2 };

static void CStdlibReqGetenv_ResetRepresentatives(
  CStdlibReqGetenv_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 20; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqGetenv_MarkRepresentatives(
  CStdlibReqGetenv_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 3; ++i ) {
    size_t rep;

    rep = CStdlibReqGetenv_PreRepBase[ i ] +
          CStdlibReqGetenv_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqGetenv_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqGetenv_CheckRepresentatives(
  const CStdlibReqGetenv_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 3; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqGetenv_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqGetenv_PreRepBase[ i ] ];

    for ( state = 0; state < CStdlibReqGetenv_PreRepStates[ i ]; ++state ) {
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
            CStdlibReqGetenv_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef CStdlibReqGetenv_Context Context;

enum { ENVIRON_NULL, ENVIRON_EMPTY, ENVIRON_ENTRIES };

#define ENTRY_COUNT 8

#define NO_ENTRY ENTRY_COUNT

static const char entries[ ENTRY_COUNT ][ 16 ] = {
  "ALPHA=one",
  "BETA=",
  "GAMMA=two",
  "DELTA",
  "GAMMA=three",
  "EPSILONX=four",
  "ZE=five",
  "=x"
};

static void AppendValue( Context *ctx, const char *value )
{
  size_t n;
  size_t m;

  n = strlen( ctx->key );
  m = strlen( value ) + 1;
  T_quiet_lt_sz( n + m, sizeof( ctx->name_with_value ) );
  memcpy( ctx->name_with_value, ctx->key, n );
  memcpy( &ctx->name_with_value[ n ], value, m );
  ctx->name = ctx->name_with_value;
}

static void Arrange( Context *ctx )
{
  size_t i;

  memset( ctx->env, 0xff, sizeof( ctx->env ) );
  memset( ctx->storage, 0xff, sizeof( ctx->storage ) );

  switch ( ctx->kind ) {
    case ENVIRON_NULL:
      ctx->environ_value = NULL;
      break;
    case ENVIRON_EMPTY:
      ctx->env[ 0 ] = NULL;
      ctx->environ_value = ctx->env;
      break;
    default:
      memcpy( ctx->storage, entries, sizeof( entries ) );

      for ( i = 0; i < ENTRY_COUNT; ++i ) {
        ctx->env[ i ] = ctx->storage[ i ];
      }

      ctx->env[ ENTRY_COUNT ] = NULL;
      ctx->environ_value = ctx->env;
      break;
  }

  if ( ctx->expected_entry != NO_ENTRY ) {
    ctx->expected = strchr( ctx->env[ ctx->expected_entry ], '=' ) + 1;
  }

  memcpy( ctx->env_before, ctx->env, sizeof( ctx->env ) );
  memcpy( ctx->storage_before, ctx->storage, sizeof( ctx->storage ) );
}

static void CStdlibReqGetenv_Pre_Environ_Prepare(
  CStdlibReqGetenv_Context    *ctx,
  CStdlibReqGetenv_Pre_Environ state
)
{
  switch ( state ) {
    case CStdlibReqGetenv_Pre_Environ_Null: {
      /*
       * While environ is NULL.
       */
      ctx->kind = ENVIRON_NULL;
      break;
    }

    case CStdlibReqGetenv_Pre_Environ_Empty: {
      /*
       * While environ references an array which contains only a NULL pointer.
       */
      ctx->kind = ENVIRON_EMPTY;
      break;
    }

    case CStdlibReqGetenv_Pre_Environ_Entries: {
      /*
       * While environ references an array of the pointers to the strings
       * `ALPHA=one`, `BETA=`, `GAMMA=two`, `DELTA`, `GAMMA=three`,
       * `EPSILONX=four`, `ZE=five` and `=x`, in this order, followed by a NULL
       * pointer.
       */
      ctx->kind = ENVIRON_ENTRIES;
      break;
    }

    case CStdlibReqGetenv_Pre_Environ_NA:
      break;
  }
}

static void CStdlibReqGetenv_Pre_Key_Prepare(
  CStdlibReqGetenv_Context *ctx,
  CStdlibReqGetenv_Pre_Key  state
)
{
  switch ( state ) {
    case CStdlibReqGetenv_Pre_Key_Found: {
      /*
       * While the array referenced by environ contains an entry whose entry
       * name is equal to the search name.
       */
      switch ( CStdlibReqGetenv_Pre_Key_Found_GetRepresentative( ctx ) ) {
        case CStdlibReqGetenv_Pre_Key_Found_Match: {
          ctx->key = "ALPHA";
          ctx->expected_entry = 0;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_Found_EmptyValue: {
          ctx->key = "BETA";
          ctx->expected_entry = 1;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_Found_Duplicate: {
          ctx->key = "GAMMA";
          ctx->expected_entry = 2;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_Found_EmptyName: {
          ctx->key = "";
          ctx->expected_entry = 7;
          break;
        }
      }
      break;
    }

    case CStdlibReqGetenv_Pre_Key_NotFound: {
      /*
       * While the array referenced by environ contains no entry whose entry
       * name is equal to the search name.
       */
      switch ( CStdlibReqGetenv_Pre_Key_NotFound_GetRepresentative( ctx ) ) {
        case CStdlibReqGetenv_Pre_Key_NotFound_Absent: {
          ctx->key = "XLPHA";
          ctx->expected_entry = NO_ENTRY;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_NotFound_Mismatch: {
          ctx->key = "ALPHB";
          ctx->expected_entry = NO_ENTRY;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_NotFound_Prefix: {
          ctx->key = "EPSILON";
          ctx->expected_entry = NO_ENTRY;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_NotFound_Longer: {
          ctx->key = "ZEE";
          ctx->expected_entry = NO_ENTRY;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_NotFound_NoEquals: {
          ctx->key = "DELTA";
          ctx->expected_entry = NO_ENTRY;
          break;
        }

        case CStdlibReqGetenv_Pre_Key_NotFound_Unterminated: {
          ctx->key = "DELTAS";
          ctx->expected_entry = NO_ENTRY;
          break;
        }
      }
      break;
    }

    case CStdlibReqGetenv_Pre_Key_NA:
      break;
  }
}

static void CStdlibReqGetenv_Pre_EqualsSign_Prepare(
  CStdlibReqGetenv_Context       *ctx,
  CStdlibReqGetenv_Pre_EqualsSign state
)
{
  switch ( state ) {
    case CStdlibReqGetenv_Pre_EqualsSign_No: {
      /*
       * While the string referenced by the `name` parameter contains no equals
       * sign.
       */
      ctx->name = ctx->key;
      break;
    }

    case CStdlibReqGetenv_Pre_EqualsSign_Yes: {
      /*
       * While the string referenced by the `name` parameter contains an equals
       * sign.
       */
      switch ( CStdlibReqGetenv_Pre_EqualsSign_Yes_GetRepresentative( ctx ) ) {
        case CStdlibReqGetenv_Pre_EqualsSign_Yes_Value: {
          AppendValue( ctx, "=other" );
          break;
        }

        case CStdlibReqGetenv_Pre_EqualsSign_Yes_EmptyValue: {
          AppendValue( ctx, "=" );
          break;
        }

        case CStdlibReqGetenv_Pre_EqualsSign_Yes_SecondEqualsSign: {
          AppendValue( ctx, "=a=b" );
          break;
        }
      }
      break;
    }

    case CStdlibReqGetenv_Pre_EqualsSign_NA:
      break;
  }
}

static void CStdlibReqGetenv_Post_Result_Check(
  CStdlibReqGetenv_Context    *ctx,
  CStdlibReqGetenv_Post_Result state
)
{
  switch ( state ) {
    case CStdlibReqGetenv_Post_Result_Value: {
      /*
       * The return value of getenv() shall be the address of the character
       * which follows the first equals sign of the first entry of the array
       * referenced by environ whose entry name is equal to the search name.
       */
      T_not_null( ctx->retval );
      T_eq_ptr( ctx->retval, ctx->expected );
      break;
    }

    case CStdlibReqGetenv_Post_Result_Null: {
      /*
       * The return value of getenv() shall be NULL.
       */
      T_null( ctx->retval );
      break;
    }

    case CStdlibReqGetenv_Post_Result_NA:
      break;
  }
}

static void CStdlibReqGetenv_Post_Environment_Check(
  CStdlibReqGetenv_Context         *ctx,
  CStdlibReqGetenv_Post_Environment state
)
{
  switch ( state ) {
    case CStdlibReqGetenv_Post_Environment_Nop: {
      /*
       * The environ variable and the objects which it references shall not be
       * modified.
       */
      T_eq_ptr( environ, ctx->environ_value );
      T_eq_mem( ctx->env, ctx->env_before, sizeof( ctx->env ) );
      T_eq_mem( ctx->storage, ctx->storage_before, sizeof( ctx->storage ) );
      break;
    }

    case CStdlibReqGetenv_Post_Environment_NA:
      break;
  }
}

static void CStdlibReqGetenv_Post_Errno_Check(
  CStdlibReqGetenv_Context   *ctx,
  CStdlibReqGetenv_Post_Errno state
)
{
  switch ( state ) {
    case CStdlibReqGetenv_Post_Errno_Nop: {
      /*
       * The value of errno shall not be modified.
       */
      T_eq_int( ctx->errno_value, -1 );
      break;
    }

    case CStdlibReqGetenv_Post_Errno_NA:
      break;
  }
}

static void CStdlibReqGetenv_Setup( CStdlibReqGetenv_Context *ctx )
{
  ctx->saved_environ = environ;
}

static void CStdlibReqGetenv_Setup_Wrap( void *arg )
{
  CStdlibReqGetenv_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqGetenv_Setup( ctx );
}

static void CStdlibReqGetenv_Prepare( CStdlibReqGetenv_Context *ctx )
{
  ctx->key = "ALPHA";
  ctx->name = "ALPHA";
  ctx->kind = ENVIRON_NULL;
  ctx->expected_entry = NO_ENTRY;
  ctx->expected = NULL;
  ctx->retval = (char *) ctx;
  ctx->errno_value = 0;
}

static void CStdlibReqGetenv_Action( CStdlibReqGetenv_Context *ctx )
{
  Arrange( ctx );
  environ = ctx->environ_value;
  errno = -1;
  ctx->retval = getenv( ctx->name );
  ctx->errno_value = errno;
}

static void CStdlibReqGetenv_Cleanup( CStdlibReqGetenv_Context *ctx )
{
  environ = ctx->saved_environ;
}

/* clang-format off */

static const CStdlibReqGetenv_Entry
CStdlibReqGetenv_Entries[] = {
  { 1, 0, 0, 0, CStdlibReqGetenv_Post_Result_NA,
    CStdlibReqGetenv_Post_Environment_NA, CStdlibReqGetenv_Post_Errno_NA },
  { 0, 0, 1, 1, CStdlibReqGetenv_Post_Result_Null,
    CStdlibReqGetenv_Post_Environment_Nop, CStdlibReqGetenv_Post_Errno_Nop },
  { 0, 0, 0, 0, CStdlibReqGetenv_Post_Result_Null,
    CStdlibReqGetenv_Post_Environment_Nop, CStdlibReqGetenv_Post_Errno_Nop },
  { 0, 0, 0, 0, CStdlibReqGetenv_Post_Result_Value,
    CStdlibReqGetenv_Post_Environment_Nop, CStdlibReqGetenv_Post_Errno_Nop },
#if defined(RTEMS_QUAL)
  { 0, 0, 0, 0, CStdlibReqGetenv_Post_Result_Value,
    CStdlibReqGetenv_Post_Environment_Nop, CStdlibReqGetenv_Post_Errno_Nop }
#else
  { 0, 0, 0, 0, CStdlibReqGetenv_Post_Result_Null,
    CStdlibReqGetenv_Post_Environment_Nop, CStdlibReqGetenv_Post_Errno_Nop }
#endif
};

static const uint8_t
CStdlibReqGetenv_Map[] = {
  1, 0, 0, 0, 1, 0, 0, 0, 3, 4, 2, 2
};

/* clang-format on */

static size_t CStdlibReqGetenv_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqGetenv_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 3 ];
    size_t i;

    for ( i = 0; i < 3; ++i ) {
      pcd[ i ] = CStdlibReqGetenv_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CStdlibReqGetenv_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqGetenv_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqGetenv_Fixture = {
  .setup = CStdlibReqGetenv_Setup_Wrap,
  .stop = NULL,
  .teardown = NULL,
  .scope = CStdlibReqGetenv_Scope,
  .initial_context = &CStdlibReqGetenv_Instance
};

static inline CStdlibReqGetenv_Entry CStdlibReqGetenv_PopEntry(
  CStdlibReqGetenv_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqGetenv_Entries[ CStdlibReqGetenv_Map[ index ] ];
}

static void CStdlibReqGetenv_SetPreConditionStates(
  CStdlibReqGetenv_Context *ctx
)
{
  ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];

  if ( ctx->Map.entry.Pre_Key_NA ) {
    ctx->Map.pcs[ 1 ] = CStdlibReqGetenv_Pre_Key_NA;
  } else {
    ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];
  }

  if ( ctx->Map.entry.Pre_EqualsSign_NA ) {
    ctx->Map.pcs[ 2 ] = CStdlibReqGetenv_Pre_EqualsSign_NA;
  } else {
    ctx->Map.pcs[ 2 ] = ctx->Map.pci[ 2 ];
  }
}

static void CStdlibReqGetenv_TestVariant( CStdlibReqGetenv_Context *ctx )
{
  CStdlibReqGetenv_Pre_Environ_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqGetenv_Pre_Key_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStdlibReqGetenv_Pre_EqualsSign_Prepare( ctx, ctx->Map.pcs[ 2 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqGetenv_Action( ctx );
  CStdlibReqGetenv_Post_Result_Check( ctx, ctx->Map.entry.Post_Result );
  CStdlibReqGetenv_Post_Environment_Check(
    ctx,
    ctx->Map.entry.Post_Environment
  );
  CStdlibReqGetenv_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
}

/**
 * @fn void T_case_body_CStdlibReqGetenv( void )
 */
T_TEST_CASE_FIXTURE( CStdlibReqGetenv, &CStdlibReqGetenv_Fixture )
{
  CStdlibReqGetenv_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqGetenv_ResetRepresentatives( ctx );

  for (
    ctx->Map.pci[ 0 ] = CStdlibReqGetenv_Pre_Environ_Null;
    ctx->Map.pci[ 0 ] < CStdlibReqGetenv_Pre_Environ_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] = CStdlibReqGetenv_Pre_Key_Found;
      ctx->Map.pci[ 1 ] < CStdlibReqGetenv_Pre_Key_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      for (
        ctx->Map.pci[ 2 ] = CStdlibReqGetenv_Pre_EqualsSign_No;
        ctx->Map.pci[ 2 ] < CStdlibReqGetenv_Pre_EqualsSign_NA;
        ++ctx->Map.pci[ 2 ]
      ) {
        ctx->Map.entry = CStdlibReqGetenv_PopEntry( ctx );

        if ( ctx->Map.entry.Skip ) {
          continue;
        }

        CStdlibReqGetenv_SetPreConditionStates( ctx );

        for (
          ctx->Map.rep = 0;
          ctx->Map.rep < CStdlibReqGetenv_GetRepresentativeCount( ctx );
          ++ctx->Map.rep
        ) {
          ctx->Map.skip_rep = false;
          CStdlibReqGetenv_Prepare( ctx );
          CStdlibReqGetenv_TestVariant( ctx );
          CStdlibReqGetenv_Cleanup( ctx );

          CStdlibReqGetenv_MarkRepresentatives( ctx );
        }
      }
    }
  }

  CStdlibReqGetenv_CheckRepresentatives( ctx );
}

/** @} */
