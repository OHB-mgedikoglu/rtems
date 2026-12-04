/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSScoreRBHeap
 *
 * @brief This header file provides the interfaces which the
 *   implementation of the @ref RTEMSScoreRBHeap shares.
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

/*
 * The trees of the heap are red-black trees of <rtems/score/rbtree.h>.  The
 * node is the first member of a descriptor, so a descriptor and its node have
 * the same address, and NULL maps to NULL.
 */

#ifndef _RTEMS_SCORE_RBHEAPIMPL_H
#define _RTEMS_SCORE_RBHEAPIMPL_H

#include <rtems/score/rbheap.h>
#include <rtems/score/rbtreeimpl.h>

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

RTEMS_STATIC_ASSERT(
  offsetof( RBHeap_Descriptor, Node ) == 0,
  RBHeap_Descriptor_node
);

static inline RBHeap_Descriptor *_RBHeap_Of_node( const RBTree_Node *node )
{
  return (RBHeap_Descriptor *) node;
}

static inline RBHeap_Descriptor *_RBHeap_Root( const RBTree_Control *tree )
{
  return _RBHeap_Of_node( _RBTree_Root( tree ) );
}

static inline RBHeap_Descriptor *_RBHeap_Left( const RBHeap_Descriptor *desc )
{
  return _RBHeap_Of_node( _RBTree_Left( &desc->Node ) );
}

static inline RBHeap_Descriptor *_RBHeap_Right( const RBHeap_Descriptor *desc )
{
  return _RBHeap_Of_node( _RBTree_Right( &desc->Node ) );
}

static inline RBHeap_Descriptor *_RBHeap_Parent(
  const RBHeap_Descriptor *desc
)
{
  return _RBHeap_Of_node( _RBTree_Parent( &desc->Node ) );
}

static inline bool _RBHeap_Is_red( const RBHeap_Descriptor *desc )
{
  return _RBTree_Color( &desc->Node ) == RTEMS_RB_RED;
}

/*
 * Inserts the descriptor as the right or the left child of the parent, else as
 * the root.  The parent has no child on that side.
 */
static inline void _RBHeap_Insert(
  RBTree_Control    *tree,
  RBHeap_Descriptor *desc,
  RBHeap_Descriptor *parent,
  bool               right
)
{
  RBTree_Node **link;

  if ( parent == NULL ) {
    link = _RBTree_Root_reference( tree );
  } else if ( right ) {
    link = _RBTree_Right_reference( &parent->Node );
  } else {
    link = _RBTree_Left_reference( &parent->Node );
  }

  _RBTree_Initialize_node( &desc->Node );
  _RBTree_Insert_with_parent(
    tree,
    &desc->Node,
    parent != NULL ? &parent->Node : NULL,
    link
  );
}

static inline void _RBHeap_Extract(
  RBTree_Control    *tree,
  RBHeap_Descriptor *desc
)
{
  _RBTree_Extract( tree, &desc->Node );
}

/* Returns the next descriptor in the order of the tree, else NULL. */
static inline RBHeap_Descriptor *_RBHeap_Successor(
  const RBHeap_Descriptor *desc
)
{
  return _RBHeap_Of_node( _RBTree_Successor( &desc->Node ) );
}

/* Returns the previous descriptor in the order of the tree, else NULL. */
static inline RBHeap_Descriptor *_RBHeap_Predecessor(
  const RBHeap_Descriptor *desc
)
{
  return _RBHeap_Of_node( _RBTree_Predecessor( &desc->Node ) );
}

static inline void _RBHeap_Acquire(
  const RBHeap_Control *control,
  ISR_lock_Context     *lock_context
)
{
  (void) control;
  _ISR_lock_ISR_disable_and_acquire(
    &RTEMS_DECONST( RBHeap_Control *, control )->Lock,
    lock_context
  );
}

static inline void _RBHeap_Release(
  const RBHeap_Control *control,
  ISR_lock_Context     *lock_context
)
{
  (void) control;
  _ISR_lock_Release_and_ISR_enable(
    &RTEMS_DECONST( RBHeap_Control *, control )->Lock,
    lock_context
  );
}

static inline const RBHeap_Descriptor *_RBHeap_Const_slot(
  const RBHeap_Slab *slab,
  uintptr_t          index
)
{
  return (const RBHeap_Descriptor *) slab + 1 + index;
}

/**
 * @brief Gets the slab of the descriptor.
 *
 * A slab begins at a multiple of #RBHEAP_SLAB_SIZE.  The address of the
 * descriptor with the lower bits cleared is therefore the address of its slab.
 *
 * @param desc is the descriptor.
 *
 * @return Returns the slab which holds the descriptor.
 */
static inline RBHeap_Slab *_RBHeap_Slab_of( const RBHeap_Descriptor *desc )
{
  return (RBHeap_Slab *) ( (uintptr_t) desc & ~( RBHEAP_SLAB_SIZE - 1 ) );
}

/*
 * Returns true if the descriptor of the entry lies in its own block.  The
 * descriptor then describes a slab inside an area.  The descriptor of a hole
 * lies in a slab, see _RBHeap_Is_hole().
 */
static inline bool _RBHeap_Is_own( const RBHeap_Descriptor *desc )
{
  return (uintptr_t) desc - desc->begin < desc->size;
}

/* Returns true if the slab lies outside of the blocks of the heap. */
static inline bool _RBHeap_Is_resident( const RBHeap_Slab *slab )
{
  return _RBHeap_Const_slot( slab, 0 )->begin != (uintptr_t) slab;
}

/*
 * A hole is a used block between two areas.  Its descriptor lies in a slab.
 * Bit 0 of its begin marks it, so that no begin of a block matches it.
 */
static inline bool _RBHeap_Is_hole( const RBHeap_Descriptor *desc )
{
  return ( desc->begin & 1 ) != 0;
}

#if defined( RTEMS_SMP )
/**
 * @brief Checks if the descriptor is a bound descriptor.
 *
 * One unsigned comparison checks that the address of the descriptor lies in
 * the range of the bound descriptors.
 *
 * @param control is the control of the heap.
 *
 * @param desc is the descriptor.
 *
 * @retval true The descriptor is a bound descriptor.
 *
 * @retval false The descriptor is no bound descriptor.
 */
static inline bool _RBHeap_Is_bound(
  const RBHeap_Control    *control,
  const RBHeap_Descriptor *desc
)
{
  return (uintptr_t) desc - control->bound_begin <
         control->bound_end - control->bound_begin;
}
#endif

/* Returns the begin of the used block or the hole. */
static inline uintptr_t _RBHeap_Begin( const RBHeap_Descriptor *desc )
{
  return desc->begin & ~(uintptr_t) 1;
}

/* Returns the index of the most significant bit of the non-zero value. */
static inline uint32_t _RBHeap_Msb( uint32_t value )
{
  uint32_t index;

  index = 0;

  while ( value > 1 ) {
    value >>= 1;
    ++index;
  }

  return index;
}

/*
 * The slab classes below RBHEAP_SLAB_CLASSES are the indices of the occupied
 * lists.
 */
#define RBHEAP_CLASS_EMPTY RBHEAP_SLAB_CLASSES

#define RBHEAP_CLASS_RESIDENT ( RBHEAP_SLAB_CLASSES + 1 )

#define RBHEAP_CLASS_FULL ( RBHEAP_SLAB_CLASSES + 2 )

/*
 * Returns the class of the list of a slab with the count of live descriptors
 * besides its own.
 */
static inline uint32_t _RBHeap_Slab_class(
  const RBHeap_Slab *slab,
  uint32_t           live
)
{
  if ( live == RBHEAP_SLAB_SLOTS - 1 ) {
    return RBHEAP_CLASS_FULL;
  }

  if ( _RBHeap_Is_resident( slab ) ) {
    return RBHEAP_CLASS_RESIDENT;
  }

  if ( live == 0 ) {
    return RBHEAP_CLASS_EMPTY;
  }

  return _RBHeap_Msb( live );
}

/* Returns true if the key of the size and the begin is below the node. */
static inline bool _RBHeap_Free_less(
  uintptr_t                size,
  uintptr_t                begin,
  const RBHeap_Descriptor *node
)
{
  return size < node->size || ( size == node->size && begin < node->begin );
}

static inline RBHeap_Descriptor *_RBHeap_First( const RBHeap_Descriptor *root )
{
  RBHeap_Descriptor *node;
  RBHeap_Descriptor *left;

  node = (RBHeap_Descriptor *) root;

  if ( node == NULL ) {
    return NULL;
  }

  while ( ( left = _RBHeap_Left( node ) ) != NULL ) {
    node = left;
  }

  return node;
}

#ifdef __cplusplus
}
#endif

#endif /* _RTEMS_SCORE_RBHEAPIMPL_H */
