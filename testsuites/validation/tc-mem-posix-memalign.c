/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqPosixMemalign
 */

/*
 * Copyright (C) 2021, 2026 embedded brains GmbH & Co. KG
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
 * @defgroup CStdlibReqPosixMemalign spec:/c/stdlib/req/posix-memalign
 *
 * @ingroup TestsuitesValidation0
 *
 * @brief Tests the action requirement of posix_memalign().
 *
 * @{
 */

typedef enum {
  CStdlibReqPosixMemalign_Pre_Memptr_Valid,
  CStdlibReqPosixMemalign_Pre_Memptr_Null,
  CStdlibReqPosixMemalign_Pre_Memptr_NA
} CStdlibReqPosixMemalign_Pre_Memptr;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Alignment_Tiny,
  CStdlibReqPosixMemalign_Pre_Alignment_NotPower2,
  CStdlibReqPosixMemalign_Pre_Alignment_Valid,
  CStdlibReqPosixMemalign_Pre_Alignment_NA
} CStdlibReqPosixMemalign_Pre_Alignment;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Size_Zero,
  CStdlibReqPosixMemalign_Pre_Size_NonZero,
  CStdlibReqPosixMemalign_Pre_Size_NA
} CStdlibReqPosixMemalign_Pre_Size;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Fit_Yes,
  CStdlibReqPosixMemalign_Pre_Fit_No,
  CStdlibReqPosixMemalign_Pre_Fit_NA
} CStdlibReqPosixMemalign_Pre_Fit;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Context_Static,
  CStdlibReqPosixMemalign_Pre_Context_SysInit,
  CStdlibReqPosixMemalign_Pre_Context_Task,
  CStdlibReqPosixMemalign_Pre_Context_Isr,
  CStdlibReqPosixMemalign_Pre_Context_Fatal,
  CStdlibReqPosixMemalign_Pre_Context_NA
} CStdlibReqPosixMemalign_Pre_Context;

typedef enum {
  CStdlibReqPosixMemalign_Post_Status_Zero,
  CStdlibReqPosixMemalign_Post_Status_EINVAL,
  CStdlibReqPosixMemalign_Post_Status_ENOMEM,
  CStdlibReqPosixMemalign_Post_Status_NA
} CStdlibReqPosixMemalign_Post_Status;

typedef enum {
  CStdlibReqPosixMemalign_Post_MemptrVar_AreaBegin,
  CStdlibReqPosixMemalign_Post_MemptrVar_Null,
  CStdlibReqPosixMemalign_Post_MemptrVar_Nop,
  CStdlibReqPosixMemalign_Post_MemptrVar_NA
} CStdlibReqPosixMemalign_Post_MemptrVar;

typedef enum {
  CStdlibReqPosixMemalign_Post_Alignment_Valid,
  CStdlibReqPosixMemalign_Post_Alignment_NA
} CStdlibReqPosixMemalign_Post_Alignment;

typedef enum {
  CStdlibReqPosixMemalign_Post_Size_Valid,
  CStdlibReqPosixMemalign_Post_Size_NA
} CStdlibReqPosixMemalign_Post_Size;

typedef enum {
  CStdlibReqPosixMemalign_Post_Heap_Allocated,
  CStdlibReqPosixMemalign_Post_Heap_Nop,
  CStdlibReqPosixMemalign_Post_Heap_NA
} CStdlibReqPosixMemalign_Post_Heap;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Memptr_NA : 1;
  uint16_t Pre_Alignment_NA : 1;
  uint16_t Pre_Size_NA : 1;
  uint16_t Pre_Fit_NA : 1;
  uint16_t Pre_Context_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_MemptrVar : 2;
  uint16_t Post_Alignment : 1;
  uint16_t Post_Size : 1;
  uint16_t Post_Heap : 2;
} CStdlibReqPosixMemalign_Entry;

/**
 * @brief Test context for spec:/c/stdlib/req/posix-memalign test case.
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
   * @brief This member provides the object referenced by the `memptr`
   *   parameter.
   */
  void *memptr_obj;

  /**
   * @brief This member contains the return value of the posix_memalign() call.
   */
  int status;

  /**
   * @brief This member specifies the `memptr` parameter value.
   */
  void **memptr;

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
    size_t pcs[ 5 ];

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
    bool rep_ran[ 40 ];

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
    CStdlibReqPosixMemalign_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqPosixMemalign_Context;

static CStdlibReqPosixMemalign_Context CStdlibReqPosixMemalign_Instance;

static const char *const CStdlibReqPosixMemalign_PreDesc_Memptr[] =
  { "Valid", "Null", "NA" };

static const char *const CStdlibReqPosixMemalign_PreDesc_Alignment[] = {
  "TinyZero",
  "TinyOne",
  "TinyPointerMinusOne",
  "NotPower2PointerPlusOne",
  "NotPower2ThreePointers",
  "NotPower2HeapPlusPointer",
  "NotPower2SizeMax",
  "ValidPointer",
  "ValidTwicePointer",
  "ValidHeap",
  "ValidTwiceHeap",
  "ValidSlab",
  "NA"
};

static const char *const CStdlibReqPosixMemalign_PreDesc_Size[] = {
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

static const char *const CStdlibReqPosixMemalign_PreDesc_Fit[] =
  { "YesEmpty", "YesExact", "NoExhausted", "NoShort", "NA" };

static const char *const CStdlibReqPosixMemalign_PreDesc_Context[] =
  { "Static", "SysInit", "Task", "Isr", "Fatal", "NA" };

static const char *const *const CStdlibReqPosixMemalign_PreDesc[] = {
  CStdlibReqPosixMemalign_PreDesc_Memptr,
  CStdlibReqPosixMemalign_PreDesc_Alignment,
  CStdlibReqPosixMemalign_PreDesc_Size,
  CStdlibReqPosixMemalign_PreDesc_Fit,
  CStdlibReqPosixMemalign_PreDesc_Context,
  NULL
};

typedef enum {
  CStdlibReqPosixMemalign_Pre_Alignment_Tiny_Zero,
  CStdlibReqPosixMemalign_Pre_Alignment_Tiny_One,
  CStdlibReqPosixMemalign_Pre_Alignment_Tiny_PointerMinusOne
} CStdlibReqPosixMemalign_Pre_Alignment_Tiny_Rep;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_PointerPlusOne,
  CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_ThreePointers,
  CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_HeapPlusPointer,
  CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_SizeMax
} CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_Rep;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Alignment_Valid_Pointer,
  CStdlibReqPosixMemalign_Pre_Alignment_Valid_TwicePointer,
  CStdlibReqPosixMemalign_Pre_Alignment_Valid_Heap,
  CStdlibReqPosixMemalign_Pre_Alignment_Valid_TwiceHeap,
  CStdlibReqPosixMemalign_Pre_Alignment_Valid_Slab
} CStdlibReqPosixMemalign_Pre_Alignment_Valid_Rep;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Size_NonZero_One,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_MinMinusOne,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_Min,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_MinPlusOne,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_UnitMinusOne,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_Unit,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_UnitPlusOne,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_Slab,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_Max,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_AboveMax,
  CStdlibReqPosixMemalign_Pre_Size_NonZero_SizeMax
} CStdlibReqPosixMemalign_Pre_Size_NonZero_Rep;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Fit_Yes_Empty,
  CStdlibReqPosixMemalign_Pre_Fit_Yes_Exact
} CStdlibReqPosixMemalign_Pre_Fit_Yes_Rep;

typedef enum {
  CStdlibReqPosixMemalign_Pre_Fit_No_Exhausted,
  CStdlibReqPosixMemalign_Pre_Fit_No_Short
} CStdlibReqPosixMemalign_Pre_Fit_No_Rep;

static const uint8_t CStdlibReqPosixMemalign_PreRepOffset_Memptr[] =
  { 0, 1, 2, 3 };

static const uint8_t CStdlibReqPosixMemalign_PreRepOffset_Alignment[] =
  { 0, 3, 7, 12, 13 };

static const uint8_t CStdlibReqPosixMemalign_PreRepOffset_Size[] =
  { 0, 1, 12, 13 };

static const uint8_t CStdlibReqPosixMemalign_PreRepOffset_Fit[] =
  { 0, 2, 4, 5 };

static const uint8_t CStdlibReqPosixMemalign_PreRepOffset_Context[] =
  { 0, 1, 2, 3, 4, 5, 6 };

static const uint8_t *const CStdlibReqPosixMemalign_PreRepOffset[] = {
  CStdlibReqPosixMemalign_PreRepOffset_Memptr,
  CStdlibReqPosixMemalign_PreRepOffset_Alignment,
  CStdlibReqPosixMemalign_PreRepOffset_Size,
  CStdlibReqPosixMemalign_PreRepOffset_Fit,
  CStdlibReqPosixMemalign_PreRepOffset_Context
};

static size_t CStdlibReqPosixMemalign_GetRepresentativeCountOf(
  const CStdlibReqPosixMemalign_Context *ctx,
  size_t                                 index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqPosixMemalign_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqPosixMemalign_GetRepresentative(
  const CStdlibReqPosixMemalign_Context *ctx,
  size_t                                 index
)
{
  size_t count;

  count = CStdlibReqPosixMemalign_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CStdlibReqPosixMemalign_GetRepresentativeCount(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 5; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqPosixMemalign_GetRepresentativeCountOf(
      ctx,
      i
    );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CStdlibReqPosixMemalign_Pre_Alignment_Tiny_Rep
CStdlibReqPosixMemalign_Pre_Alignment_Tiny_GetRepresentative(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  return (
    CStdlibReqPosixMemalign_Pre_Alignment_Tiny_Rep
  ) CStdlibReqPosixMemalign_GetRepresentative( ctx, 1 );
}

static CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_Rep
CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_GetRepresentative(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  return (
    CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_Rep
  ) CStdlibReqPosixMemalign_GetRepresentative( ctx, 1 );
}

static CStdlibReqPosixMemalign_Pre_Alignment_Valid_Rep
CStdlibReqPosixMemalign_Pre_Alignment_Valid_GetRepresentative(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  return (
    CStdlibReqPosixMemalign_Pre_Alignment_Valid_Rep
  ) CStdlibReqPosixMemalign_GetRepresentative( ctx, 1 );
}

static CStdlibReqPosixMemalign_Pre_Size_NonZero_Rep
CStdlibReqPosixMemalign_Pre_Size_NonZero_GetRepresentative(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  return (
    CStdlibReqPosixMemalign_Pre_Size_NonZero_Rep
  ) CStdlibReqPosixMemalign_GetRepresentative( ctx, 2 );
}

static CStdlibReqPosixMemalign_Pre_Fit_Yes_Rep
CStdlibReqPosixMemalign_Pre_Fit_Yes_GetRepresentative(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  return (
    CStdlibReqPosixMemalign_Pre_Fit_Yes_Rep
  ) CStdlibReqPosixMemalign_GetRepresentative( ctx, 3 );
}

static CStdlibReqPosixMemalign_Pre_Fit_No_Rep
CStdlibReqPosixMemalign_Pre_Fit_No_GetRepresentative(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  return (
    CStdlibReqPosixMemalign_Pre_Fit_No_Rep
  ) CStdlibReqPosixMemalign_GetRepresentative( ctx, 3 );
}

static const uint8_t CStdlibReqPosixMemalign_PreRepBase[] =
  { 0, 3, 16, 29, 34 };

static const uint8_t CStdlibReqPosixMemalign_PreRepStates[] =
  { 2, 3, 2, 2, 5 };

static void CStdlibReqPosixMemalign_ResetRepresentatives(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 40; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqPosixMemalign_MarkRepresentatives(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 5; ++i ) {
    size_t rep;

    rep = CStdlibReqPosixMemalign_PreRepBase[ i ] +
          CStdlibReqPosixMemalign_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqPosixMemalign_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqPosixMemalign_CheckRepresentatives(
  const CStdlibReqPosixMemalign_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 5; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqPosixMemalign_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqPosixMemalign_PreRepBase[ i ] ];

    for (
      state = 0; state < CStdlibReqPosixMemalign_PreRepStates[ i ]; ++state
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
            CStdlibReqPosixMemalign_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static void CallAction( void *arg )
{
  CStdlibReqPosixMemalign_Context *ctx;

  ctx = arg;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->before );
  ctx->status = posix_memalign( ctx->memptr, ctx->alignment, ctx->size );
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->after );
}

static void CStdlibReqPosixMemalign_Pre_Memptr_Prepare(
  CStdlibReqPosixMemalign_Context   *ctx,
  CStdlibReqPosixMemalign_Pre_Memptr state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Pre_Memptr_Valid: {
      /*
       * While the `memptr` parameter references an object of type `void *`.
       */
      ctx->memptr = &ctx->memptr_obj;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Memptr_Null: {
      /*
       * While the `memptr` parameter is equal to NULL.
       */
      ctx->memptr = NULL;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Memptr_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Pre_Alignment_Prepare(
  CStdlibReqPosixMemalign_Context      *ctx,
  CStdlibReqPosixMemalign_Pre_Alignment state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Pre_Alignment_Tiny: {
      /*
       * While the `alignment` parameter is less than `sizeof( void * )`.
       */
      switch (
        CStdlibReqPosixMemalign_Pre_Alignment_Tiny_GetRepresentative( ctx )
      ) {
        case CStdlibReqPosixMemalign_Pre_Alignment_Tiny_Zero: {
          ctx->alignment = 0;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_Tiny_One: {
          ctx->alignment = 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_Tiny_PointerMinusOne: {
          ctx->alignment = sizeof( void * ) - 1;
          break;
        }
      }
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Alignment_NotPower2: {
      /*
       * While the `alignment` parameter is greater than or equal to `sizeof(
       * void * )`, while the `alignment` parameter is not a power of two.
       */
      switch (
        CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_GetRepresentative(
          ctx
        )
      ) {
        case CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_PointerPlusOne: {
          ctx->alignment = sizeof( void * ) + 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_ThreePointers: {
          ctx->alignment = 3 * sizeof( void * );
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_HeapPlusPointer: {
          ctx->alignment = RBHEAP_ALIGNMENT + sizeof( void * );
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_NotPower2_SizeMax: {
          ctx->alignment = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Alignment_Valid: {
      /*
       * While the `alignment` parameter is greater than or equal to `sizeof(
       * void * )`, while the `alignment` parameter is a power of two.
       */
      switch (
        CStdlibReqPosixMemalign_Pre_Alignment_Valid_GetRepresentative( ctx )
      ) {
        case CStdlibReqPosixMemalign_Pre_Alignment_Valid_Pointer: {
          ctx->alignment = sizeof( void * );
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_Valid_TwicePointer: {
          ctx->alignment = 2 * sizeof( void * );
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_Valid_Heap: {
          ctx->alignment = RBHEAP_ALIGNMENT;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_Valid_TwiceHeap: {
          ctx->alignment = 2 * RBHEAP_ALIGNMENT;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Alignment_Valid_Slab: {
          ctx->alignment = RBHEAP_SLAB_SIZE;
          break;
        }
      }
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Alignment_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Pre_Size_Prepare(
  CStdlibReqPosixMemalign_Context *ctx,
  CStdlibReqPosixMemalign_Pre_Size state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Pre_Size_Zero: {
      /*
       * While the `size` parameter is equal to zero.
       */
      ctx->size = 0;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Size_NonZero: {
      /*
       * While the `size` parameter is not equal to zero.
       */
      switch (
        CStdlibReqPosixMemalign_Pre_Size_NonZero_GetRepresentative( ctx )
      ) {
        case CStdlibReqPosixMemalign_Pre_Size_NonZero_One: {
          ctx->size = 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_MinMinusOne: {
          ctx->size = RBHEAP_MIN_SIZE - 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_Min: {
          ctx->size = RBHEAP_MIN_SIZE;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_MinPlusOne: {
          ctx->size = RBHEAP_MIN_SIZE + 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_UnitMinusOne: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT - 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_Unit: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_UnitPlusOne: {
          ctx->size = RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT + 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_Slab: {
          ctx->size = RBHEAP_SLAB_SIZE;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_Max: {
          ctx->size = RBHEAP_MAX_SIZE;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_AboveMax: {
          ctx->size = RBHEAP_MAX_SIZE + 1;
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Size_NonZero_SizeMax: {
          ctx->size = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Size_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Pre_Fit_Prepare(
  CStdlibReqPosixMemalign_Context *ctx,
  CStdlibReqPosixMemalign_Pre_Fit  state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Pre_Fit_Yes: {
      /*
       * While the C Program Heap has a free block which satisfies the request.
       */
      switch ( CStdlibReqPosixMemalign_Pre_Fit_Yes_GetRepresentative( ctx ) ) {
        case CStdlibReqPosixMemalign_Pre_Fit_Yes_Empty: {
          if ( ctx->size > HeapGetLargestAllocatableSize( &_Malloc_Heap ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Fit_Yes_Exact: {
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

    case CStdlibReqPosixMemalign_Pre_Fit_No: {
      /*
       * While the C Program Heap has no free block which satisfies the
       * request.
       */
      switch ( CStdlibReqPosixMemalign_Pre_Fit_No_GetRepresentative( ctx ) ) {
        case CStdlibReqPosixMemalign_Pre_Fit_No_Exhausted: {
          HeapExhaust( &_Malloc_Heap );
          break;
        }

        case CStdlibReqPosixMemalign_Pre_Fit_No_Short: {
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

    case CStdlibReqPosixMemalign_Pre_Fit_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Pre_Context_Prepare(
  CStdlibReqPosixMemalign_Context    *ctx,
  CStdlibReqPosixMemalign_Pre_Context state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Pre_Context_Static: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization did not initialize the C
       * Program Heap.
       */
      ctx->call_context = HEAP_CALL_STATIC;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Context_SysInit: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization initialized the C Program
       * Heap.
       */
      ctx->call_context = HEAP_CALL_SYSINIT;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Context_Task: {
      /*
       * While the function is called from within task context.
       */
      ctx->call_context = HEAP_CALL_TASK;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Context_Isr: {
      /*
       * While the function is called from within interrupt context.
       */
      ctx->call_context = HEAP_CALL_ISR;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Context_Fatal: {
      /*
       * While the function is called from within fatal context.
       */
      ctx->call_context = HEAP_CALL_FATAL;
      break;
    }

    case CStdlibReqPosixMemalign_Pre_Context_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Post_Status_Check(
  CStdlibReqPosixMemalign_Context    *ctx,
  CStdlibReqPosixMemalign_Post_Status state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Post_Status_Zero: {
      /*
       * The return value of posix_memalign() shall be equal to zero.
       */
      T_eq_int( ctx->status, 0 );
      break;
    }

    case CStdlibReqPosixMemalign_Post_Status_EINVAL: {
      /*
       * The return value of posix_memalign() shall be equal to EINVAL.
       */
      T_eq_int( ctx->status, EINVAL );
      break;
    }

    case CStdlibReqPosixMemalign_Post_Status_ENOMEM: {
      /*
       * The return value of posix_memalign() shall be equal to ENOMEM.
       */
      T_eq_int( ctx->status, ENOMEM );
      break;
    }

    case CStdlibReqPosixMemalign_Post_Status_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Post_MemptrVar_Check(
  CStdlibReqPosixMemalign_Context       *ctx,
  CStdlibReqPosixMemalign_Post_MemptrVar state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStdlibReqPosixMemalign_Post_MemptrVar_AreaBegin: {
      /*
       * The value of the object referenced by the `memptr` parameter shall be
       * the begin address of a used block of the C Program Heap.
       */
      T_not_null( ctx->memptr_obj );
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->memptr_obj, &size ) );
      break;
    }

    case CStdlibReqPosixMemalign_Post_MemptrVar_Null: {
      /*
       * The value of the object referenced by the `memptr` parameter shall be
       * NULL.
       */
      T_null( ctx->memptr_obj );
      break;
    }

    case CStdlibReqPosixMemalign_Post_MemptrVar_Nop: {
      /*
       * Objects referenced by the `memptr` parameter in past calls to
       * posix_memalign() shall not be accessed by the posix_memalign() call.
       */
      T_eq_uptr( (uintptr_t) ctx->memptr_obj, 1 );
      break;
    }

    case CStdlibReqPosixMemalign_Post_MemptrVar_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Post_Alignment_Check(
  CStdlibReqPosixMemalign_Context       *ctx,
  CStdlibReqPosixMemalign_Post_Alignment state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Post_Alignment_Valid: {
      /*
       * The begin address of the used block shall be an integral multiple of
       * the `alignment` parameter.
       */
      T_eq_uptr( (uintptr_t) ctx->memptr_obj % ctx->alignment, 0 );
      break;
    }

    case CStdlibReqPosixMemalign_Post_Alignment_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Post_Size_Check(
  CStdlibReqPosixMemalign_Context  *ctx,
  CStdlibReqPosixMemalign_Post_Size state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStdlibReqPosixMemalign_Post_Size_Valid: {
      /*
       * The size of the used block shall be greater than or equal to the
       * `size` parameter.
       */
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->memptr_obj, &size ) );
      T_ge_uptr( size, ctx->size );
      break;
    }

    case CStdlibReqPosixMemalign_Post_Size_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Post_Heap_Check(
  CStdlibReqPosixMemalign_Context  *ctx,
  CStdlibReqPosixMemalign_Post_Heap state
)
{
  switch ( state ) {
    case CStdlibReqPosixMemalign_Post_Heap_Allocated: {
      /*
       * The C Program Heap shall have one more used block.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks + 1 );
      break;
    }

    case CStdlibReqPosixMemalign_Post_Heap_Nop: {
      /*
       * The used blocks and the free blocks of the C Program Heap shall not be
       * changed by the posix_memalign() call.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks );
      T_eq_u32( ctx->after.free_blocks, ctx->before.free_blocks );
      T_eq_uptr( ctx->after.free_size, ctx->before.free_size );
      break;
    }

    case CStdlibReqPosixMemalign_Post_Heap_NA:
      break;
  }
}

static void CStdlibReqPosixMemalign_Setup(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  HeapInstall( &ctx->heap );
}

static void CStdlibReqPosixMemalign_Setup_Wrap( void *arg )
{
  CStdlibReqPosixMemalign_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqPosixMemalign_Setup( ctx );
}

static void CStdlibReqPosixMemalign_Teardown(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  HeapRestore( &ctx->heap );
}

static void CStdlibReqPosixMemalign_Teardown_Wrap( void *arg )
{
  CStdlibReqPosixMemalign_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqPosixMemalign_Teardown( ctx );
}

static void CStdlibReqPosixMemalign_Prepare(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  ctx->memptr_obj = (void *) (uintptr_t) 1;
  HeapReset( &ctx->heap );
}

static void CStdlibReqPosixMemalign_Action(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  HeapCallInContext( ctx->call_context, CallAction, ctx );
}

/* clang-format off */

static const CStdlibReqPosixMemalign_Entry
CStdlibReqPosixMemalign_Entries[] = {
  { 0, 0, 0, 0, 0, 0, CStdlibReqPosixMemalign_Post_Status_EINVAL,
    CStdlibReqPosixMemalign_Post_MemptrVar_Nop,
    CStdlibReqPosixMemalign_Post_Alignment_NA,
    CStdlibReqPosixMemalign_Post_Size_NA, CStdlibReqPosixMemalign_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, 0, CStdlibReqPosixMemalign_Post_Status_EINVAL,
    CStdlibReqPosixMemalign_Post_MemptrVar_Null,
    CStdlibReqPosixMemalign_Post_Alignment_NA,
    CStdlibReqPosixMemalign_Post_Size_NA, CStdlibReqPosixMemalign_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, 0, CStdlibReqPosixMemalign_Post_Status_Zero,
    CStdlibReqPosixMemalign_Post_MemptrVar_Null,
    CStdlibReqPosixMemalign_Post_Alignment_NA,
    CStdlibReqPosixMemalign_Post_Size_NA, CStdlibReqPosixMemalign_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, 0, CStdlibReqPosixMemalign_Post_Status_ENOMEM,
    CStdlibReqPosixMemalign_Post_MemptrVar_Null,
    CStdlibReqPosixMemalign_Post_Alignment_NA,
    CStdlibReqPosixMemalign_Post_Size_NA, CStdlibReqPosixMemalign_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, 0, CStdlibReqPosixMemalign_Post_Status_Zero,
    CStdlibReqPosixMemalign_Post_MemptrVar_AreaBegin,
    CStdlibReqPosixMemalign_Post_Alignment_Valid,
    CStdlibReqPosixMemalign_Post_Size_Valid,
    CStdlibReqPosixMemalign_Post_Heap_Allocated }
};

static const uint8_t
CStdlibReqPosixMemalign_Map[] = {
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 4,
  4, 4, 4, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t CStdlibReqPosixMemalign_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqPosixMemalign_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 5 ];
    size_t i;

    for ( i = 0; i < 5; ++i ) {
      pcd[ i ] = CStdlibReqPosixMemalign_PreRepOffset[ i ]
                                                     [ ctx->Map.pcs[ i ] ] +
                 CStdlibReqPosixMemalign_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqPosixMemalign_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqPosixMemalign_Fixture = {
  .setup = CStdlibReqPosixMemalign_Setup_Wrap,
  .stop = NULL,
  .teardown = CStdlibReqPosixMemalign_Teardown_Wrap,
  .scope = CStdlibReqPosixMemalign_Scope,
  .initial_context = &CStdlibReqPosixMemalign_Instance
};

static inline CStdlibReqPosixMemalign_Entry CStdlibReqPosixMemalign_PopEntry(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqPosixMemalign_Entries
    [ CStdlibReqPosixMemalign_Map[ index ] ];
}

static void CStdlibReqPosixMemalign_TestVariant(
  CStdlibReqPosixMemalign_Context *ctx
)
{
  CStdlibReqPosixMemalign_Pre_Memptr_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqPosixMemalign_Pre_Alignment_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStdlibReqPosixMemalign_Pre_Size_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  CStdlibReqPosixMemalign_Pre_Fit_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  CStdlibReqPosixMemalign_Pre_Context_Prepare( ctx, ctx->Map.pcs[ 4 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqPosixMemalign_Action( ctx );
  CStdlibReqPosixMemalign_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  CStdlibReqPosixMemalign_Post_MemptrVar_Check(
    ctx,
    ctx->Map.entry.Post_MemptrVar
  );
  CStdlibReqPosixMemalign_Post_Alignment_Check(
    ctx,
    ctx->Map.entry.Post_Alignment
  );
  CStdlibReqPosixMemalign_Post_Size_Check( ctx, ctx->Map.entry.Post_Size );
  CStdlibReqPosixMemalign_Post_Heap_Check( ctx, ctx->Map.entry.Post_Heap );
}

/**
 * @fn void T_case_body_CStdlibReqPosixMemalign( void )
 */
T_TEST_CASE_FIXTURE(
  CStdlibReqPosixMemalign,
  &CStdlibReqPosixMemalign_Fixture
)
{
  CStdlibReqPosixMemalign_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqPosixMemalign_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStdlibReqPosixMemalign_Pre_Memptr_Valid;
    ctx->Map.pcs[ 0 ] < CStdlibReqPosixMemalign_Pre_Memptr_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = CStdlibReqPosixMemalign_Pre_Alignment_Tiny;
      ctx->Map.pcs[ 1 ] < CStdlibReqPosixMemalign_Pre_Alignment_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = CStdlibReqPosixMemalign_Pre_Size_Zero;
        ctx->Map.pcs[ 2 ] < CStdlibReqPosixMemalign_Pre_Size_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        for (
          ctx->Map.pcs[ 3 ] = CStdlibReqPosixMemalign_Pre_Fit_Yes;
          ctx->Map.pcs[ 3 ] < CStdlibReqPosixMemalign_Pre_Fit_NA;
          ++ctx->Map.pcs[ 3 ]
        ) {
          for (
            ctx->Map.pcs[ 4 ] = CStdlibReqPosixMemalign_Pre_Context_Static;
            ctx->Map.pcs[ 4 ] < CStdlibReqPosixMemalign_Pre_Context_NA;
            ++ctx->Map.pcs[ 4 ]
          ) {
            ctx->Map.entry = CStdlibReqPosixMemalign_PopEntry( ctx );

            for (
              ctx->Map.rep = 0;
              ctx->Map.rep <
              CStdlibReqPosixMemalign_GetRepresentativeCount( ctx );
              ++ctx->Map.rep
            ) {
              ctx->Map.skip_rep = false;
              CStdlibReqPosixMemalign_Prepare( ctx );
              CStdlibReqPosixMemalign_TestVariant( ctx );

              CStdlibReqPosixMemalign_MarkRepresentatives( ctx );
            }
          }
        }
      }
    }
  }

  CStdlibReqPosixMemalign_CheckRepresentatives( ctx );
}

/** @} */
