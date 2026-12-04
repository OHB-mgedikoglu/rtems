/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSScoreRBHeap
 *
 * @brief This source file contains the implementation of
 *   _RBHeap_Walk().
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <rtems/score/rbheapimpl.h>

#include <string.h>

/* Returns true if the tree of the root is a valid red-black tree. */
static bool _RBHeap_Walk_tree( const RBHeap_Descriptor *root )
{
  const RBHeap_Descriptor *node;
  uint32_t                 black_height;

  if ( root == NULL ) {
    return true;
  }

  if ( _RBHeap_Parent( root ) != NULL || _RBHeap_Is_red( root ) ) {
    return false;
  }

  black_height = 0;
  node = _RBHeap_First( root );

  while ( node != NULL ) {
    const RBHeap_Descriptor *left;
    const RBHeap_Descriptor *right;

    left = _RBHeap_Left( node );
    right = _RBHeap_Right( node );

    /*
     * The walk reaches a node with a left child only through the parent of the
     * left child, see _RBTree_Successor().
     */
    if ( right != NULL && _RBHeap_Parent( right ) != node ) {
      return false;
    }

    if (
      _RBHeap_Is_red( node ) &&
      ( ( left != NULL && _RBHeap_Is_red( left ) ) ||
        ( right != NULL && _RBHeap_Is_red( right ) ) )
    ) {
      return false;
    }

    if ( left == NULL || right == NULL ) {
      const RBHeap_Descriptor *up;
      uint32_t                 height;

      height = 0;
      up = node;

      while ( up != NULL ) {
        if ( !_RBHeap_Is_red( up ) ) {
          ++height;
        }

        up = _RBHeap_Parent( up );
      }

      if ( black_height == 0 ) {
        black_height = height;
      } else if ( height != black_height ) {
        return false;
      }
    }

    node = _RBHeap_Successor( node );
  }

  return true;
}

/* Returns true if the free tree holds the free block of the size and begin. */
static bool _RBHeap_Walk_has_free(
  const RBHeap_Control *control,
  uintptr_t             size,
  uintptr_t             begin
)
{
  const RBHeap_Descriptor *node;

  node = _RBHeap_Root( &control->Free_root );

  while ( node != NULL ) {
    if ( size == node->size && begin == node->begin ) {
      return true;
    }

    if ( _RBHeap_Free_less( size, begin, node ) ) {
      node = _RBHeap_Left( node );
    } else {
      node = _RBHeap_Right( node );
    }
  }

  return false;
}

/* The counts of a walk of the slabs. */
typedef struct {
  /* The count of descriptors of the trees in the slabs. */
  uintptr_t descriptors;

  /* The count of live descriptors of the slabs, besides their own. */
  uintptr_t live;

  /* The count of spare descriptors of the slabs on the slab lists. */
  uintptr_t spare;

  /* The count of slabs on the slab lists and of the full slabs. */
  uintptr_t slabs;

  /* The count of slabs inside the areas besides the draining slab. */
  uintptr_t area_slabs;

  /* The count of slabs in the empty list. */
  uintptr_t empty;
} RBHeap_Walk_counts;

/*
 * Returns the index of the slot of the slab at the descriptor.  A descriptor
 * between two slots gives the index of the slot below it.
 */
static uintptr_t _RBHeap_Walk_index(
  const RBHeap_Slab       *slab,
  const RBHeap_Descriptor *desc
)
{
  return ( (uintptr_t) desc - (uintptr_t) _RBHeap_Const_slot( slab, 0 ) ) /
         sizeof( *desc );
}

/*
 * Returns true if the live descriptors of the slab match its count.  Each live
 * descriptor has a size other than zero.  A slab which is not the draining
 * slab lists each spare descriptor below its first untouched one.
 */
static bool _RBHeap_Walk_slab(
  const RBHeap_Control *control,
  const RBHeap_Slab    *slab
)
{
  const RBHeap_Descriptor *desc;
  uintptr_t                live;
  uintptr_t                returned;
  uintptr_t                i;

  if ( slab->untouched == 0 || slab->untouched > RBHEAP_SLAB_SLOTS ) {
    return false;
  }

  live = 0;

  for ( i = 1; i < slab->untouched; ++i ) {
    if ( _RBHeap_Const_slot( slab, i )->size != 0 ) {
      ++live;
    }
  }

  if ( live != slab->live ) {
    return false;
  }

  if ( slab == control->draining ) {
    return true;
  }

  returned = 0;
  desc = slab->returned;

  while ( desc != NULL ) {
    uintptr_t index;

    index = _RBHeap_Walk_index( slab, desc );

    if (
      returned == slab->untouched - 1 - live ||
      _RBHeap_Slab_of( desc ) != slab || index == 0 ||
      index >= slab->untouched || _RBHeap_Const_slot( slab, index ) != desc ||
      desc->size != 0
    ) {
      return false;
    }

    ++returned;
    desc = (const RBHeap_Descriptor *) desc->begin;
  }

  return returned == slab->untouched - 1 - live;
}

/* Adds the slab to the counts. */
static bool _RBHeap_Walk_count_slab(
  const RBHeap_Control *control,
  const RBHeap_Slab    *slab,
  RBHeap_Walk_counts   *counts
)
{
  if ( !_RBHeap_Walk_slab( control, slab ) ) {
    return false;
  }

  counts->live += slab->live;
  counts->spare += RBHEAP_SLAB_SLOTS - 1 - slab->live;
  ++counts->slabs;

  if ( !_RBHeap_Is_added( slab ) ) {
    ++counts->area_slabs;
  }

  return true;
}

/*
 * Returns true if the descriptor lies below the first untouched descriptor of
 * its slab.  The first descriptor of a full slab counts the slab.
 */
static bool _RBHeap_Walk_slot(
  const RBHeap_Control    *control,
  const RBHeap_Descriptor *desc,
  RBHeap_Walk_counts      *counts
)
{
  const RBHeap_Slab *slab;
  uintptr_t          index;

  slab = _RBHeap_Slab_of( desc );
  index = _RBHeap_Walk_index( slab, desc );

  if (
    index == 0 || index >= slab->untouched ||
    _RBHeap_Const_slot( slab, index ) != desc
  ) {
    return false;
  }

  ++counts->descriptors;

  if ( index == 1 && slab->live == RBHEAP_SLAB_SLOTS - 1 ) {
    return _RBHeap_Walk_count_slab( control, slab, counts );
  }

  return true;
}

/* Adds the slabs of the list of the class to the counts. */
static bool _RBHeap_Walk_list(
  const RBHeap_Control *control,
  const RBHeap_Slab    *slab,
  uint32_t              slab_class,
  RBHeap_Walk_counts   *counts
)
{
  const RBHeap_Slab *prev;

  prev = NULL;

  while ( slab != NULL ) {
    if (
      slab->prev != prev || slab == control->draining ||
      _RBHeap_Slab_class( slab, slab->live ) != slab_class ||
      counts->slabs >= control->capacity / ( RBHEAP_SLAB_SLOTS - 1 ) ||
      !_RBHeap_Walk_count_slab( control, slab, counts )
    ) {
      return false;
    }

    if ( slab_class == RBHEAP_CLASS_EMPTY ) {
      ++counts->empty;
    }

    prev = slab;
    slab = slab->next;
  }

  return true;
}

/*
 * Returns true if the draining slab is valid.  It lies inside an area, no live
 * descriptor lies below the next slot of the drain, and the spare descriptors
 * hold the drain.
 */
static bool _RBHeap_Walk_draining( const RBHeap_Control *control )
{
  const RBHeap_Slab *slab;
  uint32_t           i;

  slab = control->draining;

  if ( slab == NULL ) {
    return true;
  }

  if (
    _RBHeap_Is_added( slab ) ||
    !_RBHeap_Walk_slab( control, slab ) || control->drain_slot == 0 ||
    control->drain_slot > slab->untouched ||
    control->spare < (uintptr_t) slab->live + 1
  ) {
    return false;
  }

  for ( i = 1; i < control->drain_slot; ++i ) {
    if ( _RBHeap_Const_slot( slab, i )->size != 0 ) {
      return false;
    }
  }

  return true;
}

/*
 * Returns true if the slabs hold each descriptor of the trees and if the
 * counts of the control match the slabs.  The function also checks that the
 * spare descriptors hold the drain.
 */
static bool _RBHeap_Walk_slabs(
  const RBHeap_Control *control,
  RBHeap_Walk_counts   *counts,
  uintptr_t             own
)
{
  uint32_t  i;
  uintptr_t draining_live;
  uintptr_t draining;

  if ( !_RBHeap_Walk_draining( control ) ) {
    return false;
  }

  if ( control->draining != NULL ) {
    draining_live = control->draining->live;
    draining = 1;
  } else {
    draining_live = 0;
    draining = 0;
  }

  if (
    !_RBHeap_Walk_list(
      control,
      control->partial,
      RBHEAP_CLASS_PARTIAL,
      counts
    ) ||
    !_RBHeap_Walk_list( control, control->empty, RBHEAP_CLASS_EMPTY, counts )
  ) {
    return false;
  }

  for ( i = 0; i < RBHEAP_SLAB_CLASSES; ++i ) {
    if ( !_RBHeap_Walk_list( control, control->occupied[ i ], i, counts ) ) {
      return false;
    }
  }

  return counts->descriptors == counts->live + draining_live &&
         counts->spare == control->spare &&
         counts->slabs * ( RBHEAP_SLAB_SLOTS - 1 ) == control->capacity &&
         counts->empty == control->empty_count &&
         counts->area_slabs + draining == own &&
         control->area_slab_count == counts->area_slabs &&
         ( own == 0 || control->slab_source == NULL );
}

static bool _RBHeap_Do_walk( const RBHeap_Control *control )
{
  const RBHeap_Descriptor *node;
  const RBHeap_Descriptor *previous;
  RBHeap_Walk_counts       counts;
  uintptr_t                end;
  uintptr_t                free_size;
  uintptr_t                free_blocks;
  uintptr_t                free_nodes;
  uintptr_t                used_blocks;
  uintptr_t                entries;
  uintptr_t                own;
  uint64_t                 used_size;

  if (
    !_RBHeap_Walk_tree( _RBHeap_Root( &control->Free_root ) ) ||
    !_RBHeap_Walk_tree( _RBHeap_Root( &control->Used_root ) )
  ) {
    return false;
  }

  memset( &counts, 0, sizeof( counts ) );
  free_nodes = 0;
  previous = NULL;
  node = _RBHeap_First( _RBHeap_Root( &control->Free_root ) );

  while ( node != NULL ) {
    if (
      node->size == 0 || ( node->begin & ( RBHEAP_ALIGNMENT - 1 ) ) != 0 ||
      ( node->size & ( RBHEAP_ALIGNMENT - 1 ) ) != 0 ||
      ( previous != NULL &&
        _RBHeap_Free_less( node->size, node->begin, previous ) ) ||
      !_RBHeap_Walk_slot( control, node, &counts )
    ) {
      return false;
    }

    ++free_nodes;
    previous = node;
    node = _RBHeap_Successor( node );
  }

  end = control->area_begin;
  free_size = 0;
  free_blocks = 0;
  used_blocks = 0;
  used_size = 0;
  entries = 0;
  own = 0;
  node = _RBHeap_First( _RBHeap_Root( &control->Used_root ) );

  while ( node != NULL ) {
    uintptr_t begin;

    begin = _RBHeap_Begin( node );

    if ( begin < end || node->size == 0 ) {
      return false;
    }

    if ( begin > end ) {
      if ( !_RBHeap_Walk_has_free( control, begin - end, end ) ) {
        return false;
      }

      free_size += begin - end;
      ++free_blocks;
    }

    /*
     * The descriptor of a hole may lie in a slab added inside the hole.  The
     * walk of the slabs counts the own descriptors against the slabs inside
     * the areas.
     */
    if ( !_RBHeap_Is_hole( node ) && _RBHeap_Is_own( node ) ) {
      if ( (uintptr_t) node != begin + sizeof( *node ) ) {
        return false;
      }

      ++own;
    } else {
      if ( !_RBHeap_Is_hole( node ) ) {
        ++used_blocks;
        used_size += node->size;
      }

#if defined( RTEMS_SMP )
      if ( !_RBHeap_Is_bound( control, node ) )
#endif
      {
        if ( !_RBHeap_Walk_slot( control, node, &counts ) ) {
          return false;
        }
      }
    }

    ++entries;
    end = begin + node->size;
    node = _RBHeap_Successor( node );
  }

  if ( end > control->area_end ) {
    return false;
  }

  if ( end < control->area_end ) {
    if ( !_RBHeap_Walk_has_free( control, control->area_end - end, end ) ) {
      return false;
    }

    free_size += control->area_end - end;
    ++free_blocks;
  }

  return free_size == control->free_size &&
         free_blocks == control->Stats.free_blocks &&
         free_nodes == free_blocks && entries == control->entries &&
         used_blocks == control->Stats.used_blocks &&
         used_size ==
           control->Stats.lifetime_allocated - control->Stats.lifetime_freed &&
         _RBHeap_Walk_slabs( control, &counts, own );
}

bool _RBHeap_Walk( const RBHeap_Control *control )
{
  ISR_lock_Context lock_context;
  bool             result;

  _RBHeap_Acquire( control, &lock_context );
  result = _RBHeap_Do_walk( control );
  _RBHeap_Release( control, &lock_context );
  return result;
}
