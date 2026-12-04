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
 * ## Purpose
 *
 * The red-black tree heap serves malloc() and free() of the C Program Heap.
 * The RTEMS Workspace uses it where #CONFIGURE_WORKSPACE_ALLOCATOR selects
 * #RTEMS_WORKSPACE_ALLOCATOR_RED_BLACK_TREE.  The heap gives three properties:
 *
 * - Each allocation and each free takes the heap ISR lock at most once.  An
 *   allocation without an alignment finds its block in a balanced tree.  Its
 *   time therefore grows with the logarithm of the count of free blocks.
 *
 * - The heap keeps its descriptors apart from the blocks.  No heap data lies
 *   at the end of a block, except for a guard word with `RTEMS_DEBUG`.  A
 *   write past the end of a block overwrites the next block.  This damages
 *   the heap only if the next block is a slab of descriptors.
 *
 * - With `RTEMS_SMP`, each processor may keep the blocks which it frees.  It
 *   takes them again without the heap ISR lock.
 *
 * The sections below explain the model of the heap, follow one allocation and
 * one free, and show where the memory goes.  The section on diagnosis maps
 * the symptoms of an application to their causes.
 *
 * ## Model
 *
 * The heap manages one or more memory areas.  _RBHeap_Initialize() sets up
 * the heap with its first area, and _RBHeap_Extend() adds further areas.  An
 * area holds a sequence of blocks.  A block is free or used.  The heap keeps a
 * descriptor for each block.  A descriptor holds the begin and the size of its
 * block and the node of the block in a tree.
 *
 * The descriptors lie in slabs.  A slab is a used block of #RBHEAP_SLAB_SIZE
 * bytes.  It consists of a header and #RBHEAP_SLAB_SLOTS slots.  A slot is
 * the place of one descriptor in the slab.  The slots have numbers from zero.
 * The descriptor in slot 0 describes the slab itself.
 *
 * @image html rbheap-structures.svg "Data structures of the heap"
 *
 * Two red-black trees order the descriptors.  The free tree orders the free
 * blocks by the size and then by the begin.  An allocation therefore finds
 * the smallest free block which fits in one descent.  The used tree orders the
 * used blocks, the slabs and the holes between the areas by the begin.  A free
 * therefore finds its block by the address.
 *
 * A resident slab lies outside of the areas.  _RBHeap_Add_descriptors() and
 * _RBHeap_Initialize_with_slab() add such slabs, and _RBHeap_New_slab() adds
 * the slabs of the slab source.  An allocation or a free never drains or frees
 * a resident slab, because its memory belongs to no area.
 *
 * Slab lists link the slabs through their headers.  The list `resident` holds
 * the resident slabs which have a spare descriptor.  A new descriptor comes
 * from this list first, see _RBHeap_Get_descriptor().  The descriptors of the
 * resident slabs cost no memory which the heap could free later.  The other
 * slabs with a spare descriptor lie on the list `empty` or on one of the
 * #RBHEAP_SLAB_CLASSES lists `occupied`.  The list `occupied[k]` holds the
 * slabs with 2^k to 2^(k+1) - 1 live descriptors.
 *
 * @image html rbheap-layout.svg "Blocks and descriptors of two areas"
 *
 * Between two entries of the used tree lies at most one free block, because
 * the heap merges adjacent free blocks.  The two trees thus give the free
 * neighbours of a used block.  A descriptor in a tree is live.  A descriptor
 * which waits in a slab for its use is spare.
 *
 * ## One allocation and one free
 *
 * The heap rounds each size up to a multiple of #RBHEAP_ALIGNMENT.  This is
 * the larger value of #CPU_HEAP_ALIGNMENT and #RBHEAP_UNIT.  It is 8 bytes on
 * most 32-bit targets and 16 bytes on 64-bit targets.  With `RTEMS_DEBUG`, a
 * guard word of #RBHEAP_GUARD_SIZE bytes ends each used block.
 *
 * @image html rbheap-alloc.svg "Allocation of 64 bytes without and with an alignment demand, each with one hold of the heap ISR lock"
 *
 * An allocation through _RBHeap_Allocate() takes the best fit of the free
 * tree.  It carves the block out of the begin of this free block, and the rest
 * stays free.  With an alignment demand through _RBHeap_Allocate_aligned(),
 * the best fit may hold no block at the alignment.  The heap then tests the
 * successors of the best fit, see the details.  The parts before and after
 * the aligned block stay free.  Each allocation holds the heap ISR lock once.
 *
 * @image html rbheap-free.svg "Free of U2 with one hold of the heap ISR lock"
 *
 * A free through _RBHeap_Free() finds the block and the gap around it in the
 * used tree.  It merges the block with the free blocks of the gap.  It then
 * drains a slab which the reserve does not need, see _RBHeap_Release_slab().
 * The free holds the heap ISR lock once.
 *
 * The free figure starts from the left result of the allocation figure.  The
 * table continues this example after the free of U2.  It lists the free
 * blocks between U1 and U3.  The example has no guard word.  With an
 * #RBHEAP_ALIGNMENT of 8 bytes, an allocation of 70 bytes then gives a block
 * of 72 bytes.
 *
 * Call | Result | Free blocks between U1 and U3
 * ---- | ------ | -----------------------------
 * Free of U2 | U2 merges with F1 and F2 | 248 bytes at 0x58
 * Allocation of 70 bytes | U5 of 72 bytes at 0x58 | 176 bytes at 0xa0
 * Free of U4 | U4 has no free neighbour | 64 bytes at 0x18, 176 bytes at 0xa0
 * Free of U5 | U5 merges with both free neighbours | 312 bytes at 0x18
 *
 * The free of U4 adds a free block, because U1 and U5 are used.  The free of
 * U5 merges three blocks into one free block.
 *
 * ## Where the memory goes
 *
 * The heap needs memory for its descriptors in addition to the blocks.  The
 * reserve of the heap holds at least 2E + 3 descriptors for E entries of the
 * used tree.  A slab has 2048 bytes on a 32-bit target and 4096 bytes on a
 * 64-bit target, and it begins at a multiple of its size.  A descriptor has
 * 20 or 40 bytes, so a slab holds 100 descriptors for blocks on both.  Each
 * entry of the used tree needs about two descriptors.  A used block thus
 * costs about 41 bytes of slabs on a 32-bit target and about 82 bytes on a
 * 64-bit target.
 *
 * @image html rbheap-slabs.svg "Life cycle of a slab in the areas of the heap"
 *
 * _RBHeap_New_slab() carves a slab when the reserve needs one.
 * _RBHeap_Release_slab() drains a slab which the reserve does not need.  A
 * drain moves a few descriptors in each operation, see _RBHeap_Drain().  No
 * operation therefore moves all descriptors of a slab.
 *
 * The heap frees a slab inside its areas only if the other slabs hold the
 * descriptors of one more slab than the reserve needs.  After the free of the
 * blocks of a load, the heap therefore keeps at most one slab more than before
 * the load.  Its free size then stays below the free size before the load by
 * at most #RBHEAP_SLAB_SIZE.  The slab which the heap drains stays a used
 * block until later frees complete the drain.  Until then, the free size stays
 * below the free size before the load by at most two times #RBHEAP_SLAB_SIZE.
 * A repeated load of the same kind does not reduce the free size further.
 *
 * ## Processor blocks
 *
 * With `RTEMS_SMP`, each allocation and each free of the heap takes the heap
 * ISR lock.  Processors which allocate at the same time wait for each other.
 *
 * Processor blocks avoid the lock for blocks up to
 * #CONFIGURE_MALLOC_CPU_MAX_SIZE.  A processor keeps a block which
 * _RBHeap_Free_to_processor() frees on it.
 * _RBHeap_Allocate_from_processor() gives the block to a later allocation.
 * Only the C Program Heap uses processor blocks.  The application
 * configuration enables them with #CONFIGURE_MALLOC_CPU_DESCRIPTORS, and
 * _RBHeap_Initialize_processor_blocks() sets them up.
 *
 * @image html rbheap-processor.svg "Allocation and free through the processor blocks"
 *
 * An allocation from a bin runs with the interrupts of the processor disabled.
 * If no block fits, _RBHeap_Allocate_from_processor() enables the interrupts
 * and returns NULL.  The caller then allocates a block of the class size from
 * the heap, and the heap ISR lock disables the interrupts again.  A free which
 * does not end in a bin takes the heap ISR lock with the interrupts still
 * disabled.  The free may bind the block to the current processor and change
 * its bins and spare pairs.  The processor must therefore not change between
 * the search in its used tree and the free to the heap.
 *
 * A processor must find a kept block which fits a request without a search.
 * The heap therefore sorts the kept blocks by size classes.  A size class
 * gives a block size in units of #RBHEAP_ALIGNMENT, the guard word included.
 * The classes of one to four units follow each other.  Above four units, each
 * power of two has four classes in steps of a quarter of the power.
 *
 * @image html rbheap-classes.svg "Size classes of the processor blocks"
 *
 * Each processor has one bin for each size class.  A request rounds up to the
 * smallest class which it fits.  A free block rounds down to the bin of the
 * largest class which its size reaches.  Each request of the class of a bin
 * therefore fits each block of the bin.  The rounding up costs memory.  A
 * block has less than 25 percent more units than the request.
 *
 * In the example, the unit has 8 bytes and a block has no guard word.  So
 * `malloc(70)` needs 9 units and gives a block of 80 bytes of the class with
 * 10 units.  The free of the block puts it into the bin of this class.  Then
 * `malloc(65)` and `malloc(80)` both take this block from the bin.  A call of
 * `malloc(60)` belongs to the class with 8 units and takes another block of
 * 64 bytes from the heap.  A call of `malloc(81)` gives a new block of 96
 * bytes.
 *
 * A processor block stays a used block of the heap.  A processor descriptor
 * and a bound descriptor of the same index form a pair, which describes one
 * processor block.  _RBHeap_Processor_Bind() binds a block to a processor.
 * The bound descriptor then replaces the heap descriptor of the block in the
 * used tree.  The processor descriptor puts the block into a bin or into the
 * used tree of the processor.  The count of pairs is half of
 * #CONFIGURE_MALLOC_CPU_DESCRIPTORS.  The bin capacity is the count of pairs
 * divided by the count of bins.  If the bin of a block holds the bin
 * capacity, a free on the owner gives the block back to the heap.  A bin may
 * hold more blocks.  A miss of a bin moves a block of the kept list into its
 * bin.  A heap without a descriptor for the free block leaves the block in its
 * bin.
 *
 * @image html rbheap-pairs.svg "Descriptors and bins of one processor"
 *
 * A free on another processor cannot change the bins of the owner.  It pushes
 * the block onto the kept list of the owner instead, see
 * _RBHeap_Processor_Release().  A miss of the bins of the owner moves one
 * block of the kept list into its bin, see _RBHeap_Processor_Drain_kept().
 *
 * ## Locks and timing
 *
 * @image html rbheap-locks.svg "Lock scopes"
 *
 * The heap ISR lock protects the trees, the slabs and the counters of a heap.
 * The bins of a processor need only disabled interrupts, since only the owner
 * accesses them.  The kept lists, the kept bits and the counters of the
 * processor blocks use atomic operations.  _RBHeap_New_slab() calls the slab
 * source with the heap ISR lock held.  The slab source of the cache-coherent
 * heap takes the heap ISR lock of the C Program Heap inside it.
 *
 * ## Diagnosis
 *
 * The application observes the heap through malloc_get_statistics() and
 * rtems_workspace_get_statistics().  For the processor blocks,
 * malloc_get_statistics() adds the blocks in the bins and kept lists through
 * _RBHeap_Get_processor_information().  It also adds the slabs which the
 * heap frees with them, see _RBHeap_Get_releasable_size().  The table lists
 * what the members of ::rtems_heap_statistics show about the heap.
 *
 * Member | What it shows
 * ------ | -------------
 * `free_size` | The free bytes, the blocks in the bins and kept lists included
 * `largest_free_size` | The largest free block, without the blocks in the bins and kept lists
 * `free_blocks` | The count of free blocks, the blocks in the bins and kept lists included
 * `used_blocks` | The count of used blocks, without the blocks in the bins and kept lists
 * `min_free_size` | The least free size since the initialization, without the blocks in the bins and kept lists
 * `allocs`, `frees` | The operations of the heap, without the hits of a bin
 * `failed_allocs` | The allocations which found no block
 *
 * _RBHeap_Walk() checks the trees, the blocks and the slabs.  A fatal error of
 * the source #RTEMS_FATAL_SOURCE_INVALID_HEAP_FREE stops the system at an
 * invalid free.  A second free of a processor block on another processor
 * stops the system later, see the section on this fatal error.
 *
 * ### malloc() returns NULL while the free size is large
 *
 * Compare the size of the request with `largest_free_size`.  A request above
 * it fails, since no single free block holds it.  For example, the free of
 * every second block of a row of blocks of equal size leaves free blocks of
 * this size only.  An allocation of two times this size then fails, although
 * about half of the row is free.  Through malloc(), such a failure sets
 * `errno` to `ENOMEM` and raises `failed_allocs` by one.
 *
 * With processor blocks, the blocks in the bins and kept lists count in
 * `free_size`, but not in `largest_free_size`.  The heap cannot merge them
 * with their neighbours.  For example, adjacent blocks of one size class which
 * a processor frees go into its bin up to the bin capacity.  These blocks stay
 * separate used blocks of the heap.  An allocation of the size of several of
 * them fails, if no other free block holds it.
 *
 * A block which another processor frees stays in the kept list of its owner
 * until the owner misses a bin.  No allocation on another processor gets this
 * block.  Each processor therefore holds up to half of
 * #CONFIGURE_MALLOC_CPU_DESCRIPTORS times #CONFIGURE_MALLOC_CPU_MAX_SIZE
 * bytes.
 *
 * To avoid fragmentation, allocate the long-lived blocks first and use few
 * distinct sizes.  To reduce the memory in the bins, lower
 * #CONFIGURE_MALLOC_CPU_DESCRIPTORS or #CONFIGURE_MALLOC_CPU_MAX_SIZE.
 *
 * ### The free size after a load stays below the free size before it
 *
 * A difference of up to one slab is expected, see the section on the memory.
 * During a drain, the difference is up to two slabs.  Compare `used_blocks`
 * before and after the load.  A higher count of used blocks after the load
 * indicates a block which the application did not free.
 *
 * ### The system stops with RTEMS_FATAL_SOURCE_INVALID_HEAP_FREE
 *
 * The fatal code is the address which free() received.  The heap rejected
 * the free of this address.  The causes are:
 *
 * - a second free of the same block,
 *
 * - an address which no allocation of this heap returned, for example an
 *   address inside a block,
 *
 * - with `RTEMS_DEBUG`, an overwritten guard word, so the application wrote
 *   past the end of this block.
 *
 * Find the call which allocated the block at this address.
 *
 * A free of a processor block on another processor puts the block into the
 * kept list of its owner.  The owner detects a second free of this block only
 * when it takes the block from its bin or from its kept list.  The system
 * then stops in an unrelated allocation on the owner, see
 * _RBHeap_Free_to_processor().  The fatal code is the address of the block.
 *
 * ### The data of a block changes without a write by its owner
 *
 * A write past the end of the block before it is the likely cause.  Without
 * `RTEMS_DEBUG`, the heap does not detect this write, because no heap data
 * lies at the end of a block.  _RBHeap_Walk() still returns true.  With
 * `RTEMS_DEBUG`, the free of the block which overran stops the system.  The
 * fatal code is then the address of this block.
 *
 * ### _RBHeap_Walk() returns false or the heap code traps
 *
 * A write into a slab damaged the descriptors.  A slab is a used block of the
 * heap.  So the cause is a write past the end of the block before the slab,
 * or a write through a stale or wild pointer.  A later operation of the heap
 * follows the damaged descriptors and may trap.
 *
 * Call _RBHeap_Walk() at more places to find the first operation after the
 * damage.  Use it as a debug aid only, because it visits each block and each
 * issued slot with interrupts disabled.  _RBHeap_Walk() does not check the
 * guard words and the parts of the processors.
 *
 * ## Reference
 *
 * Term | Meaning
 * ---- | -------
 * area | A memory range which the heap manages
 * block | A part of an area, free or used
 * descriptor | The record of the heap for one block, a slab or a hole
 * live descriptor | A descriptor in a tree
 * spare descriptor | A descriptor which waits in a slab for its use
 * slab | A used block of #RBHEAP_SLAB_SIZE bytes with a header and slots
 * slot | The numbered place of one descriptor in a slab
 * issued slot | A slot below the member `issued` of the slab header, which holds a descriptor
 * resident slab | A slab outside of the areas
 * hole | The gap between two areas
 * reserve | The descriptors which the slabs hold for the next operations
 * size class | A block size of the processor blocks in units of #RBHEAP_ALIGNMENT
 * bin | The free processor blocks of one size class of one processor
 * pair | A processor descriptor and a bound descriptor of the same index
 * kept list | The blocks which other processors freed for the owner
 *
 * Bound | Value
 * ----- | -----
 * Descriptors of the reserve for E entries of the used tree | At least 2E + 3
 * Descriptors of a slab for blocks | 100 on 32-bit and 64-bit targets
 * Free size after a load below the free size before it | At most one slab, two during a drain
 * Units of a processor block above the units of the request | Less than 25 percent
 * Blocks of a bin at which a free on the owner gives the block to the heap | The count of pairs divided by the count of bins
 *
 * Option | Default | Effect
 * ------ | ------- | ------
 * #CONFIGURE_MALLOC_CPU_DESCRIPTORS | 0 | Twice the count of pairs of each processor, zero disables the processor blocks
 * #CONFIGURE_MALLOC_CPU_MAX_SIZE | 4096 | The maximum size of a processor block, a power of two
 * #CONFIGURE_MALLOC_DESCRIPTOR_COUNT | 0 | The descriptors of the C Program Heap outside of its memory
 * #CONFIGURE_WORKSPACE_ALLOCATOR | first fit | The heap of the RTEMS Workspace
 * #CONFIGURE_WORKSPACE_DESCRIPTOR_COUNT | 2B + 3 | The descriptors of the RTEMS Workspace for B blocks
 *
 * ## Details
 *
 * This section describes the techniques which keep the operations short and
 * the data small.  A reader needs them to change the code or to read a
 * memory dump of the heap.
 *
 * ### Slabs
 *
 * A slab begins at a multiple of #RBHEAP_SLAB_SIZE.  The address of a
 * descriptor with the lower bits cleared is therefore the address of the
 * header of its slab, see _RBHeap_Slab_of().  The header takes the room of
 * one slot.  A resident slab is in no tree, and the begin of the descriptor in
 * its slot 0 is zero.
 *
 * _RBHeap_Add_descriptors() clears a heap which holds no used block besides one
 * slab in an area, see _RBHeap_Clear().  The new resident slabs then replace
 * this slab.  This happens during the setup, for example for
 * #CONFIGURE_MALLOC_DESCRIPTOR_COUNT.
 *
 * The heap sets up a new slab in constant time.  It writes only the header
 * and the descriptor in slot 0.  The member `issued` of the header counts the
 * issued slots, slot 0 included.  An issued slot holds a descriptor which was
 * live at least once.  The other slots keep the old content of the memory.
 * The drain, the cancel of a drain and _RBHeap_Walk() therefore visit only
 * the issued slots.
 *
 * A new descriptor comes from the list of returned descriptors first.
 * Otherwise, it takes the slot `issued`, and `issued` increases by one.  The
 * list of returned descriptors links its descriptors through their member
 * `begin`.
 *
 * A new descriptor comes from a resident slab first.  Otherwise it comes from
 * the slab with the most live descriptors, see _RBHeap_Get_descriptor().  The
 * occupied lists sort the slabs by the binary logarithm of their count of
 * live descriptors.  A full slab is on no list.  The live descriptors
 * therefore gather in few slabs, and the other slabs become empty.
 *
 * A drain moves up to #RBHEAP_RELEASE_MOVES live descriptors in each
 * operation.  A descriptor which returns to the draining slab joins no list.
 * A size of zero marks it, so that the drain skips it.  A cancel of the drain
 * links the spare descriptors of the slab to its list of returned
 * descriptors again.
 *
 * ### Holes and bound descriptors
 *
 * A hole between two areas is an entry of the used tree.  Bit 0 of its begin
 * marks it, so that no begin of a block matches it.  A gap therefore never
 * reaches over the end of an area.
 *
 * With `RTEMS_SMP`, the bound descriptors lie in one array outside of the
 * slabs.  One unsigned comparison of the address of a descriptor with this
 * array identifies a bound descriptor, see _RBHeap_Is_bound().
 *
 * ### Allocation with an alignment
 *
 * The best fit of the free tree may hold no block at the alignment.  The heap
 * then tests up to #RBHEAP_FIND_SUCCESSORS successors of the best fit.  Only
 * after them, it searches for a free block which holds the block at each
 * begin.
 *
 * ### Kept lists
 *
 * The kept list of a processor keeps no data in the blocks.  The kept link of a
 * pair holds the index of the next pair of the list plus one.  A free on
 * another processor holds the heap ISR lock and pushes the block with a
 * compare-and-swap.  The owner takes the whole list without this lock by an
 * atomic exchange, so the push needs the compare-and-swap.  A kept bit marks a
 * pair whose block lies in the kept list.  A set kept bit of a block in a bin
 * reveals a double free.
 *
 * ### Layout of the control
 *
 * The members of the control follow the order of their use.  The members which
 * an allocation or a free reads in most cases come first.  These are the
 * capacity, the draining slab and the roots of the trees.  The members which
 * an allocation or a free writes follow.  These are the free size, the
 * descriptor counts and the statistics.  An allocation or a free therefore
 * touches few cache lines of the control.
 *
 * In most operations, the owner of the heap ISR lock only reads the members
 * between the lock and the free size.  Where the lock and these members fill a
 * cache line, the owner seldom writes to this cache line.  The other
 * processors wait for the lock on this cache line.  Where a cache line holds
 * more, it holds also members which each allocation and each free writes.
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
