/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup ScoreObjectReqAllocate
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
#include <stdlib.h>
#include <rtems/rtems/tasksdata.h>
#include <rtems/rtems/timerdata.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/objectimpl.h>
#include <rtems/score/wkspace.h>

#include "tx-objects.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup ScoreObjectReqAllocate spec:/score/object/req/allocate
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement.
 *
 * @{
 */

typedef enum {
  ScoreObjectReqAllocate_Pre_Unlimited_Yes,
  ScoreObjectReqAllocate_Pre_Unlimited_No,
  ScoreObjectReqAllocate_Pre_Unlimited_NA
} ScoreObjectReqAllocate_Pre_Unlimited;

typedef enum {
  ScoreObjectReqAllocate_Pre_Class_Task,
  ScoreObjectReqAllocate_Pre_Class_Other,
  ScoreObjectReqAllocate_Pre_Class_NA
} ScoreObjectReqAllocate_Pre_Class;

typedef enum {
  ScoreObjectReqAllocate_Pre_Index_Enough,
  ScoreObjectReqAllocate_Pre_Index_Exhausted,
  ScoreObjectReqAllocate_Pre_Index_NA
} ScoreObjectReqAllocate_Pre_Index;

typedef enum {
  ScoreObjectReqAllocate_Pre_Released_Yes,
  ScoreObjectReqAllocate_Pre_Released_No,
  ScoreObjectReqAllocate_Pre_Released_NA
} ScoreObjectReqAllocate_Pre_Released;

typedef enum {
  ScoreObjectReqAllocate_Pre_Inactive_Yes,
  ScoreObjectReqAllocate_Pre_Inactive_No,
  ScoreObjectReqAllocate_Pre_Inactive_NA
} ScoreObjectReqAllocate_Pre_Inactive;

typedef enum {
  ScoreObjectReqAllocate_Pre_Memory_Enough,
  ScoreObjectReqAllocate_Pre_Memory_Exhausted,
  ScoreObjectReqAllocate_Pre_Memory_NA
} ScoreObjectReqAllocate_Pre_Memory;

typedef enum {
  ScoreObjectReqAllocate_Post_Object_Inactive,
  ScoreObjectReqAllocate_Post_Object_New,
  ScoreObjectReqAllocate_Post_Object_None,
  ScoreObjectReqAllocate_Post_Object_NA
} ScoreObjectReqAllocate_Post_Object;

typedef enum {
  ScoreObjectReqAllocate_Post_Maximum_Extended,
  ScoreObjectReqAllocate_Post_Maximum_Nop,
  ScoreObjectReqAllocate_Post_Maximum_NA
} ScoreObjectReqAllocate_Post_Maximum;

typedef enum {
  ScoreObjectReqAllocate_Post_Inactive_MinusOne,
  ScoreObjectReqAllocate_Post_Inactive_BlockMinusOne,
  ScoreObjectReqAllocate_Post_Inactive_Nop,
  ScoreObjectReqAllocate_Post_Inactive_NA
} ScoreObjectReqAllocate_Post_Inactive;

typedef enum {
  ScoreObjectReqAllocate_Post_Memory_Block,
  ScoreObjectReqAllocate_Post_Memory_Nop,
  ScoreObjectReqAllocate_Post_Memory_NA
} ScoreObjectReqAllocate_Post_Memory;

typedef enum {
  ScoreObjectReqAllocate_Post_Heads_Allocated,
  ScoreObjectReqAllocate_Post_Heads_Unchanged,
  ScoreObjectReqAllocate_Post_Heads_NA
} ScoreObjectReqAllocate_Post_Heads;

typedef struct {
  uint32_t Skip : 1;
  uint32_t Pre_Unlimited_NA : 1;
  uint32_t Pre_Class_NA : 1;
  uint32_t Pre_Index_NA : 1;
  uint32_t Pre_Released_NA : 1;
  uint32_t Pre_Inactive_NA : 1;
  uint32_t Pre_Memory_NA : 1;
  uint32_t Post_Object : 2;
  uint32_t Post_Maximum : 2;
  uint32_t Post_Inactive : 2;
  uint32_t Post_Memory : 2;
  uint32_t Post_Heads : 2;
} ScoreObjectReqAllocate_Entry;

#define BLOCK_COUNT 256

typedef enum { CLASS_TASK, CLASS_TIMER, CLASS_MINIMAL } ClassKind;

typedef enum { INDEX_AMPLE, INDEX_EXACT, INDEX_EXHAUSTED } IndexKind;

typedef enum {
  INACTIVE_NO,
  INACTIVE_INITIAL,
  INACTIVE_EXTENSION
} InactiveKind;

/**
 * @brief Test context for spec:/score/object/req/allocate test case.
 */
typedef struct {
  /**
   * @brief This member references the object information of the object class.
   */
  Objects_Information *info;

  /**
   * @brief This member specifies the object class.
   */
  ClassKind kind;

  /**
   * @brief This member is true, if the object class is in unlimited mode.
   */
  bool unlimited;

  /**
   * @brief This member specifies the free part of the object index range.
   */
  IndexKind index;

  /**
   * @brief This member is true, if the object class has a released allocation
   *   block.
   */
  bool released;

  /**
   * @brief This member specifies which inactive object the object class has.
   */
  InactiveKind inactive;

  /**
   * @brief This member specifies the allocation from the RTEMS Workspace which
   *   fails. The value zero lets every allocation succeed.
   */
  uint32_t fail_when;

  /**
   * @brief This member contains the objects which the test allocated.
   */
  TxObjects objects;

  /**
   * @brief This member contains a readable memory area for the local table of
   *   the class of the test in the representative Exact.
   */
  const void *exact_source;

  /**
   * @brief This member contains the object which the action allocated.
   */
  Objects_Control *object;

  /**
   * @brief This member contains the maximum object index before the action.
   */
  Objects_Maximum maximum_before;

  /**
   * @brief This member contains the count of inactive objects before the
   *   action.
   */
  size_t inactive_before;

  /**
   * @brief This member contains the size which the heaps allocated before the
   *   action.
   */
  uint64_t allocated_before;

  /**
   * @brief This member contains the count of free thread queue heads of the
   *   class of the tasks before the action.
   */
  size_t heads_count_before;

  /**
   * @brief This member contains the first free thread queue heads of the class
   *   of the tasks before the action.
   */
  const void *heads_first_before;

  /**
   * @brief This member contains the count of blocks before the action.
   */
  size_t block_count_before;

  /**
   * @brief This member is true for a block which had no objects before the
   *   action.
   */
  bool block_absent[ BLOCK_COUNT ];

  /**
   * @brief This member contains the object block table which the test
   *   constructs.
   */
  Objects_Control *fake_blocks[ BLOCK_COUNT ];

  /**
   * @brief This member contains the inactive count table which the test
   *   constructs.
   */
  Objects_Maximum fake_inactive[ BLOCK_COUNT ];

  /**
   * @brief This member provides the address of the blocks which a constructed
   *   block table names.
   */
  Objects_Control dummy;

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
    bool rep_ran[ 22 ];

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
    ScoreObjectReqAllocate_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} ScoreObjectReqAllocate_Context;

static ScoreObjectReqAllocate_Context ScoreObjectReqAllocate_Instance;

static const char *const ScoreObjectReqAllocate_PreDesc_Unlimited[] =
  { "Yes", "No", "NA" };

static const char *const ScoreObjectReqAllocate_PreDesc_Class[] =
  { "Task", "OtherTimer", "OtherMinimal", "NA" };

static const char *const ScoreObjectReqAllocate_PreDesc_Index[] =
  { "EnoughAmple", "EnoughExact", "ExhaustedFull", "NA" };

static const char *const ScoreObjectReqAllocate_PreDesc_Released[] =
  { "Yes", "No", "NA" };

static const char *const ScoreObjectReqAllocate_PreDesc_Inactive[] =
  { "Yes", "No", "NA" };

static const char *const ScoreObjectReqAllocate_PreDesc_Memory[] =
  { "Enough", "ExhaustedBlock", "ExhaustedTable", "ExhaustedHeads", "NA" };

static const char *const *const ScoreObjectReqAllocate_PreDesc[] = {
  ScoreObjectReqAllocate_PreDesc_Unlimited,
  ScoreObjectReqAllocate_PreDesc_Class,
  ScoreObjectReqAllocate_PreDesc_Index,
  ScoreObjectReqAllocate_PreDesc_Released,
  ScoreObjectReqAllocate_PreDesc_Inactive,
  ScoreObjectReqAllocate_PreDesc_Memory,
  NULL
};

typedef enum {
  ScoreObjectReqAllocate_Pre_Class_Other_Timer,
  ScoreObjectReqAllocate_Pre_Class_Other_Minimal
} ScoreObjectReqAllocate_Pre_Class_Other_Rep;

typedef enum {
  ScoreObjectReqAllocate_Pre_Index_Enough_Ample,
  ScoreObjectReqAllocate_Pre_Index_Enough_Exact
} ScoreObjectReqAllocate_Pre_Index_Enough_Rep;

typedef enum {
  ScoreObjectReqAllocate_Pre_Index_Exhausted_Full
} ScoreObjectReqAllocate_Pre_Index_Exhausted_Rep;

typedef enum {
  ScoreObjectReqAllocate_Pre_Memory_Exhausted_Block,
  ScoreObjectReqAllocate_Pre_Memory_Exhausted_Table,
  ScoreObjectReqAllocate_Pre_Memory_Exhausted_Heads
} ScoreObjectReqAllocate_Pre_Memory_Exhausted_Rep;

static const uint8_t ScoreObjectReqAllocate_PreRepOffset_Unlimited[] =
  { 0, 1, 2, 3 };

static const uint8_t ScoreObjectReqAllocate_PreRepOffset_Class[] =
  { 0, 1, 3, 4 };

static const uint8_t ScoreObjectReqAllocate_PreRepOffset_Index[] =
  { 0, 2, 3, 4 };

static const uint8_t ScoreObjectReqAllocate_PreRepOffset_Released[] =
  { 0, 1, 2, 3 };

static const uint8_t ScoreObjectReqAllocate_PreRepOffset_Inactive[] =
  { 0, 1, 2, 3 };

static const uint8_t ScoreObjectReqAllocate_PreRepOffset_Memory[] =
  { 0, 1, 4, 5 };

static const uint8_t *const ScoreObjectReqAllocate_PreRepOffset[] = {
  ScoreObjectReqAllocate_PreRepOffset_Unlimited,
  ScoreObjectReqAllocate_PreRepOffset_Class,
  ScoreObjectReqAllocate_PreRepOffset_Index,
  ScoreObjectReqAllocate_PreRepOffset_Released,
  ScoreObjectReqAllocate_PreRepOffset_Inactive,
  ScoreObjectReqAllocate_PreRepOffset_Memory
};

static size_t ScoreObjectReqAllocate_GetRepresentativeCountOf(
  const ScoreObjectReqAllocate_Context *ctx,
  size_t                                index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = ScoreObjectReqAllocate_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t ScoreObjectReqAllocate_GetProductCount_0(
  const ScoreObjectReqAllocate_Context *ctx
)
{
  return ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 1 ) *
         ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 2 ) *
         ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 5 );
}

static size_t ScoreObjectReqAllocate_GetRepresentative(
  const ScoreObjectReqAllocate_Context *ctx,
  size_t                                index
)
{
  size_t rep;
  size_t count;

  rep = ctx->Map.rep;

  switch ( index ) {
    case 1:
      count = ScoreObjectReqAllocate_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep /
             ( ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 2 ) *
               ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 5 ) );

    case 2:
      count = ScoreObjectReqAllocate_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return ( rep /
               ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 5 ) ) %
             ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 2 );

    case 5:
      count = ScoreObjectReqAllocate_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep % ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, 5 );

    default:
      break;
  }

  count = ScoreObjectReqAllocate_GetRepresentativeCountOf( ctx, index );

  if ( rep < count ) {
    return rep;
  }

  return count - 1;
}

static size_t ScoreObjectReqAllocate_GetRepresentativeCount(
  const ScoreObjectReqAllocate_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 6; ++i ) {
    size_t count_of_condition;

    count_of_condition = ScoreObjectReqAllocate_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  if ( ScoreObjectReqAllocate_GetProductCount_0( ctx ) > count ) {
    count = ScoreObjectReqAllocate_GetProductCount_0( ctx );
  }

  return count;
}

static ScoreObjectReqAllocate_Pre_Class_Other_Rep
ScoreObjectReqAllocate_Pre_Class_Other_GetRepresentative(
  const ScoreObjectReqAllocate_Context *ctx
)
{
  return (
    ScoreObjectReqAllocate_Pre_Class_Other_Rep
  ) ScoreObjectReqAllocate_GetRepresentative( ctx, 1 );
}

static ScoreObjectReqAllocate_Pre_Index_Enough_Rep
ScoreObjectReqAllocate_Pre_Index_Enough_GetRepresentative(
  const ScoreObjectReqAllocate_Context *ctx
)
{
  return (
    ScoreObjectReqAllocate_Pre_Index_Enough_Rep
  ) ScoreObjectReqAllocate_GetRepresentative( ctx, 2 );
}

static ScoreObjectReqAllocate_Pre_Index_Exhausted_Rep
ScoreObjectReqAllocate_Pre_Index_Exhausted_GetRepresentative(
  const ScoreObjectReqAllocate_Context *ctx
)
{
  return (
    ScoreObjectReqAllocate_Pre_Index_Exhausted_Rep
  ) ScoreObjectReqAllocate_GetRepresentative( ctx, 2 );
}

static ScoreObjectReqAllocate_Pre_Memory_Exhausted_Rep
ScoreObjectReqAllocate_Pre_Memory_Exhausted_GetRepresentative(
  const ScoreObjectReqAllocate_Context *ctx
)
{
  return (
    ScoreObjectReqAllocate_Pre_Memory_Exhausted_Rep
  ) ScoreObjectReqAllocate_GetRepresentative( ctx, 5 );
}

static const uint8_t ScoreObjectReqAllocate_PreRepBase[] =
  { 0, 3, 7, 11, 14, 17 };

static const uint8_t ScoreObjectReqAllocate_PreRepStates[] =
  { 2, 2, 2, 2, 2, 2 };

static void ScoreObjectReqAllocate_ResetRepresentatives(
  ScoreObjectReqAllocate_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 22; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void ScoreObjectReqAllocate_MarkRepresentatives(
  ScoreObjectReqAllocate_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 6; ++i ) {
    size_t rep;

    rep = ScoreObjectReqAllocate_PreRepBase[ i ] +
          ScoreObjectReqAllocate_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          ScoreObjectReqAllocate_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void ScoreObjectReqAllocate_CheckRepresentatives(
  const ScoreObjectReqAllocate_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 6; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = ScoreObjectReqAllocate_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ ScoreObjectReqAllocate_PreRepBase[ i ] ];

    for (
      state = 0; state < ScoreObjectReqAllocate_PreRepStates[ i ]; ++state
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
            ScoreObjectReqAllocate_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef ScoreObjectReqAllocate_Context Context;

#define MINIMAL_FULL_BLOCKS ( OBJECTS_ID_FINAL_INDEX / TX_MINIMAL_PER_BLOCK )

/*
 * The timer manager initializes the object class of the timers, if the
 * application references rtems_timer_create().
 */
RTEMS_USED static rtems_status_code ( *const timer_create_reference )(
  rtems_name,
  rtems_id *
) = rtems_timer_create;

static void TakeBlockSnapshot( Context *ctx )
{
  size_t count;
  size_t block;

  count = TxObjectsGetBlockCount( ctx->info );
  T_quiet_le_sz( count, BLOCK_COUNT );
  ctx->block_count_before = count;

  for ( block = 0; block < count; ++block ) {
    ctx->block_absent[ block ] = block > 0 &&
                                 ctx->info->object_blocks[ block ] == NULL;
  }
}

static bool IsInNewBlock( const Context *ctx, const Objects_Control *object )
{
  size_t block;

  block = TxObjectsGetBlock( ctx->info, object->id );

  return block >= ctx->block_count_before || ctx->block_absent[ block ];
}

static bool NeedsHeads( const Context *ctx )
{
  return ctx->kind == CLASS_TASK && !ctx->released;
}

static bool ProbeExactSource( Context *ctx )
{
  size_t size;
  void  *area;

  /*
   * The extension allocates the objects of a block and block tables which
   * hold an entry for each object index.
   */
  size = TX_MINIMAL_PER_BLOCK * sizeof( Objects_Control ) +
         ( OBJECTS_ID_FINAL_INDEX + 1 ) * sizeof( Objects_Control * ) +
         2 * BLOCK_COUNT * sizeof( Objects_Control * ) + 4096;
  area = malloc( size );

  if ( area == NULL ) {
    return false;
  }

  /*
   * The extension copies the old local table from this area.  The local
   * table of the class of the test holds no object, so any readable memory
   * of this size serves as its content.
   */
  ctx->exact_source = area;
  free( area );

  return true;
}

static void Release( Context *ctx )
{
  size_t n;
  size_t first;
  size_t i;

  /*
   * Add two blocks and free more than half of the objects of the second
   * block.  The two blocks reuse released blocks first.  The free of the
   * last object of the first block then exceeds the threshold of 1.5
   * blocks of inactive objects.  The shrink releases the first block,
   * which is the only block with no active object.
   */
  n = ctx->info->objects_per_block;
  first = ctx->objects.count;
  TxObjectsAddBlocks( &ctx->objects, 2 );

  for ( i = 0; i < n / 2 + 1; ++i ) {
    TxObjectsFreeAt( &ctx->objects, first + n + i );
  }

  for ( i = 0; i < n; ++i ) {
    TxObjectsFreeAt( &ctx->objects, first + i );
  }

  T_quiet_true( TxObjectsHasReleasedBlock( ctx->info ) );

  while ( !_Chain_Is_empty( &ctx->info->Inactive ) ) {
    TxObjectsAdd( &ctx->objects );
  }
}

static void FreeOneObject( Context *ctx, bool in_extension_block )
{
  size_t i;

  for ( i = 0; i < ctx->objects.count; ++i ) {
    Objects_Control *object;
    bool             in_initial_block;

    object = ctx->objects.objects[ i ];

    if ( object == NULL ) {
      continue;
    }

    in_initial_block = TxObjectsGetBlock( ctx->info, object->id ) == 0;

    if ( in_initial_block != in_extension_block ) {
      TxObjectsFreeAt( &ctx->objects, i );
      return;
    }
  }

  T_unreachable();
}

static void Construct( Context *ctx )
{
  Objects_Information *info;
  size_t               count;
  size_t               block;

  info = ctx->info;

  if ( ctx->index == INDEX_EXACT ) {
    count = MINIMAL_FULL_BLOCKS - 1;
  } else {
    count = MINIMAL_FULL_BLOCKS;
  }

  if ( ctx->index == INDEX_EXACT && !ctx->released ) {
    void *tables;

    /* The extension frees the tables which it replaces */
    tables = _Workspace_Allocate(
      count *
      ( sizeof( *info->object_blocks ) + sizeof( *info->inactive_per_block ) )
    );
    T_assert_not_null( tables );
    info->object_blocks = tables;
    info->inactive_per_block = (Objects_Maximum
                                  *) &info->object_blocks[ count ];
  } else {
    info->object_blocks = ctx->fake_blocks;
    info->inactive_per_block = ctx->fake_inactive;
  }

  info->object_blocks[ 0 ] = NULL;
  info->inactive_per_block[ 0 ] = 0;

  for ( block = 1; block < count; ++block ) {
    info->object_blocks[ block ] = &ctx->dummy;
    info->inactive_per_block[ block ] = 0;
  }

  if ( ctx->released ) {
    info->object_blocks[ 1 ] = NULL;
  }

  if ( ctx->index == INDEX_EXACT ) {
    info->local_table = RTEMS_DECONST( void *, ctx->exact_source );
  }

  info->maximum_id = ( info->maximum_id & ~OBJECTS_INDEX_MASK ) |
                     ( (Objects_Id) ( count * TX_MINIMAL_PER_BLOCK )
                       << OBJECTS_INDEX_START_BIT );
  info->inactive = 0;
  _Chain_Initialize_empty( &info->Inactive );

  if ( ctx->inactive == INACTIVE_INITIAL ) {
    _Chain_Initialize_node( &info->initial_objects->Node );
    _Chain_Append_unprotected( &info->Inactive, &info->initial_objects->Node );
    info->inactive = 1;
  }
}

static void Arrange( Context *ctx )
{
  _Objects_Allocator_lock();
  TxObjectsStart( &ctx->objects, ctx->info );

  if ( ctx->kind == CLASS_MINIMAL ) {
    TxObjectsInitializeMinimal( ctx->info, &ctx->dummy, ctx->fake_blocks );
  }

  if ( ctx->kind == CLASS_MINIMAL && ctx->index != INDEX_AMPLE ) {
    Construct( ctx );
  } else {
    if ( ctx->released ) {
      TxObjectsFillInactive( &ctx->objects );
      Release( ctx );
    } else {
      TxObjectsFill( &ctx->objects );
    }

    if ( ctx->inactive == INACTIVE_INITIAL ) {
      FreeOneObject( ctx, false );
    } else if ( ctx->inactive == INACTIVE_EXTENSION ) {
      if ( !ctx->released ) {
        TxObjectsAddBlocks( &ctx->objects, 1 );
      }

      FreeOneObject( ctx, true );
    }
  }

  _Objects_Allocator_unlock();
}

static void Cleanup( Context *ctx )
{
  _Objects_Allocator_lock();

  if ( ctx->kind == CLASS_MINIMAL ) {
    TxObjectsInitializeMinimal( ctx->info, &ctx->dummy, ctx->fake_blocks );
    ctx->objects.count = 0;
  } else {
    if ( ctx->object != NULL ) {
      if ( ctx->kind == CLASS_TASK ) {
        ( (Thread_Control *) ctx->object )->Wait.spare_heads = NULL;
      }

      TxObjectsFree( &ctx->objects, ctx->object );
    }

    TxObjectsFreeAll( &ctx->objects );
  }

  _Objects_Allocator_unlock();
}

static void ScoreObjectReqAllocate_Pre_Unlimited_Prepare(
  ScoreObjectReqAllocate_Context      *ctx,
  ScoreObjectReqAllocate_Pre_Unlimited state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Pre_Unlimited_Yes: {
      /*
       * While the object class is in unlimited mode.
       */
      ctx->unlimited = true;
      break;
    }

    case ScoreObjectReqAllocate_Pre_Unlimited_No: {
      /*
       * While the object class is not in unlimited mode.
       */
      ctx->unlimited = false;
      break;
    }

    case ScoreObjectReqAllocate_Pre_Unlimited_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Pre_Class_Prepare(
  ScoreObjectReqAllocate_Context  *ctx,
  ScoreObjectReqAllocate_Pre_Class state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Pre_Class_Task: {
      /*
       * While the object class is the class of the tasks.
       */
      ctx->kind = CLASS_TASK;
      ctx->info = &_RTEMS_tasks_Information.Objects;

      if ( _Objects_Is_auto_extend( ctx->info ) != ctx->unlimited ) {
        ctx->Map.skip = true;
      }
      break;
    }

    case ScoreObjectReqAllocate_Pre_Class_Other: {
      /*
       * While the object class is a class other than the class of the tasks.
       */
      switch (
        ScoreObjectReqAllocate_Pre_Class_Other_GetRepresentative( ctx )
      ) {
        case ScoreObjectReqAllocate_Pre_Class_Other_Timer: {
          ctx->kind = CLASS_TIMER;
          ctx->info = &_Timer_Information;

          if ( _Objects_Is_auto_extend( ctx->info ) != ctx->unlimited ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case ScoreObjectReqAllocate_Pre_Class_Other_Minimal: {
          ctx->kind = CLASS_MINIMAL;

          if ( ctx->unlimited ) {
            /*
             * The application configuration provides the fallback of the RTEMS
             * Workspace to the C Program Heap, if an object class of the
             * configuration is in unlimited mode.
             */
            if ( !_Workspace_Has_fallback ) {
              ctx->Map.skip_rep = true;
            }

            ctx->info = &TxMinimalUnlimited_Information;
          } else {
            ctx->info = &TxMinimalLimited_Information;
          }
          break;
        }
      }
      break;
    }

    case ScoreObjectReqAllocate_Pre_Class_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Pre_Index_Prepare(
  ScoreObjectReqAllocate_Context  *ctx,
  ScoreObjectReqAllocate_Pre_Index state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Pre_Index_Enough: {
      /*
       * While the object index range above the maximum number of objects of
       * the object class holds an allocation block.
       */
      switch (
        ScoreObjectReqAllocate_Pre_Index_Enough_GetRepresentative( ctx )
      ) {
        case ScoreObjectReqAllocate_Pre_Index_Enough_Ample: {
          ctx->index = INDEX_AMPLE;
          break;
        }

        case ScoreObjectReqAllocate_Pre_Index_Enough_Exact: {
          if ( ctx->kind != CLASS_MINIMAL || !ProbeExactSource( ctx ) ) {
            ctx->Map.skip_rep = true;
          }

          ctx->index = INDEX_EXACT;
          break;
        }
      }
      break;
    }

    case ScoreObjectReqAllocate_Pre_Index_Exhausted: {
      /*
       * While the object index range above the maximum number of objects of
       * the object class does not hold an allocation block.
       */
      switch (
        ScoreObjectReqAllocate_Pre_Index_Exhausted_GetRepresentative( ctx )
      ) {
        case ScoreObjectReqAllocate_Pre_Index_Exhausted_Full: {
          if ( ctx->kind != CLASS_MINIMAL ) {
            ctx->Map.skip_rep = true;
          }

          ctx->index = INDEX_EXHAUSTED;
          break;
        }
      }
      break;
    }

    case ScoreObjectReqAllocate_Pre_Index_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Pre_Released_Prepare(
  ScoreObjectReqAllocate_Context     *ctx,
  ScoreObjectReqAllocate_Pre_Released state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Pre_Released_Yes: {
      /*
       * While the object class has an allocation block which the system
       * released.
       */
      ctx->released = true;
      break;
    }

    case ScoreObjectReqAllocate_Pre_Released_No: {
      /*
       * While the object class has no allocation block which the system
       * released.
       */
      ctx->released = false;
      break;
    }

    case ScoreObjectReqAllocate_Pre_Released_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Pre_Inactive_Prepare(
  ScoreObjectReqAllocate_Context     *ctx,
  ScoreObjectReqAllocate_Pre_Inactive state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Pre_Inactive_Yes: {
      /*
       * While the object class has an inactive object.
       */
      if ( ctx->unlimited && ctx->index == INDEX_AMPLE ) {
        ctx->inactive = INACTIVE_EXTENSION;
      } else {
        ctx->inactive = INACTIVE_INITIAL;
      }
      break;
    }

    case ScoreObjectReqAllocate_Pre_Inactive_No: {
      /*
       * While the object class has no inactive object.
       */
      ctx->inactive = INACTIVE_NO;
      break;
    }

    case ScoreObjectReqAllocate_Pre_Inactive_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Pre_Memory_Prepare(
  ScoreObjectReqAllocate_Context   *ctx,
  ScoreObjectReqAllocate_Pre_Memory state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Pre_Memory_Enough: {
      /*
       * While the RTEMS Workspace or the C Program Heap can provide the memory
       * for one more allocation block of the object class.
       */
      ctx->fail_when = 0;
      break;
    }

    case ScoreObjectReqAllocate_Pre_Memory_Exhausted: {
      /*
       * While neither the RTEMS Workspace nor the C Program Heap can provide
       * the memory for one more allocation block of the object class.
       */
      switch (
        ScoreObjectReqAllocate_Pre_Memory_Exhausted_GetRepresentative( ctx )
      ) {
        case ScoreObjectReqAllocate_Pre_Memory_Exhausted_Block: {
          ctx->fail_when = NeedsHeads( ctx ) ? 2 : 1;
          break;
        }

        case ScoreObjectReqAllocate_Pre_Memory_Exhausted_Table: {
          if ( ctx->released ) {
            ctx->Map.skip_rep = true;
          }

          ctx->fail_when = NeedsHeads( ctx ) ? 3 : 2;
          break;
        }

        case ScoreObjectReqAllocate_Pre_Memory_Exhausted_Heads: {
          if ( !NeedsHeads( ctx ) ) {
            ctx->Map.skip_rep = true;
          }

          ctx->fail_when = 1;
          break;
        }
      }
      break;
    }

    case ScoreObjectReqAllocate_Pre_Memory_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Post_Object_Check(
  ScoreObjectReqAllocate_Context    *ctx,
  ScoreObjectReqAllocate_Post_Object state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Post_Object_Inactive: {
      /*
       * The system shall return an inactive object which the object class had
       * before the allocation.
       */
      T_not_null( ctx->object );
      T_false( IsInNewBlock( ctx, ctx->object ) );
      break;
    }

    case ScoreObjectReqAllocate_Post_Object_New: {
      /*
       * The system shall return an object of a new allocation block.
       */
      T_not_null( ctx->object );
      T_true( IsInNewBlock( ctx, ctx->object ) );
      break;
    }

    case ScoreObjectReqAllocate_Post_Object_None: {
      /*
       * The system shall return no object.
       */
      T_null( ctx->object );
      break;
    }

    case ScoreObjectReqAllocate_Post_Object_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Post_Maximum_Check(
  ScoreObjectReqAllocate_Context     *ctx,
  ScoreObjectReqAllocate_Post_Maximum state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Post_Maximum_Extended: {
      /*
       * The maximum number of objects of the object class shall be increased
       * by the number of objects of an allocation block.
       */
      T_eq_u32(
        _Objects_Get_maximum_index( ctx->info ),
        ctx->maximum_before + ctx->info->objects_per_block
      );
      break;
    }

    case ScoreObjectReqAllocate_Post_Maximum_Nop: {
      /*
       * The maximum number of objects of the object class shall be unchanged.
       */
      T_eq_u32( _Objects_Get_maximum_index( ctx->info ), ctx->maximum_before );
      break;
    }

    case ScoreObjectReqAllocate_Post_Maximum_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Post_Inactive_Check(
  ScoreObjectReqAllocate_Context      *ctx,
  ScoreObjectReqAllocate_Post_Inactive state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Post_Inactive_MinusOne: {
      /*
       * The number of inactive objects of the object class shall be decreased
       * by one.
       */
      T_eq_sz( TxObjectsCountInactive( ctx->info ), ctx->inactive_before - 1 );
      break;
    }

    case ScoreObjectReqAllocate_Post_Inactive_BlockMinusOne: {
      /*
       * The number of inactive objects of the object class shall be increased
       * by the number of objects of an allocation block minus one.
       */
      T_eq_sz(
        TxObjectsCountInactive( ctx->info ),
        ctx->inactive_before + ctx->info->objects_per_block - 1
      );
      break;
    }

    case ScoreObjectReqAllocate_Post_Inactive_Nop: {
      /*
       * The number of inactive objects of the object class shall be unchanged.
       */
      T_eq_sz( TxObjectsCountInactive( ctx->info ), ctx->inactive_before );
      break;
    }

    case ScoreObjectReqAllocate_Post_Inactive_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Post_Memory_Check(
  ScoreObjectReqAllocate_Context    *ctx,
  ScoreObjectReqAllocate_Post_Memory state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Post_Memory_Block: {
      /*
       * The memory which the RTEMS Workspace and the C Program Heap allocated
       * shall be increased by at least the size of the objects of an
       * allocation block.
       */
      T_ge_u64(
        TxObjectsGetAllocatedSize() - ctx->allocated_before,
        (uint64_t) ctx->info->objects_per_block * ctx->info->object_size
      );
      break;
    }

    case ScoreObjectReqAllocate_Post_Memory_Nop: {
      /*
       * The memory which the RTEMS Workspace and the C Program Heap allocated
       * shall be unchanged.
       */
      T_eq_u64( TxObjectsGetAllocatedSize(), ctx->allocated_before );
      break;
    }

    case ScoreObjectReqAllocate_Post_Memory_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Post_Heads_Check(
  ScoreObjectReqAllocate_Context   *ctx,
  ScoreObjectReqAllocate_Post_Heads state
)
{
  switch ( state ) {
    case ScoreObjectReqAllocate_Post_Heads_Allocated: {
      /*
       * The class of the tasks shall have a free thread queue heads for each
       * object of the new allocation block.
       */
      T_eq_sz(
        TxObjectsCountFreeHeads(),
        ctx->heads_count_before > ctx->info->objects_per_block
          ? ctx->heads_count_before
          : ctx->info->objects_per_block
      );
      break;
    }

    case ScoreObjectReqAllocate_Post_Heads_Unchanged: {
      /*
       * The free thread queue heads of the class of the tasks shall be
       * unchanged.
       */
      T_eq_sz( TxObjectsCountFreeHeads(), ctx->heads_count_before );

      if ( ctx->heads_first_before != NULL ) {
        T_true( TxObjectsIsFreeHeads( ctx->heads_first_before ) );
      }
      break;
    }

    case ScoreObjectReqAllocate_Post_Heads_NA:
      break;
  }
}

static void ScoreObjectReqAllocate_Setup( void )
{
  _Objects_Allocator_lock();
  TxObjectsInitializeMinimal( &TxMinimalLimited_Information, NULL, NULL );
  TxObjectsInitializeMinimal( &TxMinimalUnlimited_Information, NULL, NULL );
  _Objects_Allocator_unlock();
}

static void ScoreObjectReqAllocate_Setup_Wrap( void *arg )
{
  ScoreObjectReqAllocate_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  ScoreObjectReqAllocate_Setup();
}

static void ScoreObjectReqAllocate_Teardown(
  ScoreObjectReqAllocate_Context *ctx
)
{
  WorkspaceAllocationFailWhen( 0 );
  _Objects_Allocator_lock();
  TxObjectsFreeAll( &ctx->objects );
  TxObjectsInitializeMinimal( &TxMinimalLimited_Information, NULL, NULL );
  TxObjectsInitializeMinimal( &TxMinimalUnlimited_Information, NULL, NULL );
  _Objects_Allocator_unlock();
}

static void ScoreObjectReqAllocate_Teardown_Wrap( void *arg )
{
  ScoreObjectReqAllocate_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  ScoreObjectReqAllocate_Teardown( ctx );
}

static void ScoreObjectReqAllocate_Prepare(
  ScoreObjectReqAllocate_Context *ctx
)
{
  ctx->index = INDEX_AMPLE;
  ctx->released = false;
  ctx->inactive = INACTIVE_NO;
  ctx->fail_when = 0;
  ctx->object = NULL;
  ctx->objects.count = 0;
}

static void ScoreObjectReqAllocate_Action(
  ScoreObjectReqAllocate_Context *ctx
)
{
  Arrange( ctx );
  ctx->maximum_before = _Objects_Get_maximum_index( ctx->info );
  ctx->inactive_before = TxObjectsCountInactive( ctx->info );
  ctx->allocated_before = TxObjectsGetAllocatedSize();
  ctx->heads_count_before = TxObjectsCountFreeHeads();
  ctx->heads_first_before = TxObjectsGetFirstFreeHeads();
  TakeBlockSnapshot( ctx );

  _Objects_Allocator_lock();
  WorkspaceAllocationFailWhen( ctx->fail_when );
  ctx->object = _Objects_Allocate_unprotected( ctx->info );
  WorkspaceAllocationFailWhen( 0 );
  _Objects_Allocator_unlock();
}

static void ScoreObjectReqAllocate_Cleanup(
  ScoreObjectReqAllocate_Context *ctx
)
{
  Cleanup( ctx );
}

/* clang-format off */

static const ScoreObjectReqAllocate_Entry
ScoreObjectReqAllocate_Entries[] = {
  { 1, 0, 0, 0, 0, 0, 0, ScoreObjectReqAllocate_Post_Object_NA,
    ScoreObjectReqAllocate_Post_Maximum_NA,
    ScoreObjectReqAllocate_Post_Inactive_NA,
    ScoreObjectReqAllocate_Post_Memory_NA, ScoreObjectReqAllocate_Post_Heads_NA },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqAllocate_Post_Object_Inactive,
    ScoreObjectReqAllocate_Post_Maximum_Nop,
    ScoreObjectReqAllocate_Post_Inactive_MinusOne,
    ScoreObjectReqAllocate_Post_Memory_Nop,
    ScoreObjectReqAllocate_Post_Heads_Unchanged },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqAllocate_Post_Object_None,
    ScoreObjectReqAllocate_Post_Maximum_Nop,
    ScoreObjectReqAllocate_Post_Inactive_Nop,
    ScoreObjectReqAllocate_Post_Memory_Nop,
    ScoreObjectReqAllocate_Post_Heads_Unchanged },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqAllocate_Post_Object_New,
    ScoreObjectReqAllocate_Post_Maximum_Nop,
    ScoreObjectReqAllocate_Post_Inactive_BlockMinusOne,
    ScoreObjectReqAllocate_Post_Memory_Block,
    ScoreObjectReqAllocate_Post_Heads_Unchanged },
  { 0, 0, 0, 1, 1, 0, 1, ScoreObjectReqAllocate_Post_Object_Inactive,
    ScoreObjectReqAllocate_Post_Maximum_Nop,
    ScoreObjectReqAllocate_Post_Inactive_MinusOne,
    ScoreObjectReqAllocate_Post_Memory_Nop,
    ScoreObjectReqAllocate_Post_Heads_Unchanged },
  { 0, 0, 0, 1, 1, 0, 1, ScoreObjectReqAllocate_Post_Object_None,
    ScoreObjectReqAllocate_Post_Maximum_Nop,
    ScoreObjectReqAllocate_Post_Inactive_Nop,
    ScoreObjectReqAllocate_Post_Memory_Nop,
    ScoreObjectReqAllocate_Post_Heads_Unchanged },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqAllocate_Post_Object_New,
    ScoreObjectReqAllocate_Post_Maximum_Extended,
    ScoreObjectReqAllocate_Post_Inactive_BlockMinusOne,
    ScoreObjectReqAllocate_Post_Memory_Block,
    ScoreObjectReqAllocate_Post_Heads_Allocated },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqAllocate_Post_Object_New,
    ScoreObjectReqAllocate_Post_Maximum_Extended,
    ScoreObjectReqAllocate_Post_Inactive_BlockMinusOne,
    ScoreObjectReqAllocate_Post_Memory_Block,
    ScoreObjectReqAllocate_Post_Heads_Unchanged }
};

static const uint8_t
ScoreObjectReqAllocate_Map[] = {
  1, 1, 3, 2, 1, 1, 6, 2, 1, 1, 3, 2, 1, 1, 2, 2, 1, 1, 3, 2, 1, 1, 7, 2, 1, 1,
  3, 2, 1, 1, 2, 2, 4, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 5, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t ScoreObjectReqAllocate_Scope( void *arg, char *buf, size_t n )
{
  ScoreObjectReqAllocate_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 6 ];
    size_t i;

    for ( i = 0; i < 6; ++i ) {
      pcd[ i ] = ScoreObjectReqAllocate_PreRepOffset[ i ]
                                                    [ ctx->Map.pcs[ i ] ] +
                 ScoreObjectReqAllocate_GetRepresentative( ctx, i );
    }

    return T_get_scope( ScoreObjectReqAllocate_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture ScoreObjectReqAllocate_Fixture = {
  .setup = ScoreObjectReqAllocate_Setup_Wrap,
  .stop = NULL,
  .teardown = ScoreObjectReqAllocate_Teardown_Wrap,
  .scope = ScoreObjectReqAllocate_Scope,
  .initial_context = &ScoreObjectReqAllocate_Instance
};

static const uint8_t ScoreObjectReqAllocate_Weights[] = { 32, 16, 8, 4, 2, 1 };

static void ScoreObjectReqAllocate_Skip(
  ScoreObjectReqAllocate_Context *ctx,
  size_t                          index
)
{
  switch ( index + 1 ) {
    case 1:
      ctx->Map.pci[ 1 ] = ScoreObjectReqAllocate_Pre_Class_NA - 1;
      /* Fall through */
    case 2:
      ctx->Map.pci[ 2 ] = ScoreObjectReqAllocate_Pre_Index_NA - 1;
      /* Fall through */
    case 3:
      ctx->Map.pci[ 3 ] = ScoreObjectReqAllocate_Pre_Released_NA - 1;
      /* Fall through */
    case 4:
      ctx->Map.pci[ 4 ] = ScoreObjectReqAllocate_Pre_Inactive_NA - 1;
      /* Fall through */
    case 5:
      ctx->Map.pci[ 5 ] = ScoreObjectReqAllocate_Pre_Memory_NA - 1;
      break;
  }
}

static inline ScoreObjectReqAllocate_Entry ScoreObjectReqAllocate_PopEntry(
  ScoreObjectReqAllocate_Context *ctx
)
{
  size_t index;

  if ( ctx->Map.skip ) {
    size_t i;

    ctx->Map.skip = false;
    index = 0;

    for ( i = 0; i < 6; ++i ) {
      index += ScoreObjectReqAllocate_Weights[ i ] * ctx->Map.pci[ i ];
    }
  } else {
    index = ctx->Map.index;
  }

  ctx->Map.index = index + 1;

  return ScoreObjectReqAllocate_Entries[ ScoreObjectReqAllocate_Map[ index ] ];
}

static void ScoreObjectReqAllocate_SetPreConditionStates(
  ScoreObjectReqAllocate_Context *ctx
)
{
  ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];
  ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];

  if ( ctx->Map.entry.Pre_Index_NA ) {
    ctx->Map.pcs[ 2 ] = ScoreObjectReqAllocate_Pre_Index_NA;
  } else {
    ctx->Map.pcs[ 2 ] = ctx->Map.pci[ 2 ];
  }

  if ( ctx->Map.entry.Pre_Released_NA ) {
    ctx->Map.pcs[ 3 ] = ScoreObjectReqAllocate_Pre_Released_NA;
  } else {
    ctx->Map.pcs[ 3 ] = ctx->Map.pci[ 3 ];
  }

  ctx->Map.pcs[ 4 ] = ctx->Map.pci[ 4 ];

  if ( ctx->Map.entry.Pre_Memory_NA ) {
    ctx->Map.pcs[ 5 ] = ScoreObjectReqAllocate_Pre_Memory_NA;
  } else {
    ctx->Map.pcs[ 5 ] = ctx->Map.pci[ 5 ];
  }
}

static void ScoreObjectReqAllocate_TestVariant(
  ScoreObjectReqAllocate_Context *ctx
)
{
  ScoreObjectReqAllocate_Pre_Unlimited_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  ScoreObjectReqAllocate_Pre_Class_Prepare( ctx, ctx->Map.pcs[ 1 ] );

  if ( ctx->Map.skip ) {
    ScoreObjectReqAllocate_Skip( ctx, 1 );
    return;
  }

  ScoreObjectReqAllocate_Pre_Index_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  ScoreObjectReqAllocate_Pre_Released_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  ScoreObjectReqAllocate_Pre_Inactive_Prepare( ctx, ctx->Map.pcs[ 4 ] );
  ScoreObjectReqAllocate_Pre_Memory_Prepare( ctx, ctx->Map.pcs[ 5 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  ScoreObjectReqAllocate_Action( ctx );
  ScoreObjectReqAllocate_Post_Object_Check( ctx, ctx->Map.entry.Post_Object );
  ScoreObjectReqAllocate_Post_Maximum_Check(
    ctx,
    ctx->Map.entry.Post_Maximum
  );
  ScoreObjectReqAllocate_Post_Inactive_Check(
    ctx,
    ctx->Map.entry.Post_Inactive
  );
  ScoreObjectReqAllocate_Post_Memory_Check( ctx, ctx->Map.entry.Post_Memory );
  ScoreObjectReqAllocate_Post_Heads_Check( ctx, ctx->Map.entry.Post_Heads );
}

/**
 * @fn void T_case_body_ScoreObjectReqAllocate( void )
 */
T_TEST_CASE_FIXTURE( ScoreObjectReqAllocate, &ScoreObjectReqAllocate_Fixture )
{
  ScoreObjectReqAllocate_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ctx->Map.skip = false;
  ScoreObjectReqAllocate_ResetRepresentatives( ctx );

  for (
    ctx->Map.pci[ 0 ] = ScoreObjectReqAllocate_Pre_Unlimited_Yes;
    ctx->Map.pci[ 0 ] < ScoreObjectReqAllocate_Pre_Unlimited_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] = ScoreObjectReqAllocate_Pre_Class_Task;
      ctx->Map.pci[ 1 ] < ScoreObjectReqAllocate_Pre_Class_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      for (
        ctx->Map.pci[ 2 ] = ScoreObjectReqAllocate_Pre_Index_Enough;
        ctx->Map.pci[ 2 ] < ScoreObjectReqAllocate_Pre_Index_NA;
        ++ctx->Map.pci[ 2 ]
      ) {
        for (
          ctx->Map.pci[ 3 ] = ScoreObjectReqAllocate_Pre_Released_Yes;
          ctx->Map.pci[ 3 ] < ScoreObjectReqAllocate_Pre_Released_NA;
          ++ctx->Map.pci[ 3 ]
        ) {
          for (
            ctx->Map.pci[ 4 ] = ScoreObjectReqAllocate_Pre_Inactive_Yes;
            ctx->Map.pci[ 4 ] < ScoreObjectReqAllocate_Pre_Inactive_NA;
            ++ctx->Map.pci[ 4 ]
          ) {
            for (
              ctx->Map.pci[ 5 ] = ScoreObjectReqAllocate_Pre_Memory_Enough;
              ctx->Map.pci[ 5 ] < ScoreObjectReqAllocate_Pre_Memory_NA;
              ++ctx->Map.pci[ 5 ]
            ) {
              ctx->Map.entry = ScoreObjectReqAllocate_PopEntry( ctx );

              if ( ctx->Map.entry.Skip ) {
                continue;
              }

              ScoreObjectReqAllocate_SetPreConditionStates( ctx );

              for (
                ctx->Map.rep = 0;
                ctx->Map.rep <
                ScoreObjectReqAllocate_GetRepresentativeCount( ctx );
                ++ctx->Map.rep
              ) {
                ctx->Map.skip_rep = false;
                ScoreObjectReqAllocate_Prepare( ctx );
                ScoreObjectReqAllocate_TestVariant( ctx );
                ScoreObjectReqAllocate_Cleanup( ctx );

                if ( ctx->Map.skip ) {
                  break;
                }

                ScoreObjectReqAllocate_MarkRepresentatives( ctx );
              }
            }
          }
        }
      }
    }
  }

  ScoreObjectReqAllocate_CheckRepresentatives( ctx );
}

/** @} */
