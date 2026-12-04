/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This header file provides the functions to test the object
 *   allocation and the object free.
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

#ifndef _TX_OBJECTS_H
#define _TX_OBJECTS_H

#include <rtems/score/objectimpl.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup RTEMSTestSuitesValidation
 *
 * @{
 */

/**
 * @brief This constant defines the count of objects which a test can hold.
 */
#define TX_OBJECT_COUNT 1100

/**
 * @brief This constant defines the count of objects in an allocation block of
 *   the unlimited object class of the test.
 */
#define TX_MINIMAL_PER_BLOCK 257

/**
 * @brief This constant defines the count of objects in an allocation block of
 *   the small unlimited object class of the test.
 */
#define TX_SMALL_PER_BLOCK 2

/**
 * @brief This is the object information of the limited object class of the
 *   test.
 *
 * The objects of the class contain only the members which all objects share.
 */
extern Objects_Information TxMinimalLimited_Information;

/**
 * @brief This is the object information of the unlimited object class of the
 *   test.
 *
 * The objects of the class contain only the members which all objects share.
 */
extern Objects_Information TxMinimalUnlimited_Information;

/**
 * @brief This is the object information of the small unlimited object class of
 *   the test.
 *
 * The objects of the class contain only the members which all objects share.
 */
extern Objects_Information TxSmallUnlimited_Information;

/**
 * @brief This structure contains the objects which a test allocated.
 */
typedef struct {
  /**
   * @brief This member references the object information of the class.
   */
  Objects_Information *info;

  /**
   * @brief This member is true, if the class is the class of the tasks.
   */
  bool is_task;

  /**
   * @brief This member contains the count of allocated objects.
   */
  size_t count;

  /**
   * @brief This member contains the allocated objects.  A freed object has a
   *   NULL entry.
   */
  Objects_Control *objects[ TX_OBJECT_COUNT ];
} TxObjects;

/**
 * @brief Starts the use of the class by the objects of a test.
 *
 * @param objects is the objects of the test.
 *
 * @param info is the object information of the class.
 */
void TxObjectsStart( TxObjects *objects, Objects_Information *info );

/**
 * @brief Allocates an object of the class.
 *
 * The caller shall own the object allocator mutex.  An object of the class of
 * the tasks takes a thread queue heads as a thread creation does.
 *
 * @return Returns the allocated object or NULL.
 */
Objects_Control *TxObjectsAllocate( TxObjects *objects );

/**
 * @brief Frees an object of the class.
 *
 * The caller shall own the object allocator mutex.
 */
void TxObjectsFree( TxObjects *objects, Objects_Control *object );

/**
 * @brief Allocates an object and adds it to the objects of the test.
 */
void TxObjectsAdd( TxObjects *objects );

/**
 * @brief Frees the object of the test with the index.
 */
void TxObjectsFreeAt( TxObjects *objects, size_t i );

/**
 * @brief Allocates objects until the class has no inactive object and no
 *   released allocation block.
 */
void TxObjectsFill( TxObjects *objects );

/**
 * @brief Allocates the inactive objects of the class.
 */
void TxObjectsFillInactive( TxObjects *objects );

/**
 * @brief Allocates the objects of the count of allocation blocks.
 */
void TxObjectsAddBlocks( TxObjects *objects, size_t count );

/**
 * @brief Frees all objects of the test in the reverse order of the
 *   allocation.
 */
void TxObjectsFreeAll( TxObjects *objects );

/**
 * @brief Counts the inactive objects of the class.
 */
size_t TxObjectsCountInactive( const Objects_Information *info );

/**
 * @brief Gets the count of allocation blocks of the class.
 */
size_t TxObjectsGetBlockCount( const Objects_Information *info );

/**
 * @brief Gets the allocation block of the object identifier.
 */
size_t TxObjectsGetBlock( const Objects_Information *info, Objects_Id id );

/**
 * @brief Checks if the class has a released allocation block.
 */
bool TxObjectsHasReleasedBlock( const Objects_Information *info );

/**
 * @brief Checks if the object of the identifier is freed.
 *
 * An object is freed, if it is on the inactive chain of its class or if its
 * allocation block is released.
 *
 * @param info is the object information of the class of the object.
 *
 * @param id is the identifier of the object.
 *
 * @return Returns true, if the object is freed, otherwise false.  Returns
 *   false, if the identifier names no object of the class.
 */
bool TxObjectsIsFreed( const Objects_Information *info, Objects_Id id );

/**
 * @brief Gets the size which the RTEMS Workspace and the C Program Heap
 *   allocated.
 */
uint64_t TxObjectsGetAllocatedSize( void );

/**
 * @brief Counts the free thread queue heads of the class of the tasks.
 */
size_t TxObjectsCountFreeHeads( void );

/**
 * @brief Checks if the node is a free thread queue heads of the class of the
 *   tasks.
 */
bool TxObjectsIsFreeHeads( const void *heads );

/**
 * @brief Gets the first free thread queue heads of the class of the tasks.
 */
const void *TxObjectsGetFirstFreeHeads( void );

/**
 * @brief Initializes the object class of the test.
 *
 * The function frees the allocation blocks and the block tables of the class.
 * It does not free a block which is equal to the ignored block or a table
 * which is equal to the ignored table.  The caller shall own the object
 * allocator mutex.
 *
 * @param info is the object information of a class of the test.
 *
 * @param ignored_block is the block which the function does not free.
 *
 * @param ignored_table is the table which the function does not free.
 */
void TxObjectsInitializeMinimal(
  Objects_Information *info,
  const void          *ignored_block,
  const void          *ignored_table
);

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _TX_OBJECTS_H */
