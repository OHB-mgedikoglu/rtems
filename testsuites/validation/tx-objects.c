/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This source file contains the implementation of the functions to
 *   test the object allocation and the object free.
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

#include "tx-objects.h"

#include <rtems.h>
#include <rtems/malloc.h>
#include <rtems/rtems/tasksdata.h>
#include <rtems/score/address.h>
#include <rtems/score/chainimpl.h>
#include <rtems/score/freechainimpl.h>
#include <rtems/score/threadimpl.h>
#include <rtems/score/wkspace.h>

#include <rtems/test.h>

typedef struct {
  Objects_Control Object;
} TxMinimalControl;

OBJECTS_INFORMATION_DEFINE(
  TxMinimalLimited,
  OBJECTS_FAKE_OBJECTS_API,
  OBJECTS_FAKE_OBJECTS_NO_CLASS,
  TxMinimalControl,
  4,
  OBJECTS_NO_STRING_NAME,
  NULL
);

OBJECTS_INFORMATION_DEFINE(
  TxMinimalUnlimited,
  OBJECTS_FAKE_OBJECTS_API,
  OBJECTS_FAKE_OBJECTS_NO_CLASS,
  TxMinimalControl,
  OBJECTS_UNLIMITED_OBJECTS | TX_MINIMAL_PER_BLOCK,
  OBJECTS_NO_STRING_NAME,
  NULL
);

OBJECTS_INFORMATION_DEFINE(
  TxSmallUnlimited,
  OBJECTS_FAKE_OBJECTS_API,
  OBJECTS_FAKE_OBJECTS_NO_CLASS,
  TxMinimalControl,
  OBJECTS_UNLIMITED_OBJECTS | TX_SMALL_PER_BLOCK,
  OBJECTS_NO_STRING_NAME,
  NULL
);

static bool minimal_templates_saved;

static Objects_Information minimal_limited_template;

static Objects_Information minimal_unlimited_template;

static Objects_Information small_unlimited_template;

static Freechain_Control *GetTaskHeads( void )
{
  return &_RTEMS_tasks_Information.Thread_queue_heads.Free;
}

void TxObjectsStart( TxObjects *objects, Objects_Information *info )
{
  objects->info = info;
  objects->is_task = ( info == &_RTEMS_tasks_Information.Objects );
  objects->count = 0;
}

Objects_Control *TxObjectsAllocate( TxObjects *objects )
{
  Objects_Control *object;

  object = _Objects_Allocate_unprotected( objects->info );

  if ( object != NULL && objects->is_task ) {
    Thread_Control *thread;

    thread = (Thread_Control *) object;

    if ( _Chain_Is_empty( &GetTaskHeads()->Free ) ) {
      thread->Wait.spare_heads = NULL;
    } else {
      thread->Wait.spare_heads = _Freechain_Pop( GetTaskHeads() );
    }
  }

  return object;
}

void TxObjectsFree( TxObjects *objects, Objects_Control *object )
{
  if ( objects->is_task ) {
    Thread_Control *thread;

    thread = (Thread_Control *) object;

    if ( thread->Wait.spare_heads != NULL ) {
      _Freechain_Push( GetTaskHeads(), thread->Wait.spare_heads );
    }
  }

  _Objects_Free( objects->info, object );
}

void TxObjectsAdd( TxObjects *objects )
{
  Objects_Control *object;

  object = TxObjectsAllocate( objects );
  T_assert_not_null( object );
  T_assert_lt_sz( objects->count, TX_OBJECT_COUNT );
  objects->objects[ objects->count ] = object;
  ++objects->count;
}

void TxObjectsFreeAt( TxObjects *objects, size_t i )
{
  T_assert_lt_sz( i, objects->count );
  T_assert_not_null( objects->objects[ i ] );
  TxObjectsFree( objects, objects->objects[ i ] );
  objects->objects[ i ] = NULL;
}

void TxObjectsFill( TxObjects *objects )
{
  while (
    !_Chain_Is_empty( &objects->info->Inactive ) ||
    TxObjectsHasReleasedBlock( objects->info )
  ) {
    TxObjectsAdd( objects );
  }
}

void TxObjectsFillInactive( TxObjects *objects )
{
  while ( !_Chain_Is_empty( &objects->info->Inactive ) ) {
    TxObjectsAdd( objects );
  }
}

void TxObjectsAddBlocks( TxObjects *objects, size_t count )
{
  size_t i;

  for ( i = 0; i < count * objects->info->objects_per_block; ++i ) {
    TxObjectsAdd( objects );
  }
}

void TxObjectsFreeAll( TxObjects *objects )
{
  size_t i;

  for ( i = objects->count; i > 0; --i ) {
    if ( objects->objects[ i - 1 ] != NULL ) {
      TxObjectsFreeAt( objects, i - 1 );
    }
  }

  objects->count = 0;
}

size_t TxObjectsCountInactive( const Objects_Information *info )
{
  const Chain_Node *node;
  const Chain_Node *tail;
  size_t            count;

  _Objects_Allocator_lock();
  node = _Chain_Immutable_first( &info->Inactive );
  tail = _Chain_Immutable_tail( &info->Inactive );
  count = 0;

  while ( node != tail ) {
    ++count;
    node = _Chain_Immutable_next( node );
  }

  _Objects_Allocator_unlock();

  return count;
}

size_t TxObjectsGetBlockCount( const Objects_Information *info )
{
  if ( info->objects_per_block == 0 ) {
    return 1;
  }

  return _Objects_Get_maximum_index( info ) / info->objects_per_block;
}

size_t TxObjectsGetBlock( const Objects_Information *info, Objects_Id id )
{
  if ( info->objects_per_block == 0 ) {
    return 0;
  }

  return ( _Objects_Get_index( id ) - OBJECTS_INDEX_MINIMUM ) /
         info->objects_per_block;
}

bool TxObjectsHasReleasedBlock( const Objects_Information *info )
{
  size_t count;
  size_t block;

  if ( info->object_blocks == NULL ) {
    return false;
  }

  count = TxObjectsGetBlockCount( info );

  for ( block = 1; block < count; ++block ) {
    if ( info->object_blocks[ block ] == NULL ) {
      return true;
    }
  }

  return false;
}

static bool IsOnChain( const Chain_Control *chain, const Chain_Node *node )
{
  const Chain_Node *current;
  const Chain_Node *tail;

  current = _Chain_Immutable_first( chain );
  tail = _Chain_Immutable_tail( chain );

  while ( current != tail ) {
    if ( current == node ) {
      return true;
    }

    current = _Chain_Immutable_next( current );
  }

  return false;
}

bool TxObjectsIsFreed( const Objects_Information *info, Objects_Id id )
{
  Objects_Maximum        index;
  Objects_Maximum        objects_per_block;
  const Objects_Control *object;
  bool                   freed;

  if (
    ( id & ~OBJECTS_INDEX_MASK ) != ( info->maximum_id & ~OBJECTS_INDEX_MASK )
  ) {
    return false;
  }

  index = _Objects_Get_index( id );

  if (
    index < OBJECTS_INDEX_MINIMUM || index > _Objects_Get_maximum_index( info )
  ) {
    return false;
  }

  index -= OBJECTS_INDEX_MINIMUM;
  objects_per_block = info->objects_per_block;
  _Objects_Allocator_lock();

  if ( objects_per_block == 0 || index < objects_per_block ) {
    object = _Addresses_Add_offset(
      info->initial_objects,
      (uintptr_t) index * info->object_size
    );
    freed = IsOnChain( &info->Inactive, &object->Node );
  } else {
    const Objects_Control *object_block;

    object_block = info->object_blocks[ index / objects_per_block ];

    if ( object_block == NULL ) {
      freed = true;
    } else {
      object = _Addresses_Add_offset(
        object_block,
        (uintptr_t) ( index % objects_per_block ) * info->object_size
      );
      freed = IsOnChain( &info->Inactive, &object->Node );
    }
  }

  _Objects_Allocator_unlock();

  return freed;
}

uint64_t TxObjectsGetAllocatedSize( void )
{
  rtems_heap_statistics workspace;
  rtems_heap_statistics malloc_heap;
  bool                  ok;
  int                   eno;

  ok = rtems_workspace_get_statistics( &workspace );
  T_quiet_true( ok );
  eno = malloc_get_statistics( &malloc_heap );
  T_quiet_eq_int( eno, 0 );

  return workspace.lifetime_allocated - workspace.lifetime_freed +
         malloc_heap.lifetime_allocated - malloc_heap.lifetime_freed;
}

size_t TxObjectsCountFreeHeads( void )
{
  const Chain_Node *node;
  const Chain_Node *tail;
  size_t            count;

  _Objects_Allocator_lock();
  node = _Chain_Immutable_first( &GetTaskHeads()->Free );
  tail = _Chain_Immutable_tail( &GetTaskHeads()->Free );
  count = 0;

  while ( node != tail ) {
    ++count;
    node = _Chain_Immutable_next( node );
  }

  _Objects_Allocator_unlock();

  return count;
}

bool TxObjectsIsFreeHeads( const void *heads )
{
  const Chain_Node *node;
  const Chain_Node *tail;
  bool              found;

  _Objects_Allocator_lock();
  node = _Chain_Immutable_first( &GetTaskHeads()->Free );
  tail = _Chain_Immutable_tail( &GetTaskHeads()->Free );
  found = false;

  while ( node != tail && !found ) {
    found = ( node == heads );
    node = _Chain_Immutable_next( node );
  }

  _Objects_Allocator_unlock();

  return found;
}

const void *TxObjectsGetFirstFreeHeads( void )
{
  const void *heads;

  _Objects_Allocator_lock();

  if ( _Chain_Is_empty( &GetTaskHeads()->Free ) ) {
    heads = NULL;
  } else {
    heads = _Chain_Immutable_first( &GetTaskHeads()->Free );
  }

  _Objects_Allocator_unlock();

  return heads;
}

static void BuildInactiveChain( Objects_Information *info )
{
  Objects_Id       api_class_and_node;
  Objects_Maximum  maximum;
  Objects_Maximum  index;
  Objects_Control *object;

  api_class_and_node = info->maximum_id & ~OBJECTS_INDEX_MASK;
  maximum = _Objects_Get_maximum_index( info );
  object = info->initial_objects;
  _Chain_Initialize_empty( &info->Inactive );

  for ( index = OBJECTS_INDEX_MINIMUM; index <= maximum; ++index ) {
    object->id = api_class_and_node |
                 ( (Objects_Id) index << OBJECTS_INDEX_START_BIT );
    _Chain_Initialize_node( &object->Node );
    _Chain_Append_unprotected( &info->Inactive, &object->Node );
    object = _Addresses_Add_offset( object, info->object_size );
  }
}

void TxObjectsInitializeMinimal(
  Objects_Information *info,
  const void          *ignored_block,
  const void          *ignored_table
)
{
  if ( !minimal_templates_saved ) {
    minimal_templates_saved = true;
    minimal_limited_template = TxMinimalLimited_Information;
    minimal_unlimited_template = TxMinimalUnlimited_Information;
    small_unlimited_template = TxSmallUnlimited_Information;
  }

  if ( info->object_blocks != NULL ) {
    size_t count;
    size_t block;

    count = TxObjectsGetBlockCount( info );

    for ( block = 1; block < count; ++block ) {
      Objects_Control *object_block;

      object_block = info->object_blocks[ block ];

      if ( object_block != NULL && object_block != ignored_block ) {
        _Workspace_Free( object_block );
      }
    }

    if ( info->object_blocks != ignored_table ) {
      _Workspace_Free( info->object_blocks );
    }
  }

  if ( info == &TxMinimalLimited_Information ) {
    *info = minimal_limited_template;
  } else if ( info == &TxSmallUnlimited_Information ) {
    *info = small_unlimited_template;
  } else {
    *info = minimal_unlimited_template;
  }

  BuildInactiveChain( info );
}
