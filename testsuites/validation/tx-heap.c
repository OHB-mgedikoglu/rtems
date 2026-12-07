/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This source file contains the implementation of the functions to
 *   test the heaps.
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

#include "tx-heap.h"
#include "tx-support.h"

#include <rtems/malloc.h>
#include <rtems/score/heapinfo.h>
#include <rtems/score/isrlevel.h>
#include <rtems/score/sysstate.h>
#include <rtems/score/wkspace.h>

#include <string.h>

#include <rtems/test.h>

static char heap_area[ HEAP_AREA_SIZE ] RTEMS_ALIGNED( RBHEAP_SLAB_SIZE );

void HeapInstall( HeapContext *ctx )
{
  memcpy( &ctx->heap_before, &_Malloc_Heap, sizeof( ctx->heap_before ) );
  HeapReset( ctx );
}

void HeapInitialize( RBHeap_Control *heap )
{
  bool ok;

  ok = _RBHeap_Initialize( heap, heap_area, sizeof( heap_area ) );
  T_quiet_true( ok );
}

void HeapReset( HeapContext *ctx )
{
  (void) ctx;
  HeapInitialize( &_Malloc_Heap );
}

void HeapRestore( const HeapContext *ctx )
{
  memcpy( &_Malloc_Heap, &ctx->heap_before, sizeof( _Malloc_Heap ) );
}

void WorkspaceInstall( HeapContext *ctx )
{
  memcpy(
    &ctx->workspace_before,
    &_Workspace_RBHeap,
    sizeof( ctx->workspace_before )
  );
  WorkspaceReset( ctx );
}

void WorkspaceReset( HeapContext *ctx )
{
  bool ok;

  (void) ctx;
  ok = _RBHeap_Initialize( &_Workspace_RBHeap, heap_area, sizeof( heap_area ) );
  T_quiet_true( ok );
}

void WorkspaceRestore( const HeapContext *ctx )
{
  memcpy(
    &_Workspace_RBHeap,
    &ctx->workspace_before,
    sizeof( _Workspace_RBHeap )
  );
}

void *HeapGetArea( void )
{
  return heap_area;
}

uintptr_t HeapGetLargestFreeSize( const RBHeap_Control *heap )
{
  Heap_Information_block info;

  _RBHeap_Get_information( heap, &info );
  return info.Free.largest;
}

uintptr_t HeapGetLargestAllocatableSize( const RBHeap_Control *heap )
{
  uintptr_t size;

  size = HeapGetLargestFreeSize( heap );

  if ( size > RBHEAP_GUARD_SIZE ) {
    return size - RBHEAP_GUARD_SIZE;
  }

  return 0;
}

void HeapExhaust( RBHeap_Control *heap )
{
  uintptr_t size;

  while ( ( size = HeapGetLargestAllocatableSize( heap ) ) > 0 ) {
    if ( _RBHeap_Allocate( heap, size ) == NULL ) {
      break;
    }
  }

  while ( _RBHeap_Allocate( heap, 1 ) != NULL ) {
    /* Allocate the remaining memory */
  }
}

uintptr_t HeapFitAlignment( uintptr_t alignment )
{
  if ( alignment == 0 || ( alignment & ( alignment - 1 ) ) != 0 ) {
    return RBHEAP_ALIGNMENT;
  }

  return alignment;
}

void HeapLeaveFreeBlock(
  RBHeap_Control *heap,
  uintptr_t       size,
  uintptr_t       alignment
)
{
  void *block;

  block = _RBHeap_Allocate_aligned( heap, size, alignment );
  HeapExhaust( heap );

  if ( block != NULL ) {
    T_quiet_true( _RBHeap_Free( heap, block ) );
  }
}

size_t HeapExhaustAndRecord(
  RBHeap_Control *heap,
  void          **blocks,
  size_t          max
)
{
  size_t    n;
  uintptr_t size;

  if ( max == 0 ) {
    return 0;
  }

  /* The exhaustion surrounds the first block with used blocks */
  blocks[ 0 ] = _RBHeap_Allocate( heap, 16 * RBHEAP_MIN_SIZE );

  if ( blocks[ 0 ] == NULL ) {
    return 0;
  }

  n = 1;

  while ( n < max && ( size = HeapGetLargestAllocatableSize( heap ) ) > 0 ) {
    blocks[ n ] = _RBHeap_Allocate( heap, size );

    if ( blocks[ n ] == NULL ) {
      break;
    }

    ++n;
  }

  while ( n < max ) {
    blocks[ n ] = _RBHeap_Allocate( heap, 1 );

    if ( blocks[ n ] == NULL ) {
      break;
    }

    ++n;
  }

  return n;
}

bool HeapUseUpSpare(
  RBHeap_Control *heap,
  void           *small,
  char           *reserve,
  size_t          reserve_size
)
{
  size_t    offset;
  uintptr_t old_size;

  offset = 0;

  while ( heap->spare >= 2 && offset + 128 <= reserve_size ) {
    if ( !_RBHeap_Extend( heap, &reserve[ offset ], 64 ) ) {
      return false;
    }

    offset += 128;
  }

  /* The free rest of the shrunk block takes the last spare descriptor */
  if (
    heap->spare == 1 &&
    _RBHeap_Resize( heap, small, RBHEAP_MIN_SIZE, &old_size ) !=
      RBHEAP_RESIZE_SUCCESSFUL
  ) {
    return false;
  }

  return heap->spare == 0;
}

void HeapFreeRecorded( RBHeap_Control *heap, void **blocks, size_t n )
{
  while ( n > 0 ) {
    --n;
    T_quiet_true( _RBHeap_Free( heap, blocks[ n ] ) );
  }
}

void HeapTakeSnapshot( const RBHeap_Control *heap, HeapSnapshot *snapshot )
{
  Heap_Statistics stats;

  _RBHeap_Get_statistics( heap, &stats );
  snapshot->used_blocks = stats.used_blocks;
  snapshot->free_blocks = stats.free_blocks;
  snapshot->free_size = stats.free_size;
}

void HeapCheckSnapshot(
  const RBHeap_Control *heap,
  const HeapSnapshot   *snapshot
)
{
  HeapSnapshot now;

  HeapTakeSnapshot( heap, &now );
  T_eq_u32( now.used_blocks, snapshot->used_blocks );
  T_eq_u32( now.free_blocks, snapshot->free_blocks );
  T_eq_uptr( now.free_size, snapshot->free_size );
}

static const RBHeap_Control heap_static =
  RBHEAP_INITIALIZER( "C Program Heap" );

static RBHeap_Control heap_saved;

static void HeapCallInState(
  System_state_Codes state,
  void            ( *handler )( void * ),
  void              *arg
)
{
  ISR_Level level;

  _ISR_Local_disable( level );
  _System_state_Set( state );
  ( *handler )( arg );
  _System_state_Set( SYSTEM_STATE_UP );
  _ISR_Local_enable( level );
}

static void HeapCallStatic( void ( *handler )( void * ), void *arg )
{
  ISR_Level level;

  _ISR_Local_disable( level );
  memcpy( &heap_saved, &_Malloc_Heap, sizeof( heap_saved ) );
  memcpy( &_Malloc_Heap, &heap_static, sizeof( _Malloc_Heap ) );
  _System_state_Set( SYSTEM_STATE_BEFORE_MULTITASKING );
  ( *handler )( arg );
  _System_state_Set( SYSTEM_STATE_UP );
  memcpy( &_Malloc_Heap, &heap_saved, sizeof( _Malloc_Heap ) );
  _ISR_Local_enable( level );
}

void HeapCallInContext(
  HeapCallContext context,
  void         ( *handler )( void * ),
  void           *arg
)
{
  switch ( context ) {
    case HEAP_CALL_STATIC:
      HeapCallStatic( handler, arg );
      break;
    case HEAP_CALL_SYSINIT:
      HeapCallInState( SYSTEM_STATE_BEFORE_MULTITASKING, handler, arg );
      break;
    case HEAP_CALL_ISR:
      CallWithinISR( handler, arg );
      break;
    case HEAP_CALL_FATAL:
      /*
       * The fatal extensions run with interrupts disabled in the system state
       * of the call to _Terminate().
       */
      HeapCallInState( SYSTEM_STATE_UP, handler, arg );
      break;
    default:
      ( *handler )( arg );
      break;
  }
}
