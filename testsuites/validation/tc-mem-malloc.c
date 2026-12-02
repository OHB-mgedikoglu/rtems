/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqMalloc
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

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "tx-heap.h"

#include <rtems/test.h>

/**
 * @defgroup CStdlibReqMalloc spec:/c/stdlib/req/malloc
 *
 * @ingroup TestsuitesValidation0
 *
 * @brief Tests the action requirement of malloc().
 *
 * @{
 */

typedef enum {
  CStdlibReqMalloc_Pre_Size_Zero,
  CStdlibReqMalloc_Pre_Size_NonZero,
  CStdlibReqMalloc_Pre_Size_NA
} CStdlibReqMalloc_Pre_Size;

typedef enum {
  CStdlibReqMalloc_Pre_Fit_Yes,
  CStdlibReqMalloc_Pre_Fit_No,
  CStdlibReqMalloc_Pre_Fit_NA
} CStdlibReqMalloc_Pre_Fit;

typedef enum {
  CStdlibReqMalloc_Pre_Context_Static,
  CStdlibReqMalloc_Pre_Context_SysInit,
  CStdlibReqMalloc_Pre_Context_Task,
  CStdlibReqMalloc_Pre_Context_Isr,
  CStdlibReqMalloc_Pre_Context_Fatal,
  CStdlibReqMalloc_Pre_Context_NA
} CStdlibReqMalloc_Pre_Context;

typedef enum {
  CStdlibReqMalloc_Post_Status_Block,
  CStdlibReqMalloc_Post_Status_Null,
  CStdlibReqMalloc_Post_Status_NA
} CStdlibReqMalloc_Post_Status;

typedef enum {
  CStdlibReqMalloc_Post_Errno_Nop,
  CStdlibReqMalloc_Post_Errno_ENOMEM,
  CStdlibReqMalloc_Post_Errno_NA
} CStdlibReqMalloc_Post_Errno;

typedef enum {
  CStdlibReqMalloc_Post_Alignment_Heap,
  CStdlibReqMalloc_Post_Alignment_NA
} CStdlibReqMalloc_Post_Alignment;

typedef enum {
  CStdlibReqMalloc_Post_Size_Valid,
  CStdlibReqMalloc_Post_Size_NA
} CStdlibReqMalloc_Post_Size;

typedef enum {
  CStdlibReqMalloc_Post_Heap_Allocated,
  CStdlibReqMalloc_Post_Heap_Nop,
  CStdlibReqMalloc_Post_Heap_NA
} CStdlibReqMalloc_Post_Heap;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Size_NA : 1;
  uint16_t Pre_Fit_NA : 1;
  uint16_t Pre_Context_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_Errno : 2;
  uint16_t Post_Alignment : 1;
  uint16_t Post_Size : 1;
  uint16_t Post_Heap : 2;
} CStdlibReqMalloc_Entry;

#define ERRNO_SENTINEL -1

/**
 * @brief Test context for spec:/c/stdlib/req/malloc test case.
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
   * @brief This member contains the return value of the malloc() call.
   */
  void *ptr;

  /**
   * @brief This member contains the value of errno after the malloc() call.
   */
  int errno_value;

  /**
   * @brief This member specifies the `size` parameter value.
   */
  size_t size;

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
    bool rep_ran[ 24 ];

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
    CStdlibReqMalloc_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqMalloc_Context;

static CStdlibReqMalloc_Context CStdlibReqMalloc_Instance;

static const char *const CStdlibReqMalloc_PreDesc_Size[] = {
  "Zero",
  "NonZeroOne",
  "NonZeroMinMinusOne",
  "NonZeroMin",
  "NonZeroMinPlusOne",
  "NonZeroUnitMinusOne",
  "NonZeroUnit",
  "NonZeroUnitPlusOne",
  "NonZeroSlab",
  "NonZeroMax",
  "NonZeroAboveMax",
  "NonZeroSizeMax",
  "NA"
};

static const char *const CStdlibReqMalloc_PreDesc_Fit[] =
  { "YesEmpty", "YesExact", "NoExhausted", "NoShort", "NA" };

static const char *const CStdlibReqMalloc_PreDesc_Context[] =
  { "Static", "SysInit", "Task", "Isr", "Fatal", "NA" };

static const char *const *const CStdlibReqMalloc_PreDesc[] = {
  CStdlibReqMalloc_PreDesc_Size,
  CStdlibReqMalloc_PreDesc_Fit,
  CStdlibReqMalloc_PreDesc_Context,
  NULL
};

typedef enum {
  CStdlibReqMalloc_Pre_Size_NonZero_One,
  CStdlibReqMalloc_Pre_Size_NonZero_MinMinusOne,
  CStdlibReqMalloc_Pre_Size_NonZero_Min,
  CStdlibReqMalloc_Pre_Size_NonZero_MinPlusOne,
  CStdlibReqMalloc_Pre_Size_NonZero_UnitMinusOne,
  CStdlibReqMalloc_Pre_Size_NonZero_Unit,
  CStdlibReqMalloc_Pre_Size_NonZero_UnitPlusOne,
  CStdlibReqMalloc_Pre_Size_NonZero_Slab,
  CStdlibReqMalloc_Pre_Size_NonZero_Max,
  CStdlibReqMalloc_Pre_Size_NonZero_AboveMax,
  CStdlibReqMalloc_Pre_Size_NonZero_SizeMax
} CStdlibReqMalloc_Pre_Size_NonZero_Rep;

typedef enum {
  CStdlibReqMalloc_Pre_Fit_Yes_Empty,
  CStdlibReqMalloc_Pre_Fit_Yes_Exact
} CStdlibReqMalloc_Pre_Fit_Yes_Rep;

typedef enum {
  CStdlibReqMalloc_Pre_Fit_No_Exhausted,
  CStdlibReqMalloc_Pre_Fit_No_Short
} CStdlibReqMalloc_Pre_Fit_No_Rep;

static const uint8_t CStdlibReqMalloc_PreRepOffset_Size[] = { 0, 1, 12, 13 };

static const uint8_t CStdlibReqMalloc_PreRepOffset_Fit[] = { 0, 2, 4, 5 };

static const uint8_t CStdlibReqMalloc_PreRepOffset_Context[] =
  { 0, 1, 2, 3, 4, 5, 6 };

static const uint8_t *const CStdlibReqMalloc_PreRepOffset[] = {
  CStdlibReqMalloc_PreRepOffset_Size,
  CStdlibReqMalloc_PreRepOffset_Fit,
  CStdlibReqMalloc_PreRepOffset_Context
};

static size_t CStdlibReqMalloc_GetRepresentativeCountOf(
  const CStdlibReqMalloc_Context *ctx,
  size_t                          index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqMalloc_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqMalloc_GetRepresentative(
  const CStdlibReqMalloc_Context *ctx,
  size_t                          index
)
{
  size_t count;

  count = CStdlibReqMalloc_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CStdlibReqMalloc_GetRepresentativeCount(
  const CStdlibReqMalloc_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 3; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqMalloc_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CStdlibReqMalloc_Pre_Size_NonZero_Rep
CStdlibReqMalloc_Pre_Size_NonZero_GetRepresentative(
  const CStdlibReqMalloc_Context *ctx
)
{
  return (
    CStdlibReqMalloc_Pre_Size_NonZero_Rep
  ) CStdlibReqMalloc_GetRepresentative( ctx, 0 );
}

static CStdlibReqMalloc_Pre_Fit_Yes_Rep
CStdlibReqMalloc_Pre_Fit_Yes_GetRepresentative(
  const CStdlibReqMalloc_Context *ctx
)
{
  return (
    CStdlibReqMalloc_Pre_Fit_Yes_Rep
  ) CStdlibReqMalloc_GetRepresentative( ctx, 1 );
}

static CStdlibReqMalloc_Pre_Fit_No_Rep
CStdlibReqMalloc_Pre_Fit_No_GetRepresentative(
  const CStdlibReqMalloc_Context *ctx
)
{
  return (
    CStdlibReqMalloc_Pre_Fit_No_Rep
  ) CStdlibReqMalloc_GetRepresentative( ctx, 1 );
}

static const uint8_t CStdlibReqMalloc_PreRepBase[] = { 0, 13, 18 };

static const uint8_t CStdlibReqMalloc_PreRepStates[] = { 2, 2, 5 };

static void CStdlibReqMalloc_ResetRepresentatives(
  CStdlibReqMalloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 24; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqMalloc_MarkRepresentatives(
  CStdlibReqMalloc_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 3; ++i ) {
    size_t rep;

    rep = CStdlibReqMalloc_PreRepBase[ i ] +
          CStdlibReqMalloc_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqMalloc_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqMalloc_CheckRepresentatives(
  const CStdlibReqMalloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 3; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqMalloc_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqMalloc_PreRepBase[ i ] ];

    for ( state = 0; state < CStdlibReqMalloc_PreRepStates[ i ]; ++state ) {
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
            CStdlibReqMalloc_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static void CallAction( void *arg )
{
  CStdlibReqMalloc_Context *ctx;

  ctx = arg;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->before );
  errno = ERRNO_SENTINEL;
  ctx->ptr = malloc( ctx->size );
  ctx->errno_value = errno;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->after );
}

static void CStdlibReqMalloc_Pre_Size_Prepare(
  CStdlibReqMalloc_Context *ctx,
  CStdlibReqMalloc_Pre_Size state
)
{
  switch ( state ) {
    case CStdlibReqMalloc_Pre_Size_Zero: {
      /*
       * While the `size` parameter is equal to zero.
       */
      ctx->size = 0;
      break;
    }

    case CStdlibReqMalloc_Pre_Size_NonZero: {
      /*
       * While the `size` parameter is not equal to zero.
       */
      switch ( CStdlibReqMalloc_Pre_Size_NonZero_GetRepresentative( ctx ) ) {
        case CStdlibReqMalloc_Pre_Size_NonZero_One: {
          ctx->size = 1;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_MinMinusOne: {
          ctx->size = RBHEAP_MIN_SIZE - 1;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_Min: {
          ctx->size = RBHEAP_MIN_SIZE;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_MinPlusOne: {
          ctx->size = RBHEAP_MIN_SIZE + 1;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_UnitMinusOne: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT - 1;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_Unit: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_UnitPlusOne: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT + 1;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_Slab: {
          ctx->size = RBHEAP_SLAB_SIZE;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_Max: {
          ctx->size = RBHEAP_MAX_SIZE;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_AboveMax: {
          ctx->size = RBHEAP_MAX_SIZE + 1;
          break;
        }

        case CStdlibReqMalloc_Pre_Size_NonZero_SizeMax: {
          ctx->size = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqMalloc_Pre_Size_NA:
      break;
  }
}

static void CStdlibReqMalloc_Pre_Fit_Prepare(
  CStdlibReqMalloc_Context *ctx,
  CStdlibReqMalloc_Pre_Fit  state
)
{
  switch ( state ) {
    case CStdlibReqMalloc_Pre_Fit_Yes: {
      /*
       * While the C Program Heap has a free block which satisfies the request.
       */
      switch ( CStdlibReqMalloc_Pre_Fit_Yes_GetRepresentative( ctx ) ) {
        case CStdlibReqMalloc_Pre_Fit_Yes_Empty: {
          if ( ctx->size > HeapGetLargestAllocatableSize( &_Malloc_Heap ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case CStdlibReqMalloc_Pre_Fit_Yes_Exact: {
          if ( ctx->size > HeapGetLargestAllocatableSize( &_Malloc_Heap ) ) {
            ctx->Map.skip_rep = true;
          } else {
            HeapLeaveFreeBlock( &_Malloc_Heap, ctx->size, RBHEAP_ALIGNMENT );
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqMalloc_Pre_Fit_No: {
      /*
       * While the C Program Heap has no free block which satisfies the
       * request.
       */
      switch ( CStdlibReqMalloc_Pre_Fit_No_GetRepresentative( ctx ) ) {
        case CStdlibReqMalloc_Pre_Fit_No_Exhausted: {
          HeapExhaust( &_Malloc_Heap );
          break;
        }

        case CStdlibReqMalloc_Pre_Fit_No_Short: {
          if (
            ctx->size >= RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT &&
            ctx->size <= HeapGetLargestAllocatableSize( &_Malloc_Heap )
          ) {
            HeapLeaveFreeBlock(
              &_Malloc_Heap,
              ctx->size - RBHEAP_ALIGNMENT,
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

    case CStdlibReqMalloc_Pre_Fit_NA:
      break;
  }
}

static void CStdlibReqMalloc_Pre_Context_Prepare(
  CStdlibReqMalloc_Context    *ctx,
  CStdlibReqMalloc_Pre_Context state
)
{
  switch ( state ) {
    case CStdlibReqMalloc_Pre_Context_Static: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization did not initialize the C
       * Program Heap.
       */
      ctx->call_context = HEAP_CALL_STATIC;
      break;
    }

    case CStdlibReqMalloc_Pre_Context_SysInit: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization initialized the C Program
       * Heap.
       */
      ctx->call_context = HEAP_CALL_SYSINIT;
      break;
    }

    case CStdlibReqMalloc_Pre_Context_Task: {
      /*
       * While the function is called from within task context.
       */
      ctx->call_context = HEAP_CALL_TASK;
      break;
    }

    case CStdlibReqMalloc_Pre_Context_Isr: {
      /*
       * While the function is called from within interrupt context.
       */
      ctx->call_context = HEAP_CALL_ISR;
      break;
    }

    case CStdlibReqMalloc_Pre_Context_Fatal: {
      /*
       * While the function is called from within fatal context.
       */
      ctx->call_context = HEAP_CALL_FATAL;
      break;
    }

    case CStdlibReqMalloc_Pre_Context_NA:
      break;
  }
}

static void CStdlibReqMalloc_Post_Status_Check(
  CStdlibReqMalloc_Context    *ctx,
  CStdlibReqMalloc_Post_Status state
)
{
  switch ( state ) {
    case CStdlibReqMalloc_Post_Status_Block: {
      /*
       * The return value of malloc() shall be the begin address of a used
       * block of the C Program Heap.
       */
      T_not_null( ctx->ptr );
      break;
    }

    case CStdlibReqMalloc_Post_Status_Null: {
      /*
       * The return value of malloc() shall be equal to NULL.
       */
      T_null( ctx->ptr );
      break;
    }

    case CStdlibReqMalloc_Post_Status_NA:
      break;
  }
}

static void CStdlibReqMalloc_Post_Errno_Check(
  CStdlibReqMalloc_Context   *ctx,
  CStdlibReqMalloc_Post_Errno state
)
{
  switch ( state ) {
    case CStdlibReqMalloc_Post_Errno_Nop: {
      /*
       * The value of errno shall not be changed by the malloc() call.
       */
      T_eq_int( ctx->errno_value, ERRNO_SENTINEL );
      break;
    }

    case CStdlibReqMalloc_Post_Errno_ENOMEM: {
      /*
       * The value of errno shall be equal to ENOMEM.
       */
      T_eq_int( ctx->errno_value, ENOMEM );
      break;
    }

    case CStdlibReqMalloc_Post_Errno_NA:
      break;
  }
}

static void CStdlibReqMalloc_Post_Alignment_Check(
  CStdlibReqMalloc_Context       *ctx,
  CStdlibReqMalloc_Post_Alignment state
)
{
  switch ( state ) {
    case CStdlibReqMalloc_Post_Alignment_Heap: {
      /*
       * The begin address of the used block shall be an integral multiple of
       * the heap alignment of the target architecture.
       */
      T_eq_uptr( (uintptr_t) ctx->ptr % CPU_HEAP_ALIGNMENT, 0 );
      break;
    }

    case CStdlibReqMalloc_Post_Alignment_NA:
      break;
  }
}

static void CStdlibReqMalloc_Post_Size_Check(
  CStdlibReqMalloc_Context  *ctx,
  CStdlibReqMalloc_Post_Size state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStdlibReqMalloc_Post_Size_Valid: {
      /*
       * The size of the used block shall be greater than or equal to the
       * `size` parameter.
       */
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->ptr, &size ) );
      T_ge_uptr( size, ctx->size );
      break;
    }

    case CStdlibReqMalloc_Post_Size_NA:
      break;
  }
}

static void CStdlibReqMalloc_Post_Heap_Check(
  CStdlibReqMalloc_Context  *ctx,
  CStdlibReqMalloc_Post_Heap state
)
{
  switch ( state ) {
    case CStdlibReqMalloc_Post_Heap_Allocated: {
      /*
       * The C Program Heap shall have one more used block.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks + 1 );
      break;
    }

    case CStdlibReqMalloc_Post_Heap_Nop: {
      /*
       * The used blocks and the free blocks of the C Program Heap shall not be
       * changed by the malloc() call.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks );
      T_eq_u32( ctx->after.free_blocks, ctx->before.free_blocks );
      T_eq_uptr( ctx->after.free_size, ctx->before.free_size );
      break;
    }

    case CStdlibReqMalloc_Post_Heap_NA:
      break;
  }
}

static void CStdlibReqMalloc_Setup( CStdlibReqMalloc_Context *ctx )
{
  HeapInstall( &ctx->heap );
}

static void CStdlibReqMalloc_Setup_Wrap( void *arg )
{
  CStdlibReqMalloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqMalloc_Setup( ctx );
}

static void CStdlibReqMalloc_Teardown( CStdlibReqMalloc_Context *ctx )
{
  HeapRestore( &ctx->heap );
}

static void CStdlibReqMalloc_Teardown_Wrap( void *arg )
{
  CStdlibReqMalloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqMalloc_Teardown( ctx );
}

static void CStdlibReqMalloc_Prepare( CStdlibReqMalloc_Context *ctx )
{
  HeapReset( &ctx->heap );
}

static void CStdlibReqMalloc_Action( CStdlibReqMalloc_Context *ctx )
{
  HeapCallInContext( ctx->call_context, CallAction, ctx );
}

/* clang-format off */

static const CStdlibReqMalloc_Entry
CStdlibReqMalloc_Entries[] = {
  { 0, 0, 0, 0, CStdlibReqMalloc_Post_Status_Null,
    CStdlibReqMalloc_Post_Errno_Nop, CStdlibReqMalloc_Post_Alignment_NA,
    CStdlibReqMalloc_Post_Size_NA, CStdlibReqMalloc_Post_Heap_Nop },
  { 0, 0, 0, 0, CStdlibReqMalloc_Post_Status_Null,
    CStdlibReqMalloc_Post_Errno_ENOMEM, CStdlibReqMalloc_Post_Alignment_NA,
    CStdlibReqMalloc_Post_Size_NA, CStdlibReqMalloc_Post_Heap_Nop },
  { 0, 0, 0, 0, CStdlibReqMalloc_Post_Status_Block,
    CStdlibReqMalloc_Post_Errno_Nop, CStdlibReqMalloc_Post_Alignment_Heap,
    CStdlibReqMalloc_Post_Size_Valid, CStdlibReqMalloc_Post_Heap_Allocated }
};

static const uint8_t
CStdlibReqMalloc_Map[] = {
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 1, 1, 1, 1, 1
};

/* clang-format on */

static size_t CStdlibReqMalloc_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqMalloc_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 3 ];
    size_t i;

    for ( i = 0; i < 3; ++i ) {
      pcd[ i ] = CStdlibReqMalloc_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CStdlibReqMalloc_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqMalloc_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqMalloc_Fixture = {
  .setup = CStdlibReqMalloc_Setup_Wrap,
  .stop = NULL,
  .teardown = CStdlibReqMalloc_Teardown_Wrap,
  .scope = CStdlibReqMalloc_Scope,
  .initial_context = &CStdlibReqMalloc_Instance
};

static inline CStdlibReqMalloc_Entry CStdlibReqMalloc_PopEntry(
  CStdlibReqMalloc_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqMalloc_Entries[ CStdlibReqMalloc_Map[ index ] ];
}

static void CStdlibReqMalloc_TestVariant( CStdlibReqMalloc_Context *ctx )
{
  CStdlibReqMalloc_Pre_Size_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqMalloc_Pre_Fit_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStdlibReqMalloc_Pre_Context_Prepare( ctx, ctx->Map.pcs[ 2 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqMalloc_Action( ctx );
  CStdlibReqMalloc_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  CStdlibReqMalloc_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
  CStdlibReqMalloc_Post_Alignment_Check( ctx, ctx->Map.entry.Post_Alignment );
  CStdlibReqMalloc_Post_Size_Check( ctx, ctx->Map.entry.Post_Size );
  CStdlibReqMalloc_Post_Heap_Check( ctx, ctx->Map.entry.Post_Heap );
}

/**
 * @fn void T_case_body_CStdlibReqMalloc( void )
 */
T_TEST_CASE_FIXTURE( CStdlibReqMalloc, &CStdlibReqMalloc_Fixture )
{
  CStdlibReqMalloc_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqMalloc_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStdlibReqMalloc_Pre_Size_Zero;
    ctx->Map.pcs[ 0 ] < CStdlibReqMalloc_Pre_Size_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = CStdlibReqMalloc_Pre_Fit_Yes;
      ctx->Map.pcs[ 1 ] < CStdlibReqMalloc_Pre_Fit_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = CStdlibReqMalloc_Pre_Context_Static;
        ctx->Map.pcs[ 2 ] < CStdlibReqMalloc_Pre_Context_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        ctx->Map.entry = CStdlibReqMalloc_PopEntry( ctx );

        for (
          ctx->Map.rep = 0;
          ctx->Map.rep < CStdlibReqMalloc_GetRepresentativeCount( ctx );
          ++ctx->Map.rep
        ) {
          ctx->Map.skip_rep = false;
          CStdlibReqMalloc_Prepare( ctx );
          CStdlibReqMalloc_TestVariant( ctx );

          CStdlibReqMalloc_MarkRepresentatives( ctx );
        }
      }
    }
  }

  CStdlibReqMalloc_CheckRepresentatives( ctx );
}

/** @} */
