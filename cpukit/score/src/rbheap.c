/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSScoreRBHeap
 *
 * @brief This source file contains the implementation of the
 *   @ref RTEMSScoreRBHeap.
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

/*
 * The red-black tree heap keeps the descriptors of its blocks in slabs.  A
 * descriptor holds the links of its tree, the begin and the size of its block.
 * The free tree orders the free blocks by the size and then by the begin.  The
 * used tree orders the used blocks, the slabs and the holes by the begin.
 * Between two used blocks lies at most one free block, so the used tree and
 * the free tree give the free neighbours of a used block.
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <rtems/score/assert.h>
#include <rtems/score/rbheapimpl.h>

#include <string.h>

#if defined( RTEMS_SMP )
#include <rtems/score/atomic.h>
#include <rtems/score/interr.h>
#include <rtems/score/isrlevel.h>
#include <rtems/score/percpu.h>

#include <limits.h>
#endif

_Static_assert(
  sizeof( RBHeap_Descriptor ) == 5 * sizeof( uintptr_t ),
  "RBHeap_Descriptor"
);

_Static_assert(
  sizeof( RBHeap_Slab ) <= sizeof( RBHeap_Descriptor ),
  "RBHeap_Slab"
);

_Static_assert( RBHEAP_SLAB_SLOTS >= 8, "RBHEAP_SLAB_SLOTS" );

_Static_assert(
  RBHEAP_SLAB_SLOTS - 2 < ( 1U << RBHEAP_SLAB_CLASSES ),
  "RBHEAP_SLAB_CLASSES"
);

_Static_assert(
  RBHEAP_ALIGNMENT >= RBHEAP_UNIT &&
    ( RBHEAP_ALIGNMENT & ( RBHEAP_ALIGNMENT - 1 ) ) == 0,
  "RBHEAP_ALIGNMENT"
);

_Static_assert(
  ( RBHEAP_SLAB_SIZE & ( RBHEAP_SLAB_SIZE - 1 ) ) == 0,
  "RBHEAP_SLAB_SIZE"
);

#ifdef RBHEAP_GUARD
/* The guard is the last word of a used block. */
static inline void _RBHeap_Guard_set( uintptr_t begin, uintptr_t size )
{
  uintptr_t *guard;

  guard = (uintptr_t *) ( begin + size - RBHEAP_GUARD_SIZE );
  *guard = ~(uintptr_t) guard;
}

static inline bool _RBHeap_Guard_is_intact( uintptr_t begin, uintptr_t size )
{
  const uintptr_t *guard;

  guard = (const uintptr_t *) ( begin + size - RBHEAP_GUARD_SIZE );
  return *guard == ~(uintptr_t) guard;
}

/*
 * Returns true if the descriptor is NULL or if the guard of its block is
 * overwritten.
 */
static inline bool _RBHeap_Is_invalid( const RBHeap_Descriptor *desc )
{
  return desc == NULL || !_RBHeap_Guard_is_intact( desc->begin, desc->size );
}
#else
static inline void _RBHeap_Guard_set( uintptr_t begin, uintptr_t size )
{
  (void) begin;
  (void) size;
}

/* Returns true if the descriptor is NULL. */
static inline bool _RBHeap_Is_invalid( const RBHeap_Descriptor *desc )
{
  return desc == NULL;
}
#endif

static inline void _RBHeap_Update_min_free_size( RBHeap_Control *control )
{
  if ( control->free_size < control->Stats.min_free_size ) {
    control->Stats.min_free_size = control->free_size;
  }
}

static RBHeap_Descriptor *_RBHeap_Slot( RBHeap_Slab *slab, uintptr_t index )
{
  return (RBHeap_Descriptor *) slab + 1 + index;
}

/*
 * Returns true if the descriptor of the entry describes a slab.  Only slot 0
 * of a slab lies at the begin of a used block plus the size of a
 * descriptor.  The block of a slab has the size of a slab.
 */
static bool _RBHeap_Is_slab( const RBHeap_Descriptor *desc )
{
  bool is_slab;

  is_slab = (uintptr_t) desc == desc->begin + sizeof( RBHeap_Descriptor );
  _Assert( !is_slab || desc->size == RBHEAP_SLAB_SIZE );
  return is_slab;
}

/* Returns the end of the used block or the hole. */
static uintptr_t _RBHeap_End( const RBHeap_Descriptor *desc )
{
  return _RBHeap_Begin( desc ) + desc->size;
}

static void _RBHeap_Slab_add( RBHeap_Slab **head, RBHeap_Slab *slab )
{
  slab->prev = NULL;
  slab->next = *head;

  if ( *head != NULL ) {
    ( *head )->prev = slab;
  }

  *head = slab;
}

static void _RBHeap_Slab_remove( RBHeap_Slab **head, RBHeap_Slab *slab )
{
  if ( slab->prev != NULL ) {
    slab->prev->next = slab->next;
  } else {
    *head = slab->next;
  }

  if ( slab->next != NULL ) {
    slab->next->prev = slab->prev;
  }
}

/*
 * Adds the slab which lies outside of the blocks of the heap.  The slab stays
 * with the heap.
 */
static void _RBHeap_Slab_add_outside(
  RBHeap_Control *control,
  RBHeap_Slab    *slab
)
{
  _RBHeap_Slot( slab, 0 )->begin = 0;
  slab->returned = NULL;
  slab->live = 0;
  slab->issued = 1;
  _RBHeap_Slab_add( &control->resident, slab );
  control->spare += RBHEAP_SLAB_SLOTS - 1;
  control->capacity += RBHEAP_SLAB_SLOTS - 1;
}

static void _RBHeap_Slab_initialize(
  RBHeap_Control *control,
  RBHeap_Slab    *slab
)
{
  _RBHeap_Slot( slab, 0 )->begin = (uintptr_t) slab;
  slab->returned = NULL;
  slab->live = 0;
  slab->issued = 1;

  _RBHeap_Slab_add( &control->empty, slab );
  ++control->empty_count;
  ++control->area_slab_count;

  control->spare += RBHEAP_SLAB_SLOTS - 1;
  control->capacity += RBHEAP_SLAB_SLOTS - 1;
}

/*
 * Returns the list of a slab with the count of live descriptors besides its
 * own, else NULL for a full slab.
 */
static RBHeap_Slab **_RBHeap_Slab_list(
  RBHeap_Control *control,
  RBHeap_Slab    *slab,
  uint32_t        live
)
{
  uint32_t slab_class;

  slab_class = _RBHeap_Slab_class( slab, live );

  if ( slab_class == RBHEAP_CLASS_FULL ) {
    return NULL;
  }

  if ( slab_class == RBHEAP_CLASS_RESIDENT ) {
    return &control->resident;
  }

  if ( slab_class == RBHEAP_CLASS_EMPTY ) {
    return &control->empty;
  }

  return &control->occupied[ slab_class ];
}

/* Moves the slab to the list of its new count of live descriptors. */
static void _RBHeap_Slab_move(
  RBHeap_Control *control,
  RBHeap_Slab    *slab,
  uint32_t        live
)
{
  RBHeap_Slab **from;
  RBHeap_Slab **to;

  from = _RBHeap_Slab_list( control, slab, slab->live );
  to = _RBHeap_Slab_list( control, slab, live );
  slab->live = live;

  if ( from == to ) {
    return;
  }

  if ( from != NULL ) {
    _RBHeap_Slab_remove( from, slab );

    if ( from == &control->empty ) {
      --control->empty_count;
    }
  }

  if ( to != NULL ) {
    _RBHeap_Slab_add( to, slab );

    if ( to == &control->empty ) {
      ++control->empty_count;
    }
  }
}

/**
 * @brief Gets a spare descriptor.
 *
 * A resident slab provides it first, and then the fullest slab in an area.
 * The slabs with few live descriptors thus empty, so that
 * _RBHeap_Release_slab() can free them.  The heap has a spare descriptor.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @return Returns the descriptor, which is live afterwards.
 */
static RBHeap_Descriptor *_RBHeap_Get_descriptor( RBHeap_Control *control )
{
  RBHeap_Slab       *slab;
  RBHeap_Descriptor *desc;
  uint32_t           i;

  _Assert( control->spare > 0 );
  slab = control->resident;

  for ( i = RBHEAP_SLAB_CLASSES; slab == NULL && i > 0; --i ) {
    slab = control->occupied[ i - 1 ];
  }

  if ( slab == NULL ) {
    slab = control->empty;
  }

  desc = slab->returned;

  if ( desc != NULL ) {
    slab->returned = (RBHeap_Descriptor *) (uintptr_t) desc->begin;
  } else {
    desc = _RBHeap_Slot( slab, slab->issued );
    ++slab->issued;
  }

  _RBHeap_Slab_move( control, slab, slab->live + 1 );
  --control->spare;
  return desc;
}

/*
 * Returns the descriptor to its slab.  A size of zero marks the descriptor as
 * free for _RBHeap_Drain().  A descriptor of the draining slab joins no free
 * list.
 */
static void _RBHeap_Put_descriptor(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc
)
{
  RBHeap_Slab *slab;

  slab = _RBHeap_Slab_of( desc );
  desc->size = 0;

  if ( slab == control->draining ) {
    --slab->live;
    return;
  }

  desc->begin = (uintptr_t) slab->returned;
  slab->returned = desc;
  _RBHeap_Slab_move( control, slab, slab->live - 1 );
  ++control->spare;
}

static void _RBHeap_Used_insert(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc
)
{
  RBHeap_Descriptor *parent;
  RBHeap_Descriptor *node;
  uintptr_t          begin;
  bool               right;

  begin = desc->begin;
  parent = NULL;
  node = _RBHeap_Root( &control->Used_root );
  right = false;

  while ( node != NULL ) {
    parent = node;
    right = begin > node->begin;

    if ( right ) {
      node = _RBHeap_Right( node );
    } else {
      node = _RBHeap_Left( node );
    }
  }

  _RBHeap_Insert( &control->Used_root, desc, parent, right );
  ++control->entries;
}

/* Extracts the descriptor from the used tree. */
static void _RBHeap_Used_extract(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc
)
{
  _RBHeap_Extract( &control->Used_root, desc );
  --control->entries;
}

/* Returns the begin of the free gap before the entry of the descriptor. */
static inline uintptr_t _RBHeap_Gap_begin(
  const RBHeap_Control    *control,
  const RBHeap_Descriptor *desc
)
{
  const RBHeap_Descriptor *prev;

  prev = _RBHeap_Predecessor( desc );

  if ( prev == NULL ) {
    return control->area_begin;
  }

  return _RBHeap_End( prev );
}

/* Returns the end of the free gap after the entry of the descriptor. */
static inline uintptr_t _RBHeap_Gap_end(
  const RBHeap_Control    *control,
  const RBHeap_Descriptor *desc
)
{
  const RBHeap_Descriptor *next;

  next = _RBHeap_Successor( desc );

  if ( next == NULL ) {
    return control->area_end;
  }

  return _RBHeap_Begin( next );
}

/*
 * Returns the descriptor of the entry at the begin, else NULL.  On 64-bit
 * targets, the gap begin, if it is not NULL, and the gap end delimit the gap
 * around the block.  The descent records the ancestors on the path from the
 * root, which are the neighbours of a descriptor without a child on that side.
 * On 32-bit targets, the function sets neither.
 */
static RBHeap_Descriptor *_RBHeap_Used_find(
  const RBHeap_Control *control,
  uintptr_t             begin,
  uintptr_t            *gap_begin,
  uintptr_t            *gap_end
)
{
#if UINTPTR_MAX == UINT32_MAX
  RBHeap_Descriptor *node;

  (void) gap_begin;
  (void) gap_end;
  node = _RBHeap_Root( &control->Used_root );

  while ( node != NULL ) {
    if ( begin == node->begin ) {
      return node;
    }

    if ( begin < node->begin ) {
      node = _RBHeap_Left( node );
    } else {
      node = _RBHeap_Right( node );
    }
  }

  return NULL;
#else
  RBHeap_Descriptor *node;
  RBHeap_Descriptor *prev;
  RBHeap_Descriptor *next;

  node = _RBHeap_Root( &control->Used_root );
  prev = NULL;
  next = NULL;

  while ( node != NULL ) {
    RBHeap_Descriptor *child;

    if ( begin < node->begin ) {
      next = node;
      node = _RBHeap_Left( node );
      continue;
    }

    if ( begin > node->begin ) {
      prev = node;
      node = _RBHeap_Right( node );
      continue;
    }

    child = _RBHeap_Left( node );

    if ( child != NULL ) {
      do {
        prev = child;
        child = _RBHeap_Right( child );
      } while ( child != NULL );
    }

    child = _RBHeap_Right( node );

    if ( child != NULL ) {
      do {
        next = child;
        child = _RBHeap_Left( child );
      } while ( child != NULL );
    }

    if ( gap_begin != NULL ) {
      *gap_begin = prev != NULL ? _RBHeap_End( prev ) : control->area_begin;
    }

    *gap_end = next != NULL ? _RBHeap_Begin( next ) : control->area_end;
    return node;
  }

  return NULL;
#endif
}

static void _RBHeap_Free_insert(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc
)
{
  RBHeap_Descriptor *parent;
  RBHeap_Descriptor *node;
  uintptr_t          size;
  uintptr_t          begin;
  bool               right;

  size = desc->size;
  begin = desc->begin;
  parent = NULL;
  node = _RBHeap_Root( &control->Free_root );
  right = false;

  while ( node != NULL ) {
    parent = node;
    right = !_RBHeap_Free_less( size, begin, node );

    if ( right ) {
      node = _RBHeap_Right( node );
    } else {
      node = _RBHeap_Left( node );
    }
  }

  _RBHeap_Insert( &control->Free_root, desc, parent, right );
  ++control->Stats.free_blocks;

  if ( control->Stats.free_blocks > control->Stats.max_free_blocks ) {
    control->Stats.max_free_blocks = control->Stats.free_blocks;
  }
}

static void _RBHeap_Free_remove(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc
)
{
  _RBHeap_Extract( &control->Free_root, desc );
  --control->Stats.free_blocks;
}

/*
 * Gives the free block the begin and the size.  The block keeps its node if
 * the new key stays between the keys of its neighbours in the free tree.
 */
static void _RBHeap_Free_update(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc,
  uintptr_t          begin,
  uintptr_t          size
)
{
  const RBHeap_Descriptor *neighbour;

  if ( _RBHeap_Free_less( size, begin, desc ) ) {
    neighbour = _RBHeap_Predecessor( desc );

    if ( neighbour == NULL || !_RBHeap_Free_less( size, begin, neighbour ) ) {
      desc->begin = begin;
      desc->size = size;
      return;
    }
  } else {
    neighbour = _RBHeap_Successor( desc );

    if ( neighbour == NULL || _RBHeap_Free_less( size, begin, neighbour ) ) {
      desc->begin = begin;
      desc->size = size;
      return;
    }
  }

  _RBHeap_Free_remove( control, desc );
  desc->begin = begin;
  desc->size = size;
  _RBHeap_Free_insert( control, desc );
}

/*
 * Returns the free block of the smallest size of at least the size, the one
 * with the lowest begin among the blocks of this size, else NULL.
 */
static RBHeap_Descriptor *_RBHeap_Free_find(
  const RBHeap_Control *control,
  uintptr_t             size,
  uint32_t             *visits
)
{
  RBHeap_Descriptor *node;
  RBHeap_Descriptor *best;
  uint32_t           count;

  node = _RBHeap_Root( &control->Free_root );
  best = NULL;
  count = 0;

  while ( node != NULL ) {
    ++count;

    if ( size <= node->size ) {
      best = node;
      node = _RBHeap_Left( node );
    } else {
      node = _RBHeap_Right( node );
    }
  }

  *visits += count;
  return best;
}

/**
 * @brief Looks up the free block of the size and the begin.
 *
 * Each caller looks up a gap of the heap, and the free tree holds a block for
 * each gap, see _RBHeap_Walk_has_free().
 *
 * @param control is the control of the heap.
 *
 * @param size is the size of the free block.
 *
 * @param begin is the begin of the free block.
 *
 * @return Returns the descriptor of the free block.
 */
static RBHeap_Descriptor *_RBHeap_Free_lookup(
  const RBHeap_Control *control,
  uintptr_t             size,
  uintptr_t             begin
)
{
  RBHeap_Descriptor *node;

  node = _RBHeap_Root( &control->Free_root );

  while ( true ) {
    _Assert( node != NULL );

    if ( size == node->size && begin == node->begin ) {
      return node;
    }

    if ( _RBHeap_Free_less( size, begin, node ) ) {
      node = _RBHeap_Left( node );
    } else {
      node = _RBHeap_Right( node );
    }
  }
}

/*
 * Returns the free block after the entry of the descriptor, else NULL.  The
 * gap end is the end of the gap after the block.
 */
static RBHeap_Descriptor *_RBHeap_Next_free(
  const RBHeap_Control    *control,
  const RBHeap_Descriptor *desc,
  uintptr_t                gap_end
)
{
  uintptr_t end;

  end = desc->begin + desc->size;

  if ( end == gap_end ) {
    return NULL;
  }

  return _RBHeap_Free_lookup( control, gap_end - end, end );
}

/*
 * Returns true if a used block of the size begins in the free block at a
 * multiple of the alignment.  The first area size bytes of the used block must
 * also cross no multiple of the boundary.  A boundary of zero has no effect.
 * The area size is at most the boundary, so the next multiple of the boundary
 * is the only other begin to try.
 */
static bool _RBHeap_Fit(
  const RBHeap_Descriptor *free_desc,
  uintptr_t                block_size,
  uintptr_t                alignment,
  uintptr_t                boundary,
  uintptr_t                area_size,
  uintptr_t               *used_begin
)
{
  uintptr_t begin;
  uintptr_t size;
  uintptr_t aligned;
  uintptr_t front;

  begin = free_desc->begin;
  size = free_desc->size;
  aligned = ( begin + alignment - 1 ) & ~( alignment - 1 );

  if ( boundary != 0 ) {
    uintptr_t next;

    next = ( aligned | ( boundary - 1 ) ) + 1;

    if ( area_size > next - aligned ) {
      aligned = next;
    }
  }

  front = aligned - begin;

  if ( front > size || size - front < block_size ) {
    return false;
  }

  *used_begin = begin + front;
  return true;
}

/**
 * @brief Finds the free block of the best fit for a used block.
 *
 * The used block begins at a multiple of the alignment.  Its area crosses no
 * multiple of the boundary.  The search tests the block of the best fit and up
 * to #RBHEAP_FIND_SUCCESSORS of its successors in the free tree.  If none of
 * them holds the used block, the search leaves room for the alignment and the
 * boundary.
 *
 * @param control is the control of the heap.
 *
 * @param block_size is the size of the used block.
 *
 * @param alignment is the alignment of the used block.
 *
 * @param boundary is the boundary which the area of the used block does not
 *   cross, or zero.
 *
 * @param area_size is the size of the area of the used block.
 *
 * @param[out] used_begin is the begin of the used block, if the function
 *   returns a free block.
 *
 * @param[in, out] visits is the count of visited nodes of the free tree.  The
 *   function adds the nodes which it visits.
 *
 * @return Returns the free block which holds the used block.  It returns NULL
 *   if no free block holds it.
 */
static RBHeap_Descriptor *_RBHeap_Find(
  const RBHeap_Control *control,
  uintptr_t             block_size,
  uintptr_t             alignment,
  uintptr_t             boundary,
  uintptr_t             area_size,
  uintptr_t            *used_begin,
  uint32_t             *visits
)
{
  RBHeap_Descriptor *desc;
  uintptr_t          padded_size;
  uint32_t           i;
  bool               fits;

  desc = _RBHeap_Free_find( control, block_size, visits );

  for ( i = 0; desc != NULL && i <= RBHEAP_FIND_SUCCESSORS; ++i ) {
    if (
      _RBHeap_Fit(
        desc,
        block_size,
        alignment,
        boundary,
        area_size,
        used_begin
      )
    ) {
      return desc;
    }

    desc = _RBHeap_Successor( desc );
    ++*visits;
  }

  if ( desc == NULL ) {
    return NULL;
  }

  padded_size = block_size + alignment - RBHEAP_ALIGNMENT;

  if ( boundary != 0 ) {
    padded_size += block_size - RBHEAP_ALIGNMENT;
  }

  desc = _RBHeap_Free_find( control, padded_size, visits );

  if ( desc == NULL ) {
    return NULL;
  }

  fits = _RBHeap_Fit(
    desc,
    block_size,
    alignment,
    boundary,
    area_size,
    used_begin
  );
  _Assert( fits );
  (void) fits;
  return desc;
}

/**
 * @brief Turns a part of the free block into a used block.
 *
 * The parts before and after the used block stay free.  The caller inserts
 * the descriptor of the entry into the used tree.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param[in, out] free_desc is the descriptor of the free block.
 *
 * @param used_begin is the begin of the used block.
 *
 * @param block_size is the size of the used block.
 *
 * @param[out] used is the descriptor of the used block, or NULL.  For NULL,
 *   the function takes a descriptor.
 *
 * @return Returns the descriptor of the used block.
 */
static RBHeap_Descriptor *_RBHeap_Carve(
  RBHeap_Control    *control,
  RBHeap_Descriptor *free_desc,
  uintptr_t          used_begin,
  uintptr_t          block_size,
  RBHeap_Descriptor *used
)
{
  uintptr_t front;
  uintptr_t rest;

  front = used_begin - free_desc->begin;
  rest = free_desc->size - front - block_size;

  if ( front == 0 ) {
    if ( rest == 0 ) {
      _RBHeap_Free_remove( control, free_desc );

      if ( used == NULL ) {
        used = free_desc;
      } else {
        _RBHeap_Put_descriptor( control, free_desc );
      }
    } else {
      if ( used == NULL ) {
        used = _RBHeap_Get_descriptor( control );
      }

      _RBHeap_Free_update( control, free_desc, used_begin + block_size, rest );
    }
  } else {
    if ( used == NULL ) {
      used = _RBHeap_Get_descriptor( control );
    }

    _RBHeap_Free_update( control, free_desc, free_desc->begin, front );

    if ( rest != 0 ) {
      RBHeap_Descriptor *tail;

      tail = _RBHeap_Get_descriptor( control );
      tail->begin = used_begin + block_size;
      tail->size = rest;
      _RBHeap_Free_insert( control, tail );
    }
  }

  used->begin = used_begin;
  used->size = block_size;
  control->free_size -= block_size;
  return used;
}

/**
 * @brief Adds a slab of descriptors.
 *
 * A heap with a slab source takes the slab from it.  Otherwise, the heap
 * carves the slab out of a free block.  The slab provides the descriptors of
 * its carve.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @retval true The heap added a slab.
 *
 * @retval false The slab source returned no slab, or no free block holds a
 *   slab.
 */
static bool _RBHeap_New_slab( RBHeap_Control *control )
{
  RBHeap_Descriptor *free_desc;
  RBHeap_Descriptor *desc;
  uintptr_t          used_begin;
  RBHeap_Slab       *slab;
  uint32_t           visits;

  if ( control->slab_source != NULL ) {
    slab = ( *control->slab_source )();

    if ( slab == NULL ) {
      return false;
    }

    _RBHeap_Slab_add_outside( control, slab );
    return true;
  }

  visits = 0;
  free_desc = _RBHeap_Find(
    control,
    RBHEAP_SLAB_SIZE,
    RBHEAP_SLAB_SIZE,
    0,
    RBHEAP_SLAB_SIZE,
    &used_begin,
    &visits
  );

  if ( free_desc == NULL ) {
    return false;
  }

  slab = (RBHeap_Slab *) used_begin;
  _RBHeap_Slab_initialize( control, slab );
  desc = _RBHeap_Carve(
    control,
    free_desc,
    used_begin,
    RBHEAP_SLAB_SIZE,
    _RBHeap_Slot( slab, 0 )
  );
  _RBHeap_Used_insert( control, desc );
  return true;
}

/*
 * Returns true if the capacity holds one more entry of the used tree.  With E
 * entries, at most E + 1 free blocks exist, so 2 * E + 1 descriptors hold each
 * block.  The heap keeps this capacity for one more entry after each
 * operation.  _RBHeap_Release_slab() keeps the descriptors of one more slab.
 * An allocation and a free at this bound therefore do not carve and release a
 * slab each time.
 */
static bool _RBHeap_Holds_entry( uintptr_t capacity, uintptr_t entries )
{
  return capacity >= 2 * entries + 3;
}

/**
 * @brief Cancels the drain of the draining slab.
 *
 * The function returns the draining slab to the list of its count of live
 * descriptors.  The spare descriptors of the slab form its list of returned
 * descriptors again.
 *
 * @param[in, out] control is the control of the heap.  It has a draining
 *   slab.
 */
static void _RBHeap_Cancel_drain( RBHeap_Control *control )
{
  RBHeap_Slab  *slab;
  RBHeap_Slab **list;
  uint32_t      i;

  slab = control->draining;
  control->draining = NULL;
  slab->returned = NULL;

  for ( i = 1; i < slab->issued; ++i ) {
    RBHeap_Descriptor *desc;

    desc = _RBHeap_Slot( slab, i );

    if ( desc->size == 0 ) {
      desc->begin = (uintptr_t) slab->returned;
      slab->returned = desc;
    }
  }

  list = _RBHeap_Slab_list( control, slab, slab->live );
  _Assert( list != NULL );
  _RBHeap_Slab_add( list, slab );

  if ( list == &control->empty ) {
    ++control->empty_count;
  }

  ++control->area_slab_count;
  control->spare += RBHEAP_SLAB_SLOTS - 1 - slab->live;
  control->capacity += RBHEAP_SLAB_SLOTS - 1;
}

/**
 * @brief Ensures the capacity for the entry of an allocation and for one more
 *   entry after it.
 *
 * The draining slab provides the capacity before a new slab.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @retval true The heap has the capacity.
 *
 * @retval false The area has no room for a slab which the capacity needs.
 */
static bool _RBHeap_Reserve_entry( RBHeap_Control *control )
{
  while ( !_RBHeap_Holds_entry( control->capacity, control->entries + 1 ) ) {
    if ( control->draining != NULL ) {
      _RBHeap_Cancel_drain( control );
    } else if ( !_RBHeap_New_slab( control ) ) {
      return false;
    }
  }

  return true;
}

/*
 * Cancels the drain if the spare descriptors do not hold the count and the
 * descriptors which the drain needs.  The drain needs one descriptor for each
 * live descriptor of the draining slab besides its own, and one for the free
 * block of the slab.
 */
static void _RBHeap_Keep_drain( RBHeap_Control *control, uintptr_t count )
{
  RBHeap_Slab *slab;

  slab = control->draining;

  if ( slab != NULL && control->spare < count + slab->live + 1 ) {
    _RBHeap_Cancel_drain( control );
  }
}

/*
 * Ensures a spare descriptor besides the descriptors which the drain needs.
 * Returns false if the area has no room for a slab which the descriptor needs.
 */
static bool _RBHeap_Reserve_descriptor( RBHeap_Control *control )
{
  _RBHeap_Keep_drain( control, 1 );
  return control->spare > 0 || _RBHeap_New_slab( control );
}

#if defined( RTEMS_ASSERTIONS_ENABLED )
/* Returns the count of new descriptors which a carve needs. */
static uintptr_t _RBHeap_Carve_descriptors(
  const RBHeap_Descriptor *free_desc,
  uintptr_t                used_begin,
  uintptr_t                block_size
)
{
  uintptr_t front;
  uintptr_t rest;

  front = used_begin - free_desc->begin;
  rest = free_desc->size - front - block_size;

  if ( front == 0 ) {
    return rest == 0 ? 0 : 1;
  }

  return rest == 0 ? 1 : 2;
}
#endif

/**
 * @brief Frees the used block and merges it with its free neighbours.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param[in, out] desc is the descriptor of the used block.
 *
 * @param gap_begin is the begin of the gap around the block.
 *
 * @param gap_end is the end of the gap around the block.
 *
 * @param is_slab is true if the used block is a slab.  The descriptor of a
 *   slab lies in the freed block.
 */
static void _RBHeap_Merge_gap(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc,
  uintptr_t          gap_begin,
  uintptr_t          gap_end,
  bool               is_slab
)
{
  uintptr_t          begin;
  uintptr_t          size;
  uintptr_t          end;
  RBHeap_Descriptor *prev;
  RBHeap_Descriptor *next;

  begin = desc->begin;
  size = desc->size;
  end = begin + size;
  _RBHeap_Used_extract( control, desc );
  control->free_size += size;

  if ( gap_begin != begin ) {
    prev = _RBHeap_Free_lookup( control, begin - gap_begin, gap_begin );
  } else {
    prev = NULL;
  }

  if ( gap_end != end ) {
    next = _RBHeap_Free_lookup( control, gap_end - end, end );
  } else {
    next = NULL;
  }

  if ( prev != NULL ) {
    if ( next != NULL ) {
      _RBHeap_Free_remove( control, next );
      size += next->size;
      _RBHeap_Put_descriptor( control, next );
    }

    if ( !is_slab ) {
      _RBHeap_Put_descriptor( control, desc );
    }

    _RBHeap_Free_update( control, prev, prev->begin, prev->size + size );
  } else if ( next != NULL ) {
    if ( !is_slab ) {
      _RBHeap_Put_descriptor( control, desc );
    }

    _RBHeap_Free_update( control, next, begin, next->size + size );
  } else {
    if ( is_slab ) {
      desc = _RBHeap_Get_descriptor( control );
      desc->begin = begin;
      desc->size = size;
    }

    _RBHeap_Free_insert( control, desc );
  }
}

/*
 * Frees the used block of the descriptor and merges it with its free
 * neighbours.  The descriptor of a slab lies in the freed block.
 */
static void _RBHeap_Merge(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc,
  bool               is_slab
)
{
  _RBHeap_Merge_gap(
    control,
    desc,
    _RBHeap_Gap_begin( control, desc ),
    _RBHeap_Gap_end( control, desc ),
    is_slab
  );
}

/* Returns the slab in an area with the fewest live descriptors, else NULL. */
static RBHeap_Slab *_RBHeap_Least_slab( const RBHeap_Control *control )
{
  uint32_t i;

  if ( control->empty != NULL ) {
    return control->empty;
  }

  for ( i = 0; i < RBHEAP_SLAB_CLASSES; ++i ) {
    if ( control->occupied[ i ] != NULL ) {
      return control->occupied[ i ];
    }
  }

  return NULL;
}

/**
 * @brief Moves up to #RBHEAP_RELEASE_MOVES live descriptors of the draining
 *   slab, besides its own, to other slabs.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param[in, out] slab is the draining slab.
 *
 * @retval true The draining slab has no live descriptor besides its own.
 *
 * @retval false The draining slab has another live descriptor.
 */
static bool _RBHeap_Drain( RBHeap_Control *control, RBHeap_Slab *slab )
{
  uint32_t i;
  uint32_t moves;

  i = control->drain_slot;
  moves = 0;

  while ( slab->live > 0 && moves < RBHEAP_RELEASE_MOVES ) {
    RBHeap_Descriptor *desc;
    RBHeap_Descriptor *other;
    RBTree_Control    *tree;

    _Assert( i < slab->issued );
    desc = _RBHeap_Slot( slab, i );
    ++i;

    if ( desc->size == 0 ) {
      continue;
    }

    other = _RBHeap_Get_descriptor( control );

    /* Only the root of a tree needs the tree, and the root has no parent. */
    if ( _RBHeap_Root( &control->Used_root ) == desc ) {
      tree = &control->Used_root;
    } else {
      tree = &control->Free_root;
    }

    _RBTree_Replace_node( tree, &desc->Node, &other->Node );
    other->begin = desc->begin;
    other->size = desc->size;
    desc->size = 0;
    --slab->live;
    ++moves;
  }

  control->drain_slot = i;
  return slab->live == 0;
}

/**
 * @brief Empties and frees the slabs in the areas which the heap does not
 *   need.
 *
 * The heap needs the capacity for one more entry and the descriptors of one
 * more slab, see _RBHeap_Holds_entry().  The slab with the fewest live
 * descriptors goes first.  One call moves up to #RBHEAP_RELEASE_MOVES of its
 * live descriptors to other slabs, see _RBHeap_Drain().
 *
 * @param[in, out] control is the control of the heap.
 */
static void _RBHeap_Release_slab( RBHeap_Control *control )
{
  RBHeap_Slab *slab;

  slab = control->draining;

  if ( slab == NULL ) {
    RBHeap_Slab **list;

    /*
     * Each slab in an area is an entry, so the capacity holds its
     * descriptors.
     */
    if (
      control->entries == 0 ||
      control->capacity < 2 * ( RBHEAP_SLAB_SLOTS - 1 ) ||
      !_RBHeap_Holds_entry(
        control->capacity - 2 * ( RBHEAP_SLAB_SLOTS - 1 ),
        control->entries - 1
      )
    ) {
      return;
    }

    slab = _RBHeap_Least_slab( control );

    if ( slab == NULL ) {
      return;
    }

    /* The least slab is on a list, so it is not full. */
    list = _RBHeap_Slab_list( control, slab, slab->live );
    _Assert( list != NULL );
    _RBHeap_Slab_remove( list, slab );

    if ( list == &control->empty ) {
      --control->empty_count;
    }

    --control->area_slab_count;
    control->spare -= RBHEAP_SLAB_SLOTS - 1 - slab->live;
    control->capacity -= RBHEAP_SLAB_SLOTS - 1;
    control->draining = slab;
    control->drain_slot = 1;
  }

  if ( _RBHeap_Drain( control, slab ) ) {
    control->draining = NULL;
    _RBHeap_Merge( control, _RBHeap_Slot( slab, 0 ), true );
  }
}

/**
 * @brief Gets the used block of the begin.
 *
 * A slab and a hole are no used block.
 *
 * @param control is the control of the heap.
 *
 * @param begin is the begin of the used block.
 *
 * @param[out] gap_begin is the begin of the gap around the block, or NULL.  On
 *   32-bit targets, the function does not set it.
 *
 * @param[out] gap_end is the end of the gap around the block.  On 32-bit
 *   targets, the function does not set it.
 *
 * @return Returns the descriptor of the used block.  It returns NULL if the
 *   begin is no begin of a used block.
 */
static inline RBHeap_Descriptor *_RBHeap_Get_used(
  const RBHeap_Control *control,
  void                 *begin,
  uintptr_t            *gap_begin,
  uintptr_t            *gap_end
)
{
  RBHeap_Descriptor *desc;

  desc = _RBHeap_Used_find( control, (uintptr_t) begin, gap_begin, gap_end );

  /* The begin of a hole plus one matches the marked begin of the hole */
  if ( desc == NULL || _RBHeap_Is_own( desc ) || _RBHeap_Is_hole( desc ) ) {
    return NULL;
  }

  return desc;
}

/*
 * Returns the descriptor of the entry with the greatest begin up to the begin.
 */
static RBHeap_Descriptor *_RBHeap_Used_floor(
  const RBHeap_Control *control,
  uintptr_t             begin
)
{
  RBHeap_Descriptor *node;
  RBHeap_Descriptor *floor;

  node = _RBHeap_Root( &control->Used_root );
  floor = NULL;

  while ( node != NULL ) {
    if ( _RBHeap_Begin( node ) <= begin ) {
      floor = node;
      node = _RBHeap_Right( node );
    } else {
      node = _RBHeap_Left( node );
    }
  }

  return floor;
}

/* Returns the hole which holds the range, else NULL. */
static RBHeap_Descriptor *_RBHeap_Hole_of(
  const RBHeap_Control *control,
  uintptr_t             begin,
  uintptr_t             end
)
{
  RBHeap_Descriptor *hole;

  hole = _RBHeap_Used_floor( control, begin );

  if (
    hole == NULL || !_RBHeap_Is_hole( hole ) || end > _RBHeap_End( hole )
  ) {
    return NULL;
  }

  return hole;
}

/* Returns true if the heap holds no used block besides at most one slab. */
static bool _RBHeap_Is_unused( const RBHeap_Control *control )
{
  const RBHeap_Descriptor *root;

  root = _RBHeap_Root( &control->Used_root );
  return root == NULL ||
         ( _RBHeap_Left( root ) == NULL && _RBHeap_Right( root ) == NULL &&
           _RBHeap_Is_slab( root ) );
}

/**
 * @brief Empties the trees of a heap without a used block.
 *
 * Each descriptor of a free block returns to its slab.  The slab of the heap,
 * if one exists, leaves the slab lists.
 *
 * @param[in, out] control is the control of the heap.
 */
static void _RBHeap_Clear( RBHeap_Control *control )
{
  RBHeap_Descriptor *desc;
  uint32_t           visits;

  visits = 0;

  while ( ( desc = _RBHeap_Free_find( control, 1, &visits ) ) != NULL ) {
    _RBHeap_Free_remove( control, desc );
    _RBHeap_Put_descriptor( control, desc );
  }

  desc = _RBHeap_Root( &control->Used_root );

  if ( desc != NULL ) {
    RBHeap_Slab *slab;

    slab = (RBHeap_Slab *) desc->begin;
    _Assert( slab->live == 0 );
    if ( slab == control->draining ) {
      control->draining = NULL;
    } else {
      _RBHeap_Slab_remove( &control->empty, slab );
      --control->empty_count;
      --control->area_slab_count;
      control->spare -= RBHEAP_SLAB_SLOTS - 1;
      control->capacity -= RBHEAP_SLAB_SLOTS - 1;
    }

    _RBTree_Initialize_empty( &control->Used_root );
    control->entries = 0;
  }
}

static bool _RBHeap_Do_add_descriptors(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
)
{
  uintptr_t begin;
  uintptr_t end;
  uintptr_t slab_begin;
  bool      unused;

  begin = (uintptr_t) area_begin;
  end = ( begin + area_size ) & ~( RBHEAP_SLAB_SIZE - 1 );
  slab_begin = ( begin + RBHEAP_SLAB_SIZE - 1 ) & ~( RBHEAP_SLAB_SIZE - 1 );

  /*
   * If the end of the area wraps, either the begin of the slab wraps too, or
   * the end lies below it.
   */
  if ( slab_begin < begin || slab_begin >= end ) {
    return false;
  }

  if (
    slab_begin < control->area_end && end > control->area_begin &&
    _RBHeap_Hole_of( control, slab_begin, end ) == NULL
  ) {
    return false;
  }

  unused = _RBHeap_Is_unused( control );

  if ( unused ) {
    _RBHeap_Clear( control );
  }

  if ( control->resident_begin == control->resident_end ) {
    control->resident_begin = slab_begin;
    control->resident_end = end;
  } else {
    if ( slab_begin < control->resident_begin ) {
      control->resident_begin = slab_begin;
    }

    if ( end > control->resident_end ) {
      control->resident_end = end;
    }
  }

  for ( ; slab_begin < end; slab_begin += RBHEAP_SLAB_SIZE ) {
    RBHeap_Slab *slab;

    slab = (RBHeap_Slab *) slab_begin;
    _RBHeap_Slab_add_outside( control, slab );
  }

  if ( unused ) {
    RBHeap_Descriptor *desc;

    control->free_size = control->area_end - control->area_begin;
    desc = _RBHeap_Get_descriptor( control );
    desc->begin = control->area_begin;
    desc->size = control->free_size;
    _RBHeap_Free_insert( control, desc );
  }

  return true;
}

bool _RBHeap_Add_descriptors(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
)
{
  ISR_lock_Context lock_context;
  bool             result;

  _RBHeap_Acquire( control, &lock_context );
  result = _RBHeap_Do_add_descriptors( control, area_begin, area_size );
  _RBHeap_Release( control, &lock_context );
  return result;
}

/* Returns the free block which ends at the end, else NULL. */
static RBHeap_Descriptor *_RBHeap_Free_before(
  const RBHeap_Control *control,
  uintptr_t             end
)
{
  const RBHeap_Descriptor *prev;
  uintptr_t                begin;

  prev = _RBHeap_Used_floor( control, end - 1 );
  begin = prev != NULL ? _RBHeap_End( prev ) : control->area_begin;

  if ( begin == end ) {
    return NULL;
  }

  return _RBHeap_Free_lookup( control, end - begin, begin );
}

/* Returns the free block which begins at the begin, else NULL. */
static RBHeap_Descriptor *_RBHeap_Free_after(
  const RBHeap_Control *control,
  uintptr_t             begin
)
{
  const RBHeap_Descriptor *prev;
  const RBHeap_Descriptor *next;
  uintptr_t                end;

  prev = _RBHeap_Used_floor( control, begin );

  if ( prev != NULL ) {
    if ( _RBHeap_Begin( prev ) == begin ) {
      return NULL;
    }

    next = _RBHeap_Successor( prev );
  } else {
    next = _RBHeap_Root( &control->Used_root );

    if ( next != NULL ) {
      const RBHeap_Descriptor *left;

      while ( ( left = _RBHeap_Left( next ) ) != NULL ) {
        next = left;
      }
    }
  }

  end = next != NULL ? _RBHeap_Begin( next ) : control->area_end;
  return _RBHeap_Free_lookup( control, end - begin, begin );
}

/* Inserts the hole into the used tree.  A spare descriptor exists. */
static void _RBHeap_Hole_insert(
  RBHeap_Control *control,
  uintptr_t       begin,
  uintptr_t       end
)
{
  RBHeap_Descriptor *hole;

  hole = _RBHeap_Get_descriptor( control );
  hole->begin = begin | 1;
  hole->size = end - begin;
  _RBHeap_Used_insert( control, hole );
}

static bool _RBHeap_Do_extend(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
)
{
  RBHeap_Descriptor *hole;
  RBHeap_Descriptor *below;
  RBHeap_Descriptor *above;
  RBHeap_Slab       *slab;
  uintptr_t          begin;
  uintptr_t          end;
  uintptr_t          size;
  uintptr_t          lower_begin;
  uintptr_t          upper_end;
  uintptr_t          need;
  bool               merge_below;
  bool               merge_above;

  begin = (uintptr_t) area_begin;

  if ( area_size > RBHEAP_MAX_SIZE ) {
    area_size = RBHEAP_MAX_SIZE;
  }

  end = ( begin + area_size ) & ~( RBHEAP_ALIGNMENT - 1 );
  begin = ( begin + RBHEAP_ALIGNMENT - 1 ) & ~( RBHEAP_ALIGNMENT - 1 );

  if ( begin < (uintptr_t) area_begin || end <= begin ) {
    return false;
  }

  if ( begin < control->resident_end && end > control->resident_begin ) {
    return false;
  }

  /* An empty heap has no area, so the first area leaves no hole */
  if ( control->area_begin == control->area_end ) {
    control->area_begin = begin;
    control->area_end = begin;
  }

  /*
   * The area leaves a hole from the lower begin to its begin and a hole from
   * its end to the upper end.  Each hole may be empty.
   */
  if ( begin >= control->area_end ) {
    hole = NULL;
    lower_begin = control->area_end;
    upper_end = end;
    merge_below = ( lower_begin == begin );
    merge_above = false;
  } else if ( end <= control->area_begin ) {
    hole = NULL;
    lower_begin = begin;
    upper_end = control->area_begin;
    merge_below = false;
    merge_above = ( upper_end == end );
  } else {
    hole = _RBHeap_Hole_of( control, begin, end );

    if ( hole == NULL ) {
      return false;
    }

    lower_begin = _RBHeap_Begin( hole );
    upper_end = _RBHeap_End( hole );
    merge_below = ( lower_begin == begin );
    merge_above = ( upper_end == end );
  }

  below = merge_below ? _RBHeap_Free_before( control, begin ) : NULL;
  above = merge_above ? _RBHeap_Free_after( control, end ) : NULL;

  /*
   * A new hole needs a descriptor.  A hole of the heap provides the descriptor
   * of one of the holes which the area leaves.  The area needs a descriptor if
   * it merges with no free block.
   */
  need = 0;

  if ( lower_begin != begin ) {
    ++need;
  }

  if ( upper_end != end ) {
    ++need;
  }

  if ( hole != NULL && need > 0 ) {
    --need;
  }

  if ( below == NULL && above == NULL ) {
    ++need;
  }

  slab = NULL;
  _RBHeap_Keep_drain( control, need );

  if ( control->spare < need ) {
    uintptr_t slab_begin;

    slab_begin = ( begin + RBHEAP_SLAB_SIZE - 1 ) & ~( RBHEAP_SLAB_SIZE - 1 );

    if (
      control->slab_source == NULL && slab_begin >= begin &&
      slab_begin <= end && end - slab_begin >= RBHEAP_SLAB_SIZE
    ) {
      slab = (RBHeap_Slab *) slab_begin;
      _RBHeap_Slab_initialize( control, slab );
    } else if ( _RBHeap_New_slab( control ) ) {
      /* The slab may come from a free block next to the area. */
      below = merge_below ? _RBHeap_Free_before( control, begin ) : NULL;
      above = merge_above ? _RBHeap_Free_after( control, end ) : NULL;
    } else {
      return false;
    }
  }

  if ( hole != NULL ) {
    if ( lower_begin != begin ) {
      hole->size = begin - lower_begin;

      if ( upper_end != end ) {
        _RBHeap_Hole_insert( control, end, upper_end );
      }
    } else if ( upper_end != end ) {
      /* The hole keeps its place in the used tree. */
      hole->begin = end | 1;
      hole->size = upper_end - end;
    } else {
      _RBHeap_Used_extract( control, hole );
      _RBHeap_Put_descriptor( control, hole );
    }
  } else if ( begin >= control->area_end ) {
    if ( lower_begin != begin ) {
      _RBHeap_Hole_insert( control, lower_begin, begin );
    }

    control->area_end = end;
  } else {
    if ( upper_end != end ) {
      _RBHeap_Hole_insert( control, end, upper_end );
    }

    control->area_begin = begin;
  }

  size = end - begin;
  control->free_size += size;
  control->Stats.size += size;
  control->Stats.min_free_size += size;

  if ( below != NULL ) {
    if ( above != NULL ) {
      size += above->size;
      _RBHeap_Free_remove( control, above );
      _RBHeap_Put_descriptor( control, above );
    }

    above = below;
    _RBHeap_Free_update( control, below, below->begin, below->size + size );
  } else if ( above != NULL ) {
    _RBHeap_Free_update( control, above, begin, above->size + size );
  } else {
    above = _RBHeap_Get_descriptor( control );
    above->begin = begin;
    above->size = size;
    _RBHeap_Free_insert( control, above );
  }

  if ( slab != NULL ) {
    RBHeap_Descriptor *desc;

    desc = _RBHeap_Carve(
      control,
      above,
      (uintptr_t) slab,
      RBHEAP_SLAB_SIZE,
      _RBHeap_Slot( slab, 0 )
    );
    _RBHeap_Used_insert( control, desc );
  }

  _RBHeap_Update_min_free_size( control );
  return true;
}

bool _RBHeap_Extend(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
)
{
  ISR_lock_Context lock_context;
  bool             result;

  _RBHeap_Acquire( control, &lock_context );
  result = _RBHeap_Do_extend( control, area_begin, area_size );
  _RBHeap_Release( control, &lock_context );
  return result;
}

void _RBHeap_Initialize_empty( RBHeap_Control *control )
{
  memset( control, 0, sizeof( *control ) );
  _ISR_lock_Initialize( &control->Lock, "RBHeap" );
}

bool _RBHeap_Initialize(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
)
{
  uintptr_t          begin;
  uintptr_t          end;
  uintptr_t          slab_begin;
  RBHeap_Slab       *slab;
  RBHeap_Descriptor *desc;

  begin = (uintptr_t) area_begin;

  if ( area_size > RBHEAP_MAX_SIZE ) {
    area_size = RBHEAP_MAX_SIZE;
  }

  end = ( begin + area_size ) & ~( RBHEAP_ALIGNMENT - 1 );
  begin = ( begin + RBHEAP_ALIGNMENT - 1 ) & ~( RBHEAP_ALIGNMENT - 1 );
  slab_begin = ( begin + RBHEAP_SLAB_SIZE - 1 ) & ~( RBHEAP_SLAB_SIZE - 1 );

  if (
    end < begin || slab_begin < begin || slab_begin > end ||
    end - slab_begin < RBHEAP_SLAB_SIZE
  ) {
    return false;
  }

  memset( control, 0, sizeof( *control ) );
  _ISR_lock_Initialize( &control->Lock, "RBHeap" );
  control->area_begin = begin;
  control->area_end = end;
  control->free_size = end - begin;

  slab = (RBHeap_Slab *) slab_begin;
  _RBHeap_Slab_initialize( control, slab );
  desc = _RBHeap_Get_descriptor( control );
  desc->begin = begin;
  desc->size = end - begin;
  _RBHeap_Free_insert( control, desc );
  desc = _RBHeap_Carve(
    control,
    desc,
    slab_begin,
    RBHEAP_SLAB_SIZE,
    _RBHeap_Slot( slab, 0 )
  );
  _RBHeap_Used_insert( control, desc );
  control->Stats.size = end - begin;
  control->Stats.min_free_size = control->free_size;
  return true;
}

bool _RBHeap_Initialize_with_slab(
  RBHeap_Control    *control,
  void              *area_begin,
  uintptr_t          area_size,
  void              *slab,
  RBHeap_Slab_source slab_source
)
{
  uintptr_t          begin;
  uintptr_t          end;
  RBHeap_Descriptor *desc;

  begin = (uintptr_t) area_begin;

  if ( area_size > RBHEAP_MAX_SIZE ) {
    area_size = RBHEAP_MAX_SIZE;
  }

  end = ( begin + area_size ) & ~( RBHEAP_ALIGNMENT - 1 );
  begin = ( begin + RBHEAP_ALIGNMENT - 1 ) & ~( RBHEAP_ALIGNMENT - 1 );

  if ( begin < (uintptr_t) area_begin || end <= begin ) {
    return false;
  }

  memset( control, 0, sizeof( *control ) );
  _ISR_lock_Initialize( &control->Lock, "RBHeap" );
  control->area_begin = begin;
  control->area_end = end;
  control->free_size = end - begin;
  control->slab_source = slab_source;
  _RBHeap_Slab_add_outside( control, slab );
  desc = _RBHeap_Get_descriptor( control );
  desc->begin = begin;
  desc->size = end - begin;
  _RBHeap_Free_insert( control, desc );
  control->Stats.size = end - begin;
  control->Stats.min_free_size = control->free_size;
  return true;
}

void *_RBHeap_Allocate( RBHeap_Control *control, uintptr_t size )
{
  return _RBHeap_Allocate_aligned( control, size, RBHEAP_ALIGNMENT );
}

static void *_RBHeap_Do_allocate_aligned(
  RBHeap_Control *control,
  uintptr_t       size,
  uintptr_t       alignment,
  uintptr_t       boundary
)
{
  uintptr_t          area_size;
  uintptr_t          block_size;
  uintptr_t          used_begin;
  RBHeap_Descriptor *desc;
  uint32_t           visits;

  if ( size > RBHEAP_MAX_SIZE || alignment > RBHEAP_MAX_SIZE ) {
    ++control->Stats.failed_allocs;
    return NULL;
  }

  area_size = size;

  if ( size < RBHEAP_MIN_SIZE ) {
    size = RBHEAP_MIN_SIZE;
  }

  size += RBHEAP_GUARD_SIZE;

  if ( alignment < RBHEAP_ALIGNMENT ) {
    alignment = RBHEAP_ALIGNMENT;
  }

  block_size = ( size + RBHEAP_ALIGNMENT - 1 ) & ~( RBHEAP_ALIGNMENT - 1 );

  visits = 0;

  if ( _RBHeap_Reserve_entry( control ) ) {
    desc = _RBHeap_Find(
      control,
      block_size,
      alignment,
      boundary,
      area_size,
      &used_begin,
      &visits
    );
  } else {
    desc = NULL;
  }

  _Assert(
    desc == NULL ||
    control->spare >= _RBHeap_Carve_descriptors( desc, used_begin, block_size )
  );
  ++control->Stats.searches;

  if ( visits > control->Stats.max_search ) {
    control->Stats.max_search = visits;
  }

  if ( desc == NULL ) {
    ++control->Stats.failed_allocs;
    return NULL;
  }

  desc = _RBHeap_Carve( control, desc, used_begin, block_size, NULL );
  _RBHeap_Used_insert( control, desc );
  _RBHeap_Guard_set( used_begin, block_size );
  ++control->Stats.allocs;
  ++control->Stats.used_blocks;
  control->Stats.lifetime_allocated += block_size;
  _RBHeap_Update_min_free_size( control );
  return (void *) used_begin;
}

void *_RBHeap_Allocate_aligned(
  RBHeap_Control *control,
  uintptr_t       size,
  uintptr_t       alignment
)
{
  ISR_lock_Context lock_context;
  void            *result;

  _RBHeap_Acquire( control, &lock_context );
  result = _RBHeap_Do_allocate_aligned( control, size, alignment, 0 );
  _RBHeap_Release( control, &lock_context );
  return result;
}

static RBHeap_Resize_status _RBHeap_Do_resize(
  RBHeap_Control *control,
  void           *begin,
  uintptr_t       size,
  uintptr_t      *old_size
)
{
  RBHeap_Descriptor *desc;
  RBHeap_Descriptor *next;
  uintptr_t          block_size;
  uintptr_t          current_size;
  uintptr_t          gap_end;

  desc = _RBHeap_Get_used( control, begin, NULL, &gap_end );

  if ( _RBHeap_Is_invalid( desc ) ) {
    *old_size = 0;
    return RBHEAP_RESIZE_INVALID_BLOCK;
  }

  current_size = desc->size;
  *old_size = current_size - RBHEAP_GUARD_SIZE;

#if defined( RTEMS_SMP )
  if ( _RBHeap_Is_bound( control, desc ) ) {
    return RBHEAP_RESIZE_BOUND;
  }
#endif

  if ( size > RBHEAP_MAX_SIZE ) {
    return RBHEAP_RESIZE_UNSATISFIED;
  }

  if ( size < RBHEAP_MIN_SIZE ) {
    size = RBHEAP_MIN_SIZE;
  }

  size += RBHEAP_GUARD_SIZE;
  block_size = ( size + RBHEAP_ALIGNMENT - 1 ) & ~( RBHEAP_ALIGNMENT - 1 );

  if ( block_size == current_size ) {
    return RBHEAP_RESIZE_SUCCESSFUL;
  }

#if UINTPTR_MAX == UINT32_MAX
  gap_end = _RBHeap_Gap_end( control, desc );
#endif

  next = _RBHeap_Next_free( control, desc, gap_end );

  if ( block_size > current_size ) {
    uintptr_t need;

    need = block_size - current_size;

    if ( next == NULL || next->size < need ) {
      return RBHEAP_RESIZE_UNSATISFIED;
    }

    if ( next->size == need ) {
      _RBHeap_Free_remove( control, next );
      _RBHeap_Put_descriptor( control, next );
    } else {
      _RBHeap_Free_update(
        control,
        next,
        next->begin + need,
        next->size - need
      );
    }

    desc->size = block_size;
    control->free_size -= need;
    control->Stats.lifetime_allocated += need;
    _RBHeap_Guard_set( desc->begin, block_size );
    _RBHeap_Release_slab( control );
  } else {
    uintptr_t rest;

    rest = current_size - block_size;

    if ( next != NULL ) {
      _RBHeap_Free_update(
        control,
        next,
        next->begin - rest,
        next->size + rest
      );
    } else if ( _RBHeap_Reserve_descriptor( control ) ) {
      RBHeap_Descriptor *tail;

      tail = _RBHeap_Get_descriptor( control );
      tail->begin = desc->begin + block_size;
      tail->size = rest;
      _RBHeap_Free_insert( control, tail );
    } else {
      return RBHEAP_RESIZE_SUCCESSFUL;
    }

    desc->size = block_size;
    control->free_size += rest;
    control->Stats.lifetime_freed += rest;
    _RBHeap_Guard_set( desc->begin, block_size );
  }

  return RBHEAP_RESIZE_SUCCESSFUL;
}

RBHeap_Resize_status _RBHeap_Resize(
  RBHeap_Control *control,
  void           *begin,
  uintptr_t       size,
  uintptr_t      *old_size
)
{
  ISR_lock_Context     lock_context;
  RBHeap_Resize_status status;

  _RBHeap_Acquire( control, &lock_context );
  status = _RBHeap_Do_resize( control, begin, size, old_size );

  if ( status == RBHEAP_RESIZE_SUCCESSFUL ) {
    ++control->Stats.resizes;
    _RBHeap_Update_min_free_size( control );
  }

  _RBHeap_Release( control, &lock_context );
  return status;
}

/* Frees the used block of the descriptor of the heap. */
static void _RBHeap_Free_used(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc,
  uintptr_t          gap_begin,
  uintptr_t          gap_end
)
{
  (void) gap_begin;
  (void) gap_end;
  ++control->Stats.frees;
  --control->Stats.used_blocks;
  control->Stats.lifetime_freed += desc->size;

#if UINTPTR_MAX == UINT32_MAX
  _RBHeap_Merge( control, desc, false );
#else
  _RBHeap_Merge_gap( control, desc, gap_begin, gap_end, false );
#endif
  _RBHeap_Release_slab( control );
}

static bool _RBHeap_Do_free( RBHeap_Control *control, void *begin )
{
  RBHeap_Descriptor *desc;
  uintptr_t          gap_begin;
  uintptr_t          gap_end;

  /* The caller returns for a NULL block. */
  _Assert( begin != NULL );

  desc = _RBHeap_Get_used( control, begin, &gap_begin, &gap_end );

  if ( _RBHeap_Is_invalid( desc ) ) {
    return false;
  }

#if defined( RTEMS_SMP )
  if ( _RBHeap_Is_bound( control, desc ) ) {
    return false;
  }
#endif

  _RBHeap_Free_used( control, desc, gap_begin, gap_end );
  return true;
}

bool _RBHeap_Free( RBHeap_Control *control, void *begin )
{
  ISR_lock_Context lock_context;
  bool             result;

  if ( begin == NULL ) {
    return true;
  }

  _RBHeap_Acquire( control, &lock_context );
  result = _RBHeap_Do_free( control, begin );
  _RBHeap_Release( control, &lock_context );
  return result;
}

#if defined( RTEMS_SMP )
/*
 * A processor owns the blocks which it binds.  A bound block stays a used
 * block of the heap.  Its heap descriptor is a bound descriptor of the
 * processor, and a processor descriptor of the same index describes it in the
 * processor.  A free block of a processor lies in the bin of the largest size
 * class which its size reaches.  A used block of a processor lies in the used
 * tree of the processor.
 *
 * The processor changes its bins and its used tree with interrupts disabled.
 * A free on another processor sets the kept bit of the processor descriptor
 * and pushes the descriptor onto the kept list of the owner.  The kept links
 * of the owner link the list by the index of each descriptor plus one.  The
 * heap therefore keeps no data in the memory of a block.  A miss of the bins
 * drains one kept block into its bin.  Only the owner reads its bins, so the
 * free on another processor cannot see whether the block lies in a bin.  The
 * owner checks the kept bit when it takes a descriptor out of a bin and when
 * it drains a block.
 *
 * Each allocation and each free takes the lock of the heap at most once.
 */

#define BITS_PER_WORD ( sizeof( unsigned long ) * CHAR_BIT )

typedef struct RBHeap_Processor_descriptor {
  union {
    /**
     * @brief The node of a used block in the used tree of the processor.
     */
    RBTree_Node Node;

    /**
     * @brief The next descriptor of a bin or of the spare list.
     */
    struct RBHeap_Processor_descriptor *next;
  };

  /**
   * @brief The begin of the block.
   */
  uintptr_t begin;

  /**
   * @brief The size of the block without the guard word.
   */
  uintptr_t size;
} RBHeap_Processor_descriptor;

typedef struct RBHeap_Processor {
  /**
   * @brief The used blocks of the processor ordered by the begin.
   */
  RBTree_Control Used;

  /**
   * @brief The first descriptor of each bin.
   */
  RBHeap_Processor_descriptor **bins;

  /**
   * @brief The count of descriptors of each bin.
   */
  uint32_t *bin_counts;

  /**
   * @brief The processor descriptors.
   */
  RBHeap_Processor_descriptor *descs;

  /**
   * @brief The kept bit of each descriptor.
   *
   * A set bit marks a descriptor whose block lies in the kept list.
   */
  Atomic_Ulong *kept_bits;

  /**
   * @brief The count of blocks in the bins.
   *
   * Only the owner writes this member.  _RBHeap_Get_processor_information()
   * reads it on each processor.
   */
  Atomic_Uintptr free_blocks;

  /**
   * @brief The total size of the blocks in the bins, the guard words
   *   included.
   *
   * Only the owner writes this member.  _RBHeap_Get_processor_information()
   * reads it on each processor.
   */
  Atomic_Uintptr free_bytes;

  /**
   * @brief The descriptors without a block.
   */
  RBHeap_Processor_descriptor *spare;

  /**
   * @brief The bound descriptors of the same index.
   */
  RBHeap_Descriptor *bound;

  /**
   * @brief The kept link of each descriptor.
   *
   * The link is the index of the next descriptor of the kept list plus one,
   * else zero.
   */
  uintptr_t *kept_links;

  /**
   * @brief The index plus one of the first descriptor of the kept list which
   *   the processor took and did not drain yet, else zero.
   */
  uintptr_t pending;

  /**
   * @brief The index plus one of the first descriptor of the kept list which
   *   other processors push onto, else zero.
   *
   * Other processors write this member, so it begins a cache line of its own.
   */
  Atomic_Uintptr kept RTEMS_ALIGNED( CPU_CACHE_LINE_BYTES );

  /**
   * @brief The count of blocks in the kept list.
   */
  Atomic_Uintptr kept_blocks;

  /**
   * @brief The total size of the blocks in the kept list, the guard words
   *   included.
   */
  Atomic_Uintptr kept_bytes;
} RTEMS_ALIGNED( CPU_CACHE_LINE_BYTES ) RBHeap_Processor;

/**
 * @brief The status of a free through the processor blocks.
 */
typedef enum {
  /**
   * @brief The heap freed the block.
   */
  RBHEAP_FREE_FREED,

  /**
   * @brief A processor bound the block.  The block stays a used block of the
   *   heap.
   */
  RBHEAP_FREE_BOUND,

  /**
   * @brief The block is a processor block of another processor.  The block
   *   went into the kept list of its processor.
   */
  RBHEAP_FREE_DEFERRED,

  /**
   * @brief The address is no begin of a used block, the guard word of the
   *   block is overwritten, or the free of the processor block is invalid.
   *   The heap is unchanged.
   */
  RBHEAP_FREE_INVALID
} RBHeap_Free_status;

static uint32_t _RBHeap_Processor_Msb( uintptr_t value )
{
  return (uint32_t) ( sizeof( unsigned long ) * CHAR_BIT - 1 ) -
         (uint32_t) __builtin_clzl( (unsigned long) value );
}

/*
 * A size class has a size in units of the alignment.  The classes of one to
 * four units follow each other.  Above four units, each power of two has four
 * classes in steps of a quarter of the power.
 */
static uint32_t _RBHeap_Processor_Class_up( uintptr_t units )
{
  uint32_t shift;
  uint32_t size_class;

  if ( units <= 4 ) {
    return (uint32_t) units - 1;
  }

  shift = _RBHeap_Processor_Msb( units - 1 );
  size_class = 4 * ( shift - 1 ) +
               (uint32_t) ( ( units - 1 - ( (uintptr_t) 1 << shift ) ) >>
                            ( shift - 2 ) );
  _Assert( size_class < 4 * ( sizeof( uintptr_t ) * CHAR_BIT - 2 ) );
  return size_class;
}

static uintptr_t _RBHeap_Processor_Class_units( uint32_t size_class )
{
  uint32_t shift;

  _Assert( size_class < 4 * ( sizeof( uintptr_t ) * CHAR_BIT - 2 ) );

  if ( size_class < 4 ) {
    return size_class + 1;
  }

  shift = size_class / 4 + 1;
  return ( (uintptr_t) 1 << shift ) +
         ( (uintptr_t) ( size_class % 4 + 1 ) << ( shift - 2 ) );
}

/* The units are at least one. */
static uint32_t _RBHeap_Processor_Class_down( uintptr_t units )
{
  uint32_t size_class;

  size_class = _RBHeap_Processor_Class_up( units );

  if ( _RBHeap_Processor_Class_units( size_class ) > units ) {
    --size_class;
  }

  return size_class;
}

static RBHeap_Processor *_RBHeap_Processor_Current(
  const RBHeap_Control *control
)
{
  return &control->processors[ _Per_CPU_Get_index( _Per_CPU_Get() ) ];
}

static bool _RBHeap_Processor_Less(
  const void        *left,
  const RBTree_Node *right
)
{
  const uintptr_t                   *begin;
  const RBHeap_Processor_descriptor *desc;

  begin = left;
  desc = (const RBHeap_Processor_descriptor *) right;
  return *begin < desc->begin;
}

static void *_RBHeap_Processor_Map( RBTree_Node *node )
{
  return node;
}

static bool _RBHeap_Processor_Equal(
  const void        *left,
  const RBTree_Node *right
)
{
  const uintptr_t                   *begin;
  const RBHeap_Processor_descriptor *desc;

  begin = left;
  desc = (const RBHeap_Processor_descriptor *) right;
  return *begin == desc->begin;
}

static RBHeap_Processor_descriptor *_RBHeap_Processor_Used_find(
  RBHeap_Processor *cpu,
  uintptr_t         begin
)
{
  return _RBTree_Find_inline(
    &cpu->Used,
    &begin,
    _RBHeap_Processor_Equal,
    _RBHeap_Processor_Less,
    _RBHeap_Processor_Map
  );
}

static void _RBHeap_Processor_Used_insert(
  RBHeap_Processor            *cpu,
  RBHeap_Processor_descriptor *desc
)
{
  _RBTree_Initialize_node( &desc->Node );
  (void) _RBTree_Insert_inline(
    &cpu->Used,
    &desc->Node,
    &desc->begin,
    _RBHeap_Processor_Less
  );
}

/*
 * Returns the size class of the block of a request of the size.  The heap
 * rounds the size of a block in the same way.
 */
static uint32_t _RBHeap_Processor_Class_of_request( uintptr_t size )
{
  if ( size < RBHEAP_MIN_SIZE ) {
    size = RBHEAP_MIN_SIZE;
  }

  return _RBHeap_Processor_Class_up(
    ( size + RBHEAP_GUARD_SIZE + RBHEAP_ALIGNMENT - 1 ) / RBHEAP_ALIGNMENT
  );
}

/*
 * Returns the bin of a block of the size without the guard word.  Each request
 * of the size class of the bin fits into the block.
 */
static uint32_t _RBHeap_Processor_Bin_of( uintptr_t size )
{
  return _RBHeap_Processor_Class_down(
    ( size + RBHEAP_GUARD_SIZE ) / RBHEAP_ALIGNMENT
  );
}

/*
 * Adds the deltas to the bin counters of the processor.  Only the owner writes
 * the counters, so a relaxed load and store suffice.
 */
static void _RBHeap_Processor_Add_free(
  RBHeap_Processor *cpu,
  uintptr_t         blocks,
  uintptr_t         bytes
)
{
  _Atomic_Store_uintptr(
    &cpu->free_blocks,
    _Atomic_Load_uintptr( &cpu->free_blocks, ATOMIC_ORDER_RELAXED ) + blocks,
    ATOMIC_ORDER_RELAXED
  );
  _Atomic_Store_uintptr(
    &cpu->free_bytes,
    _Atomic_Load_uintptr( &cpu->free_bytes, ATOMIC_ORDER_RELAXED ) + bytes,
    ATOMIC_ORDER_RELAXED
  );
}

static void _RBHeap_Processor_Bin_push(
  RBHeap_Processor            *cpu,
  uint32_t                     bin,
  RBHeap_Processor_descriptor *desc
)
{
  desc->next = cpu->bins[ bin ];
  cpu->bins[ bin ] = desc;
  ++cpu->bin_counts[ bin ];
  _RBHeap_Processor_Add_free( cpu, 1, desc->size + RBHEAP_GUARD_SIZE );
}

/* Frees the block of the bound descriptor.  The heap has a spare descriptor. */
static void _RBHeap_Do_free_bound(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc
)
{
  ++control->Stats.frees;
  --control->Stats.used_blocks;
  control->Stats.lifetime_freed += desc->size;
  _RBHeap_Merge( control, desc, true );
  _RBHeap_Release_slab( control );
  _RBHeap_Update_min_free_size( control );
}

/*
 * Frees the block of the bound descriptor, if the heap has a descriptor for
 * the free block.
 */
static bool _RBHeap_Free_bound(
  RBHeap_Control    *control,
  RBHeap_Descriptor *desc
)
{
  ISR_lock_Context lock_context;
  bool             result;

  _Assert( _RBHeap_Is_bound( control, desc ) );
  _RBHeap_Acquire( control, &lock_context );
  result = _RBHeap_Reserve_descriptor( control );

  if ( result ) {
    _RBHeap_Do_free_bound( control, desc );
  }

  _RBHeap_Release( control, &lock_context );
  return result;
}

/*
 * Puts the free block of the descriptor into its bin.  A block for a full bin
 * goes to the heap.
 */
static void _RBHeap_Processor_Put(
  RBHeap_Control              *control,
  RBHeap_Processor            *cpu,
  RBHeap_Processor_descriptor *desc
)
{
  uint32_t bin;

  bin = _RBHeap_Processor_Bin_of( desc->size );

  if (
    cpu->bin_counts[ bin ] >= control->bin_capacity &&
    _RBHeap_Free_bound( control, &cpu->bound[ desc - cpu->descs ] )
  ) {
    desc->next = cpu->spare;
    cpu->spare = desc;
    return;
  }

  _RBHeap_Processor_Bin_push( cpu, bin, desc );
}

static uintptr_t _RBHeap_Processor_Index(
  const RBHeap_Processor            *cpu,
  const RBHeap_Processor_descriptor *desc
)
{
  return (uintptr_t) ( desc - cpu->descs );
}

static bool _RBHeap_Processor_Test_bit( Atomic_Ulong *bits, uintptr_t index )
{
  return ( _Atomic_Load_ulong(
             &bits[ index / BITS_PER_WORD ],
             ATOMIC_ORDER_RELAXED
           ) &
           ( 1UL << ( index % BITS_PER_WORD ) ) ) != 0;
}

static void _RBHeap_Processor_Clear_bit( Atomic_Ulong *bits, uintptr_t index )
{
  (void) _Atomic_Fetch_and_ulong(
    &bits[ index / BITS_PER_WORD ],
    ~( 1UL << ( index % BITS_PER_WORD ) ),
    ATOMIC_ORDER_RELAXED
  );
}

/**
 * @brief Moves one block of the kept list into its bin, also into a full bin.
 *
 * @param[in, out] cpu is the processor blocks of the current processor.
 */
static RTEMS_NO_INLINE void _RBHeap_Processor_Drain_kept(
  RBHeap_Processor *cpu
)
{
  uintptr_t                    index;
  RBHeap_Processor_descriptor *desc;

  if ( cpu->pending == 0 ) {
    cpu->pending = _Atomic_Exchange_uintptr(
      &cpu->kept,
      0,
      ATOMIC_ORDER_ACQUIRE
    );

    if ( cpu->pending == 0 ) {
      return;
    }
  }

  index = cpu->pending - 1;
  cpu->pending = cpu->kept_links[ index ];
  desc = &cpu->descs[ index ];

  /* A kept block which lies in a bin was freed twice. */
  if ( _RBHeap_Processor_Used_find( cpu, desc->begin ) != desc ) {
    _Terminate(
      RTEMS_FATAL_SOURCE_INVALID_HEAP_FREE,
      (Internal_errors_t) desc->begin
    );
  }

  (void)
    _Atomic_Fetch_sub_uintptr( &cpu->kept_blocks, 1, ATOMIC_ORDER_RELAXED );
  (void) _Atomic_Fetch_sub_uintptr(
    &cpu->kept_bytes,
    desc->size + RBHEAP_GUARD_SIZE,
    ATOMIC_ORDER_RELAXED
  );
  _RBHeap_Processor_Clear_bit( cpu->kept_bits, index );
  _RBTree_Extract( &cpu->Used, &desc->Node );
  _RBHeap_Processor_Bin_push(
    cpu,
    _RBHeap_Processor_Bin_of( desc->size ),
    desc
  );
}

void *_RBHeap_Allocate_from_processor(
  RBHeap_Control *control,
  uintptr_t       size
)
{
  ISR_Level                    level;
  RBHeap_Processor            *cpu;
  RBHeap_Processor_descriptor *desc;
  uint32_t                     bin;
  void                        *block;

  if (
    control->processors == NULL || size == 0 ||
    size > control->processor_max_size
  ) {
    return NULL;
  }

  bin = _RBHeap_Processor_Class_of_request( size );

#ifdef RBHEAP_GUARD
  /* Only with the guard word, a request of the maximum size has no bin. */
  if ( bin >= control->bin_count ) {
    return NULL;
  }
#else
  _Assert( bin < control->bin_count );
#endif

  _ISR_Local_disable( level );
  cpu = _RBHeap_Processor_Current( control );
  desc = cpu->bins[ bin ];

  if ( desc == NULL ) {
    _RBHeap_Processor_Drain_kept( cpu );
    desc = cpu->bins[ bin ];
  }

  if ( desc != NULL ) {
    /* Another processor freed the free block of the bin. */
    if (
      _RBHeap_Processor_Test_bit(
        cpu->kept_bits,
        _RBHeap_Processor_Index( cpu, desc )
      )
    ) {
      _Terminate(
        RTEMS_FATAL_SOURCE_INVALID_HEAP_FREE,
        (Internal_errors_t) desc->begin
      );
    }

    cpu->bins[ bin ] = desc->next;
    --cpu->bin_counts[ bin ];
    _RBHeap_Processor_Add_free(
      cpu,
      (uintptr_t) -1,
      (uintptr_t) -( desc->size + RBHEAP_GUARD_SIZE )
    );
    _RBHeap_Processor_Used_insert( cpu, desc );
    block = (void *) desc->begin;
  } else {
    block = NULL;
  }

  _ISR_Local_enable( level );
  return block;
}

/**
 * @brief Binds the used block to the processor.
 *
 * The heap ISR lock is held.
 *
 * @param control is the control of the heap.
 *
 * @param[in, out] cpu is the processor blocks of the current processor.
 *
 * @param begin is the begin of the used block.
 *
 * @param size is the size of the used block.
 *
 * @return Returns the bound descriptor of the block.  It returns NULL if the
 *   block is too large, the processor has no spare pair or the bin of the
 *   block is full.
 */
static RBHeap_Descriptor *_RBHeap_Processor_Bind(
  const RBHeap_Control *control,
  RBHeap_Processor     *cpu,
  uintptr_t             begin,
  uintptr_t             size
)
{
  RBHeap_Processor_descriptor *desc;
  uint32_t                     bin;

  desc = cpu->spare;

  if ( size > control->processor_max_size || desc == NULL ) {
    return NULL;
  }

  bin = _RBHeap_Processor_Bin_of( size );
  _Assert( bin < control->bin_count );

  if ( cpu->bin_counts[ bin ] >= control->bin_capacity ) {
    return NULL;
  }

  cpu->spare = desc->next;
  desc->begin = begin;
  desc->size = size;
  _RBHeap_Processor_Bin_push( cpu, bin, desc );
  return &cpu->bound[ desc - cpu->descs ];
}

/**
 * @brief Puts the block of the bound descriptor into the kept list of its
 *   processor.
 *
 * The heap ISR lock is held.
 *
 * @param control is the control of the heap.
 *
 * @param cpu is the processor blocks of the current processor.
 *
 * @param bound is the bound descriptor of the block.
 *
 * @retval true The block is in the kept list of its processor.
 *
 * @retval false The block belongs to the current processor, or its kept bit
 *   is set already.  The free is invalid.
 */
static bool _RBHeap_Processor_Release(
  const RBHeap_Control   *control,
  const RBHeap_Processor *cpu,
  RBHeap_Descriptor      *bound
)
{
  uintptr_t         index;
  RBHeap_Processor *owner;
  unsigned long     bit;
  unsigned long     previous;
  uintptr_t         head;

  index = (uintptr_t) ( bound - (RBHeap_Descriptor *) control->bound_begin );
  owner = &control->processors[ index / control->processor_pairs ];

  if ( owner == cpu ) {
    return false;
  }

  index %= control->processor_pairs;
  bit = 1UL << ( index % BITS_PER_WORD );
  previous = _Atomic_Fetch_or_ulong(
    &owner->kept_bits[ index / BITS_PER_WORD ],
    bit,
    ATOMIC_ORDER_RELAXED
  );

  if ( ( previous & bit ) != 0 ) {
    return false;
  }

  (void)
    _Atomic_Fetch_add_uintptr( &owner->kept_blocks, 1, ATOMIC_ORDER_RELAXED );
  (void) _Atomic_Fetch_add_uintptr(
    &owner->kept_bytes,
    bound->size,
    ATOMIC_ORDER_RELAXED
  );
  head = _Atomic_Load_uintptr( &owner->kept, ATOMIC_ORDER_RELAXED );

  do {
    owner->kept_links[ index ] = head;
  } while ( !_Atomic_Compare_exchange_uintptr(
    &owner->kept,
    &head,
    index + 1,
    ATOMIC_ORDER_RELEASE,
    ATOMIC_ORDER_RELAXED
  ) );

  return true;
}

/*
 * Frees the block to the heap, binds it to the processor, or puts it into the
 * kept list of the processor of its bound descriptor.  The heap lock is held.
 */
static RBHeap_Free_status _RBHeap_Do_free_to_heap(
  RBHeap_Control   *control,
  RBHeap_Processor *cpu,
  void             *begin
)
{
  RBHeap_Descriptor *desc;
  RBHeap_Descriptor *bound;
  uintptr_t          gap_begin;
  uintptr_t          gap_end;

  desc = _RBHeap_Get_used( control, begin, &gap_begin, &gap_end );

  if ( _RBHeap_Is_invalid( desc ) ) {
    return RBHEAP_FREE_INVALID;
  }

  if ( _RBHeap_Is_bound( control, desc ) ) {
    if ( !_RBHeap_Processor_Release( control, cpu, desc ) ) {
      return RBHEAP_FREE_INVALID;
    }

    return RBHEAP_FREE_DEFERRED;
  }

  bound = _RBHeap_Processor_Bind(
    control,
    cpu,
    desc->begin,
    desc->size - RBHEAP_GUARD_SIZE
  );

  if ( bound == NULL ) {
    _RBHeap_Free_used( control, desc, gap_begin, gap_end );
    return RBHEAP_FREE_FREED;
  }

  bound->begin = desc->begin;
  bound->size = desc->size;
  _RBTree_Replace_node( &control->Used_root, &desc->Node, &bound->Node );
  _RBHeap_Put_descriptor( control, desc );
  _RBHeap_Release_slab( control );
  return RBHEAP_FREE_BOUND;
}

#ifdef RBHEAP_GUARD
/*
 * Returns true if the block of the descriptor is in a bin of the processor or
 * if the guard of the block is overwritten.
 */
static bool _RBHeap_Processor_Is_invalid(
  RBHeap_Processor                  *cpu,
  const RBHeap_Processor_descriptor *desc
)
{
  return _RBHeap_Processor_Test_bit(
           cpu->kept_bits,
           _RBHeap_Processor_Index( cpu, desc )
         ) ||
         !_RBHeap_Guard_is_intact(
           desc->begin,
           desc->size + RBHEAP_GUARD_SIZE
         );
}
#else
/* Returns true if the block of the descriptor is in a bin of the processor. */
static bool _RBHeap_Processor_Is_invalid(
  RBHeap_Processor                  *cpu,
  const RBHeap_Processor_descriptor *desc
)
{
  return _RBHeap_Processor_Test_bit(
    cpu->kept_bits,
    _RBHeap_Processor_Index( cpu, desc )
  );
}
#endif

bool _RBHeap_Free_to_processor( RBHeap_Control *control, void *block )
{
  ISR_Level                    level;
  ISR_lock_Context             lock_context;
  RBHeap_Processor            *cpu;
  RBHeap_Processor_descriptor *desc;
  RBHeap_Free_status           status;

  if ( block == NULL ) {
    return true;
  }

  if ( control->processors == NULL ) {
    return _RBHeap_Free( control, block );
  }

  _ISR_Local_disable( level );
  cpu = _RBHeap_Processor_Current( control );
  desc = _RBHeap_Processor_Used_find( cpu, (uintptr_t) block );

  if ( desc != NULL ) {
    if ( _RBHeap_Processor_Is_invalid( cpu, desc ) ) {
      _ISR_Local_enable( level );
      return false;
    }

    _RBTree_Extract( &cpu->Used, &desc->Node );
    _RBHeap_Processor_Put( control, cpu, desc );
    _ISR_Local_enable( level );
    return true;
  }

  _RBHeap_Acquire( control, &lock_context );
  status = _RBHeap_Do_free_to_heap( control, cpu, block );
  _RBHeap_Release( control, &lock_context );
  _ISR_Local_enable( level );
  return status != RBHEAP_FREE_INVALID;
}

bool _RBHeap_Processor_keeps(
  const RBHeap_Control *control,
  uintptr_t             size,
  uintptr_t             old_size
)
{
  (void) control;

  if ( size > old_size ) {
    return false;
  }

  return _RBHeap_Processor_Class_of_request( size ) >=
         _RBHeap_Processor_Bin_of( old_size );
}

uintptr_t _RBHeap_Round_for_processor(
  const RBHeap_Control *control,
  uintptr_t             size
)
{
  uint32_t size_class;

  if (
    control->processors == NULL || size == 0 ||
    size > control->processor_max_size
  ) {
    return size;
  }

  size_class = _RBHeap_Processor_Class_of_request( size );

#ifdef RBHEAP_GUARD
  /* Only with the guard word, a request of the maximum size has no bin. */
  if ( size_class >= control->bin_count ) {
    return size;
  }
#else
  _Assert( size_class < control->bin_count );
#endif

  return _RBHeap_Processor_Class_units( size_class ) * RBHEAP_ALIGNMENT -
         RBHEAP_GUARD_SIZE;
}

void _RBHeap_Get_processor_information(
  const RBHeap_Control   *control,
  Heap_Information_block *info
)
{
  uint32_t i;

  if ( control->processors == NULL ) {
    return;
  }

  for ( i = 0; i < control->processor_count; ++i ) {
    const RBHeap_Processor *cpu;
    uintptr_t               blocks;
    uintptr_t               bytes;

    cpu = &control->processors[ i ];
    blocks = _Atomic_Load_uintptr( &cpu->free_blocks, ATOMIC_ORDER_RELAXED ) +
             _Atomic_Load_uintptr( &cpu->kept_blocks, ATOMIC_ORDER_RELAXED );
    bytes = _Atomic_Load_uintptr( &cpu->free_bytes, ATOMIC_ORDER_RELAXED ) +
            _Atomic_Load_uintptr( &cpu->kept_bytes, ATOMIC_ORDER_RELAXED );
    info->Used.number -= blocks;
    info->Used.total -= bytes;
    info->Free.number += blocks;
    info->Free.total += bytes;
  }
}

static void _RBHeap_Processor_Free_parts(
  RBHeap_Control   *control,
  RBHeap_Processor *cpus,
  uint32_t          cpu_count
)
{
  uint32_t i;

  for ( i = 0; i < cpu_count; ++i ) {
    (void) _RBHeap_Free( control, cpus[ i ].bins );
  }
}

bool _RBHeap_Initialize_processor_blocks(
  RBHeap_Control *control,
  uint32_t        processor_count,
  uintptr_t       descriptors,
  uintptr_t       max_size
)
{
  uintptr_t          pairs;
  uint32_t           bin_count;
  uintptr_t          words;
  uintptr_t          total;
  uintptr_t          part_size;
  RBHeap_Processor  *cpus;
  RBHeap_Descriptor *bound;
  uint32_t           i;

  if ( descriptors == 0 ) {
    return true;
  }

  _Assert( max_size >= 4 * RBHEAP_ALIGNMENT );
  _Assert( ( max_size & ( max_size - 1 ) ) == 0 );

  pairs = descriptors / 2;
  bin_count = _RBHeap_Processor_Class_up( max_size / RBHEAP_ALIGNMENT ) + 1;

  /* The application configuration checks the count of descriptors. */
  _Assert( pairs >= bin_count );

  words = ( pairs + BITS_PER_WORD - 1 ) / BITS_PER_WORD;
  total = processor_count * pairs;
  part_size = words * sizeof( *cpus->kept_bits ) +
              pairs * sizeof( *cpus->kept_links ) +
              pairs * sizeof( *cpus->descs ) +
              bin_count * sizeof( *cpus->bins ) +
              bin_count * sizeof( *cpus->bin_counts );

  cpus = _RBHeap_Allocate_aligned(
    control,
    processor_count * sizeof( *cpus ),
    CPU_CACHE_LINE_BYTES
  );
  bound = _RBHeap_Allocate( control, total * sizeof( *bound ) );

  if ( cpus == NULL || bound == NULL ) {
    (void) _RBHeap_Free( control, bound );
    (void) _RBHeap_Free( control, cpus );
    return false;
  }

  memset( cpus, 0, processor_count * sizeof( *cpus ) );

  for ( i = 0; i < processor_count; ++i ) {
    RBHeap_Processor *cpu;
    char             *part;
    uintptr_t         j;

    cpu = &cpus[ i ];
    part = _RBHeap_Allocate( control, part_size );

    if ( part == NULL ) {
      _RBHeap_Processor_Free_parts( control, cpus, i );
      (void) _RBHeap_Free( control, bound );
      (void) _RBHeap_Free( control, cpus );
      return false;
    }

    memset( part, 0, part_size );

    /* The bins begin the part, so that the part is freed through them. */
    cpu->bins = (RBHeap_Processor_descriptor **) part;
    part += bin_count * sizeof( *cpu->bins );
    cpu->kept_bits = (Atomic_Ulong *) part;
    part += words * sizeof( *cpu->kept_bits );
    cpu->kept_links = (uintptr_t *) part;
    part += pairs * sizeof( *cpu->kept_links );
    cpu->descs = (RBHeap_Processor_descriptor *) part;
    part += pairs * sizeof( *cpu->descs );
    cpu->bin_counts = (uint32_t *) part;
    cpu->bound = &bound[ i * pairs ];
    _RBTree_Initialize_empty( &cpu->Used );
    _Atomic_Init_uintptr( &cpu->kept, 0 );
    _Atomic_Init_uintptr( &cpu->kept_blocks, 0 );
    _Atomic_Init_uintptr( &cpu->kept_bytes, 0 );
    _Atomic_Init_uintptr( &cpu->free_blocks, 0 );
    _Atomic_Init_uintptr( &cpu->free_bytes, 0 );

    for ( j = 0; j < words; ++j ) {
      _Atomic_Init_ulong( &cpu->kept_bits[ j ], 0 );
    }

    for ( j = pairs; j > 0; --j ) {
      cpu->descs[ j - 1 ].next = cpu->spare;
      cpu->spare = &cpu->descs[ j - 1 ];
    }
  }

  control->processor_pairs = pairs;
  control->processor_words = words;
  control->processor_max_size = max_size;
  control->processor_count = processor_count;
  control->bin_count = bin_count;
  control->bin_capacity = (uint32_t) ( pairs / bin_count );
  control->bound_begin = (uintptr_t) bound;
  control->bound_end = (uintptr_t) &bound[ total ];
  control->processors = cpus;
  return true;
}
#endif

void *_RBHeap_Allocate_aligned_with_boundary(
  RBHeap_Control *control,
  uintptr_t       size,
  uintptr_t       alignment,
  uintptr_t       boundary
)
{
  ISR_lock_Context lock_context;
  void            *block;

  _RBHeap_Acquire( control, &lock_context );

  if (
    ( alignment & ( alignment - 1 ) ) != 0 ||
    ( boundary & ( boundary - 1 ) ) != 0 ||
    ( boundary != 0 && ( boundary < alignment || size > boundary ) )
  ) {
    ++control->Stats.failed_allocs;
    block = NULL;
  } else {
    block = _RBHeap_Do_allocate_aligned( control, size, alignment, boundary );
  }

  _RBHeap_Release( control, &lock_context );
  return block;
}

static bool _RBHeap_Do_size_of_block(
  const RBHeap_Control *control,
  const void           *block,
  uintptr_t            *size
)
{
  RBHeap_Descriptor *desc;
  uintptr_t          gap_begin;
  uintptr_t          gap_end;

  desc = _RBHeap_Get_used( control, (void *) block, &gap_begin, &gap_end );

  if ( desc == NULL ) {
    return false;
  }

  *size = desc->size - RBHEAP_GUARD_SIZE;
  return true;
}

bool _RBHeap_Size_of_block(
  const RBHeap_Control *control,
  const void           *block,
  uintptr_t            *size
)
{
  ISR_lock_Context lock_context;
  bool             result;

  _RBHeap_Acquire( control, &lock_context );
  result = _RBHeap_Do_size_of_block( control, block, size );
  _RBHeap_Release( control, &lock_context );
  return result;
}

void _RBHeap_Get_statistics(
  const RBHeap_Control *control,
  Heap_Statistics      *stats
)
{
  ISR_lock_Context lock_context;

  _RBHeap_Acquire( control, &lock_context );
  *stats = control->Stats;
  stats->free_size = control->free_size;
  _RBHeap_Release( control, &lock_context );
}

/* Returns the size of the largest free block, else zero. */
static uintptr_t _RBHeap_Do_get_largest_free_size(
  const RBHeap_Control *control
)
{
  const RBHeap_Descriptor *node;
  uintptr_t                size;

  node = _RBHeap_Root( &control->Free_root );
  size = 0;

  /* The tree orders the free blocks by size. */
  while ( node != NULL ) {
    size = node->size;
    node = _RBHeap_Right( node );
  }

  return size;
}

uintptr_t _RBHeap_Get_largest_free_size( const RBHeap_Control *control )
{
  ISR_lock_Context lock_context;
  uintptr_t        size;

  _RBHeap_Acquire( control, &lock_context );
  size = _RBHeap_Do_get_largest_free_size( control );
  _RBHeap_Release( control, &lock_context );
  return size;
}

uintptr_t _RBHeap_Get_releasable_size(
  const RBHeap_Control *control,
  uintptr_t             entries
)
{
  ISR_lock_Context lock_context;
  uintptr_t        remaining;
  uintptr_t        need;
  uintptr_t        count;

  _RBHeap_Acquire( control, &lock_context );

  remaining = control->entries;

  /* The draining slab is out of the capacity and leaves the tree. */
  if ( control->draining != NULL ) {
    --remaining;
  }

  if ( entries < remaining ) {
    remaining -= entries;
  } else {
    remaining = 0;
  }

  /*
   * Each release takes the descriptors of one slab from the capacity and one
   * entry from the tree.  The capacity keeps the descriptors of one more slab,
   * see
   * _RBHeap_Release_slab().
   */
  need = 2 * remaining + 3 + RBHEAP_SLAB_SLOTS - 1;

  if ( control->capacity > need ) {
    count = ( control->capacity - need ) / ( RBHEAP_SLAB_SLOTS - 3 );
  } else {
    count = 0;
  }

  if ( count > control->area_slab_count ) {
    count = control->area_slab_count;
  }

  /* The frees which return the entries complete the drain. */
  if ( control->draining != NULL ) {
    ++count;
  }

  _RBHeap_Release( control, &lock_context );
  return count * RBHEAP_SLAB_SIZE;
}

/*
 * The counters provide the information without a visit of each block.  The
 * size of the largest used block stays zero.
 */
static void _RBHeap_Do_get_information(
  const RBHeap_Control   *control,
  Heap_Information_block *info
)
{
  memset( info, 0, sizeof( *info ) );
  info->Stats = control->Stats;
  info->Stats.free_size = control->free_size;
  info->Free.number = control->Stats.free_blocks;
  info->Free.total = control->free_size;
  info->Free.largest = _RBHeap_Do_get_largest_free_size( control );
  info->Used.number = control->Stats.used_blocks;
  info->Used.total = (uintptr_t) ( control->Stats.lifetime_allocated -
                                   control->Stats.lifetime_freed );
}

void _RBHeap_Get_information(
  const RBHeap_Control   *control,
  Heap_Information_block *info
)
{
  ISR_lock_Context lock_context;

  _RBHeap_Acquire( control, &lock_context );
  _RBHeap_Do_get_information( control, info );
  _RBHeap_Release( control, &lock_context );
}
