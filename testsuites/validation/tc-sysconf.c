/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CUnistdReqSysconf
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

#include <errno.h>
#include <limits.h>
#include <rtems.h>
#include <unistd.h>

#include "ts-config.h"

#include <rtems/test.h>

/**
 * @defgroup CUnistdReqSysconf spec:/c/unistd/req/sysconf
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the action requirement of sysconf().
 *
 * @{
 */

typedef enum {
  CUnistdReqSysconf_Pre_Name_ClkTck,
  CUnistdReqSysconf_Pre_Name_OpenMax,
  CUnistdReqSysconf_Pre_Name_GetpwRSizeMax,
  CUnistdReqSysconf_Pre_Name_PageSize,
  CUnistdReqSysconf_Pre_Name_SymloopMax,
  CUnistdReqSysconf_Pre_Name_NprocessorsConf,
  CUnistdReqSysconf_Pre_Name_NprocessorsOnln,
  CUnistdReqSysconf_Pre_Name_Posix26Version,
  CUnistdReqSysconf_Pre_Name_Invalid,
  CUnistdReqSysconf_Pre_Name_NA
} CUnistdReqSysconf_Pre_Name;

typedef enum {
  CUnistdReqSysconf_Post_Value_ClockTicks,
  CUnistdReqSysconf_Post_Value_FileDescriptors,
  CUnistdReqSysconf_Post_Value_GetpwRSize,
  CUnistdReqSysconf_Post_Value_PageSize,
  CUnistdReqSysconf_Post_Value_SymloopMax,
  CUnistdReqSysconf_Post_Value_ConfiguredProcessors,
  CUnistdReqSysconf_Post_Value_OnlineProcessors,
  CUnistdReqSysconf_Post_Value_Posix26Version,
  CUnistdReqSysconf_Post_Value_MinusOne,
  CUnistdReqSysconf_Post_Value_NA
} CUnistdReqSysconf_Post_Value;

typedef enum {
  CUnistdReqSysconf_Post_Errno_Nop,
  CUnistdReqSysconf_Post_Errno_EINVAL,
  CUnistdReqSysconf_Post_Errno_NA
} CUnistdReqSysconf_Post_Errno;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Name_NA : 1;
  uint8_t Post_Value : 4;
  uint8_t Post_Errno : 2;
} CUnistdReqSysconf_Entry;

/**
 * @brief Test context for spec:/c/unistd/req/sysconf test case.
 */
typedef struct {
  /**
   * @brief This member specifies the `name` parameter value.
   */
  int name;

  /**
   * @brief This member contains the return value of the sysconf() call.
   */
  long value;

  /**
   * @brief This member contains the value of errno after the sysconf() call.
   */
  int errno_value;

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
    bool rep_ran[ 15 ];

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
    CUnistdReqSysconf_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CUnistdReqSysconf_Context;

static CUnistdReqSysconf_Context CUnistdReqSysconf_Instance;

static const char *const CUnistdReqSysconf_PreDesc_Name[] = {
  "ClkTck",
  "OpenMax",
  "GetpwRSizeMax",
  "PageSize",
  "SymloopMax",
  "NprocessorsConf",
  "NprocessorsOnln",
  "Posix26Version",
  "InvalidMin",
  "InvalidMinusOne",
  "InvalidArgMax",
  "InvalidGap",
  "InvalidAboveLast",
  "InvalidMax",
  "NA"
};

static const char *const *const CUnistdReqSysconf_PreDesc[] = {
  CUnistdReqSysconf_PreDesc_Name,
  NULL
};

typedef enum {
  CUnistdReqSysconf_Pre_Name_Invalid_Min,
  CUnistdReqSysconf_Pre_Name_Invalid_MinusOne,
  CUnistdReqSysconf_Pre_Name_Invalid_ArgMax,
  CUnistdReqSysconf_Pre_Name_Invalid_Gap,
  CUnistdReqSysconf_Pre_Name_Invalid_AboveLast,
  CUnistdReqSysconf_Pre_Name_Invalid_Max
} CUnistdReqSysconf_Pre_Name_Invalid_Rep;

static const uint8_t CUnistdReqSysconf_PreRepOffset_Name[] =
  { 0, 1, 2, 3, 4, 5, 6, 7, 8, 14, 15 };

static const uint8_t *const CUnistdReqSysconf_PreRepOffset[] = {
  CUnistdReqSysconf_PreRepOffset_Name
};

static size_t CUnistdReqSysconf_GetRepresentativeCountOf(
  const CUnistdReqSysconf_Context *ctx,
  size_t                           index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CUnistdReqSysconf_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CUnistdReqSysconf_GetRepresentative(
  const CUnistdReqSysconf_Context *ctx,
  size_t                           index
)
{
  size_t count;

  count = CUnistdReqSysconf_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CUnistdReqSysconf_GetRepresentativeCount(
  const CUnistdReqSysconf_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 1; ++i ) {
    size_t count_of_condition;

    count_of_condition = CUnistdReqSysconf_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CUnistdReqSysconf_Pre_Name_Invalid_Rep
CUnistdReqSysconf_Pre_Name_Invalid_GetRepresentative(
  const CUnistdReqSysconf_Context *ctx
)
{
  return (
    CUnistdReqSysconf_Pre_Name_Invalid_Rep
  ) CUnistdReqSysconf_GetRepresentative( ctx, 0 );
}

static const uint8_t CUnistdReqSysconf_PreRepBase[] = { 0 };

static const uint8_t CUnistdReqSysconf_PreRepStates[] = { 9 };

static void CUnistdReqSysconf_ResetRepresentatives(
  CUnistdReqSysconf_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 15; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CUnistdReqSysconf_MarkRepresentatives(
  CUnistdReqSysconf_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 1; ++i ) {
    size_t rep;

    rep = CUnistdReqSysconf_PreRepBase[ i ] +
          CUnistdReqSysconf_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CUnistdReqSysconf_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CUnistdReqSysconf_CheckRepresentatives(
  const CUnistdReqSysconf_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 1; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CUnistdReqSysconf_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CUnistdReqSysconf_PreRepBase[ i ] ];

    for ( state = 0; state < CUnistdReqSysconf_PreRepStates[ i ]; ++state ) {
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
            CUnistdReqSysconf_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

#if defined( RTEMS_SMP )
#define CONFIGURED_PROCESSORS 5
#else
#define CONFIGURED_PROCESSORS 1
#endif

static void CUnistdReqSysconf_Pre_Name_Prepare(
  CUnistdReqSysconf_Context *ctx,
  CUnistdReqSysconf_Pre_Name state
)
{
  switch ( state ) {
    case CUnistdReqSysconf_Pre_Name_ClkTck: {
      /*
       * While the `name` parameter is equal to _SC_CLK_TCK.
       */
      ctx->name = _SC_CLK_TCK;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_OpenMax: {
      /*
       * While the `name` parameter is equal to _SC_OPEN_MAX.
       */
      ctx->name = _SC_OPEN_MAX;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_GetpwRSizeMax: {
      /*
       * While the `name` parameter is equal to _SC_GETPW_R_SIZE_MAX.
       */
      ctx->name = _SC_GETPW_R_SIZE_MAX;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_PageSize: {
      /*
       * While the `name` parameter is equal to _SC_PAGESIZE.
       */
      ctx->name = _SC_PAGESIZE;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_SymloopMax: {
      /*
       * While the `name` parameter is equal to _SC_SYMLOOP_MAX.
       */
      ctx->name = _SC_SYMLOOP_MAX;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_NprocessorsConf: {
      /*
       * While the `name` parameter is equal to _SC_NPROCESSORS_CONF.
       */
      ctx->name = _SC_NPROCESSORS_CONF;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_NprocessorsOnln: {
      /*
       * While the `name` parameter is equal to _SC_NPROCESSORS_ONLN.
       */
      ctx->name = _SC_NPROCESSORS_ONLN;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_Posix26Version: {
      /*
       * While the `name` parameter is equal to _SC_POSIX_26_VERSION.
       */
      ctx->name = _SC_POSIX_26_VERSION;
      break;
    }

    case CUnistdReqSysconf_Pre_Name_Invalid: {
      /*
       * While the `name` parameter is not equal to any of _SC_CLK_TCK,
       * _SC_OPEN_MAX, _SC_GETPW_R_SIZE_MAX, _SC_PAGESIZE, _SC_SYMLOOP_MAX,
       * _SC_NPROCESSORS_CONF, _SC_NPROCESSORS_ONLN, or _SC_POSIX_26_VERSION.
       */
      switch ( CUnistdReqSysconf_Pre_Name_Invalid_GetRepresentative( ctx ) ) {
        case CUnistdReqSysconf_Pre_Name_Invalid_Min: {
          ctx->name = INT_MIN;
          break;
        }

        case CUnistdReqSysconf_Pre_Name_Invalid_MinusOne: {
          ctx->name = -1;
          break;
        }

        case CUnistdReqSysconf_Pre_Name_Invalid_ArgMax: {
          ctx->name = _SC_ARG_MAX;
          break;
        }

        case CUnistdReqSysconf_Pre_Name_Invalid_Gap: {
          ctx->name = _SC_NGROUPS_MAX;
          break;
        }

        case CUnistdReqSysconf_Pre_Name_Invalid_AboveLast: {
          ctx->name = _SC_POSIX_26_VERSION + 1;
          break;
        }

        case CUnistdReqSysconf_Pre_Name_Invalid_Max: {
          ctx->name = INT_MAX;
          break;
        }
      }
      break;
    }

    case CUnistdReqSysconf_Pre_Name_NA:
      break;
  }
}

static void CUnistdReqSysconf_Post_Value_Check(
  CUnistdReqSysconf_Context   *ctx,
  CUnistdReqSysconf_Post_Value state
)
{
  switch ( state ) {
    case CUnistdReqSysconf_Post_Value_ClockTicks: {
      /*
       * The return value of sysconf() shall be equal to the number of clock
       * ticks per second.
       */
      T_eq_long( ctx->value, 1000000 / TEST_MICROSECONDS_PER_TICK );
      break;
    }

    case CUnistdReqSysconf_Post_Value_FileDescriptors: {
      /*
       * The return value of sysconf() shall be equal to the value of
       * CONFIGURE_MAXIMUM_FILE_DESCRIPTORS.
       */
      T_eq_long( ctx->value, 0 );
      break;
    }

    case CUnistdReqSysconf_Post_Value_GetpwRSize: {
      /*
       * The return value of sysconf() shall be equal to 1024\.
       */
      T_eq_long( ctx->value, 1024 );
      break;
    }

    case CUnistdReqSysconf_Post_Value_PageSize: {
      /*
       * The return value of sysconf() shall be equal to 4096\.
       */
      T_eq_long( ctx->value, 4096 );
      break;
    }

    case CUnistdReqSysconf_Post_Value_SymloopMax: {
      /*
       * The return value of sysconf() shall be equal to 32\.
       */
      T_eq_long( ctx->value, 32 );
      break;
    }

    case CUnistdReqSysconf_Post_Value_ConfiguredProcessors: {
      /*
       * The return value of sysconf() shall be equal to the maximum number of
       * processors of the application configuration.
       */
      T_eq_long( ctx->value, CONFIGURED_PROCESSORS );
      break;
    }

    case CUnistdReqSysconf_Post_Value_OnlineProcessors: {
      /*
       * The return value of sysconf() shall be equal to the number of
       * processors which the system uses.
       */
      T_eq_long( ctx->value, (long) rtems_scheduler_get_processor_maximum() );
      break;
    }

    case CUnistdReqSysconf_Post_Value_Posix26Version: {
      /*
       * The return value of sysconf() shall be equal to the value of
       * _POSIX_26_VERSION.
       */
      T_eq_long( ctx->value, _POSIX_26_VERSION );
      break;
    }

    case CUnistdReqSysconf_Post_Value_MinusOne: {
      /*
       * The return value of sysconf() shall be equal to minus one.
       */
      T_eq_long( ctx->value, -1 );
      break;
    }

    case CUnistdReqSysconf_Post_Value_NA:
      break;
  }
}

static void CUnistdReqSysconf_Post_Errno_Check(
  CUnistdReqSysconf_Context   *ctx,
  CUnistdReqSysconf_Post_Errno state
)
{
  switch ( state ) {
    case CUnistdReqSysconf_Post_Errno_Nop: {
      /*
       * The value of errno shall not be modified.
       */
      T_eq_int( ctx->errno_value, -1 );
      break;
    }

    case CUnistdReqSysconf_Post_Errno_EINVAL: {
      /*
       * The value of errno shall be equal to EINVAL.
       */
      T_eq_int( ctx->errno_value, EINVAL );
      break;
    }

    case CUnistdReqSysconf_Post_Errno_NA:
      break;
  }
}

static void CUnistdReqSysconf_Action( CUnistdReqSysconf_Context *ctx )
{
  errno = -1;
  ctx->value = sysconf( ctx->name );
  ctx->errno_value = errno;
}

/* clang-format off */

static const CUnistdReqSysconf_Entry
CUnistdReqSysconf_Entries[] = {
  { 0, 0, CUnistdReqSysconf_Post_Value_ClockTicks,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_FileDescriptors,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_GetpwRSize,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_PageSize,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_SymloopMax,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_ConfiguredProcessors,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_OnlineProcessors,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_Posix26Version,
    CUnistdReqSysconf_Post_Errno_Nop },
  { 0, 0, CUnistdReqSysconf_Post_Value_MinusOne,
    CUnistdReqSysconf_Post_Errno_EINVAL }
};

static const uint8_t
CUnistdReqSysconf_Map[] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8
};

/* clang-format on */

static size_t CUnistdReqSysconf_Scope( void *arg, char *buf, size_t n )
{
  CUnistdReqSysconf_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 1 ];
    size_t i;

    for ( i = 0; i < 1; ++i ) {
      pcd[ i ] = CUnistdReqSysconf_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CUnistdReqSysconf_GetRepresentative( ctx, i );
    }

    return T_get_scope( CUnistdReqSysconf_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CUnistdReqSysconf_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = NULL,
  .scope = CUnistdReqSysconf_Scope,
  .initial_context = &CUnistdReqSysconf_Instance
};

static inline CUnistdReqSysconf_Entry CUnistdReqSysconf_PopEntry(
  CUnistdReqSysconf_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CUnistdReqSysconf_Entries[ CUnistdReqSysconf_Map[ index ] ];
}

static void CUnistdReqSysconf_TestVariant( CUnistdReqSysconf_Context *ctx )
{
  CUnistdReqSysconf_Pre_Name_Prepare( ctx, ctx->Map.pcs[ 0 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CUnistdReqSysconf_Action( ctx );
  CUnistdReqSysconf_Post_Value_Check( ctx, ctx->Map.entry.Post_Value );
  CUnistdReqSysconf_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
}

/**
 * @fn void T_case_body_CUnistdReqSysconf( void )
 */
T_TEST_CASE_FIXTURE( CUnistdReqSysconf, &CUnistdReqSysconf_Fixture )
{
  CUnistdReqSysconf_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CUnistdReqSysconf_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CUnistdReqSysconf_Pre_Name_ClkTck;
    ctx->Map.pcs[ 0 ] < CUnistdReqSysconf_Pre_Name_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = CUnistdReqSysconf_PopEntry( ctx );

    for (
      ctx->Map.rep = 0;
      ctx->Map.rep < CUnistdReqSysconf_GetRepresentativeCount( ctx );
      ++ctx->Map.rep
    ) {
      ctx->Map.skip_rep = false;
      CUnistdReqSysconf_TestVariant( ctx );

      CUnistdReqSysconf_MarkRepresentatives( ctx );
    }
  }

  CUnistdReqSysconf_CheckRepresentatives( ctx );
}

/** @} */
