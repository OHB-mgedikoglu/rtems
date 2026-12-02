/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqAlignedAlloc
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
 * @defgroup CStdlibReqAlignedAlloc spec:/c/stdlib/req/aligned-alloc
 *
 * @ingroup TestsuitesValidation0
 *
 * @brief Tests the action requirement of aligned_alloc().
 *
 * @{
 */

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Alignment_Zero,
  CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2,
  CStdlibReqAlignedAlloc_Pre_Alignment_Power2,
  CStdlibReqAlignedAlloc_Pre_Alignment_NA
} CStdlibReqAlignedAlloc_Pre_Alignment;

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Size_Zero,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero,
  CStdlibReqAlignedAlloc_Pre_Size_NA
} CStdlibReqAlignedAlloc_Pre_Size;

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Fit_Yes,
  CStdlibReqAlignedAlloc_Pre_Fit_No,
  CStdlibReqAlignedAlloc_Pre_Fit_NA
} CStdlibReqAlignedAlloc_Pre_Fit;

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Context_Static,
  CStdlibReqAlignedAlloc_Pre_Context_SysInit,
  CStdlibReqAlignedAlloc_Pre_Context_Task,
  CStdlibReqAlignedAlloc_Pre_Context_Isr,
  CStdlibReqAlignedAlloc_Pre_Context_Fatal,
  CStdlibReqAlignedAlloc_Pre_Context_NA
} CStdlibReqAlignedAlloc_Pre_Context;

typedef enum {
  CStdlibReqAlignedAlloc_Post_Status_Block,
  CStdlibReqAlignedAlloc_Post_Status_Null,
  CStdlibReqAlignedAlloc_Post_Status_NA
} CStdlibReqAlignedAlloc_Post_Status;

typedef enum {
  CStdlibReqAlignedAlloc_Post_Errno_Nop,
  CStdlibReqAlignedAlloc_Post_Errno_EINVAL,
  CStdlibReqAlignedAlloc_Post_Errno_ENOMEM,
  CStdlibReqAlignedAlloc_Post_Errno_NA
} CStdlibReqAlignedAlloc_Post_Errno;

typedef enum {
  CStdlibReqAlignedAlloc_Post_Alignment_Valid,
  CStdlibReqAlignedAlloc_Post_Alignment_NA
} CStdlibReqAlignedAlloc_Post_Alignment;

typedef enum {
  CStdlibReqAlignedAlloc_Post_Size_Valid,
  CStdlibReqAlignedAlloc_Post_Size_NA
} CStdlibReqAlignedAlloc_Post_Size;

typedef enum {
  CStdlibReqAlignedAlloc_Post_Heap_Allocated,
  CStdlibReqAlignedAlloc_Post_Heap_Nop,
  CStdlibReqAlignedAlloc_Post_Heap_NA
} CStdlibReqAlignedAlloc_Post_Heap;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Alignment_NA : 1;
  uint16_t Pre_Size_NA : 1;
  uint16_t Pre_Fit_NA : 1;
  uint16_t Pre_Context_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_Errno : 2;
  uint16_t Post_Alignment : 1;
  uint16_t Post_Size : 1;
  uint16_t Post_Heap : 2;
} CStdlibReqAlignedAlloc_Entry;

#define ERRNO_SENTINEL -1

/**
 * @brief Test context for spec:/c/stdlib/req/aligned-alloc test case.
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
   * @brief This member contains the return value of the aligned_alloc() call.
   */
  void *ptr;

  /**
   * @brief This member contains the value of errno after the aligned_alloc()
   *   call.
   */
  int errno_value;

  /**
   * @brief This member specifies the `alignment` parameter value.
   */
  size_t alignment;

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
    size_t pcs[ 4 ];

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
    bool rep_ran[ 37 ];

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
    CStdlibReqAlignedAlloc_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqAlignedAlloc_Context;

static CStdlibReqAlignedAlloc_Context CStdlibReqAlignedAlloc_Instance;

static const char *const CStdlibReqAlignedAlloc_PreDesc_Alignment[] = {
  "Zero",
  "NotPower2Three",
  "NotPower2PointerPlusOne",
  "NotPower2HeapPlusOne",
  "NotPower2TwiceHeapMinusOne",
  "NotPower2SizeMax",
  "Power2One",
  "Power2Two",
  "Power2Pointer",
  "Power2Heap",
  "Power2TwiceHeap",
  "Power2Slab",
  "NA"
};

static const char *const CStdlibReqAlignedAlloc_PreDesc_Size[] = {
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

static const char *const CStdlibReqAlignedAlloc_PreDesc_Fit[] =
  { "YesEmpty", "YesExact", "NoExhausted", "NoShort", "NA" };

static const char *const CStdlibReqAlignedAlloc_PreDesc_Context[] =
  { "Static", "SysInit", "Task", "Isr", "Fatal", "NA" };

static const char *const *const CStdlibReqAlignedAlloc_PreDesc[] = {
  CStdlibReqAlignedAlloc_PreDesc_Alignment,
  CStdlibReqAlignedAlloc_PreDesc_Size,
  CStdlibReqAlignedAlloc_PreDesc_Fit,
  CStdlibReqAlignedAlloc_PreDesc_Context,
  NULL
};

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_Three,
  CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_PointerPlusOne,
  CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_HeapPlusOne,
  CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_TwiceHeapMinusOne,
  CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_SizeMax
} CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_Rep;

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Alignment_Power2_One,
  CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Two,
  CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Pointer,
  CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Heap,
  CStdlibReqAlignedAlloc_Pre_Alignment_Power2_TwiceHeap,
  CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Slab
} CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Rep;

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_One,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_MinMinusOne,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_Min,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_MinPlusOne,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_UnitMinusOne,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_Unit,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_UnitPlusOne,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_Slab,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_Max,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_AboveMax,
  CStdlibReqAlignedAlloc_Pre_Size_NonZero_SizeMax
} CStdlibReqAlignedAlloc_Pre_Size_NonZero_Rep;

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Fit_Yes_Empty,
  CStdlibReqAlignedAlloc_Pre_Fit_Yes_Exact
} CStdlibReqAlignedAlloc_Pre_Fit_Yes_Rep;

typedef enum {
  CStdlibReqAlignedAlloc_Pre_Fit_No_Exhausted,
  CStdlibReqAlignedAlloc_Pre_Fit_No_Short
} CStdlibReqAlignedAlloc_Pre_Fit_No_Rep;

static const uint8_t CStdlibReqAlignedAlloc_PreRepOffset_Alignment[] =
  { 0, 1, 6, 12, 13 };

static const uint8_t CStdlibReqAlignedAlloc_PreRepOffset_Size[] =
  { 0, 1, 12, 13 };

static const uint8_t CStdlibReqAlignedAlloc_PreRepOffset_Fit[] =
  { 0, 2, 4, 5 };

static const uint8_t CStdlibReqAlignedAlloc_PreRepOffset_Context[] =
  { 0, 1, 2, 3, 4, 5, 6 };

static const uint8_t *const CStdlibReqAlignedAlloc_PreRepOffset[] = {
  CStdlibReqAlignedAlloc_PreRepOffset_Alignment,
  CStdlibReqAlignedAlloc_PreRepOffset_Size,
  CStdlibReqAlignedAlloc_PreRepOffset_Fit,
  CStdlibReqAlignedAlloc_PreRepOffset_Context
};

static size_t CStdlibReqAlignedAlloc_GetRepresentativeCountOf(
  const CStdlibReqAlignedAlloc_Context *ctx,
  size_t                                index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqAlignedAlloc_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqAlignedAlloc_GetRepresentative(
  const CStdlibReqAlignedAlloc_Context *ctx,
  size_t                                index
)
{
  size_t count;

  count = CStdlibReqAlignedAlloc_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CStdlibReqAlignedAlloc_GetRepresentativeCount(
  const CStdlibReqAlignedAlloc_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 4; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqAlignedAlloc_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_Rep
CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_GetRepresentative(
  const CStdlibReqAlignedAlloc_Context *ctx
)
{
  return (
    CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_Rep
  ) CStdlibReqAlignedAlloc_GetRepresentative( ctx, 0 );
}

static CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Rep
CStdlibReqAlignedAlloc_Pre_Alignment_Power2_GetRepresentative(
  const CStdlibReqAlignedAlloc_Context *ctx
)
{
  return (
    CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Rep
  ) CStdlibReqAlignedAlloc_GetRepresentative( ctx, 0 );
}

static CStdlibReqAlignedAlloc_Pre_Size_NonZero_Rep
CStdlibReqAlignedAlloc_Pre_Size_NonZero_GetRepresentative(
  const CStdlibReqAlignedAlloc_Context *ctx
)
{
  return (
    CStdlibReqAlignedAlloc_Pre_Size_NonZero_Rep
  ) CStdlibReqAlignedAlloc_GetRepresentative( ctx, 1 );
}

static CStdlibReqAlignedAlloc_Pre_Fit_Yes_Rep
CStdlibReqAlignedAlloc_Pre_Fit_Yes_GetRepresentative(
  const CStdlibReqAlignedAlloc_Context *ctx
)
{
  return (
    CStdlibReqAlignedAlloc_Pre_Fit_Yes_Rep
  ) CStdlibReqAlignedAlloc_GetRepresentative( ctx, 2 );
}

static CStdlibReqAlignedAlloc_Pre_Fit_No_Rep
CStdlibReqAlignedAlloc_Pre_Fit_No_GetRepresentative(
  const CStdlibReqAlignedAlloc_Context *ctx
)
{
  return (
    CStdlibReqAlignedAlloc_Pre_Fit_No_Rep
  ) CStdlibReqAlignedAlloc_GetRepresentative( ctx, 2 );
}

static const uint8_t CStdlibReqAlignedAlloc_PreRepBase[] = { 0, 13, 26, 31 };

static const uint8_t CStdlibReqAlignedAlloc_PreRepStates[] = { 3, 2, 2, 5 };

static void CStdlibReqAlignedAlloc_ResetRepresentatives(
  CStdlibReqAlignedAlloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 37; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqAlignedAlloc_MarkRepresentatives(
  CStdlibReqAlignedAlloc_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 4; ++i ) {
    size_t rep;

    rep = CStdlibReqAlignedAlloc_PreRepBase[ i ] +
          CStdlibReqAlignedAlloc_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqAlignedAlloc_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqAlignedAlloc_CheckRepresentatives(
  const CStdlibReqAlignedAlloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 4; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqAlignedAlloc_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqAlignedAlloc_PreRepBase[ i ] ];

    for (
      state = 0; state < CStdlibReqAlignedAlloc_PreRepStates[ i ]; ++state
    ) {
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
            CStdlibReqAlignedAlloc_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static void CallAction( void *arg )
{
  CStdlibReqAlignedAlloc_Context *ctx;

  ctx = arg;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->before );
  errno = ERRNO_SENTINEL;
  ctx->ptr = aligned_alloc( ctx->alignment, ctx->size );
  ctx->errno_value = errno;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->after );
}

static void CStdlibReqAlignedAlloc_Pre_Alignment_Prepare(
  CStdlibReqAlignedAlloc_Context      *ctx,
  CStdlibReqAlignedAlloc_Pre_Alignment state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Pre_Alignment_Zero: {
      /*
       * While the `alignment` parameter is equal to zero.
       */
      ctx->alignment = 0;
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2: {
      /*
       * While the `alignment` parameter is not equal to zero, while the
       * `alignment` parameter is not a power of two.
       */
      switch (
        CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_GetRepresentative( ctx )
      ) {
        case CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_Three: {
          ctx->alignment = 3;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_PointerPlusOne: {
          ctx->alignment = sizeof( void * ) + 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_HeapPlusOne: {
          ctx->alignment = RBHEAP_ALIGNMENT + 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_TwiceHeapMinusOne: {
          ctx->alignment = 2 * RBHEAP_ALIGNMENT - 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_NotPower2_SizeMax: {
          ctx->alignment = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Alignment_Power2: {
      /*
       * While the `alignment` parameter is a power of two.
       */
      switch (
        CStdlibReqAlignedAlloc_Pre_Alignment_Power2_GetRepresentative( ctx )
      ) {
        case CStdlibReqAlignedAlloc_Pre_Alignment_Power2_One: {
          ctx->alignment = 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Two: {
          ctx->alignment = 2;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Pointer: {
          ctx->alignment = sizeof( void * );
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Heap: {
          ctx->alignment = RBHEAP_ALIGNMENT;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_Power2_TwiceHeap: {
          ctx->alignment = 2 * RBHEAP_ALIGNMENT;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Alignment_Power2_Slab: {
          ctx->alignment = RBHEAP_SLAB_SIZE;
          break;
        }
      }
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Alignment_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Pre_Size_Prepare(
  CStdlibReqAlignedAlloc_Context *ctx,
  CStdlibReqAlignedAlloc_Pre_Size state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Pre_Size_Zero: {
      /*
       * While the `size` parameter is equal to zero.
       */
      ctx->size = 0;
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Size_NonZero: {
      /*
       * While the `size` parameter is not equal to zero.
       */
      switch (
        CStdlibReqAlignedAlloc_Pre_Size_NonZero_GetRepresentative( ctx )
      ) {
        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_One: {
          ctx->size = 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_MinMinusOne: {
          ctx->size = RBHEAP_MIN_SIZE - 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_Min: {
          ctx->size = RBHEAP_MIN_SIZE;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_MinPlusOne: {
          ctx->size = RBHEAP_MIN_SIZE + 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_UnitMinusOne: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT - 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_Unit: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_UnitPlusOne: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT + 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_Slab: {
          ctx->size = RBHEAP_SLAB_SIZE;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_Max: {
          ctx->size = RBHEAP_MAX_SIZE;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_AboveMax: {
          ctx->size = RBHEAP_MAX_SIZE + 1;
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Size_NonZero_SizeMax: {
          ctx->size = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Size_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Pre_Fit_Prepare(
  CStdlibReqAlignedAlloc_Context *ctx,
  CStdlibReqAlignedAlloc_Pre_Fit  state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Pre_Fit_Yes: {
      /*
       * While the C Program Heap has a free block which satisfies the request.
       */
      switch ( CStdlibReqAlignedAlloc_Pre_Fit_Yes_GetRepresentative( ctx ) ) {
        case CStdlibReqAlignedAlloc_Pre_Fit_Yes_Empty: {
          if ( ctx->size > HeapGetLargestAllocatableSize( &_Malloc_Heap ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Fit_Yes_Exact: {
          if ( ctx->size > HeapGetLargestAllocatableSize( &_Malloc_Heap ) ) {
            ctx->Map.skip_rep = true;
          } else {
            HeapLeaveFreeBlock(
              &_Malloc_Heap,
              ctx->size,
              HeapFitAlignment( ctx->alignment )
            );
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Fit_No: {
      /*
       * While the C Program Heap has no free block which satisfies the
       * request.
       */
      switch ( CStdlibReqAlignedAlloc_Pre_Fit_No_GetRepresentative( ctx ) ) {
        case CStdlibReqAlignedAlloc_Pre_Fit_No_Exhausted: {
          HeapExhaust( &_Malloc_Heap );
          break;
        }

        case CStdlibReqAlignedAlloc_Pre_Fit_No_Short: {
          if (
            ctx->size >= RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT &&
            ctx->size <= HeapGetLargestAllocatableSize( &_Malloc_Heap )
          ) {
            HeapLeaveFreeBlock(
              &_Malloc_Heap,
              ctx->size - RBHEAP_ALIGNMENT,
              HeapFitAlignment( ctx->alignment )
            );
          } else {
            HeapExhaust( &_Malloc_Heap );
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Fit_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Pre_Context_Prepare(
  CStdlibReqAlignedAlloc_Context    *ctx,
  CStdlibReqAlignedAlloc_Pre_Context state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Pre_Context_Static: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization did not initialize the C
       * Program Heap.
       */
      ctx->call_context = HEAP_CALL_STATIC;
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Context_SysInit: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization initialized the C Program
       * Heap.
       */
      ctx->call_context = HEAP_CALL_SYSINIT;
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Context_Task: {
      /*
       * While the function is called from within task context.
       */
      ctx->call_context = HEAP_CALL_TASK;
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Context_Isr: {
      /*
       * While the function is called from within interrupt context.
       */
      ctx->call_context = HEAP_CALL_ISR;
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Context_Fatal: {
      /*
       * While the function is called from within fatal context.
       */
      ctx->call_context = HEAP_CALL_FATAL;
      break;
    }

    case CStdlibReqAlignedAlloc_Pre_Context_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Post_Status_Check(
  CStdlibReqAlignedAlloc_Context    *ctx,
  CStdlibReqAlignedAlloc_Post_Status state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Post_Status_Block: {
      /*
       * The return value of aligned_alloc() shall be the begin address of a
       * used block of the C Program Heap.
       */
      T_not_null( ctx->ptr );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Status_Null: {
      /*
       * The return value of aligned_alloc() shall be equal to NULL.
       */
      T_null( ctx->ptr );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Status_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Post_Errno_Check(
  CStdlibReqAlignedAlloc_Context   *ctx,
  CStdlibReqAlignedAlloc_Post_Errno state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Post_Errno_Nop: {
      /*
       * The value of errno shall not be changed by the aligned_alloc() call.
       */
      T_eq_int( ctx->errno_value, ERRNO_SENTINEL );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Errno_EINVAL: {
      /*
       * The value of errno shall be equal to EINVAL.
       */
      T_eq_int( ctx->errno_value, EINVAL );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Errno_ENOMEM: {
      /*
       * The value of errno shall be equal to ENOMEM.
       */
      T_eq_int( ctx->errno_value, ENOMEM );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Errno_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Post_Alignment_Check(
  CStdlibReqAlignedAlloc_Context       *ctx,
  CStdlibReqAlignedAlloc_Post_Alignment state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Post_Alignment_Valid: {
      /*
       * The begin address of the used block shall be an integral multiple of
       * the `alignment` parameter.
       */
      T_eq_uptr( (uintptr_t) ctx->ptr % ctx->alignment, 0 );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Alignment_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Post_Size_Check(
  CStdlibReqAlignedAlloc_Context  *ctx,
  CStdlibReqAlignedAlloc_Post_Size state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStdlibReqAlignedAlloc_Post_Size_Valid: {
      /*
       * The size of the used block shall be greater than or equal to the
       * `size` parameter.
       */
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->ptr, &size ) );
      T_ge_uptr( size, ctx->size );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Size_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Post_Heap_Check(
  CStdlibReqAlignedAlloc_Context  *ctx,
  CStdlibReqAlignedAlloc_Post_Heap state
)
{
  switch ( state ) {
    case CStdlibReqAlignedAlloc_Post_Heap_Allocated: {
      /*
       * The C Program Heap shall have one more used block.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks + 1 );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Heap_Nop: {
      /*
       * The used blocks and the free blocks of the C Program Heap shall not be
       * changed by the aligned_alloc() call.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks );
      T_eq_u32( ctx->after.free_blocks, ctx->before.free_blocks );
      T_eq_uptr( ctx->after.free_size, ctx->before.free_size );
      break;
    }

    case CStdlibReqAlignedAlloc_Post_Heap_NA:
      break;
  }
}

static void CStdlibReqAlignedAlloc_Setup( CStdlibReqAlignedAlloc_Context *ctx )
{
  HeapInstall( &ctx->heap );
}

static void CStdlibReqAlignedAlloc_Setup_Wrap( void *arg )
{
  CStdlibReqAlignedAlloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqAlignedAlloc_Setup( ctx );
}

static void CStdlibReqAlignedAlloc_Teardown(
  CStdlibReqAlignedAlloc_Context *ctx
)
{
  HeapRestore( &ctx->heap );
}

static void CStdlibReqAlignedAlloc_Teardown_Wrap( void *arg )
{
  CStdlibReqAlignedAlloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqAlignedAlloc_Teardown( ctx );
}

static void CStdlibReqAlignedAlloc_Prepare(
  CStdlibReqAlignedAlloc_Context *ctx
)
{
  HeapReset( &ctx->heap );
}

static void CStdlibReqAlignedAlloc_Action(
  CStdlibReqAlignedAlloc_Context *ctx
)
{
  HeapCallInContext( ctx->call_context, CallAction, ctx );
}

/* clang-format off */

static const CStdlibReqAlignedAlloc_Entry
CStdlibReqAlignedAlloc_Entries[] = {
  { 0, 0, 0, 0, 0, CStdlibReqAlignedAlloc_Post_Status_Null,
    CStdlibReqAlignedAlloc_Post_Errno_EINVAL,
    CStdlibReqAlignedAlloc_Post_Alignment_NA,
    CStdlibReqAlignedAlloc_Post_Size_NA, CStdlibReqAlignedAlloc_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, CStdlibReqAlignedAlloc_Post_Status_Null,
    CStdlibReqAlignedAlloc_Post_Errno_Nop,
    CStdlibReqAlignedAlloc_Post_Alignment_NA,
    CStdlibReqAlignedAlloc_Post_Size_NA, CStdlibReqAlignedAlloc_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, CStdlibReqAlignedAlloc_Post_Status_Null,
    CStdlibReqAlignedAlloc_Post_Errno_ENOMEM,
    CStdlibReqAlignedAlloc_Post_Alignment_NA,
    CStdlibReqAlignedAlloc_Post_Size_NA, CStdlibReqAlignedAlloc_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, CStdlibReqAlignedAlloc_Post_Status_Block,
    CStdlibReqAlignedAlloc_Post_Errno_Nop,
    CStdlibReqAlignedAlloc_Post_Alignment_Valid,
    CStdlibReqAlignedAlloc_Post_Size_Valid,
    CStdlibReqAlignedAlloc_Post_Heap_Allocated }
};

static const uint8_t
CStdlibReqAlignedAlloc_Map[] = {
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 3,
  3, 3, 3, 2, 2, 2, 2, 2
};

/* clang-format on */

static size_t CStdlibReqAlignedAlloc_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqAlignedAlloc_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 4 ];
    size_t i;

    for ( i = 0; i < 4; ++i ) {
      pcd[ i ] = CStdlibReqAlignedAlloc_PreRepOffset[ i ]
                                                    [ ctx->Map.pcs[ i ] ] +
                 CStdlibReqAlignedAlloc_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqAlignedAlloc_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqAlignedAlloc_Fixture = {
  .setup = CStdlibReqAlignedAlloc_Setup_Wrap,
  .stop = NULL,
  .teardown = CStdlibReqAlignedAlloc_Teardown_Wrap,
  .scope = CStdlibReqAlignedAlloc_Scope,
  .initial_context = &CStdlibReqAlignedAlloc_Instance
};

static inline CStdlibReqAlignedAlloc_Entry CStdlibReqAlignedAlloc_PopEntry(
  CStdlibReqAlignedAlloc_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqAlignedAlloc_Entries[ CStdlibReqAlignedAlloc_Map[ index ] ];
}

static void CStdlibReqAlignedAlloc_TestVariant(
  CStdlibReqAlignedAlloc_Context *ctx
)
{
  CStdlibReqAlignedAlloc_Pre_Alignment_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqAlignedAlloc_Pre_Size_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStdlibReqAlignedAlloc_Pre_Fit_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  CStdlibReqAlignedAlloc_Pre_Context_Prepare( ctx, ctx->Map.pcs[ 3 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqAlignedAlloc_Action( ctx );
  CStdlibReqAlignedAlloc_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  CStdlibReqAlignedAlloc_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
  CStdlibReqAlignedAlloc_Post_Alignment_Check(
    ctx,
    ctx->Map.entry.Post_Alignment
  );
  CStdlibReqAlignedAlloc_Post_Size_Check( ctx, ctx->Map.entry.Post_Size );
  CStdlibReqAlignedAlloc_Post_Heap_Check( ctx, ctx->Map.entry.Post_Heap );
}

/**
 * @fn void T_case_body_CStdlibReqAlignedAlloc( void )
 */
T_TEST_CASE_FIXTURE( CStdlibReqAlignedAlloc, &CStdlibReqAlignedAlloc_Fixture )
{
  CStdlibReqAlignedAlloc_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqAlignedAlloc_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStdlibReqAlignedAlloc_Pre_Alignment_Zero;
    ctx->Map.pcs[ 0 ] < CStdlibReqAlignedAlloc_Pre_Alignment_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = CStdlibReqAlignedAlloc_Pre_Size_Zero;
      ctx->Map.pcs[ 1 ] < CStdlibReqAlignedAlloc_Pre_Size_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = CStdlibReqAlignedAlloc_Pre_Fit_Yes;
        ctx->Map.pcs[ 2 ] < CStdlibReqAlignedAlloc_Pre_Fit_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        for (
          ctx->Map.pcs[ 3 ] = CStdlibReqAlignedAlloc_Pre_Context_Static;
          ctx->Map.pcs[ 3 ] < CStdlibReqAlignedAlloc_Pre_Context_NA;
          ++ctx->Map.pcs[ 3 ]
        ) {
          ctx->Map.entry = CStdlibReqAlignedAlloc_PopEntry( ctx );

          for (
            ctx->Map.rep = 0;
            ctx->Map.rep <
            CStdlibReqAlignedAlloc_GetRepresentativeCount( ctx );
            ++ctx->Map.rep
          ) {
            ctx->Map.skip_rep = false;
            CStdlibReqAlignedAlloc_Prepare( ctx );
            CStdlibReqAlignedAlloc_TestVariant( ctx );

            CStdlibReqAlignedAlloc_MarkRepresentatives( ctx );
          }
        }
      }
    }
  }

  CStdlibReqAlignedAlloc_CheckRepresentatives( ctx );
}

/** @} */
