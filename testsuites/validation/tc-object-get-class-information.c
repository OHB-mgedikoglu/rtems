/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsObjectReqGetClassInformation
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
#include <string.h>
#include <rtems/extensionimpl.h>
#include <rtems/rtems/timerdata.h>
#include <rtems/score/objectimpl.h>
#include <rtems/score/userextimpl.h>

#include "tx-objects.h"

#include <rtems/test.h>

/**
 * @defgroup RtemsObjectReqGetClassInformation \
 *   spec:/rtems/object/req/get-class-information
 *
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement of rtems_object_get_class_information().
 *
 * @{
 */

typedef enum {
  RtemsObjectReqGetClassInformation_Pre_Api_Internal,
  RtemsObjectReqGetClassInformation_Pre_Api_Classic,
  RtemsObjectReqGetClassInformation_Pre_Api_Posix,
  RtemsObjectReqGetClassInformation_Pre_Api_Invalid,
  RtemsObjectReqGetClassInformation_Pre_Api_NA
} RtemsObjectReqGetClassInformation_Pre_Api;

typedef enum {
  RtemsObjectReqGetClassInformation_Pre_Class_Configured,
  RtemsObjectReqGetClassInformation_Pre_Class_NoInformation,
  RtemsObjectReqGetClassInformation_Pre_Class_ZeroMaximum,
  RtemsObjectReqGetClassInformation_Pre_Class_Invalid,
  RtemsObjectReqGetClassInformation_Pre_Class_NA
} RtemsObjectReqGetClassInformation_Pre_Class;

typedef enum {
  RtemsObjectReqGetClassInformation_Pre_Info_Valid,
  RtemsObjectReqGetClassInformation_Pre_Info_Null,
  RtemsObjectReqGetClassInformation_Pre_Info_NA
} RtemsObjectReqGetClassInformation_Pre_Info;

typedef enum {
  RtemsObjectReqGetClassInformation_Pre_Unlimited_Yes,
  RtemsObjectReqGetClassInformation_Pre_Unlimited_No,
  RtemsObjectReqGetClassInformation_Pre_Unlimited_NA
} RtemsObjectReqGetClassInformation_Pre_Unlimited;

typedef enum {
  RtemsObjectReqGetClassInformation_Pre_Released_Yes,
  RtemsObjectReqGetClassInformation_Pre_Released_No,
  RtemsObjectReqGetClassInformation_Pre_Released_NA
} RtemsObjectReqGetClassInformation_Pre_Released;

typedef enum {
  RtemsObjectReqGetClassInformation_Post_Status_Ok,
  RtemsObjectReqGetClassInformation_Post_Status_InvAddr,
  RtemsObjectReqGetClassInformation_Post_Status_InvNum,
  RtemsObjectReqGetClassInformation_Post_Status_NA
} RtemsObjectReqGetClassInformation_Post_Status;

typedef enum {
  RtemsObjectReqGetClassInformation_Post_Ids_Set,
  RtemsObjectReqGetClassInformation_Post_Ids_Nop,
  RtemsObjectReqGetClassInformation_Post_Ids_NA
} RtemsObjectReqGetClassInformation_Post_Ids;

typedef enum {
  RtemsObjectReqGetClassInformation_Post_Maximum_Set,
  RtemsObjectReqGetClassInformation_Post_Maximum_Nop,
  RtemsObjectReqGetClassInformation_Post_Maximum_NA
} RtemsObjectReqGetClassInformation_Post_Maximum;

typedef enum {
  RtemsObjectReqGetClassInformation_Post_AutoExtend_True,
  RtemsObjectReqGetClassInformation_Post_AutoExtend_False,
  RtemsObjectReqGetClassInformation_Post_AutoExtend_Nop,
  RtemsObjectReqGetClassInformation_Post_AutoExtend_NA
} RtemsObjectReqGetClassInformation_Post_AutoExtend;

typedef enum {
  RtemsObjectReqGetClassInformation_Post_Unallocated_Set,
  RtemsObjectReqGetClassInformation_Post_Unallocated_Nop,
  RtemsObjectReqGetClassInformation_Post_Unallocated_NA
} RtemsObjectReqGetClassInformation_Post_Unallocated;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Api_NA : 1;
  uint16_t Pre_Class_NA : 1;
  uint16_t Pre_Info_NA : 1;
  uint16_t Pre_Unlimited_NA : 1;
  uint16_t Pre_Released_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_Ids : 2;
  uint16_t Post_Maximum : 2;
  uint16_t Post_AutoExtend : 2;
  uint16_t Post_Unallocated : 2;
} RtemsObjectReqGetClassInformation_Entry;

#define TIMER_COUNT 1024

typedef enum {
  CLASS_CONFIGURED,
  CLASS_NO_INFORMATION,
  CLASS_ZERO_MAXIMUM,
  CLASS_INVALID
} ClassState;

/**
 * @brief Test context for spec:/rtems/object/req/get-class-information test
 *   case.
 */
typedef struct {
  /**
   * @brief This member specifies the `the_api` parameter value.
   */
  int api;

  /**
   * @brief This member specifies the `the_class` parameter value.
   */
  int class;

  /**
   * @brief This member specifies the `info` parameter value.
   */
  rtems_object_api_class_information *info;

  /**
   * @brief This member provides the object referenced by the `info` parameter.
   */
  rtems_object_api_class_information info_obj;

  /**
   * @brief This member specifies the state of the object class.
   */
  ClassState class_state;

  /**
   * @brief This member is true, if the object class is in unlimited mode.
   */
  bool unlimited;

  /**
   * @brief This member is true, if the object class has a released allocation
   *   block.
   */
  bool released;

  /**
   * @brief This member contains the timers which the test created.
   */
  rtems_id timers[ TIMER_COUNT ];

  /**
   * @brief This member contains the count of timers which the test created.
   */
  size_t timer_count;

  /**
   * @brief This member references the object information with no object which
   *   the test installed, otherwise it is NULL.
   */
  Objects_Information *zero_information;

  /**
   * @brief This member references the user extension set which the test
   *   created and closed.
   */
  Extension_Control *extension;

  /**
   * @brief This member contains the maximum object index of the class before
   *   the action.
   */
  uint32_t maximum;

  /**
   * @brief This member contains the count of inactive objects of the class
   *   before the action.
   */
  uint32_t inactive;

  /**
   * @brief This member contains the return status of the action.
   */
  rtems_status_code status;

  struct {
    /**
     * @brief This member defines the pre-condition indices for the next
     *   action.
     */
    size_t pci[ 5 ];

    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 5 ];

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
    bool rep_ran[ 21 ];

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
    RtemsObjectReqGetClassInformation_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} RtemsObjectReqGetClassInformation_Context;

static RtemsObjectReqGetClassInformation_Context
  RtemsObjectReqGetClassInformation_Instance;

static const char *const RtemsObjectReqGetClassInformation_PreDesc_Api[] =
  { "Internal", "Classic", "Posix", "InvalidZero", "InvalidLarge", "NA" };

static const char *const RtemsObjectReqGetClassInformation_PreDesc_Class[] = {
  "Configured",
  "NoInformation",
  "ZeroMaximum",
  "InvalidZero",
  "InvalidLarge",
  "NA"
};

static const char *const RtemsObjectReqGetClassInformation_PreDesc_Info[] =
  { "Valid", "Null", "NA" };

static const char *const
  RtemsObjectReqGetClassInformation_PreDesc_Unlimited[] =
    { "Yes", "No", "NA" };

static const char *const RtemsObjectReqGetClassInformation_PreDesc_Released[] =
  { "Yes", "No", "NA" };

static const char *const *const RtemsObjectReqGetClassInformation_PreDesc[] = {
  RtemsObjectReqGetClassInformation_PreDesc_Api,
  RtemsObjectReqGetClassInformation_PreDesc_Class,
  RtemsObjectReqGetClassInformation_PreDesc_Info,
  RtemsObjectReqGetClassInformation_PreDesc_Unlimited,
  RtemsObjectReqGetClassInformation_PreDesc_Released,
  NULL
};

typedef enum {
  RtemsObjectReqGetClassInformation_Pre_Api_Invalid_Zero,
  RtemsObjectReqGetClassInformation_Pre_Api_Invalid_Large
} RtemsObjectReqGetClassInformation_Pre_Api_Invalid_Rep;

typedef enum {
  RtemsObjectReqGetClassInformation_Pre_Class_Invalid_Zero,
  RtemsObjectReqGetClassInformation_Pre_Class_Invalid_Large
} RtemsObjectReqGetClassInformation_Pre_Class_Invalid_Rep;

static const uint8_t RtemsObjectReqGetClassInformation_PreRepOffset_Api[] =
  { 0, 1, 2, 3, 5, 6 };

static const uint8_t RtemsObjectReqGetClassInformation_PreRepOffset_Class[] =
  { 0, 1, 2, 3, 5, 6 };

static const uint8_t RtemsObjectReqGetClassInformation_PreRepOffset_Info[] =
  { 0, 1, 2, 3 };

static const uint8_t
  RtemsObjectReqGetClassInformation_PreRepOffset_Unlimited[] = { 0, 1, 2, 3 };

static const uint8_t
  RtemsObjectReqGetClassInformation_PreRepOffset_Released[] = { 0, 1, 2, 3 };

static const uint8_t *const RtemsObjectReqGetClassInformation_PreRepOffset[] =
  { RtemsObjectReqGetClassInformation_PreRepOffset_Api,
    RtemsObjectReqGetClassInformation_PreRepOffset_Class,
    RtemsObjectReqGetClassInformation_PreRepOffset_Info,
    RtemsObjectReqGetClassInformation_PreRepOffset_Unlimited,
    RtemsObjectReqGetClassInformation_PreRepOffset_Released };

static size_t RtemsObjectReqGetClassInformation_GetRepresentativeCountOf(
  const RtemsObjectReqGetClassInformation_Context *ctx,
  size_t                                           index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = RtemsObjectReqGetClassInformation_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t RtemsObjectReqGetClassInformation_GetRepresentative(
  const RtemsObjectReqGetClassInformation_Context *ctx,
  size_t                                           index
)
{
  size_t count;

  count = RtemsObjectReqGetClassInformation_GetRepresentativeCountOf(
    ctx,
    index
  );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t RtemsObjectReqGetClassInformation_GetRepresentativeCount(
  const RtemsObjectReqGetClassInformation_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 5; ++i ) {
    size_t count_of_condition;

    count_of_condition =
      RtemsObjectReqGetClassInformation_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static RtemsObjectReqGetClassInformation_Pre_Api_Invalid_Rep
RtemsObjectReqGetClassInformation_Pre_Api_Invalid_GetRepresentative(
  const RtemsObjectReqGetClassInformation_Context *ctx
)
{
  return (
    RtemsObjectReqGetClassInformation_Pre_Api_Invalid_Rep
  ) RtemsObjectReqGetClassInformation_GetRepresentative( ctx, 0 );
}

static RtemsObjectReqGetClassInformation_Pre_Class_Invalid_Rep
RtemsObjectReqGetClassInformation_Pre_Class_Invalid_GetRepresentative(
  const RtemsObjectReqGetClassInformation_Context *ctx
)
{
  return (
    RtemsObjectReqGetClassInformation_Pre_Class_Invalid_Rep
  ) RtemsObjectReqGetClassInformation_GetRepresentative( ctx, 1 );
}

static const uint8_t RtemsObjectReqGetClassInformation_PreRepBase[] =
  { 0, 6, 12, 15, 18 };

static const uint8_t RtemsObjectReqGetClassInformation_PreRepStates[] =
  { 4, 4, 2, 2, 2 };

static void RtemsObjectReqGetClassInformation_ResetRepresentatives(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 21; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void RtemsObjectReqGetClassInformation_MarkRepresentatives(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 5; ++i ) {
    size_t rep;

    rep = RtemsObjectReqGetClassInformation_PreRepBase[ i ] +
          RtemsObjectReqGetClassInformation_PreRepOffset[ i ]
                                                        [ ctx->Map.pcs[ i ] ] +
          RtemsObjectReqGetClassInformation_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void RtemsObjectReqGetClassInformation_CheckRepresentatives(
  const RtemsObjectReqGetClassInformation_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 5; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = RtemsObjectReqGetClassInformation_PreRepOffset[ i ];
    ran = &ctx->Map
             .rep_ran[ RtemsObjectReqGetClassInformation_PreRepBase[ i ] ];

    for (
      state = 0; state < RtemsObjectReqGetClassInformation_PreRepStates[ i ];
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
            RtemsObjectReqGetClassInformation_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef RtemsObjectReqGetClassInformation_Context Context;

static void CreateTimer( Context *ctx )
{
  rtems_status_code sc;

  T_assert_lt_sz( ctx->timer_count, TIMER_COUNT );
  sc = rtems_timer_create(
    rtems_build_name( 'T', 'E', 'S', 'T' ),
    &ctx->timers[ ctx->timer_count ]
  );
  T_assert_rsc_success( sc );
  ++ctx->timer_count;
}

static void DeleteTimer( Context *ctx, size_t i )
{
  rtems_status_code sc;

  sc = rtems_timer_delete( ctx->timers[ i ] );
  T_rsc_success( sc );
  ctx->timers[ i ] = 0;
}

static void DeleteTimers( Context *ctx )
{
  size_t i;

  for ( i = ctx->timer_count; i > 0; --i ) {
    if ( ctx->timers[ i - 1 ] != 0 ) {
      DeleteTimer( ctx, i - 1 );
    }
  }

  ctx->timer_count = 0;
}

static const rtems_extensions_table extensions;

/*
 * The table entries of the ports and of the shared memory objects are empty,
 * since the application uses neither of them.  The test installs an object
 * information with no object in one of these entries to construct a
 * registered object class with no object.
 */
OBJECTS_INFORMATION_DEFINE_ZERO(
  TestZeroClassic,
  OBJECTS_CLASSIC_API,
  OBJECTS_RTEMS_PORTS,
  OBJECTS_NO_STRING_NAME
);

OBJECTS_INFORMATION_DEFINE_ZERO(
  TestZeroPosix,
  OBJECTS_POSIX_API,
  OBJECTS_POSIX_SHMS,
  OBJECTS_NO_STRING_NAME
);

static int GetEmptyClass( int api )
{
  if ( api == OBJECTS_POSIX_API ) {
    return OBJECTS_POSIX_SHMS;
  }

  return OBJECTS_RTEMS_PORTS;
}

static int GetLastClass( int api )
{
  switch ( api ) {
    case OBJECTS_INTERNAL_API:
      return OBJECTS_INTERNAL_CLASSES_LAST;
    case OBJECTS_POSIX_API:
      return OBJECTS_POSIX_CLASSES_LAST;
    default:
      return OBJECTS_RTEMS_CLASSES_LAST;
  }
}

static bool InstallZeroMaximumClass( Context *ctx )
{
  Objects_Information **entry;
  Objects_Information  *info;

  ctx->class = GetEmptyClass( ctx->api );

  /* Only the Classic and the POSIX API have a table entry for the class */
  if ( ctx->api != OBJECTS_CLASSIC_API && ctx->api != OBJECTS_POSIX_API ) {
    return true;
  }

  entry = &_Objects_Information_table[ ctx->api ][ ctx->class ];

  if ( *entry != NULL ) {
    return false;
  }

  if ( ctx->api == OBJECTS_POSIX_API ) {
    info = &TestZeroPosix_Information;
  } else {
    info = &TestZeroClassic_Information;
  }

  *entry = info;
  ctx->zero_information = info;
  return true;
}

static void RemoveZeroMaximumClass( Context *ctx )
{
  if ( ctx->zero_information != NULL ) {
    _Objects_Information_table[ ctx->api ][ ctx->class ] = NULL;
    ctx->zero_information = NULL;
  }
}

static void CreateClosedExtension( Context *ctx )
{
  rtems_status_code sc;
  rtems_id          id;

  sc = rtems_extension_create(
    rtems_build_name( 'T', 'E', 'S', 'T' ),
    &extensions,
    &id
  );
  T_assert_rsc_success( sc );

  /*
   * A closed object which the system did not free yet is no inactive
   * object.  A deleted task stays in this state until the system frees it.
   */
  _Objects_Allocator_lock();
  ctx->extension = _Extension_Get( id );

  if ( ctx->extension != NULL ) {
    _Objects_Close( &_Extension_Information, &ctx->extension->Object );
  }

  _Objects_Allocator_unlock();
  T_assert_not_null( ctx->extension );
}

static void FreeExtension( Context *ctx )
{
  if ( ctx->extension != NULL ) {
    _Objects_Allocator_lock();
    _User_extensions_Remove_set( &ctx->extension->Extension );
    _Extension_Free( ctx->extension );
    _Objects_Allocator_unlock();
    ctx->extension = NULL;
  }
}

static void ArrangeTimers( Context *ctx )
{
  const Objects_Information *info;
  size_t                     n;
  size_t                     first;
  size_t                     i;

  info = &_Timer_Information;
  n = info->objects_per_block;

  /* Create timers until no inactive timer and no released block exists */
  while (
    TxObjectsCountInactive( info ) > 0 || TxObjectsHasReleasedBlock( info )
  ) {
    CreateTimer( ctx );
  }

  if ( !ctx->released ) {
    return;
  }

  /*
   * Create two blocks of timers and delete more than half of the timers of
   * the second block.  The delete of the last timer of the first block then
   * exceeds the threshold of 1.5 blocks of inactive objects and releases
   * the first block.
   */
  first = ctx->timer_count;

  for ( i = 0; i < 2 * n; ++i ) {
    CreateTimer( ctx );
  }

  for ( i = 0; i < n / 2 + 1; ++i ) {
    DeleteTimer( ctx, first + n + i );
  }

  for ( i = 0; i < n; ++i ) {
    DeleteTimer( ctx, first + i );
  }

  T_assert_true( TxObjectsHasReleasedBlock( info ) );
}

static void RtemsObjectReqGetClassInformation_Pre_Api_Prepare(
  RtemsObjectReqGetClassInformation_Context *ctx,
  RtemsObjectReqGetClassInformation_Pre_Api  state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Pre_Api_Internal: {
      /*
       * While the `the_api` parameter is the internal object API.
       */
      ctx->api = OBJECTS_INTERNAL_API;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Api_Classic: {
      /*
       * While the `the_api` parameter is the Classic API.
       */
      ctx->api = OBJECTS_CLASSIC_API;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Api_Posix: {
      /*
       * While the `the_api` parameter is the POSIX API.
       */
      ctx->api = OBJECTS_POSIX_API;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Api_Invalid: {
      /*
       * While the `the_api` parameter is not a valid object API.
       */
      switch (
        RtemsObjectReqGetClassInformation_Pre_Api_Invalid_GetRepresentative(
          ctx
        )
      ) {
        case RtemsObjectReqGetClassInformation_Pre_Api_Invalid_Zero: {
          ctx->api = 0;
          break;
        }

        case RtemsObjectReqGetClassInformation_Pre_Api_Invalid_Large: {
          ctx->api = OBJECTS_APIS_LAST + 1;
          break;
        }
      }
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Api_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Pre_Class_Prepare(
  RtemsObjectReqGetClassInformation_Context  *ctx,
  RtemsObjectReqGetClassInformation_Pre_Class state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Pre_Class_Configured: {
      /*
       * While the `the_class` parameter is an object class of the object API
       * with at least one configured object.
       */
      ctx->class_state = CLASS_CONFIGURED;

      if ( ctx->api == OBJECTS_INTERNAL_API ) {
        ctx->class = OBJECTS_INTERNAL_THREADS;
      } else if ( ctx->api == OBJECTS_CLASSIC_API ) {
        ctx->class = OBJECTS_RTEMS_EXTENSIONS;
      } else {
        /* The pre-qualified feature set has no POSIX object class */
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Class_NoInformation: {
      /*
       * While the `the_class` parameter is an object class of the object API
       * which no linked manager registers.
       */
      ctx->class_state = CLASS_NO_INFORMATION;
      ctx->class = GetEmptyClass( ctx->api );
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Class_ZeroMaximum: {
      /*
       * While the `the_class` parameter is an object class of the object API
       * which a linked manager registers with no configured object.
       */
      ctx->class_state = CLASS_ZERO_MAXIMUM;

      if ( !InstallZeroMaximumClass( ctx ) ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Class_Invalid: {
      /*
       * While the `the_class` parameter is not an object class of the object
       * API.
       */
      switch (
        RtemsObjectReqGetClassInformation_Pre_Class_Invalid_GetRepresentative(
          ctx
        )
      ) {
        case RtemsObjectReqGetClassInformation_Pre_Class_Invalid_Zero: {
          ctx->class_state = CLASS_INVALID;
          ctx->class = 0;
          break;
        }

        case RtemsObjectReqGetClassInformation_Pre_Class_Invalid_Large: {
          ctx->class_state = CLASS_INVALID;
          ctx->class = GetLastClass( ctx->api ) + 1;
          break;
        }
      }
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Class_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Pre_Info_Prepare(
  RtemsObjectReqGetClassInformation_Context *ctx,
  RtemsObjectReqGetClassInformation_Pre_Info state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Pre_Info_Valid: {
      /*
       * While the `info` parameter references an object of type
       * rtems_object_api_class_information.
       */
      ctx->info = &ctx->info_obj;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Info_Null: {
      /*
       * While the `info` parameter is equal to NULL.
       */
      ctx->info = NULL;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Info_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Pre_Unlimited_Prepare(
  RtemsObjectReqGetClassInformation_Context      *ctx,
  RtemsObjectReqGetClassInformation_Pre_Unlimited state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Pre_Unlimited_Yes: {
      /*
       * While the object class is in unlimited mode.
       */
      ctx->unlimited = true;
      ctx->class = OBJECTS_RTEMS_TIMERS;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Unlimited_No: {
      /*
       * While the object class is not in unlimited mode.
       */
      ctx->unlimited = false;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Unlimited_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Pre_Released_Prepare(
  RtemsObjectReqGetClassInformation_Context     *ctx,
  RtemsObjectReqGetClassInformation_Pre_Released state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Pre_Released_Yes: {
      /*
       * While the object class has an allocation block which the system
       * released.
       */
      ctx->released = true;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Released_No: {
      /*
       * While the object class has no allocation block which the system
       * released.
       */
      ctx->released = false;
      break;
    }

    case RtemsObjectReqGetClassInformation_Pre_Released_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Post_Status_Check(
  RtemsObjectReqGetClassInformation_Context    *ctx,
  RtemsObjectReqGetClassInformation_Post_Status state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Post_Status_Ok: {
      /*
       * The return status of rtems_object_get_class_information() shall be
       * RTEMS_SUCCESSFUL.
       */
      T_rsc_success( ctx->status );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Status_InvAddr: {
      /*
       * The return status of rtems_object_get_class_information() shall be
       * RTEMS_INVALID_ADDRESS.
       */
      T_rsc( ctx->status, RTEMS_INVALID_ADDRESS );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Status_InvNum: {
      /*
       * The return status of rtems_object_get_class_information() shall be
       * RTEMS_INVALID_NUMBER.
       */
      T_rsc( ctx->status, RTEMS_INVALID_NUMBER );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Status_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Post_Ids_Check(
  RtemsObjectReqGetClassInformation_Context *ctx,
  RtemsObjectReqGetClassInformation_Post_Ids state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Post_Ids_Set: {
      /*
       * The minimum_id and maximum_id members of the object referenced by the
       * `info` parameter shall be set to the minimum and the maximum object
       * identifier of the object class.
       */
      T_eq_u32(
        ctx->info_obj.minimum_id,
        rtems_build_id( ctx->api, ctx->class, 1, 1 )
      );
      T_eq_u32(
        ctx->info_obj.maximum_id,
        rtems_build_id( ctx->api, ctx->class, 1, ctx->maximum )
      );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Ids_Nop: {
      /*
       * The minimum_id and maximum_id members of the object referenced by the
       * `info` parameter shall be unchanged.
       */
      T_eq_u32( ctx->info_obj.minimum_id, 0xffffffff );
      T_eq_u32( ctx->info_obj.maximum_id, 0xffffffff );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Ids_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Post_Maximum_Check(
  RtemsObjectReqGetClassInformation_Context     *ctx,
  RtemsObjectReqGetClassInformation_Post_Maximum state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Post_Maximum_Set: {
      /*
       * The maximum member of the object referenced by the `info` parameter
       * shall be set to the maximum object index of the object class.
       */
      T_eq_u32( ctx->info_obj.maximum, ctx->maximum );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Maximum_Nop: {
      /*
       * The maximum member of the object referenced by the `info` parameter
       * shall be unchanged.
       */
      T_eq_u32( ctx->info_obj.maximum, 0xffffffff );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Maximum_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Post_AutoExtend_Check(
  RtemsObjectReqGetClassInformation_Context        *ctx,
  RtemsObjectReqGetClassInformation_Post_AutoExtend state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Post_AutoExtend_True: {
      /*
       * The auto_extend member of the object referenced by the `info`
       * parameter shall be set to true.
       */
      T_true( ctx->info_obj.auto_extend );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_AutoExtend_False: {
      /*
       * The auto_extend member of the object referenced by the `info`
       * parameter shall be set to false.
       */
      T_false( ctx->info_obj.auto_extend );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_AutoExtend_Nop: {
      /*
       * The auto_extend member of the object referenced by the `info`
       * parameter shall be unchanged.
       */
      T_eq_u8( *(uint8_t *) &ctx->info_obj.auto_extend, 0xff );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_AutoExtend_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Post_Unallocated_Check(
  RtemsObjectReqGetClassInformation_Context         *ctx,
  RtemsObjectReqGetClassInformation_Post_Unallocated state
)
{
  switch ( state ) {
    case RtemsObjectReqGetClassInformation_Post_Unallocated_Set: {
      /*
       * The unallocated member of the object referenced by the `info`
       * parameter shall be set to the number of inactive objects of the object
       * class.
       */
      T_eq_u32( ctx->info_obj.unallocated, ctx->inactive );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Unallocated_Nop: {
      /*
       * The unallocated member of the object referenced by the `info`
       * parameter shall be unchanged.
       */
      T_eq_u32( ctx->info_obj.unallocated, 0xffffffff );
      break;
    }

    case RtemsObjectReqGetClassInformation_Post_Unallocated_NA:
      break;
  }
}

static void RtemsObjectReqGetClassInformation_Teardown(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  DeleteTimers( ctx );
  FreeExtension( ctx );
  RemoveZeroMaximumClass( ctx );
}

static void RtemsObjectReqGetClassInformation_Teardown_Wrap( void *arg )
{
  RtemsObjectReqGetClassInformation_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  RtemsObjectReqGetClassInformation_Teardown( ctx );
}

static void RtemsObjectReqGetClassInformation_Prepare(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  ctx->timer_count = 0;
  ctx->zero_information = NULL;
  ctx->extension = NULL;
  ctx->class = OBJECTS_RTEMS_TIMERS;
  ctx->class_state = CLASS_INVALID;
  ctx->unlimited = false;
  ctx->released = false;
}

static void RtemsObjectReqGetClassInformation_Action(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  if ( ctx->class_state == CLASS_CONFIGURED ) {
    if ( ctx->unlimited ) {
      ArrangeTimers( ctx );
    } else if ( ctx->api == OBJECTS_CLASSIC_API ) {
      CreateClosedExtension( ctx );
    }
  }

  if ( ctx->class_state != CLASS_INVALID ) {
    const Objects_Information *info;

    info = NULL;

    if ( ctx->class_state == CLASS_CONFIGURED ) {
      info = _Objects_Get_information( ctx->api, ctx->class );
      T_assert_not_null( info );
    } else if ( ctx->class_state == CLASS_ZERO_MAXIMUM ) {
      info = ctx->zero_information;
    }

    if ( info != NULL ) {
      ctx->maximum = _Objects_Get_maximum_index( info );
      ctx->inactive = TxObjectsCountInactive( info );
    }
  }

  memset( &ctx->info_obj, 0xff, sizeof( ctx->info_obj ) );
  ctx->status = rtems_object_get_class_information(
    ctx->api,
    ctx->class,
    ctx->info
  );
}

static void RtemsObjectReqGetClassInformation_Cleanup(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  DeleteTimers( ctx );
  FreeExtension( ctx );
  RemoveZeroMaximumClass( ctx );
}

/* clang-format off */

static const RtemsObjectReqGetClassInformation_Entry
RtemsObjectReqGetClassInformation_Entries[] = {
  { 0, 0, 0, 0, 1, 1, RtemsObjectReqGetClassInformation_Post_Status_InvAddr,
    RtemsObjectReqGetClassInformation_Post_Ids_Nop,
    RtemsObjectReqGetClassInformation_Post_Maximum_Nop,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_Nop,
    RtemsObjectReqGetClassInformation_Post_Unallocated_Nop },
  { 0, 0, 0, 0, 1, 1, RtemsObjectReqGetClassInformation_Post_Status_InvNum,
    RtemsObjectReqGetClassInformation_Post_Ids_Nop,
    RtemsObjectReqGetClassInformation_Post_Maximum_Nop,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_Nop,
    RtemsObjectReqGetClassInformation_Post_Unallocated_Nop },
  { 1, 0, 0, 0, 1, 1, RtemsObjectReqGetClassInformation_Post_Status_NA,
    RtemsObjectReqGetClassInformation_Post_Ids_NA,
    RtemsObjectReqGetClassInformation_Post_Maximum_NA,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_NA,
    RtemsObjectReqGetClassInformation_Post_Unallocated_NA },
  { 0, 0, 1, 0, 1, 1, RtemsObjectReqGetClassInformation_Post_Status_InvNum,
    RtemsObjectReqGetClassInformation_Post_Ids_Nop,
    RtemsObjectReqGetClassInformation_Post_Maximum_Nop,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_Nop,
    RtemsObjectReqGetClassInformation_Post_Unallocated_Nop },
#if defined(RTEMS_MULTIPROCESSING)
  { 0, 0, 0, 0, 1, 1, RtemsObjectReqGetClassInformation_Post_Status_Ok,
    RtemsObjectReqGetClassInformation_Post_Ids_Set,
    RtemsObjectReqGetClassInformation_Post_Maximum_Set,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_False,
    RtemsObjectReqGetClassInformation_Post_Unallocated_Set },
#else
  { 0, 0, 0, 0, 1, 1, RtemsObjectReqGetClassInformation_Post_Status_InvNum,
    RtemsObjectReqGetClassInformation_Post_Ids_Nop,
    RtemsObjectReqGetClassInformation_Post_Maximum_Nop,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_Nop,
    RtemsObjectReqGetClassInformation_Post_Unallocated_Nop },
#endif
  { 0, 0, 0, 0, 0, 0, RtemsObjectReqGetClassInformation_Post_Status_Ok,
    RtemsObjectReqGetClassInformation_Post_Ids_Set,
    RtemsObjectReqGetClassInformation_Post_Maximum_Set,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_True,
    RtemsObjectReqGetClassInformation_Post_Unallocated_Set },
  { 1, 0, 0, 0, 0, 0, RtemsObjectReqGetClassInformation_Post_Status_NA,
    RtemsObjectReqGetClassInformation_Post_Ids_NA,
    RtemsObjectReqGetClassInformation_Post_Maximum_NA,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_NA,
    RtemsObjectReqGetClassInformation_Post_Unallocated_NA },
  { 0, 0, 0, 0, 0, 0, RtemsObjectReqGetClassInformation_Post_Status_Ok,
    RtemsObjectReqGetClassInformation_Post_Ids_Set,
    RtemsObjectReqGetClassInformation_Post_Maximum_Set,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_False,
    RtemsObjectReqGetClassInformation_Post_Unallocated_Set },
  { 1, 0, 0, 0, 0, 0, RtemsObjectReqGetClassInformation_Post_Status_NA,
    RtemsObjectReqGetClassInformation_Post_Ids_NA,
    RtemsObjectReqGetClassInformation_Post_Maximum_NA,
    RtemsObjectReqGetClassInformation_Post_AutoExtend_NA,
    RtemsObjectReqGetClassInformation_Post_Unallocated_NA }
};

static const uint8_t
RtemsObjectReqGetClassInformation_Map[] = {
  8, 8, 6, 7, 0, 0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1,
  1, 1, 0, 0, 0, 0, 5, 5, 6, 7, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 4, 4, 4, 4,
  0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 5, 5, 6, 7, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0,
  0, 0, 4, 4, 4, 4, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 3, 3, 3, 3, 0, 0, 0, 0,
  3, 3, 3, 3, 0, 0, 0, 0, 3, 3, 3, 3, 0, 0, 0, 0, 3, 3, 3, 3, 0, 0, 0, 0
};

/* clang-format on */

static size_t RtemsObjectReqGetClassInformation_Scope(
  void  *arg,
  char  *buf,
  size_t n
)
{
  RtemsObjectReqGetClassInformation_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 5 ];
    size_t i;

    for ( i = 0; i < 5; ++i ) {
      pcd[ i ] = RtemsObjectReqGetClassInformation_PreRepOffset
                   [ i ][ ctx->Map.pcs[ i ] ] +
                 RtemsObjectReqGetClassInformation_GetRepresentative( ctx, i );
    }

    return T_get_scope(
      RtemsObjectReqGetClassInformation_PreDesc,
      buf,
      n,
      pcd
    );
  }

  return 0;
}

static T_fixture RtemsObjectReqGetClassInformation_Fixture = {
  .setup = NULL,
  .stop = NULL,
  .teardown = RtemsObjectReqGetClassInformation_Teardown_Wrap,
  .scope = RtemsObjectReqGetClassInformation_Scope,
  .initial_context = &RtemsObjectReqGetClassInformation_Instance
};

static const uint8_t RtemsObjectReqGetClassInformation_Weights[] =
  { 32, 8, 4, 2, 1 };

static void RtemsObjectReqGetClassInformation_Skip(
  RtemsObjectReqGetClassInformation_Context *ctx,
  size_t                                     index
)
{
  switch ( index + 1 ) {
    case 1:
      ctx->Map.pci[ 1 ] = RtemsObjectReqGetClassInformation_Pre_Class_NA - 1;
      /* Fall through */
    case 2:
      ctx->Map.pci[ 2 ] = RtemsObjectReqGetClassInformation_Pre_Info_NA - 1;
      /* Fall through */
    case 3:
      ctx->Map.pci[ 3 ] = RtemsObjectReqGetClassInformation_Pre_Unlimited_NA -
                          1;
      /* Fall through */
    case 4:
      ctx->Map.pci[ 4 ] = RtemsObjectReqGetClassInformation_Pre_Released_NA -
                          1;
      break;
  }
}

static inline RtemsObjectReqGetClassInformation_Entry
RtemsObjectReqGetClassInformation_PopEntry(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  size_t index;

  if ( ctx->Map.skip ) {
    size_t i;

    ctx->Map.skip = false;
    index = 0;

    for ( i = 0; i < 5; ++i ) {
      index += RtemsObjectReqGetClassInformation_Weights[ i ] *
               ctx->Map.pci[ i ];
    }
  } else {
    index = ctx->Map.index;
  }

  ctx->Map.index = index + 1;

  return RtemsObjectReqGetClassInformation_Entries
    [ RtemsObjectReqGetClassInformation_Map[ index ] ];
}

static void RtemsObjectReqGetClassInformation_SetPreConditionStates(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];

  if ( ctx->Map.entry.Pre_Class_NA ) {
    ctx->Map.pcs[ 1 ] = RtemsObjectReqGetClassInformation_Pre_Class_NA;
  } else {
    ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];
  }

  ctx->Map.pcs[ 2 ] = ctx->Map.pci[ 2 ];

  if ( ctx->Map.entry.Pre_Unlimited_NA ) {
    ctx->Map.pcs[ 3 ] = RtemsObjectReqGetClassInformation_Pre_Unlimited_NA;
  } else {
    ctx->Map.pcs[ 3 ] = ctx->Map.pci[ 3 ];
  }

  if ( ctx->Map.entry.Pre_Released_NA ) {
    ctx->Map.pcs[ 4 ] = RtemsObjectReqGetClassInformation_Pre_Released_NA;
  } else {
    ctx->Map.pcs[ 4 ] = ctx->Map.pci[ 4 ];
  }
}

static void RtemsObjectReqGetClassInformation_TestVariant(
  RtemsObjectReqGetClassInformation_Context *ctx
)
{
  RtemsObjectReqGetClassInformation_Pre_Api_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  RtemsObjectReqGetClassInformation_Pre_Class_Prepare(
    ctx,
    ctx->Map.pcs[ 1 ]
  );

  if ( ctx->Map.skip ) {
    RtemsObjectReqGetClassInformation_Skip( ctx, 1 );
    return;
  }

  RtemsObjectReqGetClassInformation_Pre_Info_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  RtemsObjectReqGetClassInformation_Pre_Unlimited_Prepare(
    ctx,
    ctx->Map.pcs[ 3 ]
  );
  RtemsObjectReqGetClassInformation_Pre_Released_Prepare(
    ctx,
    ctx->Map.pcs[ 4 ]
  );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  RtemsObjectReqGetClassInformation_Action( ctx );
  RtemsObjectReqGetClassInformation_Post_Status_Check(
    ctx,
    ctx->Map.entry.Post_Status
  );
  RtemsObjectReqGetClassInformation_Post_Ids_Check(
    ctx,
    ctx->Map.entry.Post_Ids
  );
  RtemsObjectReqGetClassInformation_Post_Maximum_Check(
    ctx,
    ctx->Map.entry.Post_Maximum
  );
  RtemsObjectReqGetClassInformation_Post_AutoExtend_Check(
    ctx,
    ctx->Map.entry.Post_AutoExtend
  );
  RtemsObjectReqGetClassInformation_Post_Unallocated_Check(
    ctx,
    ctx->Map.entry.Post_Unallocated
  );
}

/**
 * @fn void T_case_body_RtemsObjectReqGetClassInformation( void )
 */
T_TEST_CASE_FIXTURE(
  RtemsObjectReqGetClassInformation,
  &RtemsObjectReqGetClassInformation_Fixture
)
{
  RtemsObjectReqGetClassInformation_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ctx->Map.skip = false;
  RtemsObjectReqGetClassInformation_ResetRepresentatives( ctx );

  for (
    ctx->Map.pci[ 0 ] = RtemsObjectReqGetClassInformation_Pre_Api_Internal;
    ctx->Map.pci[ 0 ] < RtemsObjectReqGetClassInformation_Pre_Api_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] =
        RtemsObjectReqGetClassInformation_Pre_Class_Configured;
      ctx->Map.pci[ 1 ] < RtemsObjectReqGetClassInformation_Pre_Class_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      for (
        ctx->Map.pci[ 2 ] = RtemsObjectReqGetClassInformation_Pre_Info_Valid;
        ctx->Map.pci[ 2 ] < RtemsObjectReqGetClassInformation_Pre_Info_NA;
        ++ctx->Map.pci[ 2 ]
      ) {
        for (
          ctx->Map.pci[ 3 ] =
            RtemsObjectReqGetClassInformation_Pre_Unlimited_Yes;
          ctx->Map.pci[ 3 ] <
          RtemsObjectReqGetClassInformation_Pre_Unlimited_NA;
          ++ctx->Map.pci[ 3 ]
        ) {
          for (
            ctx->Map.pci[ 4 ] =
              RtemsObjectReqGetClassInformation_Pre_Released_Yes;
            ctx->Map.pci[ 4 ] <
            RtemsObjectReqGetClassInformation_Pre_Released_NA;
            ++ctx->Map.pci[ 4 ]
          ) {
            ctx->Map.entry = RtemsObjectReqGetClassInformation_PopEntry( ctx );

            if ( ctx->Map.entry.Skip ) {
              continue;
            }

            RtemsObjectReqGetClassInformation_SetPreConditionStates( ctx );

            for (
              ctx->Map.rep = 0;
              ctx->Map.rep <
              RtemsObjectReqGetClassInformation_GetRepresentativeCount( ctx );
              ++ctx->Map.rep
            ) {
              ctx->Map.skip_rep = false;
              RtemsObjectReqGetClassInformation_Prepare( ctx );
              RtemsObjectReqGetClassInformation_TestVariant( ctx );
              RtemsObjectReqGetClassInformation_Cleanup( ctx );

              if ( ctx->Map.skip ) {
                break;
              }

              RtemsObjectReqGetClassInformation_MarkRepresentatives( ctx );
            }
          }
        }
      }
    }
  }

  RtemsObjectReqGetClassInformation_CheckRepresentatives( ctx );
}

/** @} */
