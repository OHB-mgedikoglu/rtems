/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStringReqStrdup
 */

/*
 * Copyright (C) 2026 OHB System AG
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

#include <errno.h>
#include <stdint.h>
#include <string.h>

#include "tx-heap.h"

#include <rtems/test.h>

/**
 * @defgroup CStringReqStrdup spec:/c/string/req/strdup
 *
 * @ingroup TestsuitesValidation0
 *
 * @brief Tests the action requirement of strdup().
 *
 * The string holds the letters of the alphabet in turn. A character which is
 * not a null character follows its terminating null character. The bytes of
 * the memory area of the heap hold the value 0xaa before the call.
 *
 * @{
 */

typedef enum {
  CStringReqStrdup_Pre_Length_Empty,
  CStringReqStrdup_Pre_Length_NonEmpty,
  CStringReqStrdup_Pre_Length_NA
} CStringReqStrdup_Pre_Length;

typedef enum {
  CStringReqStrdup_Pre_Fit_Yes,
  CStringReqStrdup_Pre_Fit_No,
  CStringReqStrdup_Pre_Fit_NA
} CStringReqStrdup_Pre_Fit;

typedef enum {
  CStringReqStrdup_Pre_Context_Static,
  CStringReqStrdup_Pre_Context_SysInit,
  CStringReqStrdup_Pre_Context_Task,
  CStringReqStrdup_Pre_Context_Isr,
  CStringReqStrdup_Pre_Context_Fatal,
  CStringReqStrdup_Pre_Context_NA
} CStringReqStrdup_Pre_Context;

typedef enum {
  CStringReqStrdup_Post_Result_Block,
  CStringReqStrdup_Post_Result_Null,
  CStringReqStrdup_Post_Result_NA
} CStringReqStrdup_Post_Result;

typedef enum {
  CStringReqStrdup_Post_Errno_Nop,
  CStringReqStrdup_Post_Errno_ENOMEM,
  CStringReqStrdup_Post_Errno_NA
} CStringReqStrdup_Post_Errno;

typedef enum {
  CStringReqStrdup_Post_Alignment_Heap,
  CStringReqStrdup_Post_Alignment_NA
} CStringReqStrdup_Post_Alignment;

typedef enum {
  CStringReqStrdup_Post_Content_Copy,
  CStringReqStrdup_Post_Content_NA
} CStringReqStrdup_Post_Content;

typedef enum {
  CStringReqStrdup_Post_Size_Valid,
  CStringReqStrdup_Post_Size_NA
} CStringReqStrdup_Post_Size;

typedef enum {
  CStringReqStrdup_Post_Src_Nop,
  CStringReqStrdup_Post_Src_NA
} CStringReqStrdup_Post_Src;

typedef enum {
  CStringReqStrdup_Post_Heap_Allocated,
  CStringReqStrdup_Post_Heap_Nop,
  CStringReqStrdup_Post_Heap_NA
} CStringReqStrdup_Post_Heap;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Length_NA : 1;
  uint16_t Pre_Fit_NA : 1;
  uint16_t Pre_Context_NA : 1;
  uint16_t Post_Result : 2;
  uint16_t Post_Errno : 2;
  uint16_t Post_Alignment : 1;
  uint16_t Post_Content : 1;
  uint16_t Post_Size : 1;
  uint16_t Post_Src : 1;
  uint16_t Post_Heap : 2;
} CStringReqStrdup_Entry;

#define ERRNO_SENTINEL -1

/**
 * @brief Test context for spec:/c/string/req/strdup test case.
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
   * @brief This member specifies the length of the string referenced by the
   *   `s` parameter.
   */
  size_t length;

  /**
   * @brief This member provides the source buffer.
   */
  char src_buf[ RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT + 2 ];

  /**
   * @brief This member contains the content of the source buffer before the
   *   strdup() call.
   */
  char src_before[ RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT + 2 ];

  /**
   * @brief This member contains the return value of the strdup() call.
   */
  char *ptr;

  /**
   * @brief This member contains the value of errno after the strdup() call.
   */
  int errno_value;

  /**
   * @brief This member specifies the calling context of the call.
   */
  HeapCallContext call_context;

  struct {
    /**
     * @brief This member defines the pre-condition states for the next action.
     */
    size_t pcs[ 3 ];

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
    bool rep_ran[ 16 ];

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
    CStringReqStrdup_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStringReqStrdup_Context;

static CStringReqStrdup_Context CStringReqStrdup_Instance;

static const char *const CStringReqStrdup_PreDesc_Length[] =
  { "Empty", "NonEmptyOne", "NonEmptyUnit", "NonEmptyAboveUnit", "NA" };

static const char *const CStringReqStrdup_PreDesc_Fit[] =
  { "YesFresh", "YesExact", "NoExhausted", "NoShort", "NA" };

static const char *const CStringReqStrdup_PreDesc_Context[] =
  { "Static", "SysInit", "Task", "Isr", "Fatal", "NA" };

static const char *const *const CStringReqStrdup_PreDesc[] = {
  CStringReqStrdup_PreDesc_Length,
  CStringReqStrdup_PreDesc_Fit,
  CStringReqStrdup_PreDesc_Context,
  NULL
};

typedef enum {
  CStringReqStrdup_Pre_Length_NonEmpty_One,
  CStringReqStrdup_Pre_Length_NonEmpty_Unit,
  CStringReqStrdup_Pre_Length_NonEmpty_AboveUnit
} CStringReqStrdup_Pre_Length_NonEmpty_Rep;

typedef enum {
  CStringReqStrdup_Pre_Fit_Yes_Fresh,
  CStringReqStrdup_Pre_Fit_Yes_Exact
} CStringReqStrdup_Pre_Fit_Yes_Rep;

typedef enum {
  CStringReqStrdup_Pre_Fit_No_Exhausted,
  CStringReqStrdup_Pre_Fit_No_Short
} CStringReqStrdup_Pre_Fit_No_Rep;

static const uint8_t CStringReqStrdup_PreRepOffset_Length[] = { 0, 1, 4, 5 };

static const uint8_t CStringReqStrdup_PreRepOffset_Fit[] = { 0, 2, 4, 5 };

static const uint8_t CStringReqStrdup_PreRepOffset_Context[] =
  { 0, 1, 2, 3, 4, 5, 6 };

static const uint8_t *const CStringReqStrdup_PreRepOffset[] = {
  CStringReqStrdup_PreRepOffset_Length,
  CStringReqStrdup_PreRepOffset_Fit,
  CStringReqStrdup_PreRepOffset_Context
};

static size_t CStringReqStrdup_GetRepresentativeCountOf(
  const CStringReqStrdup_Context *ctx,
  size_t                          index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStringReqStrdup_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStringReqStrdup_GetProductCount_0(
  const CStringReqStrdup_Context *ctx
)
{
  return CStringReqStrdup_GetRepresentativeCountOf( ctx, 0 ) *
         CStringReqStrdup_GetRepresentativeCountOf( ctx, 1 );
}

static size_t CStringReqStrdup_GetRepresentative(
  const CStringReqStrdup_Context *ctx,
  size_t                          index
)
{
  size_t rep;
  size_t count;

  rep = ctx->Map.rep;

  switch ( index ) {
    case 0:
      count = CStringReqStrdup_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep / CStringReqStrdup_GetRepresentativeCountOf( ctx, 1 );

    case 1:
      count = CStringReqStrdup_GetProductCount_0( ctx );

      if ( rep >= count ) {
        rep = count - 1;
      }

      return rep % CStringReqStrdup_GetRepresentativeCountOf( ctx, 1 );

    default:
      break;
  }

  count = CStringReqStrdup_GetRepresentativeCountOf( ctx, index );

  if ( rep < count ) {
    return rep;
  }

  return count - 1;
}

static size_t CStringReqStrdup_GetRepresentativeCount(
  const CStringReqStrdup_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 3; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStringReqStrdup_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  if ( CStringReqStrdup_GetProductCount_0( ctx ) > count ) {
    count = CStringReqStrdup_GetProductCount_0( ctx );
  }

  return count;
}

static CStringReqStrdup_Pre_Length_NonEmpty_Rep
CStringReqStrdup_Pre_Length_NonEmpty_GetRepresentative(
  const CStringReqStrdup_Context *ctx
)
{
  return (
    CStringReqStrdup_Pre_Length_NonEmpty_Rep
  ) CStringReqStrdup_GetRepresentative( ctx, 0 );
}

static CStringReqStrdup_Pre_Fit_Yes_Rep
CStringReqStrdup_Pre_Fit_Yes_GetRepresentative(
  const CStringReqStrdup_Context *ctx
)
{
  return (
    CStringReqStrdup_Pre_Fit_Yes_Rep
  ) CStringReqStrdup_GetRepresentative( ctx, 1 );
}

static CStringReqStrdup_Pre_Fit_No_Rep
CStringReqStrdup_Pre_Fit_No_GetRepresentative(
  const CStringReqStrdup_Context *ctx
)
{
  return (
    CStringReqStrdup_Pre_Fit_No_Rep
  ) CStringReqStrdup_GetRepresentative( ctx, 1 );
}

static const uint8_t CStringReqStrdup_PreRepBase[] = { 0, 5, 10 };

static const uint8_t CStringReqStrdup_PreRepStates[] = { 2, 2, 5 };

static void CStringReqStrdup_ResetRepresentatives(
  CStringReqStrdup_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 16; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStringReqStrdup_MarkRepresentatives(
  CStringReqStrdup_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 3; ++i ) {
    size_t rep;

    rep = CStringReqStrdup_PreRepBase[ i ] +
          CStringReqStrdup_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStringReqStrdup_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStringReqStrdup_CheckRepresentatives(
  const CStringReqStrdup_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 3; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStringReqStrdup_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStringReqStrdup_PreRepBase[ i ] ];

    for ( state = 0; state < CStringReqStrdup_PreRepStates[ i ]; ++state ) {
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
            CStringReqStrdup_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

typedef CStringReqStrdup_Context Context;

static void Arrange( Context *ctx )
{
  size_t i;

  for ( i = 0; i < ctx->length; ++i ) {
    ctx->src_buf[ i ] = (char) ( 'A' + i % 26 );
  }

  ctx->src_buf[ ctx->length ] = '\0';
  ctx->src_buf[ ctx->length + 1 ] = 'Z';
  memcpy( ctx->src_before, ctx->src_buf, sizeof( ctx->src_buf ) );
}

static void CallAction( void *arg )
{
  Context *ctx;

  ctx = arg;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->before );
  errno = ERRNO_SENTINEL;
  ctx->ptr = strdup( ctx->src_buf );
  ctx->errno_value = errno;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->after );
}

static void CStringReqStrdup_Pre_Length_Prepare(
  CStringReqStrdup_Context   *ctx,
  CStringReqStrdup_Pre_Length state
)
{
  switch ( state ) {
    case CStringReqStrdup_Pre_Length_Empty: {
      /*
       * While the string referenced by the `s` parameter is the empty string.
       */
      ctx->length = 0;
      break;
    }

    case CStringReqStrdup_Pre_Length_NonEmpty: {
      /*
       * While the string referenced by the `s` parameter is not the empty
       * string.
       */
      switch (
        CStringReqStrdup_Pre_Length_NonEmpty_GetRepresentative( ctx )
      ) {
        case CStringReqStrdup_Pre_Length_NonEmpty_One: {
          ctx->length = 1;
          break;
        }

        case CStringReqStrdup_Pre_Length_NonEmpty_Unit: {
          ctx->length = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT - 1;
          break;
        }

        case CStringReqStrdup_Pre_Length_NonEmpty_AboveUnit: {
          ctx->length = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT;
          break;
        }
      }
      break;
    }

    case CStringReqStrdup_Pre_Length_NA:
      break;
  }
}

static void CStringReqStrdup_Pre_Fit_Prepare(
  CStringReqStrdup_Context *ctx,
  CStringReqStrdup_Pre_Fit  state
)
{
  switch ( state ) {
    case CStringReqStrdup_Pre_Fit_Yes: {
      /*
       * While the C Program Heap has a free block which satisfies a request of
       * the length of the string referenced by the `s` parameter plus one.
       */
      switch ( CStringReqStrdup_Pre_Fit_Yes_GetRepresentative( ctx ) ) {
        case CStringReqStrdup_Pre_Fit_Yes_Fresh: {
          /* The heap is in its initial state */
          break;
        }

        case CStringReqStrdup_Pre_Fit_Yes_Exact: {
          HeapLeaveFreeBlock(
            &_Malloc_Heap,
            ctx->length + 1,
            RBHEAP_ALIGNMENT
          );
          break;
        }
      }
      break;
    }

    case CStringReqStrdup_Pre_Fit_No: {
      /*
       * While the C Program Heap has no free block which satisfies a request
       * of the length of the string referenced by the `s` parameter plus one.
       */
      switch ( CStringReqStrdup_Pre_Fit_No_GetRepresentative( ctx ) ) {
        case CStringReqStrdup_Pre_Fit_No_Exhausted: {
          HeapExhaust( &_Malloc_Heap );
          break;
        }

        case CStringReqStrdup_Pre_Fit_No_Short: {
          if ( ctx->length + 1 >= RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT ) {
            HeapLeaveFreeBlock(
              &_Malloc_Heap,
              ctx->length + 1 - RBHEAP_ALIGNMENT,
              RBHEAP_ALIGNMENT
            );
          } else {
            HeapExhaust( &_Malloc_Heap );
          }
          break;
        }
      }
      break;
    }

    case CStringReqStrdup_Pre_Fit_NA:
      break;
  }
}

static void CStringReqStrdup_Pre_Context_Prepare(
  CStringReqStrdup_Context    *ctx,
  CStringReqStrdup_Pre_Context state
)
{
  switch ( state ) {
    case CStringReqStrdup_Pre_Context_Static: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization did not initialize the C
       * Program Heap.
       */
      ctx->call_context = HEAP_CALL_STATIC;
      break;
    }

    case CStringReqStrdup_Pre_Context_SysInit: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization initialized the C Program
       * Heap.
       */
      ctx->call_context = HEAP_CALL_SYSINIT;
      break;
    }

    case CStringReqStrdup_Pre_Context_Task: {
      /*
       * While the function is called from within task context.
       */
      ctx->call_context = HEAP_CALL_TASK;
      break;
    }

    case CStringReqStrdup_Pre_Context_Isr: {
      /*
       * While the function is called from within interrupt context.
       */
      ctx->call_context = HEAP_CALL_ISR;
      break;
    }

    case CStringReqStrdup_Pre_Context_Fatal: {
      /*
       * While the function is called from within fatal context.
       */
      ctx->call_context = HEAP_CALL_FATAL;
      break;
    }

    case CStringReqStrdup_Pre_Context_NA:
      break;
  }
}

static void CStringReqStrdup_Post_Result_Check(
  CStringReqStrdup_Context    *ctx,
  CStringReqStrdup_Post_Result state
)
{
  switch ( state ) {
    case CStringReqStrdup_Post_Result_Block: {
      /*
       * The return value of strdup() shall be the begin address of a used
       * block of the C Program Heap.
       */
      T_not_null( ctx->ptr );
      break;
    }

    case CStringReqStrdup_Post_Result_Null: {
      /*
       * The return value of strdup() shall be equal to NULL.
       */
      T_null( ctx->ptr );
      break;
    }

    case CStringReqStrdup_Post_Result_NA:
      break;
  }
}

static void CStringReqStrdup_Post_Errno_Check(
  CStringReqStrdup_Context   *ctx,
  CStringReqStrdup_Post_Errno state
)
{
  switch ( state ) {
    case CStringReqStrdup_Post_Errno_Nop: {
      /*
       * The value of errno shall not be modified.
       */
      T_eq_int( ctx->errno_value, ERRNO_SENTINEL );
      break;
    }

    case CStringReqStrdup_Post_Errno_ENOMEM: {
      /*
       * The value of errno shall be equal to ENOMEM.
       */
      T_eq_int( ctx->errno_value, ENOMEM );
      break;
    }

    case CStringReqStrdup_Post_Errno_NA:
      break;
  }
}

static void CStringReqStrdup_Post_Alignment_Check(
  CStringReqStrdup_Context       *ctx,
  CStringReqStrdup_Post_Alignment state
)
{
  switch ( state ) {
    case CStringReqStrdup_Post_Alignment_Heap: {
      /*
       * The begin address of the used block shall be an integral multiple of
       * the heap alignment of the target architecture.
       */
      T_eq_uptr( (uintptr_t) ctx->ptr % CPU_HEAP_ALIGNMENT, 0 );
      break;
    }

    case CStringReqStrdup_Post_Alignment_NA:
      break;
  }
}

static void CStringReqStrdup_Post_Content_Check(
  CStringReqStrdup_Context     *ctx,
  CStringReqStrdup_Post_Content state
)
{
  uintptr_t size;
  uintptr_t i;

  switch ( state ) {
    case CStringReqStrdup_Post_Content_Copy: {
      /*
       * Only the string referenced by the `s` parameter, including its
       * terminating null character, shall be copied to the begin of the used
       * block.
       */
      T_eq_nstr( ctx->ptr, ctx->src_buf, ctx->length + 1 );
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->ptr, &size ) );

      for ( i = ctx->length + 1; i < size; ++i ) {
        T_quiet_eq_u8( (unsigned char) ctx->ptr[ i ], 0xaa );
      }
      break;
    }

    case CStringReqStrdup_Post_Content_NA:
      break;
  }
}

static void CStringReqStrdup_Post_Size_Check(
  CStringReqStrdup_Context  *ctx,
  CStringReqStrdup_Post_Size state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStringReqStrdup_Post_Size_Valid: {
      /*
       * The size of the used block shall be greater than the length of the
       * string referenced by the `s` parameter.
       */
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->ptr, &size ) );
      T_gt_uptr( size, ctx->length );
      break;
    }

    case CStringReqStrdup_Post_Size_NA:
      break;
  }
}

static void CStringReqStrdup_Post_Src_Check(
  CStringReqStrdup_Context *ctx,
  CStringReqStrdup_Post_Src state
)
{
  switch ( state ) {
    case CStringReqStrdup_Post_Src_Nop: {
      /*
       * The bytes of the string referenced by the `s` parameter shall not be
       * modified.
       */
      T_eq_mem( ctx->src_buf, ctx->src_before, sizeof( ctx->src_buf ) );
      break;
    }

    case CStringReqStrdup_Post_Src_NA:
      break;
  }
}

static void CStringReqStrdup_Post_Heap_Check(
  CStringReqStrdup_Context  *ctx,
  CStringReqStrdup_Post_Heap state
)
{
  switch ( state ) {
    case CStringReqStrdup_Post_Heap_Allocated: {
      /*
       * The C Program Heap shall have one more used block.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks + 1 );
      break;
    }

    case CStringReqStrdup_Post_Heap_Nop: {
      /*
       * The used blocks and the free blocks of the C Program Heap shall not be
       * changed by the strdup() call.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks );
      T_eq_u32( ctx->after.free_blocks, ctx->before.free_blocks );
      T_eq_uptr( ctx->after.free_size, ctx->before.free_size );
      break;
    }

    case CStringReqStrdup_Post_Heap_NA:
      break;
  }
}

static void CStringReqStrdup_Setup( CStringReqStrdup_Context *ctx )
{
  HeapInstall( &ctx->heap );
}

static void CStringReqStrdup_Setup_Wrap( void *arg )
{
  CStringReqStrdup_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStringReqStrdup_Setup( ctx );
}

static void CStringReqStrdup_Teardown( CStringReqStrdup_Context *ctx )
{
  HeapRestore( &ctx->heap );
}

static void CStringReqStrdup_Teardown_Wrap( void *arg )
{
  CStringReqStrdup_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStringReqStrdup_Teardown( ctx );
}

static void CStringReqStrdup_Prepare( CStringReqStrdup_Context *ctx )
{
  memset( HeapGetArea(), 0xaa, HEAP_AREA_SIZE );
  HeapReset( &ctx->heap );
  memset( ctx->src_buf, 0, sizeof( ctx->src_buf ) );
  ctx->length = 0;
  ctx->ptr = NULL;
}

static void CStringReqStrdup_Action( CStringReqStrdup_Context *ctx )
{
  Arrange( ctx );
  HeapCallInContext( ctx->call_context, CallAction, ctx );
}

/* clang-format off */

static const CStringReqStrdup_Entry
CStringReqStrdup_Entries[] = {
  { 0, 0, 0, 0, CStringReqStrdup_Post_Result_Null,
    CStringReqStrdup_Post_Errno_ENOMEM, CStringReqStrdup_Post_Alignment_NA,
    CStringReqStrdup_Post_Content_NA, CStringReqStrdup_Post_Size_NA,
    CStringReqStrdup_Post_Src_Nop, CStringReqStrdup_Post_Heap_Nop },
  { 0, 0, 0, 0, CStringReqStrdup_Post_Result_Block,
    CStringReqStrdup_Post_Errno_Nop, CStringReqStrdup_Post_Alignment_Heap,
    CStringReqStrdup_Post_Content_Copy, CStringReqStrdup_Post_Size_Valid,
    CStringReqStrdup_Post_Src_Nop, CStringReqStrdup_Post_Heap_Allocated }
};

static const uint8_t
CStringReqStrdup_Map[] = {
  0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t CStringReqStrdup_Scope( void *arg, char *buf, size_t n )
{
  CStringReqStrdup_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 3 ];
    size_t i;

    for ( i = 0; i < 3; ++i ) {
      pcd[ i ] = CStringReqStrdup_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CStringReqStrdup_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStringReqStrdup_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStringReqStrdup_Fixture = {
  .setup = CStringReqStrdup_Setup_Wrap,
  .stop = NULL,
  .teardown = CStringReqStrdup_Teardown_Wrap,
  .scope = CStringReqStrdup_Scope,
  .initial_context = &CStringReqStrdup_Instance
};

static inline CStringReqStrdup_Entry CStringReqStrdup_PopEntry(
  CStringReqStrdup_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStringReqStrdup_Entries[ CStringReqStrdup_Map[ index ] ];
}

static void CStringReqStrdup_TestVariant( CStringReqStrdup_Context *ctx )
{
  CStringReqStrdup_Pre_Length_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStringReqStrdup_Pre_Fit_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStringReqStrdup_Pre_Context_Prepare( ctx, ctx->Map.pcs[ 2 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStringReqStrdup_Action( ctx );
  CStringReqStrdup_Post_Result_Check( ctx, ctx->Map.entry.Post_Result );
  CStringReqStrdup_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
  CStringReqStrdup_Post_Alignment_Check( ctx, ctx->Map.entry.Post_Alignment );
  CStringReqStrdup_Post_Content_Check( ctx, ctx->Map.entry.Post_Content );
  CStringReqStrdup_Post_Size_Check( ctx, ctx->Map.entry.Post_Size );
  CStringReqStrdup_Post_Src_Check( ctx, ctx->Map.entry.Post_Src );
  CStringReqStrdup_Post_Heap_Check( ctx, ctx->Map.entry.Post_Heap );
}

/**
 * @fn void T_case_body_CStringReqStrdup( void )
 */
T_TEST_CASE_FIXTURE( CStringReqStrdup, &CStringReqStrdup_Fixture )
{
  CStringReqStrdup_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStringReqStrdup_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStringReqStrdup_Pre_Length_Empty;
    ctx->Map.pcs[ 0 ] < CStringReqStrdup_Pre_Length_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = CStringReqStrdup_Pre_Fit_Yes;
      ctx->Map.pcs[ 1 ] < CStringReqStrdup_Pre_Fit_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = CStringReqStrdup_Pre_Context_Static;
        ctx->Map.pcs[ 2 ] < CStringReqStrdup_Pre_Context_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        ctx->Map.entry = CStringReqStrdup_PopEntry( ctx );

        for (
          ctx->Map.rep = 0;
          ctx->Map.rep < CStringReqStrdup_GetRepresentativeCount( ctx );
          ++ctx->Map.rep
        ) {
          ctx->Map.skip_rep = false;
          CStringReqStrdup_Prepare( ctx );
          CStringReqStrdup_TestVariant( ctx );

          CStringReqStrdup_MarkRepresentatives( ctx );
        }
      }
    }
  }

  CStringReqStrdup_CheckRepresentatives( ctx );
}

/** @} */
