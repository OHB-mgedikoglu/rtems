/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup ScoreObjectReqFree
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
#include <stdint.h>
#include <rtems/rtems/tasksdata.h>
#include <rtems/rtems/timerdata.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/freechainimpl.h>
#include <rtems/score/objectimpl.h>
#include <rtems/score/threadimpl.h>
#include <rtems/score/wkspace.h>

#include "tx-objects.h"
#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup ScoreObjectReqFree spec:/score/object/req/free
 *
 * @ingroup TestsuitesValidationNoClock0
 * @ingroup TestsuitesValidationUnlimited0
 *
 * @brief Tests the action requirement.
 *
 * @{
 */

typedef enum {
  ScoreObjectReqFree_Pre_Size_Large,
  ScoreObjectReqFree_Pre_Size_Small,
  ScoreObjectReqFree_Pre_Size_NA
} ScoreObjectReqFree_Pre_Size;

typedef enum {
  ScoreObjectReqFree_Pre_Unlimited_Yes,
  ScoreObjectReqFree_Pre_Unlimited_No,
  ScoreObjectReqFree_Pre_Unlimited_NA
} ScoreObjectReqFree_Pre_Unlimited;

typedef enum {
  ScoreObjectReqFree_Pre_Block_First,
  ScoreObjectReqFree_Pre_Block_Extension,
  ScoreObjectReqFree_Pre_Block_NA
} ScoreObjectReqFree_Pre_Block;

typedef enum {
  ScoreObjectReqFree_Pre_Exceeded_Yes,
  ScoreObjectReqFree_Pre_Exceeded_No,
  ScoreObjectReqFree_Pre_Exceeded_NA
} ScoreObjectReqFree_Pre_Exceeded;

typedef enum {
  ScoreObjectReqFree_Pre_Rest_Inactive,
  ScoreObjectReqFree_Pre_Rest_Active,
  ScoreObjectReqFree_Pre_Rest_NA
} ScoreObjectReqFree_Pre_Rest;

typedef enum {
  ScoreObjectReqFree_Pre_Empty_None,
  ScoreObjectReqFree_Pre_Empty_Lower,
  ScoreObjectReqFree_Pre_Empty_Higher,
  ScoreObjectReqFree_Pre_Empty_NA
} ScoreObjectReqFree_Pre_Empty;

typedef enum {
  ScoreObjectReqFree_Post_Object_Inactive,
  ScoreObjectReqFree_Post_Object_Released,
  ScoreObjectReqFree_Post_Object_NA
} ScoreObjectReqFree_Post_Object;

typedef enum {
  ScoreObjectReqFree_Post_Inactive_PlusOne,
  ScoreObjectReqFree_Post_Inactive_PlusOneMinusBlock,
  ScoreObjectReqFree_Post_Inactive_NA
} ScoreObjectReqFree_Post_Inactive;

typedef enum {
  ScoreObjectReqFree_Post_Memory_Block,
  ScoreObjectReqFree_Post_Memory_Nop,
  ScoreObjectReqFree_Post_Memory_NA
} ScoreObjectReqFree_Post_Memory;

typedef enum {
  ScoreObjectReqFree_Post_Maximum_Nop,
  ScoreObjectReqFree_Post_Maximum_NA
} ScoreObjectReqFree_Post_Maximum;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Size_NA : 1;
  uint16_t Pre_Unlimited_NA : 1;
  uint16_t Pre_Block_NA : 1;
  uint16_t Pre_Exceeded_NA : 1;
  uint16_t Pre_Rest_NA : 1;
  uint16_t Pre_Empty_NA : 1;
  uint16_t Post_Object : 2;
  uint16_t Post_Inactive : 2;
  uint16_t Post_Memory : 2;
  uint16_t Post_Maximum : 1;
} ScoreObjectReqFree_Entry;

typedef enum { CLASS_TASK, CLASS_TIMER, CLASS_MINIMAL } ClassKind;

typedef enum { BLOCK_FIRST, BLOCK_EXTENSION } BlockKind;

typedef enum {
  EXCEEDED_YES_BOUND,
  EXCEEDED_NO_BOUND,
  EXCEEDED_NO_LOW
} ExceededKind;

typedef enum { EMPTY_NONE, EMPTY_LOWER, EMPTY_HIGHER } EmptyKind;

/**
 * @brief Test context for spec:/score/object/req/free test case.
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
   * @brief This member specifies the allocation block of the object.
   */
  BlockKind block;

  /**
   * @brief This member is true, if an allocation block of the object class has
   *   at most two objects.
   */
  bool small;

  /**
   * @brief This member specifies the number of inactive objects before the
   *   free.
   */
  ExceededKind exceeded;

  /**
   * @brief This member is true, if each object of the allocation block of the
   *   object other than the object is inactive before the free.
   */
  bool rest_inactive;

  /**
   * @brief This member specifies the allocation block other than the first one
   *   and other than the one of the object which contains only inactive
   *   objects before the free.
   */
  EmptyKind empty;

  /**
   * @brief This member contains the objects which the test allocated.
   */
  TxObjects objects;

  /**
   * @brief This member references the object which the action frees.
   */
  Objects_Control *object;

  /**
   * @brief This member contains the allocation block of the object.
   */
  size_t object_block;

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
    ScoreObjectReqFree_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} ScoreObjectReqFree_Context;

static ScoreObjectReqFree_Context ScoreObjectReqFree_Instance;

static const char *const ScoreObjectReqFree_PreDesc_Size[] =
  { "Large", "Small", "NA" };

static const char *const ScoreObjectReqFree_PreDesc_Unlimited[] =
  { "YesTask", "YesTimer", "YesMinimal", "No", "NA" };

static const char *const ScoreObjectReqFree_PreDesc_Block[] =
  { "First", "Extension", "NA" };

static const char *const ScoreObjectReqFree_PreDesc_Exceeded[] =
  { "YesBound", "NoBound", "NoLow", "NA" };

static const char *const ScoreObjectReqFree_PreDesc_Rest[] =
  { "Inactive", "Active", "NA" };

static const char *const ScoreObjectReqFree_PreDesc_Empty[] =
  { "None", "Lower", "Higher", "NA" };

static const char *const *const ScoreObjectReqFree_PreDesc[] = {
  ScoreObjectReqFree_PreDesc_Size,
  ScoreObjectReqFree_PreDesc_Unlimited,
  ScoreObjectReqFree_PreDesc_Block,
  ScoreObjectReqFree_PreDesc_Exceeded,
  ScoreObjectReqFree_PreDesc_Rest,
  ScoreObjectReqFree_PreDesc_Empty,
  NULL
};

typedef enum {
  ScoreObjectReqFree_Pre_Unlimited_Yes_Task,
  ScoreObjectReqFree_Pre_Unlimited_Yes_Timer,
  ScoreObjectReqFree_Pre_Unlimited_Yes_Minimal
} ScoreObjectReqFree_Pre_Unlimited_Yes_Rep;

typedef enum {
  ScoreObjectReqFree_Pre_Exceeded_Yes_Bound
} ScoreObjectReqFree_Pre_Exceeded_Yes_Rep;

typedef enum {
  ScoreObjectReqFree_Pre_Exceeded_No_Bound,
  ScoreObjectReqFree_Pre_Exceeded_No_Low
} ScoreObjectReqFree_Pre_Exceeded_No_Rep;

static const uint8_t ScoreObjectReqFree_PreRepOffset_Size[] = { 0, 1, 2, 3 };

static const uint8_t ScoreObjectReqFree_PreRepOffset_Unlimited[] =
  { 0, 3, 4, 5 };

static const uint8_t ScoreObjectReqFree_PreRepOffset_Block[] = { 0, 1, 2, 3 };

static const uint8_t ScoreObjectReqFree_PreRepOffset_Exceeded[] =
  { 0, 1, 3, 4 };

static const uint8_t ScoreObjectReqFree_PreRepOffset_Rest[] = { 0, 1, 2, 3 };

static const uint8_t ScoreObjectReqFree_PreRepOffset_Empty[] =
  { 0, 1, 2, 3, 4 };

static const uint8_t *const ScoreObjectReqFree_PreRepOffset[] = {
  ScoreObjectReqFree_PreRepOffset_Size,
  ScoreObjectReqFree_PreRepOffset_Unlimited,
  ScoreObjectReqFree_PreRepOffset_Block,
  ScoreObjectReqFree_PreRepOffset_Exceeded,
  ScoreObjectReqFree_PreRepOffset_Rest,
  ScoreObjectReqFree_PreRepOffset_Empty
};

static size_t ScoreObjectReqFree_GetRepresentativeCountOf(
  const ScoreObjectReqFree_Context *ctx,
  size_t                            index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = ScoreObjectReqFree_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t ScoreObjectReqFree_GetProductCount_0(
  const ScoreObjectReqFree_Context *ctx
)
{
  return ScoreObjectReqFree_GetRepresentativeCountOf( ctx, 1 ) *
         ScoreObjectReqFree_GetRepresentativeCountOf( ctx, 3 );
}

static size_t ScoreObjectReqFree_GetRepresentative(
  const ScoreObjectReqFree_Context *ctx,
  size_t                            index
)
{
  size_t rep;
  size_t count;

  rep = ctx->Map.rep;

  switch ( index ) {
    case 1:
      count = ScoreObjectReqFree_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep / ScoreObjectReqFree_GetRepresentativeCountOf( ctx, 3 );

    case 3:
      count = ScoreObjectReqFree_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep % ScoreObjectReqFree_GetRepresentativeCountOf( ctx, 3 );

    default:
      break;
  }

  count = ScoreObjectReqFree_GetRepresentativeCountOf( ctx, index );

  if ( rep < count ) {
    return rep;
  }

  return count - 1;
}

static size_t ScoreObjectReqFree_GetRepresentativeCount(
  const ScoreObjectReqFree_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 6; ++i ) {
    size_t count_of_condition;

    count_of_condition = ScoreObjectReqFree_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  if ( ScoreObjectReqFree_GetProductCount_0( ctx ) > count ) {
    count = ScoreObjectReqFree_GetProductCount_0( ctx );
  }

  return count;
}

static ScoreObjectReqFree_Pre_Unlimited_Yes_Rep
ScoreObjectReqFree_Pre_Unlimited_Yes_GetRepresentative(
  const ScoreObjectReqFree_Context *ctx
)
{
  return (
    ScoreObjectReqFree_Pre_Unlimited_Yes_Rep
  ) ScoreObjectReqFree_GetRepresentative( ctx, 1 );
}

static ScoreObjectReqFree_Pre_Exceeded_Yes_Rep
ScoreObjectReqFree_Pre_Exceeded_Yes_GetRepresentative(
  const ScoreObjectReqFree_Context *ctx
)
{
  return (
    ScoreObjectReqFree_Pre_Exceeded_Yes_Rep
  ) ScoreObjectReqFree_GetRepresentative( ctx, 3 );
}

static ScoreObjectReqFree_Pre_Exceeded_No_Rep
ScoreObjectReqFree_Pre_Exceeded_No_GetRepresentative(
  const ScoreObjectReqFree_Context *ctx
)
{
  return (
    ScoreObjectReqFree_Pre_Exceeded_No_Rep
  ) ScoreObjectReqFree_GetRepresentative( ctx, 3 );
}

static const uint8_t ScoreObjectReqFree_PreRepBase[] = { 0, 3, 8, 11, 15, 18 };

static const uint8_t ScoreObjectReqFree_PreRepStates[] = { 2, 2, 2, 2, 2, 3 };

static void ScoreObjectReqFree_ResetRepresentatives(
  ScoreObjectReqFree_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 22; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void ScoreObjectReqFree_MarkRepresentatives(
  ScoreObjectReqFree_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 6; ++i ) {
    size_t rep;

    rep = ScoreObjectReqFree_PreRepBase[ i ] +
          ScoreObjectReqFree_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          ScoreObjectReqFree_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void ScoreObjectReqFree_CheckRepresentatives(
  const ScoreObjectReqFree_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 6; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = ScoreObjectReqFree_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ ScoreObjectReqFree_PreRepBase[ i ] ];

    for ( state = 0; state < ScoreObjectReqFree_PreRepStates[ i ]; ++state ) {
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
            ScoreObjectReqFree_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef ScoreObjectReqFree_Context Context;

/*
 * The timer manager initializes the object class of the timers, if the
 * application references rtems_timer_create().
 */
RTEMS_USED static rtems_status_code ( *const timer_create_reference )(
  rtems_name,
  rtems_id *
) = rtems_timer_create;

static bool IsInactive( const Context *ctx )
{
  const Chain_Node *node;
  const Chain_Node *tail;
  bool              found;

  _Objects_Allocator_lock();
  node = _Chain_Immutable_first( &ctx->info->Inactive );
  tail = _Chain_Immutable_tail( &ctx->info->Inactive );
  found = false;

  while ( node != tail && !found ) {
    found = ( node == &ctx->object->Node );
    node = _Chain_Immutable_next( node );
  }

  _Objects_Allocator_unlock();

  return found;
}

static size_t FindObjectInBlock( const Context *ctx, size_t block )
{
  size_t i;

  for ( i = 0; i < ctx->objects.count; ++i ) {
    const Objects_Control *object;

    object = ctx->objects.objects[ i ];

    if (
      object != NULL && TxObjectsGetBlock( ctx->info, object->id ) == block
    ) {
      return i;
    }
  }

  T_unreachable();
}

static bool IsClassOfSize( const Context *ctx )
{
  return _Objects_Is_auto_extend( ctx->info ) &&
         ( ctx->info->objects_per_block <= 2 ) == ctx->small;
}

static size_t GetGroupBlock( const Context *ctx, size_t group )
{
  return TxObjectsGetBlock( ctx->info, ctx->objects.objects[ group ]->id );
}

/*
 * Each group is the index of the first object of an allocation block which
 * the test added.  Sort the groups by the object indexes of their blocks.
 */
static void GetGroups( const Context *ctx, size_t first, size_t group[ 3 ] )
{
  size_t n;
  size_t i;

  n = ctx->info->objects_per_block;

  for ( i = 0; i < 3; ++i ) {
    size_t g;
    size_t j;

    g = first + i * n;
    j = i;

    while (
      j > 0 && GetGroupBlock( ctx, group[ j - 1 ] ) > GetGroupBlock( ctx, g )
    ) {
      group[ j ] = group[ j - 1 ];
      --j;
    }

    group[ j ] = g;
  }
}

static void FreeSome(
  Context *ctx,
  size_t   first,
  size_t   count,
  size_t   skip,
  size_t  *remaining
)
{
  size_t i;

  for ( i = first; i < first + count && *remaining > 0; ++i ) {
    if ( i != skip && ctx->objects.objects[ i ] != NULL ) {
      TxObjectsFreeAt( &ctx->objects, i );
      --*remaining;
    }
  }
}

static void FreeInFirstBlock(
  Context *ctx,
  size_t   count,
  size_t   skip,
  size_t  *remaining
)
{
  size_t i;

  for ( i = 0; i < count && *remaining > 0; ++i ) {
    const Objects_Control *object;

    object = ctx->objects.objects[ i ];

    if (
      i != skip && object != NULL &&
      TxObjectsGetBlock( ctx->info, object->id ) == 0
    ) {
      TxObjectsFreeAt( &ctx->objects, i );
      --*remaining;
    }
  }
}

static size_t GetInactiveBefore( const Context *ctx )
{
  size_t n;
  size_t threshold;
  size_t inactive;

  n = ctx->info->objects_per_block;
  threshold = n + n / 2;

  switch ( ctx->exceeded ) {
    case EXCEEDED_YES_BOUND:
      return threshold;
    case EXCEEDED_NO_BOUND:
      return threshold - 1;
    default:
      break;
  }

  inactive = 0;

  if ( ctx->rest_inactive ) {
    inactive += n - 1;
  }

  if ( ctx->empty != EMPTY_NONE ) {
    inactive += n;
  }

  return inactive;
}

static void ArrangeUnlimited( Context *ctx )
{
  size_t n;
  size_t first;
  size_t group[ 3 ];
  size_t own;
  size_t empty;
  size_t x;
  size_t remaining;
  size_t i;

  /*
   * Allocate all inactive objects and three more allocation blocks.  The
   * object belongs to the first block or to one of the new blocks.  The
   * new block of the state Lower or Higher receives only inactive objects.
   * Each other new block keeps one active object.  The other inactive
   * objects come from these blocks and from the first block.  The number of
   * inactive objects stays at or below the threshold, so no shrink happens.
   */
  TxObjectsFillInactive( &ctx->objects );
  n = ctx->info->objects_per_block;
  first = ctx->objects.count;
  TxObjectsAddBlocks( &ctx->objects, 3 );
  GetGroups( ctx, first, group );
  own = SIZE_MAX;
  empty = SIZE_MAX;

  if ( ctx->block == BLOCK_FIRST ) {
    x = FindObjectInBlock( ctx, 0 );

    if ( ctx->empty == EMPTY_HIGHER ) {
      empty = group[ 0 ];
    }
  } else {
    if ( ctx->empty == EMPTY_LOWER ) {
      empty = group[ 0 ];
      own = group[ 1 ];
    } else {
      own = group[ 0 ];

      if ( ctx->empty == EMPTY_HIGHER ) {
        empty = group[ 1 ];
      }
    }

    x = own;
  }

  remaining = GetInactiveBefore( ctx );

  if ( empty != SIZE_MAX ) {
    FreeSome( ctx, empty, n, SIZE_MAX, &remaining );
  }

  if ( ctx->rest_inactive ) {
    FreeSome( ctx, own, n, x, &remaining );
  }

  for ( i = 0; i < 3; ++i ) {
    if ( group[ i ] != own && group[ i ] != empty ) {
      FreeSome( ctx, group[ i ], n - 1, SIZE_MAX, &remaining );
    }
  }

  FreeInFirstBlock( ctx, first, x, &remaining );
  T_quiet_eq_sz( remaining, 0 );
  T_quiet_eq_sz(
    TxObjectsCountInactive( ctx->info ),
    GetInactiveBefore( ctx )
  );
  ctx->object = ctx->objects.objects[ x ];
  ctx->objects.objects[ x ] = NULL;
}

static void Arrange( Context *ctx )
{
  _Objects_Allocator_lock();
  TxObjectsStart( &ctx->objects, ctx->info );

  if ( ctx->kind == CLASS_MINIMAL ) {
    TxObjectsInitializeMinimal( ctx->info, NULL, NULL );
  }

  if ( ctx->unlimited ) {
    ArrangeUnlimited( ctx );
  } else {
    TxObjectsFill( &ctx->objects );
    ctx->object = ctx->objects.objects[ 0 ];
    ctx->objects.objects[ 0 ] = NULL;
  }

  ctx->object_block = TxObjectsGetBlock( ctx->info, ctx->object->id );

  if ( ctx->kind == CLASS_TASK ) {
    Thread_Control *thread;

    /* The free of a thread returns its thread queue heads */
    thread = (Thread_Control *) ctx->object;

    if ( thread->Wait.spare_heads != NULL ) {
      _Freechain_Push(
        &_RTEMS_tasks_Information.Thread_queue_heads.Free,
        thread->Wait.spare_heads
      );
      thread->Wait.spare_heads = NULL;
    }
  }

  _Objects_Allocator_unlock();
}

static void ScoreObjectReqFree_Pre_Size_Prepare(
  ScoreObjectReqFree_Context *ctx,
  ScoreObjectReqFree_Pre_Size state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Pre_Size_Large: {
      /*
       * While the number of objects of an allocation block of the object class
       * is greater than two.
       */
      ctx->small = false;
      break;
    }

    case ScoreObjectReqFree_Pre_Size_Small: {
      /*
       * While the number of objects of an allocation block of the object class
       * is less than or equal to two.
       */
      ctx->small = true;
      break;
    }

    case ScoreObjectReqFree_Pre_Size_NA:
      break;
  }
}

static void ScoreObjectReqFree_Pre_Unlimited_Prepare(
  ScoreObjectReqFree_Context      *ctx,
  ScoreObjectReqFree_Pre_Unlimited state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Pre_Unlimited_Yes: {
      /*
       * While the object class is in unlimited mode.
       */
      switch (
        ScoreObjectReqFree_Pre_Unlimited_Yes_GetRepresentative( ctx )
      ) {
        case ScoreObjectReqFree_Pre_Unlimited_Yes_Task: {
          ctx->kind = CLASS_TASK;
          ctx->info = &_RTEMS_tasks_Information.Objects;

          if ( !IsClassOfSize( ctx ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case ScoreObjectReqFree_Pre_Unlimited_Yes_Timer: {
          ctx->kind = CLASS_TIMER;
          ctx->info = &_Timer_Information;

          if ( !IsClassOfSize( ctx ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case ScoreObjectReqFree_Pre_Unlimited_Yes_Minimal: {
          ctx->kind = CLASS_MINIMAL;

          if ( ctx->small ) {
            ctx->info = &TxSmallUnlimited_Information;
          } else {
            ctx->info = &TxMinimalUnlimited_Information;
          }

          /*
           * The application configuration provides the fallback of the RTEMS
           * Workspace to the C Program Heap, if an object class of the
           * configuration is in unlimited mode.
           */
          if ( !_Workspace_Has_fallback ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }
      }

      ctx->unlimited = true;
      break;
    }

    case ScoreObjectReqFree_Pre_Unlimited_No: {
      /*
       * While the object class is not in unlimited mode.
       */
      ctx->unlimited = false;
      ctx->kind = CLASS_MINIMAL;
      ctx->info = &TxMinimalLimited_Information;
      break;
    }

    case ScoreObjectReqFree_Pre_Unlimited_NA:
      break;
  }
}

static void ScoreObjectReqFree_Pre_Block_Prepare(
  ScoreObjectReqFree_Context  *ctx,
  ScoreObjectReqFree_Pre_Block state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Pre_Block_First: {
      /*
       * While the object belongs to the first allocation block of the object
       * class.
       */
      ctx->block = BLOCK_FIRST;
      break;
    }

    case ScoreObjectReqFree_Pre_Block_Extension: {
      /*
       * While the object belongs to an allocation block of the object class
       * other than the first one.
       */
      ctx->block = BLOCK_EXTENSION;
      break;
    }

    case ScoreObjectReqFree_Pre_Block_NA:
      break;
  }
}

static void ScoreObjectReqFree_Pre_Exceeded_Prepare(
  ScoreObjectReqFree_Context     *ctx,
  ScoreObjectReqFree_Pre_Exceeded state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Pre_Exceeded_Yes: {
      /*
       * While the number of inactive objects of the object class plus one is
       * greater than one and a half times the number of objects of an
       * allocation block.
       */
      switch ( ScoreObjectReqFree_Pre_Exceeded_Yes_GetRepresentative( ctx ) ) {
        case ScoreObjectReqFree_Pre_Exceeded_Yes_Bound: {
          ctx->exceeded = EXCEEDED_YES_BOUND;
          break;
        }
      }
      break;
    }

    case ScoreObjectReqFree_Pre_Exceeded_No: {
      /*
       * While the number of inactive objects of the object class plus one is
       * less than or equal to one and a half times the number of objects of an
       * allocation block.
       */
      switch ( ScoreObjectReqFree_Pre_Exceeded_No_GetRepresentative( ctx ) ) {
        case ScoreObjectReqFree_Pre_Exceeded_No_Bound: {
          ctx->exceeded = EXCEEDED_NO_BOUND;
          break;
        }

        case ScoreObjectReqFree_Pre_Exceeded_No_Low: {
          ctx->exceeded = EXCEEDED_NO_LOW;
          break;
        }
      }
      break;
    }

    case ScoreObjectReqFree_Pre_Exceeded_NA:
      break;
  }
}

static void ScoreObjectReqFree_Pre_Rest_Prepare(
  ScoreObjectReqFree_Context *ctx,
  ScoreObjectReqFree_Pre_Rest state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Pre_Rest_Inactive: {
      /*
       * While each object of the allocation block of the object other than the
       * object is an inactive object.
       */
      ctx->rest_inactive = true;
      break;
    }

    case ScoreObjectReqFree_Pre_Rest_Active: {
      /*
       * While an object of the allocation block of the object other than the
       * object is not an inactive object.
       */
      ctx->rest_inactive = false;
      break;
    }

    case ScoreObjectReqFree_Pre_Rest_NA:
      break;
  }
}

static void ScoreObjectReqFree_Pre_Empty_Prepare(
  ScoreObjectReqFree_Context  *ctx,
  ScoreObjectReqFree_Pre_Empty state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Pre_Empty_None: {
      /*
       * While no allocation block other than the first one and other than the
       * one of the object contains only inactive objects.
       */
      ctx->empty = EMPTY_NONE;
      break;
    }

    case ScoreObjectReqFree_Pre_Empty_Lower: {
      /*
       * While an allocation block other than the first one contains only
       * inactive objects, and its object indexs are less than the object index
       * of the object.
       */
      ctx->empty = EMPTY_LOWER;
      break;
    }

    case ScoreObjectReqFree_Pre_Empty_Higher: {
      /*
       * While an allocation block other than the first one contains only
       * inactive objects, and its object indexs are greater than the object
       * index of the object.
       */
      ctx->empty = EMPTY_HIGHER;
      break;
    }

    case ScoreObjectReqFree_Pre_Empty_NA:
      break;
  }
}

static void ScoreObjectReqFree_Post_Object_Check(
  ScoreObjectReqFree_Context    *ctx,
  ScoreObjectReqFree_Post_Object state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Post_Object_Inactive: {
      /*
       * The object shall be an inactive object of the object class.
       */
      T_true( IsInactive( ctx ) );
      break;
    }

    case ScoreObjectReqFree_Post_Object_Released: {
      /*
       * The object shall be no object of the object class.
       */
      T_false( IsInactive( ctx ) );
      T_null( ctx->info->object_blocks[ ctx->object_block ] );
      break;
    }

    case ScoreObjectReqFree_Post_Object_NA:
      break;
  }
}

static void ScoreObjectReqFree_Post_Inactive_Check(
  ScoreObjectReqFree_Context      *ctx,
  ScoreObjectReqFree_Post_Inactive state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Post_Inactive_PlusOne: {
      /*
       * The number of inactive objects of the object class shall be increased
       * by one.
       */
      T_eq_sz( TxObjectsCountInactive( ctx->info ), ctx->inactive_before + 1 );
      break;
    }

    case ScoreObjectReqFree_Post_Inactive_PlusOneMinusBlock: {
      /*
       * The number of inactive objects of the object class shall be increased
       * by one and decreased by the number of objects of an allocation block.
       */
      T_eq_sz(
        TxObjectsCountInactive( ctx->info ),
        ctx->inactive_before + 1 - ctx->info->objects_per_block
      );
      break;
    }

    case ScoreObjectReqFree_Post_Inactive_NA:
      break;
  }
}

static void ScoreObjectReqFree_Post_Memory_Check(
  ScoreObjectReqFree_Context    *ctx,
  ScoreObjectReqFree_Post_Memory state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Post_Memory_Block: {
      /*
       * The memory which the RTEMS Workspace and the C Program Heap allocated
       * shall be decreased by the memory of one allocation block.
       */
      uint64_t block_size;
      uint64_t freed;

      /* The heap may add an overhead to the size of an allocated block */
      block_size = (uint64_t) ctx->info->objects_per_block *
                   ctx->info->object_size;
      freed = ctx->allocated_before - TxObjectsGetAllocatedSize();
      T_ge_u64( freed, block_size );
      T_lt_u64( freed, 2 * block_size );
      break;
    }

    case ScoreObjectReqFree_Post_Memory_Nop: {
      /*
       * The memory which the RTEMS Workspace and the C Program Heap allocated
       * shall be unchanged.
       */
      T_eq_u64( TxObjectsGetAllocatedSize(), ctx->allocated_before );
      break;
    }

    case ScoreObjectReqFree_Post_Memory_NA:
      break;
  }
}

static void ScoreObjectReqFree_Post_Maximum_Check(
  ScoreObjectReqFree_Context     *ctx,
  ScoreObjectReqFree_Post_Maximum state
)
{
  switch ( state ) {
    case ScoreObjectReqFree_Post_Maximum_Nop: {
      /*
       * The maximum number of objects of the object class shall be unchanged.
       */
      T_eq_u32( _Objects_Get_maximum_index( ctx->info ), ctx->maximum_before );
      break;
    }

    case ScoreObjectReqFree_Post_Maximum_NA:
      break;
  }
}

static void ScoreObjectReqFree_Setup( void )
{
  _Objects_Allocator_lock();
  TxObjectsInitializeMinimal( &TxMinimalLimited_Information, NULL, NULL );
  TxObjectsInitializeMinimal( &TxMinimalUnlimited_Information, NULL, NULL );
  TxObjectsInitializeMinimal( &TxSmallUnlimited_Information, NULL, NULL );
  _Objects_Allocator_unlock();
}

static void ScoreObjectReqFree_Setup_Wrap( void *arg )
{
  ScoreObjectReqFree_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  ScoreObjectReqFree_Setup();
}

static void ScoreObjectReqFree_Teardown( ScoreObjectReqFree_Context *ctx )
{
  WorkspaceAllocationFailWhen( 0 );
  _Objects_Allocator_lock();
  TxObjectsFreeAll( &ctx->objects );
  TxObjectsInitializeMinimal( &TxMinimalLimited_Information, NULL, NULL );
  TxObjectsInitializeMinimal( &TxMinimalUnlimited_Information, NULL, NULL );
  TxObjectsInitializeMinimal( &TxSmallUnlimited_Information, NULL, NULL );
  _Objects_Allocator_unlock();
}

static void ScoreObjectReqFree_Teardown_Wrap( void *arg )
{
  ScoreObjectReqFree_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  ScoreObjectReqFree_Teardown( ctx );
}

static void ScoreObjectReqFree_Prepare( ScoreObjectReqFree_Context *ctx )
{
  ctx->small = false;
  ctx->block = BLOCK_FIRST;
  ctx->rest_inactive = false;
  ctx->exceeded = EXCEEDED_NO_LOW;
  ctx->empty = EMPTY_NONE;
  ctx->object = NULL;
  ctx->objects.count = 0;
}

static void ScoreObjectReqFree_Action( ScoreObjectReqFree_Context *ctx )
{
  Arrange( ctx );
  ctx->maximum_before = _Objects_Get_maximum_index( ctx->info );
  ctx->inactive_before = TxObjectsCountInactive( ctx->info );
  ctx->allocated_before = TxObjectsGetAllocatedSize();

  _Objects_Allocator_lock();
  _Objects_Free( ctx->info, ctx->object );
  _Objects_Allocator_unlock();
}

static void ScoreObjectReqFree_Cleanup( ScoreObjectReqFree_Context *ctx )
{
  _Objects_Allocator_lock();
  TxObjectsFreeAll( &ctx->objects );

  if ( ctx->kind == CLASS_MINIMAL ) {
    TxObjectsInitializeMinimal( ctx->info, NULL, NULL );
  }

  _Objects_Allocator_unlock();
}

/* clang-format off */

static const ScoreObjectReqFree_Entry
ScoreObjectReqFree_Entries[] = {
  { 1, 0, 0, 0, 0, 0, 0, ScoreObjectReqFree_Post_Object_NA,
    ScoreObjectReqFree_Post_Inactive_NA, ScoreObjectReqFree_Post_Memory_NA,
    ScoreObjectReqFree_Post_Maximum_NA },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqFree_Post_Object_Inactive,
    ScoreObjectReqFree_Post_Inactive_PlusOne,
    ScoreObjectReqFree_Post_Memory_Nop, ScoreObjectReqFree_Post_Maximum_Nop },
  { 1, 0, 0, 0, 0, 1, 0, ScoreObjectReqFree_Post_Object_NA,
    ScoreObjectReqFree_Post_Inactive_NA, ScoreObjectReqFree_Post_Memory_NA,
    ScoreObjectReqFree_Post_Maximum_NA },
  { 0, 0, 0, 0, 0, 1, 0, ScoreObjectReqFree_Post_Object_Inactive,
    ScoreObjectReqFree_Post_Inactive_PlusOne,
    ScoreObjectReqFree_Post_Memory_Nop, ScoreObjectReqFree_Post_Maximum_Nop },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqFree_Post_Object_Inactive,
    ScoreObjectReqFree_Post_Inactive_PlusOneMinusBlock,
    ScoreObjectReqFree_Post_Memory_Block, ScoreObjectReqFree_Post_Maximum_Nop },
  { 0, 0, 0, 0, 0, 0, 0, ScoreObjectReqFree_Post_Object_Released,
    ScoreObjectReqFree_Post_Inactive_PlusOneMinusBlock,
    ScoreObjectReqFree_Post_Memory_Block, ScoreObjectReqFree_Post_Maximum_Nop },
  { 0, 0, 0, 0, 0, 1, 0, ScoreObjectReqFree_Post_Object_Inactive,
    ScoreObjectReqFree_Post_Inactive_PlusOneMinusBlock,
    ScoreObjectReqFree_Post_Memory_Block, ScoreObjectReqFree_Post_Maximum_Nop },
  { 1, 0, 0, 0, 0, 0, 0, ScoreObjectReqFree_Post_Object_NA,
    ScoreObjectReqFree_Post_Inactive_NA, ScoreObjectReqFree_Post_Memory_NA,
    ScoreObjectReqFree_Post_Maximum_NA },
  { 0, 1, 0, 1, 1, 1, 1, ScoreObjectReqFree_Post_Object_Inactive,
    ScoreObjectReqFree_Post_Inactive_PlusOne,
    ScoreObjectReqFree_Post_Memory_Nop, ScoreObjectReqFree_Post_Maximum_Nop }
};

static const uint8_t
ScoreObjectReqFree_Map[] = {
  3, 2, 6, 0, 2, 0, 3, 2, 3, 0, 2, 0, 5, 0, 0, 1, 4, 4, 1, 0, 0, 1, 1, 1, 8, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 2, 6, 0,
  2, 0, 3, 2, 3, 0, 2, 0, 5, 4, 5, 1, 4, 4, 1, 7, 7, 1, 1, 1, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t ScoreObjectReqFree_Scope( void *arg, char *buf, size_t n )
{
  ScoreObjectReqFree_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 6 ];
    size_t i;

    for ( i = 0; i < 6; ++i ) {
      pcd[ i ] = ScoreObjectReqFree_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 ScoreObjectReqFree_GetRepresentative( ctx, i );
    }

    return T_get_scope( ScoreObjectReqFree_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture ScoreObjectReqFree_Fixture = {
  .setup = ScoreObjectReqFree_Setup_Wrap,
  .stop = NULL,
  .teardown = ScoreObjectReqFree_Teardown_Wrap,
  .scope = ScoreObjectReqFree_Scope,
  .initial_context = &ScoreObjectReqFree_Instance
};

static inline ScoreObjectReqFree_Entry ScoreObjectReqFree_PopEntry(
  ScoreObjectReqFree_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return ScoreObjectReqFree_Entries[ ScoreObjectReqFree_Map[ index ] ];
}

static void ScoreObjectReqFree_SetPreConditionStates(
  ScoreObjectReqFree_Context *ctx
)
{
  if ( ctx->Map.entry.Pre_Size_NA ) {
    ctx->Map.pcs[ 0 ] = ScoreObjectReqFree_Pre_Size_NA;
  } else {
    ctx->Map.pcs[ 0 ] = ctx->Map.pci[ 0 ];
  }

  ctx->Map.pcs[ 1 ] = ctx->Map.pci[ 1 ];

  if ( ctx->Map.entry.Pre_Block_NA ) {
    ctx->Map.pcs[ 2 ] = ScoreObjectReqFree_Pre_Block_NA;
  } else {
    ctx->Map.pcs[ 2 ] = ctx->Map.pci[ 2 ];
  }

  if ( ctx->Map.entry.Pre_Exceeded_NA ) {
    ctx->Map.pcs[ 3 ] = ScoreObjectReqFree_Pre_Exceeded_NA;
  } else {
    ctx->Map.pcs[ 3 ] = ctx->Map.pci[ 3 ];
  }

  if ( ctx->Map.entry.Pre_Rest_NA ) {
    ctx->Map.pcs[ 4 ] = ScoreObjectReqFree_Pre_Rest_NA;
  } else {
    ctx->Map.pcs[ 4 ] = ctx->Map.pci[ 4 ];
  }

  if ( ctx->Map.entry.Pre_Empty_NA ) {
    ctx->Map.pcs[ 5 ] = ScoreObjectReqFree_Pre_Empty_NA;
  } else {
    ctx->Map.pcs[ 5 ] = ctx->Map.pci[ 5 ];
  }
}

static void ScoreObjectReqFree_TestVariant( ScoreObjectReqFree_Context *ctx )
{
  ScoreObjectReqFree_Pre_Size_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  ScoreObjectReqFree_Pre_Unlimited_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  ScoreObjectReqFree_Pre_Block_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  ScoreObjectReqFree_Pre_Exceeded_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  ScoreObjectReqFree_Pre_Rest_Prepare( ctx, ctx->Map.pcs[ 4 ] );
  ScoreObjectReqFree_Pre_Empty_Prepare( ctx, ctx->Map.pcs[ 5 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  ScoreObjectReqFree_Action( ctx );
  ScoreObjectReqFree_Post_Object_Check( ctx, ctx->Map.entry.Post_Object );
  ScoreObjectReqFree_Post_Inactive_Check( ctx, ctx->Map.entry.Post_Inactive );
  ScoreObjectReqFree_Post_Memory_Check( ctx, ctx->Map.entry.Post_Memory );
  ScoreObjectReqFree_Post_Maximum_Check( ctx, ctx->Map.entry.Post_Maximum );
}

/**
 * @fn void T_case_body_ScoreObjectReqFree( void )
 */
T_TEST_CASE_FIXTURE( ScoreObjectReqFree, &ScoreObjectReqFree_Fixture )
{
  ScoreObjectReqFree_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  ScoreObjectReqFree_ResetRepresentatives( ctx );

  for (
    ctx->Map.pci[ 0 ] = ScoreObjectReqFree_Pre_Size_Large;
    ctx->Map.pci[ 0 ] < ScoreObjectReqFree_Pre_Size_NA;
    ++ctx->Map.pci[ 0 ]
  ) {
    for (
      ctx->Map.pci[ 1 ] = ScoreObjectReqFree_Pre_Unlimited_Yes;
      ctx->Map.pci[ 1 ] < ScoreObjectReqFree_Pre_Unlimited_NA;
      ++ctx->Map.pci[ 1 ]
    ) {
      for (
        ctx->Map.pci[ 2 ] = ScoreObjectReqFree_Pre_Block_First;
        ctx->Map.pci[ 2 ] < ScoreObjectReqFree_Pre_Block_NA;
        ++ctx->Map.pci[ 2 ]
      ) {
        for (
          ctx->Map.pci[ 3 ] = ScoreObjectReqFree_Pre_Exceeded_Yes;
          ctx->Map.pci[ 3 ] < ScoreObjectReqFree_Pre_Exceeded_NA;
          ++ctx->Map.pci[ 3 ]
        ) {
          for (
            ctx->Map.pci[ 4 ] = ScoreObjectReqFree_Pre_Rest_Inactive;
            ctx->Map.pci[ 4 ] < ScoreObjectReqFree_Pre_Rest_NA;
            ++ctx->Map.pci[ 4 ]
          ) {
            for (
              ctx->Map.pci[ 5 ] = ScoreObjectReqFree_Pre_Empty_None;
              ctx->Map.pci[ 5 ] < ScoreObjectReqFree_Pre_Empty_NA;
              ++ctx->Map.pci[ 5 ]
            ) {
              ctx->Map.entry = ScoreObjectReqFree_PopEntry( ctx );

              if ( ctx->Map.entry.Skip ) {
                continue;
              }

              ScoreObjectReqFree_SetPreConditionStates( ctx );

              for (
                ctx->Map.rep = 0;
                ctx->Map.rep <
                ScoreObjectReqFree_GetRepresentativeCount( ctx );
                ++ctx->Map.rep
              ) {
                ctx->Map.skip_rep = false;
                ScoreObjectReqFree_Prepare( ctx );
                ScoreObjectReqFree_TestVariant( ctx );
                ScoreObjectReqFree_Cleanup( ctx );

                ScoreObjectReqFree_MarkRepresentatives( ctx );
              }
            }
          }
        }
      }
    }
  }

  ScoreObjectReqFree_CheckRepresentatives( ctx );
}

/** @} */
