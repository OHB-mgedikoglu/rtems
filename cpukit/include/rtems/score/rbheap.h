/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSScoreRBHeap
 *
 * @brief This header file provides the interfaces of the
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

#ifndef _RTEMS_SCORE_RBHEAP_H
#define _RTEMS_SCORE_RBHEAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <rtems/score/cpu.h>
#include <rtems/score/cpuopts.h>
#include <rtems/score/heapinfo.h>
#include <rtems/score/isrlock.h>
#include <rtems/score/rbtree.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @defgroup RTEMSScoreRBHeap Red-Black Tree Heap Handler
 *
 * @ingroup RTEMSScore
 *
 * @brief This group contains the red-black tree heap.
 *
 * The heap keeps a descriptor for each block in slabs apart from the blocks.
 * A red-black tree orders the free blocks by the size and then by the begin.
 * A second tree orders the used blocks, the slabs and the holes by the begin.
 *
 * @image html rbheap-structures.svg "Data structures of the heap"
 *
 * The control of a heap holds the roots of the two trees, the slab lists and
 * the counts of the descriptors.  Each node of a tree is a descriptor in a
 * slot of a slab.  The first slot of a slab in an area describes the slab
 * itself.  The slab lists order the slabs by the count of their live
 * descriptors.
 *
 * @image html rbheap-layout.svg "Blocks and descriptors of two areas"
 *
 * The used tree holds the used blocks, the slabs inside the areas and the
 * holes between the areas.  The free tree holds the free blocks.  Between two
 * entries of the used tree lies at most one free block, so the two trees give
 * the free neighbours of a used block.  A resident slab lies outside the
 * blocks of the heap and is in no tree.
 *
 * @image html rbheap-alloc.svg "Allocation"
 *
 * An allocation takes the best fit of the free tree which holds the block at a
 * multiple of the alignment.  It carves the block out of the free block.  The
 * parts before and after the block stay free.  The allocation holds the heap
 * ISR lock once.
 *
 * @image html rbheap-free.svg "Free"
 *
 * A free finds the block and the gap around it in the used tree.  It merges
 * the block with the free blocks of the gap.  It then drains a slab which the
 * reserve does not need.  The free holds the heap ISR lock once.
 *
 * @image html rbheap-slabs.svg "Life cycle of a slab"
 *
 * The capacity of the slabs holds at least 2E + 3 descriptors for E entries of
 * the used tree.  The heap carves a slab when the reserve needs one.  It
 * drains a slab which the reserve does not need.  A drain moves a few
 * descriptors in each operation, so no operation moves all descriptors of a
 * slab.
 *
 * The heap frees a slab inside its areas only if the other slabs hold the
 * descriptors of one more slab than the reserve needs.  After the free of the
 * blocks of a load, the heap therefore keeps at most one slab more than before
 * the load.  Its free size then stays below the free size before the load by
 * at most #RBHEAP_SLAB_SIZE.  The slab which the heap drains stays a used
 * block until later frees complete the drain.  Until then, the free size stays
 * below the free size before the load by at most two times #RBHEAP_SLAB_SIZE.
 *
 * @image html rbheap-processor.svg "Processor blocks"
 *
 * With `RTEMS_SMP`, each processor keeps the blocks which it frees in bins of
 * size classes, up to a maximum block size.  A hit of a bin takes no heap
 * lock.  A free on another processor puts the block into the kept list of the
 * owner.
 *
 * @image html rbheap-locks.svg "Lock scopes"
 *
 * The heap ISR lock protects the trees, the slabs and the counters of a heap.
 * The bins of a processor need only disabled interrupts, since only the owner
 * accesses them.  The kept lists, the kept bits and the counters of the
 * processor blocks use atomic operations.  A slab source runs with the heap
 * ISR lock held.  The slab source of the cache-coherent heap takes the heap
 * ISR lock of the C Program Heap inside it.
 *
 * The members of the control follow the order of their use.  The members which
 * an allocation or a free reads in most cases come first.  These are the
 * capacity, the draining slab and the roots of the trees.  The members which
 * an allocation or a free writes follow.  These are the free
 * size, the descriptor counts and the statistics.  An allocation or a free
 * therefore touches few cache lines of the control.
 *
 * In most operations, the owner of the heap ISR lock only reads the members
 * between the lock and the free size.  Where the lock and these members fill a
 * cache line, the owner seldom writes to the cache line on which the other
 * processors wait for the lock.  Where a cache line holds more, it holds also
 * members which each allocation and each free writes.
 *
 * With `RTEMS_SMP`, the members of the processor blocks begin the control, and
 * the heap ISR lock begins the next cache line.  A hit of a bin reads these
 * members without the heap ISR lock.  No operation writes them after the
 * initialization, so their cache line stays valid in each processor.  The
 * members of a processor which a hit of a bin uses share one cache line.  The
 * kept list of a processor begins a cache line of its own, since other
 * processors write it.
 *
 * @{
 */

#if defined( RTEMS_DEBUG ) && !defined( RBHEAP_GUARD )
/**
 * @brief Each used block ends with a guard word which a free and a resize
 *   check.
 */
#define RBHEAP_GUARD
#endif

/**
 * @brief The least value of #RBHEAP_ALIGNMENT.
 */
#define RBHEAP_UNIT 8

/**
 * @brief The least usable size of a used block of the red-black tree heap.
 *
 * A used block holds at least two pointers, so that a user can keep a chain
 * node in it.
 */
#define RBHEAP_MIN_SIZE ( 2 * sizeof( void * ) )

/**
 * @brief The size of a slab of descriptors of the red-black tree heap.
 *
 * A slab is a used block.  It begins at a multiple of its size.
 */
#define RBHEAP_SLAB_SIZE ( 512 * sizeof( uintptr_t ) )

/**
 * @brief The status of a resize of the red-black tree heap.
 */
typedef enum {
  RBHEAP_RESIZE_SUCCESSFUL,
  RBHEAP_RESIZE_UNSATISFIED,
  RBHEAP_RESIZE_INVALID_BLOCK,
  RBHEAP_RESIZE_BOUND
} RBHeap_Resize_status;

/**
 * @brief The alignment of each begin and the unit of each size of a block of
 *   the red-black tree heap.
 *
 * It is the heap alignment of the CPU port, at least #RBHEAP_UNIT.
 */
#ifndef RBHEAP_ALIGNMENT
#if CPU_HEAP_ALIGNMENT > RBHEAP_UNIT
#define RBHEAP_ALIGNMENT CPU_HEAP_ALIGNMENT
#else
#define RBHEAP_ALIGNMENT RBHEAP_UNIT
#endif
#endif

/**
 * @brief Returns the count of size classes of the processor blocks for the
 *   maximum size.
 *
 * The maximum size is a power of two of at least four times
 * #RBHEAP_ALIGNMENT.
 */
#define RBHEAP_PROCESSOR_CLASS_COUNT( max_size ) \
  ( 4 * ( RBHEAP_LOG2( max_size ) - RBHEAP_LOG2( RBHEAP_ALIGNMENT ) - 1 ) )

/**
 * @brief Returns the binary logarithm of a power of two from 4 up to 2 to the
 *   power of 20.
 */
#define RBHEAP_LOG2( x )    \
  ( ( x ) >= 0x100000  ? 20 \
    : ( x ) >= 0x80000 ? 19 \
    : ( x ) >= 0x40000 ? 18 \
    : ( x ) >= 0x20000 ? 17 \
    : ( x ) >= 0x10000 ? 16 \
    : ( x ) >= 0x8000  ? 15 \
    : ( x ) >= 0x4000  ? 14 \
    : ( x ) >= 0x2000  ? 13 \
    : ( x ) >= 0x1000  ? 12 \
    : ( x ) >= 0x800   ? 11 \
    : ( x ) >= 0x400   ? 10 \
    : ( x ) >= 0x200   ? 9  \
    : ( x ) >= 0x100   ? 8  \
    : ( x ) >= 0x80    ? 7  \
    : ( x ) >= 0x40    ? 6  \
    : ( x ) >= 0x20    ? 5  \
    : ( x ) >= 0x10    ? 4  \
    : ( x ) >= 0x8     ? 3  \
                       : 2 )

/**
 * @brief The descriptor of a block of the red-black tree heap.
 *
 * The descriptor is the node of the block in the used tree or in the free
 * tree.
 */
typedef struct RBHeap_Descriptor {
  /**
   * @brief The node of the descriptor in the used tree or in the free tree.
   */
  RBTree_Node Node;

  /**
   * @brief The begin of the block.
   *
   * A descriptor in the list of the returned descriptors of a slab holds the
   * next descriptor of the list.
   */
  uintptr_t begin;

  /**
   * @brief The size of the block.
   */
  uintptr_t size;
} RBHeap_Descriptor;

/**
 * @brief The maximum size of the area and of a request.
 */
#define RBHEAP_MAX_SIZE ( UINTPTR_MAX / 4 )

/**
 * @brief The count of successors of the best fit which an aligned allocation
 *   tests in the free tree.
 *
 * The best fit and these successors may all fail to hold the block at its
 * alignment.  The allocation then searches for a free block which holds the
 * block at each begin.  An aligned allocation can therefore fail while a free
 * block exists which holds the block.
 */
#define RBHEAP_FIND_SUCCESSORS 4

/**
 * @brief The header of a slab of descriptors of the red-black tree heap.
 *
 * A slab consists of the header and #RBHEAP_SLAB_SLOTS slots.  A slot is the
 * place of one descriptor in the slab.  The slots have numbers from zero.  The
 * header takes the room of one slot.  The descriptor in slot 0 describes the
 * slab itself.
 */
typedef struct RBHeap_Slab {
  /**
   * @brief The next slab of the list of the slab, else NULL.
   */
  struct RBHeap_Slab *next;

  /**
   * @brief The previous slab of the list of the slab, else NULL.
   */
  struct RBHeap_Slab *prev;

  /**
   * @brief The first descriptor of the list of the returned descriptors.
   */
  RBHeap_Descriptor *returned;

  /**
   * @brief The count of live descriptors besides the one of the slab.
   */
  uint32_t live;

  /**
   * @brief The count of issued slots, slot 0 included.
   *
   * The slots below this count are the issued slots.  Each of them holds a
   * descriptor which was live at least once.  The other slots keep the old
   * content of the memory.
   */
  uint32_t issued;
} RBHeap_Slab;

/**
 * @brief The count of slots in a slab, slot 0 for the descriptor of the slab
 *   included.
 */
#define RBHEAP_SLAB_SLOTS \
  ( RBHEAP_SLAB_SIZE / sizeof( RBHeap_Descriptor ) - 1 )

/**
 * @brief The count of the occupancy classes of the slabs in the areas of a
 *   red-black tree heap.
 */
#define RBHEAP_SLAB_CLASSES 8

/**
 * @brief The count of descriptors which one call of _RBHeap_Release_slab()
 *   moves out of the draining slab at most.
 */
#define RBHEAP_RELEASE_MOVES 4

/**
 * @brief The size of the guard word which ends a used block.
 *
 * Without #RBHEAP_GUARD, the size is zero.
 */
#ifdef RBHEAP_GUARD
#define RBHEAP_GUARD_SIZE sizeof( uintptr_t )
#else
#define RBHEAP_GUARD_SIZE 0
#endif

/**
 * @brief An upper bound of the bytes which an area takes beyond the blocks
 *   which it provides.
 *
 * The bound holds the first slab of descriptors, the alignment of the slab,
 * and the alignment of the begin and the end of the area.
 */
#define RBHEAP_AREA_OVERHEAD ( 2 * RBHEAP_SLAB_SIZE + 2 * RBHEAP_ALIGNMENT )

/**
 * @brief The handler which provides a slab of descriptors to a red-black tree
 *   heap.
 *
 * @return Returns the begin of a slab of #RBHEAP_SLAB_SIZE bytes, which begins
 *   at a multiple of its size, else NULL.  The slab lies outside of each area
 *   of the heap and stays with the heap.
 */
typedef void *( *RBHeap_Slab_source )( void );

/**
 * @brief The control of a red-black tree heap.
 */
typedef struct RBHeap_Control {
#if defined( RTEMS_SMP )
  /**
   * @brief The begin of the range of the bound descriptors.
   *
   * A bound descriptor lies outside of the slabs.  It describes a processor
   * block.
   */
  uintptr_t bound_begin;

  /**
   * @brief The end of the range of the bound descriptors.
   */
  uintptr_t bound_end;

  /**
   * @brief The processor blocks of each processor, else NULL.
   */
  struct RBHeap_Processor *processors;

  /**
   * @brief The count of processors with processor blocks.
   */
  uint32_t processor_count;

  /**
   * @brief The count of bins of each processor.
   */
  uint32_t bin_count;

  /**
   * @brief The count of blocks of a bin at which a free gives the block to the
   *   heap.
   */
  uint32_t bin_capacity;

  /**
   * @brief The count of processor descriptors of each processor.
   */
  uintptr_t processor_pairs;

  /**
   * @brief The count of words of each bitmap of a processor.
   */
  uintptr_t processor_words;

  /**
   * @brief The maximum size of a processor block in bytes.
   */
  uintptr_t processor_max_size;
#endif

#if ISR_LOCK_NEEDS_OBJECT
  /**
   * @brief The lock which protects the trees, the slabs and the counters of
   *   the heap.
   */
#if defined( RTEMS_SMP )
  ISR_lock_Control Lock RTEMS_ALIGNED( CPU_CACHE_LINE_BYTES );
#else
  ISR_lock_Control Lock;
#endif
#endif

  /**
   * @brief The count of descriptors of all slabs, each without the
   *   descriptor of its slab.
   */
  uintptr_t capacity;

  /**
   * @brief The slab which _RBHeap_Release_slab() empties, else NULL.
   *
   * The draining slab is on no slab list.  The capacity and the spare count
   * leave out its descriptors.
   */
  RBHeap_Slab *draining;

  /**
   * @brief The root of the free tree, which orders the free blocks by the size
   *   and then by the begin.
   */
  RBTree_Control Free_root;

  /**
   * @brief The root of the used tree, which orders the used blocks, the slabs
   *   and the holes by the begin.
   */
  RBTree_Control Used_root;

  /**
   * @brief The begin of the first area.
   */
  uintptr_t area_begin;

  /**
   * @brief The end of the last area.
   */
  uintptr_t area_end;

  /**
   * @brief The total size of the free blocks.
   */
  uintptr_t free_size;

  /**
   * @brief The count of spare descriptors in the slabs.
   */
  uintptr_t spare;

  /**
   * @brief The count of entries of the used tree.
   *
   * The used blocks, the holes, and the slabs inside the areas are the
   * entries.  At most one free block lies between two entries, so the free
   * blocks are at most one more than the entries.  The heap keeps a capacity
   * of at least two descriptors per entry plus three, so that the next
   * allocation finds its descriptors.
   */
  uintptr_t entries;

  /**
   * @brief The resident slabs, each with a spare descriptor.
   *
   * The resident slabs lie outside of the areas.  An allocation or a free
   * never drains or frees a resident slab.
   */
  RBHeap_Slab *resident;

  /**
   * @brief The count of slabs in the empty list.
   */
  uintptr_t empty_count;

  /**
   * @brief The source of the slabs of descriptors, else NULL.
   *
   * Without a source, the heap takes each slab from its areas.  With a source,
   * the heap writes nothing into its areas besides the guard words.
   */
  RBHeap_Slab_source slab_source;

  /**
   * @brief The count of slabs in the areas besides the draining slab.
   */
  uintptr_t area_slab_count;

  /**
   * @brief The statistics of the heap.
   *
   * The member free_size of the statistics is unused.  The member free_size
   * of the control holds the free size.
   */
  Heap_Statistics Stats;

  /**
   * @brief The slabs in the areas with a spare descriptor and a live
   *   descriptor besides their own, by occupancy.
   *
   * Index i holds the slabs with 2^i up to below 2^(i + 1) live descriptors
   * besides their own.
   */
  RBHeap_Slab *occupied[ RBHEAP_SLAB_CLASSES ];

  /**
   * @brief The slabs in the areas without a live descriptor besides their own.
   */
  RBHeap_Slab *empty;

  /**
   * @brief The index of the next slot of the draining slab which
   *   _RBHeap_Release_slab() visits.
   */
  uint32_t drain_slot;

  /**
   * @brief The begin of the range of the resident slabs of
   *   _RBHeap_Add_descriptors().
   */
  uintptr_t resident_begin;

  /**
   * @brief The end of the range of the resident slabs of
   *   _RBHeap_Add_descriptors().
   */
  uintptr_t resident_end;
} RBHeap_Control;

/**
 * @brief Initializes a heap control statically to an empty heap.
 *
 * An allocation from the empty heap returns NULL.  An initialization of the
 * heap may follow.
 *
 * @param _name is the name of the lock of the heap.
 */
#if ISR_LOCK_NEEDS_OBJECT
#define RBHEAP_INITIALIZER( _name ) { .Lock = ISR_LOCK_INITIALIZER( _name ) }
#else
#define RBHEAP_INITIALIZER( _name ) { 0 }
#endif

/**
 * @brief Initializes the red-black tree heap so that it manages no area.
 *
 * Each allocation from the heap fails.
 *
 * @param[out] control is the control of the heap.
 */
void _RBHeap_Initialize_empty( RBHeap_Control *control );

/**
 * @brief Initializes the red-black tree heap so that it manages the area.
 *
 * The first slab of descriptors takes a part of the area.
 *
 * @param[out] control is the control of the heap.
 *
 * @param area_begin is the begin of the area.
 *
 * @param area_size is the size of the area.
 *
 * @retval true The heap manages the area.
 *
 * @retval false The area is too small.
 */
bool _RBHeap_Initialize(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
);

/**
 * @brief Initializes the red-black tree heap so that it manages the area with
 *   descriptors outside of the area.
 *
 * The heap takes its first slab of descriptors from the slab and each further
 * slab from the slab source.  It writes nothing into its areas besides the
 * guard words.
 *
 * @param[out] control is the control of the heap.
 *
 * @param area_begin is the begin of the area.
 *
 * @param area_size is the size of the area.
 *
 * @param slab is the begin of the first slab of descriptors.  The slab has
 *   #RBHEAP_SLAB_SIZE bytes, begins at a multiple of its size, and lies outside
 *   of the area.  It stays with the heap.
 *
 * @param slab_source is the source of the further slabs of descriptors.
 *
 * @retval true The heap manages the area.
 *
 * @retval false The area holds no block.
 */
bool _RBHeap_Initialize_with_slab(
  RBHeap_Control    *control,
  void              *area_begin,
  uintptr_t          area_size,
  void              *slab,
  RBHeap_Slab_source slab_source
);

/**
 * @brief Adds the descriptors of the area to the red-black tree heap.
 *
 * The heap takes each slab of #RBHEAP_SLAB_SIZE at a multiple of its
 * size in the area.  Such a resident slab stays with the heap and never becomes
 * a block.  If the heap holds no used block, the free area moves to the new
 * descriptors and the slab of the initialization becomes free.
 *
 * The function checks the area only against the areas of the blocks of the
 * heap.  The area shall not overlap an area of a previous call.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param area_begin is the begin of the area.
 *
 * @param area_size is the size of the area.
 *
 * @retval true The heap uses the descriptors of the area.
 *
 * @retval false The area holds no slab or overlaps an area of the heap.  The
 *   heap is unchanged.
 */
bool _RBHeap_Add_descriptors(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
);

/**
 * @brief Extends the red-black tree heap by the area.
 *
 * The area lies below the areas of the heap, above them, or in a hole between
 * two of them.  A hole between two areas is a used block.  Its descriptor lies
 * in a slab of descriptors, and bit 0 of its begin is set.  A free and a
 * resize of a hole fail.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param area_begin is the begin of the area.
 *
 * @param area_size is the size of the area.
 *
 * @retval true The heap manages the area.
 *
 * @retval false The area is too small, or it overlaps an area of the heap or
 *   the range of the resident slabs.  Else the heap lacks a descriptor for a
 *   hole or for the area.  The heap is unchanged.
 */
bool _RBHeap_Extend(
  RBHeap_Control *control,
  void           *area_begin,
  uintptr_t       area_size
);

/**
 * @brief Allocates a block of the size in the red-black tree heap.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param size is the size of the block.
 *
 * @return Returns the begin of the block, else NULL.  The begin is a multiple
 *   of #RBHEAP_ALIGNMENT.  The size of the block is a multiple of
 *   #RBHEAP_ALIGNMENT.  With #RBHEAP_GUARD, a guard word ends the block.
 */
void *_RBHeap_Allocate( RBHeap_Control *control, uintptr_t size );

/**
 * @brief Allocates a block of the size which begins at a multiple of the
 *   alignment in the red-black tree heap.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param size is the size of the block.
 *
 * @param alignment is the alignment of the block.  It is a power of two.
 *
 * @return Returns the begin of the block, else NULL.  The begin is a
 *   multiple of the alignment and of #RBHEAP_ALIGNMENT.  The size of the
 *   block is a multiple of #RBHEAP_ALIGNMENT.  The function can return NULL
 *   while a free block exists which holds the block, see
 *   #RBHEAP_FIND_SUCCESSORS.
 */
void *_RBHeap_Allocate_aligned(
  RBHeap_Control *control,
  uintptr_t       size,
  uintptr_t       alignment
);

/**
 * @brief Resizes the block of the red-black tree heap in place.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param block is the begin of the block.
 *
 * @param size is the new size of the block.
 *
 * @param[out] old_size is the size of the block before the resize.  With
 *   #RBHEAP_GUARD, it is the size before the guard word.
 *
 * @retval RBHEAP_RESIZE_SUCCESSFUL The block holds the new size.  A shrink
 *   without a free block after the block and without a spare descriptor leaves
 *   the block unchanged.
 *
 * @retval RBHEAP_RESIZE_UNSATISFIED The neighbours of the block cannot
 *   provide the new size.  The block is unchanged.
 *
 * @retval RBHEAP_RESIZE_INVALID_BLOCK The address is no begin of a used
 *   block, or the guard word of the block is overwritten.
 *
 * @retval RBHEAP_RESIZE_BOUND The block is a processor block.  The block is
 *   unchanged, and the old size is set.  Only a heap with processor blocks
 *   returns this status.
 */
RBHeap_Resize_status _RBHeap_Resize(
  RBHeap_Control *control,
  void           *block,
  uintptr_t       size,
  uintptr_t      *old_size
);

/**
 * @brief Frees the block of the red-black tree heap.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param block is the begin of the block, or NULL.
 *
 * @retval true The block is free, or the block is NULL.
 *
 * @retval false The address is no begin of a used block, the guard word of
 *   the block is overwritten, or the block has a bound descriptor.  The heap
 *   is unchanged.
 */
bool _RBHeap_Free( RBHeap_Control *control, void *block );

#if defined( RTEMS_SMP )
/**
 * @brief Sets up the processor blocks of the red-black tree heap.
 *
 * Each processor gets the count of descriptors.  Two descriptors describe one
 * processor block.  The heap provides the storage of the processor blocks.
 * Without enough storage, the heap has no processor blocks.
 *
 * The caller shall call the function before another processor uses the heap.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param processor_count is the count of processors.
 *
 * @param descriptors is the count of descriptors of each processor.  It is
 *   zero, or it is at least two times the count of size classes of the
 *   maximum size.
 *
 * @param max_size is the maximum size of a processor block in bytes.  It is
 *   a power of two of at least four times #RBHEAP_ALIGNMENT.
 *
 * @retval true The heap has processor blocks, or the count of descriptors is
 *   zero.
 *
 * @retval false The heap has no storage for the processor blocks.
 */
bool _RBHeap_Initialize_processor_blocks(
  RBHeap_Control *control,
  uint32_t        processor_count,
  uintptr_t       descriptors,
  uintptr_t       max_size
);

/**
 * @brief Allocates a block of the size from a bin of the current processor.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param size is the size of the block.
 *
 * @return Returns the begin of the block, else NULL.
 */
void *_RBHeap_Allocate_from_processor(
  RBHeap_Control *control,
  uintptr_t       size
);

/**
 * @brief Gets the size of the request to the heap which gives a block of the
 *   bound of the size class of the size.
 *
 * @param control is the control of the heap.
 *
 * @param size is the size of the request.
 *
 * @return Returns the size of the request to the heap, if the size has a
 *   size class, else the size.
 */
uintptr_t _RBHeap_Round_for_processor(
  const RBHeap_Control *control,
  uintptr_t             size
);

/**
 * @brief Frees the block of the red-black tree heap through the processor
 *   blocks.
 *
 * A free of a processor block on another processor puts the block into the
 * kept list of its owner.  The function then cannot see whether the block lies
 * in a bin of the owner.  The owner detects such a double free when it takes
 * the block from its bin or drains its kept list.  It then terminates the
 * system with #RTEMS_FATAL_SOURCE_INVALID_HEAP_FREE in the context of an
 * unrelated allocation.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param block is the begin of the block, or NULL.
 *
 * @retval true The block is free, or the block is NULL.
 *
 * @retval false The address is no begin of a used block, or the guard word of
 *   the block is overwritten.  The value also reports an invalid free of a
 *   processor block.
 */
bool _RBHeap_Free_to_processor( RBHeap_Control *control, void *block );

/**
 * @brief Checks if a processor block of the old size serves a request of the
 *   size.
 *
 * @param control is the control of the heap.
 *
 * @param size is the size of the request.
 *
 * @param old_size is the size of the processor block.
 *
 * @return Returns true, if the processor block serves the request, else
 *   false.
 */
bool _RBHeap_Processor_keeps(
  const RBHeap_Control *control,
  uintptr_t             size,
  uintptr_t             old_size
);

/**
 * @brief Moves the blocks in the bins and in the kept lists of the processors
 *   from the used to the free information.
 *
 * @param control is the control of the heap.
 *
 * @param[in, out] info is the information of the heap.
 */
void _RBHeap_Get_processor_information(
  const RBHeap_Control   *control,
  Heap_Information_block *info
);

/**
 * @brief Checks if the red-black tree heap has processor blocks.
 *
 * @param control is the control of the heap.
 *
 * @return Returns true, if the heap has processor blocks, else false.
 */
static inline bool _RBHeap_Has_processor_blocks(
  const RBHeap_Control *control
)
{
  return control->processors != NULL;
}
#endif

/**
 * @brief Allocates a block of the size which begins at a multiple of the
 *   alignment and which crosses no multiple of the boundary in the red-black
 *   tree heap.
 *
 * The first size bytes of the block cross no multiple of a boundary other
 * than zero.  The function can return NULL while a free block exists which
 * holds the block, see #RBHEAP_FIND_SUCCESSORS.
 *
 * @param[in, out] control is the control of the heap.
 *
 * @param size is the size of the block.
 *
 * @param alignment is the alignment of the block.  It is zero or a power of
 *   two.
 *
 * @param boundary is the boundary of the block.  It is zero or a power of
 *   two.
 *
 * @return Returns the begin of the block, else NULL.  The function returns
 *   NULL if the alignment or the boundary is not zero and no power of two.  It
 *   returns NULL if the boundary is not zero and is no multiple of the
 *   alignment.  It returns NULL if the size is greater than a boundary which
 *   is not zero.
 */
void *_RBHeap_Allocate_aligned_with_boundary(
  RBHeap_Control *control,
  uintptr_t       size,
  uintptr_t       alignment,
  uintptr_t       boundary
);

/**
 * @brief Gets the size of the used block of the red-black tree heap.
 *
 * @param[in] control is the control of the heap.
 *
 * @param block is the begin of the block.
 *
 * @param[out] size is the size of the block, without the guard word of
 *   #RBHEAP_GUARD.
 *
 * @retval true The address is the begin of a used block.
 *
 * @retval false The address is no begin of a used block.  The function does
 *   not set the size.
 */
bool _RBHeap_Size_of_block(
  const RBHeap_Control *control,
  const void           *block,
  uintptr_t            *size
);

/**
 * @brief Gets the information of the red-black tree heap.
 *
 * The information comes from the counters of the heap and from the largest
 * block of the free tree.  The function therefore takes logarithmic time in
 * the count of the free blocks.  The used information holds the blocks of the
 * users alone.  The size of the largest used block is zero.
 *
 * @param[in] control is the control of the heap.
 *
 * @param[out] info is the information.
 */
void _RBHeap_Get_information(
  const RBHeap_Control   *control,
  Heap_Information_block *info
);

/**
 * @brief Gets the statistics of the red-black tree heap.
 *
 * The function visits no block of the heap.
 *
 * @param control is the control of the heap.
 *
 * @param[out] stats is the statistics of the heap.
 */
void _RBHeap_Get_statistics(
  const RBHeap_Control *control,
  Heap_Statistics      *stats
);

/**
 * @brief Gets the size of the largest free block of the red-black tree heap.
 *
 * @param control is the control of the heap.
 *
 * @return Returns the size in bytes of the largest free block, else zero.
 */
uintptr_t _RBHeap_Get_largest_free_size( const RBHeap_Control *control );

/**
 * @brief Gets the size of the slabs of the red-black tree heap which the heap
 *   frees if the used tree loses the count of entries.
 *
 * @param control is the control of the heap.
 *
 * @param entries is the count of entries.
 *
 * @return Returns the size in bytes of the slabs in the areas which the
 *   capacity does not need after the loss of the entries.  The size includes
 *   the slab which the heap drains.
 */
uintptr_t _RBHeap_Get_releasable_size(
  const RBHeap_Control *control,
  uintptr_t             entries
);

/**
 * @brief Checks the trees, the blocks and the slabs of descriptors of the
 *   red-black tree heap.
 *
 * The function is a debug aid.  It visits each block and each slot of each
 * slab with interrupts disabled.  Its time grows with the count of blocks
 * times the height of the trees, plus the capacity of the slabs.
 *
 * With `RTEMS_SMP`, the function counts a bound descriptor as a used block and
 * checks nothing else of it.  It does not visit the bins, the used trees, the
 * kept lists and the kept bits of the processors.  The function checks no
 * guard word of a block.
 *
 * @param[in] control is the control of the heap.
 *
 * @retval true The heap is consistent.
 *
 * @retval false The heap is inconsistent.
 */
bool _RBHeap_Walk( const RBHeap_Control *control );

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _RTEMS_SCORE_RBHEAP_H */
