/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqFree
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

#include <stdlib.h>
#include <rtems/score/isrlevel.h>

#include "tx-heap.h"

#include <rtems/test.h>

/**
 * @defgroup CStdlibReqFree spec:/c/stdlib/req/free
 *
 * @ingroup TestsuitesValidation0
 *
 * @brief Tests the action requirement of free().
 *
 * @{
 */

typedef enum {
  CStdlibReqFree_Pre_Ptr_Null,
  CStdlibReqFree_Pre_Ptr_Used,
  CStdlibReqFree_Pre_Ptr_Invalid,
  CStdlibReqFree_Pre_Ptr_NA
} CStdlibReqFree_Pre_Ptr;

typedef enum {
  CStdlibReqFree_Post_Heap_Freed,
  CStdlibReqFree_Post_Heap_Nop,
  CStdlibReqFree_Post_Heap_NoAccess,
  CStdlibReqFree_Post_Heap_NA
} CStdlibReqFree_Post_Heap;

typedef struct {
  uint8_t Skip : 1;
  uint8_t Pre_Ptr_NA : 1;
  uint8_t Post_Heap : 2;
} CStdlibReqFree_Entry;

/**
 * @brief Test context for spec:/c/stdlib/req/free test case.
 */
typedef struct {
  /**
   * @brief This member contains the heap of the test.
   */
  HeapContext heap;

  /**
   * @brief This member contains the snapshot of the heap before the call.
   */
  HeapSnapshot before;

  /**
   * @brief This member contains the snapshot of the heap after the call.
   */
  HeapSnapshot after;

  /**
   * @brief This member contains the size of the block referenced by the `ptr`
   *   parameter.
   */
  uintptr_t block_size;

  /**
   * @brief This member specifies the `ptr` parameter value.
   */
  void *ptr;

  /**
   * @brief This member is true, if the C Program Heap kept its content during
   *   the call.
   */
  bool untouched;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 1 ];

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
    CStdlibReqFree_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqFree_Context;

static CStdlibReqFree_Context CStdlibReqFree_Instance;

static const char *const CStdlibReqFree_PreDesc_Ptr[] =
  { "Null", "Used", "Invalid", "NA" };

static const char *const *const CStdlibReqFree_PreDesc[] = {
  CStdlibReqFree_PreDesc_Ptr,
  NULL
};

static void FreeNull( CStdlibReqFree_Context *ctx )
{
  RBHeap_Control saved;
  unsigned char *byte;
  size_t         i;
  ISR_Level      level;

  _ISR_Local_disable( level );
  saved = _Malloc_Heap;
  byte = (unsigned char *) &_Malloc_Heap;

  for ( i = 0; i < sizeof( _Malloc_Heap ); ++i ) {
    byte[ i ] = 0xa5;
  }

  free( NULL );
  ctx->untouched = true;

  for ( i = 0; i < sizeof( _Malloc_Heap ); ++i ) {
    ctx->untouched = ctx->untouched && byte[ i ] == 0xa5;
  }

  _Malloc_Heap = saved;
  _ISR_Local_enable( level );
}

static void CStdlibReqFree_Pre_Ptr_Prepare(
  CStdlibReqFree_Context *ctx,
  CStdlibReqFree_Pre_Ptr  state
)
{
  switch ( state ) {
    case CStdlibReqFree_Pre_Ptr_Null: {
      /*
       * While the `ptr` parameter is equal to NULL.
       */
      ctx->ptr = NULL;
      break;
    }

    case CStdlibReqFree_Pre_Ptr_Used: {
      /*
       * While the `ptr` parameter is the begin address of a used block of the
       * C Program Heap.
       */
      ctx->ptr = malloc( 1 );
      T_quiet_not_null( ctx->ptr );
      T_quiet_true(
        _RBHeap_Size_of_block( &_Malloc_Heap, ctx->ptr, &ctx->block_size )
      );
      ctx->block_size += RBHEAP_GUARD_SIZE;
      break;
    }

    case CStdlibReqFree_Pre_Ptr_Invalid: {
      /*
       * While the `ptr` parameter is not equal to NULL, while the `ptr`
       * parameter is not the begin address of a used block of the C Program
       * Heap.
       */
      ctx->ptr = HeapGetArea();
      break;
    }

    case CStdlibReqFree_Pre_Ptr_NA:
      break;
  }
}

static void CStdlibReqFree_Post_Heap_Check(
  CStdlibReqFree_Context  *ctx,
  CStdlibReqFree_Post_Heap state
)
{
  switch ( state ) {
    case CStdlibReqFree_Post_Heap_Freed: {
      /*
       * The memory area referenced by the `ptr` parameter shall be a free
       * block of the C Program Heap.
       */
      T_eq_u32( ctx->after.used_blocks + 1, ctx->before.used_blocks );
      T_eq_uptr(
        ctx->after.free_size,
        ctx->before.free_size + ctx->block_size
      );
      break;
    }

    case CStdlibReqFree_Post_Heap_Nop: {
      /*
       * The used blocks and the free blocks of the C Program Heap shall not be
       * changed by the free() call.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks );
      T_eq_u32( ctx->after.free_blocks, ctx->before.free_blocks );
      T_eq_uptr( ctx->after.free_size, ctx->before.free_size );
      break;
    }

    case CStdlibReqFree_Post_Heap_NoAccess: {
      /*
       * The free() call shall not access the C Program Heap.
       */
      T_true( ctx->untouched );
      break;
    }

    case CStdlibReqFree_Post_Heap_NA:
      break;
  }
}

static void CStdlibReqFree_Setup( CStdlibReqFree_Context *ctx )
{
  HeapInstall( &ctx->heap );
}

static void CStdlibReqFree_Setup_Wrap( void *arg )
{
  CStdlibReqFree_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqFree_Setup( ctx );
}

static void CStdlibReqFree_Teardown( CStdlibReqFree_Context *ctx )
{
  HeapRestore( &ctx->heap );
}

static void CStdlibReqFree_Teardown_Wrap( void *arg )
{
  CStdlibReqFree_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqFree_Teardown( ctx );
}

static void CStdlibReqFree_Prepare( CStdlibReqFree_Context *ctx )
{
  HeapReset( &ctx->heap );
}

static void CStdlibReqFree_Action( CStdlibReqFree_Context *ctx )
{
  if ( ctx->ptr == NULL ) {
    FreeNull( ctx );
  } else {
    HeapTakeSnapshot( &_Malloc_Heap, &ctx->before );
    free( ctx->ptr );
    HeapTakeSnapshot( &_Malloc_Heap, &ctx->after );
  }
}

/* clang-format off */

static const CStdlibReqFree_Entry
CStdlibReqFree_Entries[] = {
  { 0, 0, CStdlibReqFree_Post_Heap_NoAccess },
  { 0, 0, CStdlibReqFree_Post_Heap_Freed },
  { 1, 0, CStdlibReqFree_Post_Heap_NA }
};

static const uint8_t
CStdlibReqFree_Map[] = {
  0, 1, 2
};

/* clang-format on */

static size_t CStdlibReqFree_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqFree_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    return T_get_scope( CStdlibReqFree_PreDesc, buf, n, ctx->Map.pcs );
  }

  return 0;
}

static T_fixture CStdlibReqFree_Fixture = {
  .setup = CStdlibReqFree_Setup_Wrap,
  .stop = NULL,
  .teardown = CStdlibReqFree_Teardown_Wrap,
  .scope = CStdlibReqFree_Scope,
  .initial_context = &CStdlibReqFree_Instance
};

static inline CStdlibReqFree_Entry CStdlibReqFree_PopEntry(
  CStdlibReqFree_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqFree_Entries[ CStdlibReqFree_Map[ index ] ];
}

static void CStdlibReqFree_TestVariant( CStdlibReqFree_Context *ctx )
{
  CStdlibReqFree_Pre_Ptr_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqFree_Action( ctx );
  CStdlibReqFree_Post_Heap_Check( ctx, ctx->Map.entry.Post_Heap );
}

/**
 * @fn void T_case_body_CStdlibReqFree( void )
 */
T_TEST_CASE_FIXTURE( CStdlibReqFree, &CStdlibReqFree_Fixture )
{
  CStdlibReqFree_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;

  for (
    ctx->Map.pcs[ 0 ] = CStdlibReqFree_Pre_Ptr_Null;
    ctx->Map.pcs[ 0 ] < CStdlibReqFree_Pre_Ptr_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    ctx->Map.entry = CStdlibReqFree_PopEntry( ctx );

    if ( ctx->Map.entry.Skip ) {
      continue;
    }

    CStdlibReqFree_Prepare( ctx );
    CStdlibReqFree_TestVariant( ctx );
  }
}

/** @} */
