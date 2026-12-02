/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqCalloc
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
#include <string.h>

#include "tx-heap.h"

#include <rtems/test.h>

/**
 * @defgroup CStdlibReqCalloc spec:/c/stdlib/req/calloc
 *
 * @ingroup TestsuitesValidation0
 *
 * @brief Tests the action requirement of calloc().
 *
 * @{
 */

typedef enum {
  CStdlibReqCalloc_Pre_Nmemb_Zero,
  CStdlibReqCalloc_Pre_Nmemb_NonZero,
  CStdlibReqCalloc_Pre_Nmemb_NA
} CStdlibReqCalloc_Pre_Nmemb;

typedef enum {
  CStdlibReqCalloc_Pre_Size_Zero,
  CStdlibReqCalloc_Pre_Size_NonZero,
  CStdlibReqCalloc_Pre_Size_NA
} CStdlibReqCalloc_Pre_Size;

typedef enum {
  CStdlibReqCalloc_Pre_Product_Valid,
  CStdlibReqCalloc_Pre_Product_Overflow,
  CStdlibReqCalloc_Pre_Product_NA
} CStdlibReqCalloc_Pre_Product;

typedef enum {
  CStdlibReqCalloc_Pre_Fit_Yes,
  CStdlibReqCalloc_Pre_Fit_No,
  CStdlibReqCalloc_Pre_Fit_NA
} CStdlibReqCalloc_Pre_Fit;

typedef enum {
  CStdlibReqCalloc_Pre_Context_Static,
  CStdlibReqCalloc_Pre_Context_SysInit,
  CStdlibReqCalloc_Pre_Context_Task,
  CStdlibReqCalloc_Pre_Context_Isr,
  CStdlibReqCalloc_Pre_Context_Fatal,
  CStdlibReqCalloc_Pre_Context_NA
} CStdlibReqCalloc_Pre_Context;

typedef enum {
  CStdlibReqCalloc_Post_Status_Block,
  CStdlibReqCalloc_Post_Status_Null,
  CStdlibReqCalloc_Post_Status_NA
} CStdlibReqCalloc_Post_Status;

typedef enum {
  CStdlibReqCalloc_Post_Errno_Nop,
  CStdlibReqCalloc_Post_Errno_ENOMEM,
  CStdlibReqCalloc_Post_Errno_NA
} CStdlibReqCalloc_Post_Errno;

typedef enum {
  CStdlibReqCalloc_Post_Alignment_Heap,
  CStdlibReqCalloc_Post_Alignment_NA
} CStdlibReqCalloc_Post_Alignment;

typedef enum {
  CStdlibReqCalloc_Post_Content_Zero,
  CStdlibReqCalloc_Post_Content_NA
} CStdlibReqCalloc_Post_Content;

typedef enum {
  CStdlibReqCalloc_Post_Heap_Allocated,
  CStdlibReqCalloc_Post_Heap_Nop,
  CStdlibReqCalloc_Post_Heap_NA
} CStdlibReqCalloc_Post_Heap;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Nmemb_NA : 1;
  uint16_t Pre_Size_NA : 1;
  uint16_t Pre_Product_NA : 1;
  uint16_t Pre_Fit_NA : 1;
  uint16_t Pre_Context_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_Errno : 2;
  uint16_t Post_Alignment : 1;
  uint16_t Post_Content : 1;
  uint16_t Post_Heap : 2;
} CStdlibReqCalloc_Entry;

#define ERRNO_SENTINEL -1

/**
 * @brief Test context for spec:/c/stdlib/req/calloc test case.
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
   * @brief This member contains the return value of the calloc() call.
   */
  void *ptr;

  /**
   * @brief This member contains the value of errno after the calloc() call.
   */
  int errno_value;

  /**
   * @brief This member specifies the `nmemb` parameter value.
   */
  size_t nmemb;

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
    bool rep_ran[ 30 ];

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
    CStdlibReqCalloc_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqCalloc_Context;

static CStdlibReqCalloc_Context CStdlibReqCalloc_Instance;

static const char *const CStdlibReqCalloc_PreDesc_Nmemb[] = {
  "Zero",
  "NonZeroTwo",
  "NonZeroOne",
  "NonZeroLarge",
  "NonZeroSizeMax",
  "NA"
};

static const char *const CStdlibReqCalloc_PreDesc_Size[] = {
  "Zero",
  "NonZeroOne",
  "NonZeroMinMinusOne",
  "NonZeroMin",
  "NonZeroMinPlusOne",
  "NonZeroSlab",
  "NonZeroSizeMax",
  "NA"
};

static const char *const CStdlibReqCalloc_PreDesc_Product[] =
  { "ValidGiven", "ValidLimit", "OverflowJustAbove", "OverflowMax", "NA" };

static const char *const CStdlibReqCalloc_PreDesc_Fit[] =
  { "YesEmpty", "YesExact", "NoExhausted", "NoShort", "NA" };

static const char *const CStdlibReqCalloc_PreDesc_Context[] =
  { "Static", "SysInit", "Task", "Isr", "Fatal", "NA" };

static const char *const *const CStdlibReqCalloc_PreDesc[] = {
  CStdlibReqCalloc_PreDesc_Nmemb,
  CStdlibReqCalloc_PreDesc_Size,
  CStdlibReqCalloc_PreDesc_Product,
  CStdlibReqCalloc_PreDesc_Fit,
  CStdlibReqCalloc_PreDesc_Context,
  NULL
};

typedef enum {
  CStdlibReqCalloc_Pre_Nmemb_NonZero_Two,
  CStdlibReqCalloc_Pre_Nmemb_NonZero_One,
  CStdlibReqCalloc_Pre_Nmemb_NonZero_Large,
  CStdlibReqCalloc_Pre_Nmemb_NonZero_SizeMax
} CStdlibReqCalloc_Pre_Nmemb_NonZero_Rep;

typedef enum {
  CStdlibReqCalloc_Pre_Size_NonZero_One,
  CStdlibReqCalloc_Pre_Size_NonZero_MinMinusOne,
  CStdlibReqCalloc_Pre_Size_NonZero_Min,
  CStdlibReqCalloc_Pre_Size_NonZero_MinPlusOne,
  CStdlibReqCalloc_Pre_Size_NonZero_Slab,
  CStdlibReqCalloc_Pre_Size_NonZero_SizeMax
} CStdlibReqCalloc_Pre_Size_NonZero_Rep;

typedef enum {
  CStdlibReqCalloc_Pre_Product_Valid_Given,
  CStdlibReqCalloc_Pre_Product_Valid_Limit
} CStdlibReqCalloc_Pre_Product_Valid_Rep;

typedef enum {
  CStdlibReqCalloc_Pre_Product_Overflow_JustAbove,
  CStdlibReqCalloc_Pre_Product_Overflow_Max
} CStdlibReqCalloc_Pre_Product_Overflow_Rep;

typedef enum {
  CStdlibReqCalloc_Pre_Fit_Yes_Empty,
  CStdlibReqCalloc_Pre_Fit_Yes_Exact
} CStdlibReqCalloc_Pre_Fit_Yes_Rep;

typedef enum {
  CStdlibReqCalloc_Pre_Fit_No_Exhausted,
  CStdlibReqCalloc_Pre_Fit_No_Short
} CStdlibReqCalloc_Pre_Fit_No_Rep;

static const uint8_t CStdlibReqCalloc_PreRepOffset_Nmemb[] = { 0, 1, 5, 6 };

static const uint8_t CStdlibReqCalloc_PreRepOffset_Size[] = { 0, 1, 7, 8 };

static const uint8_t CStdlibReqCalloc_PreRepOffset_Product[] = { 0, 2, 4, 5 };

static const uint8_t CStdlibReqCalloc_PreRepOffset_Fit[] = { 0, 2, 4, 5 };

static const uint8_t CStdlibReqCalloc_PreRepOffset_Context[] =
  { 0, 1, 2, 3, 4, 5, 6 };

static const uint8_t *const CStdlibReqCalloc_PreRepOffset[] = {
  CStdlibReqCalloc_PreRepOffset_Nmemb,
  CStdlibReqCalloc_PreRepOffset_Size,
  CStdlibReqCalloc_PreRepOffset_Product,
  CStdlibReqCalloc_PreRepOffset_Fit,
  CStdlibReqCalloc_PreRepOffset_Context
};

static size_t CStdlibReqCalloc_GetRepresentativeCountOf(
  const CStdlibReqCalloc_Context *ctx,
  size_t                          index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqCalloc_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqCalloc_GetRepresentative(
  const CStdlibReqCalloc_Context *ctx,
  size_t                          index
)
{
  size_t count;

  count = CStdlibReqCalloc_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CStdlibReqCalloc_GetRepresentativeCount(
  const CStdlibReqCalloc_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 5; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqCalloc_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CStdlibReqCalloc_Pre_Nmemb_NonZero_Rep
CStdlibReqCalloc_Pre_Nmemb_NonZero_GetRepresentative(
  const CStdlibReqCalloc_Context *ctx
)
{
  return (
    CStdlibReqCalloc_Pre_Nmemb_NonZero_Rep
  ) CStdlibReqCalloc_GetRepresentative( ctx, 0 );
}

static CStdlibReqCalloc_Pre_Size_NonZero_Rep
CStdlibReqCalloc_Pre_Size_NonZero_GetRepresentative(
  const CStdlibReqCalloc_Context *ctx
)
{
  return (
    CStdlibReqCalloc_Pre_Size_NonZero_Rep
  ) CStdlibReqCalloc_GetRepresentative( ctx, 1 );
}

static CStdlibReqCalloc_Pre_Product_Valid_Rep
CStdlibReqCalloc_Pre_Product_Valid_GetRepresentative(
  const CStdlibReqCalloc_Context *ctx
)
{
  return (
    CStdlibReqCalloc_Pre_Product_Valid_Rep
  ) CStdlibReqCalloc_GetRepresentative( ctx, 2 );
}

static CStdlibReqCalloc_Pre_Product_Overflow_Rep
CStdlibReqCalloc_Pre_Product_Overflow_GetRepresentative(
  const CStdlibReqCalloc_Context *ctx
)
{
  return (
    CStdlibReqCalloc_Pre_Product_Overflow_Rep
  ) CStdlibReqCalloc_GetRepresentative( ctx, 2 );
}

static CStdlibReqCalloc_Pre_Fit_Yes_Rep
CStdlibReqCalloc_Pre_Fit_Yes_GetRepresentative(
  const CStdlibReqCalloc_Context *ctx
)
{
  return (
    CStdlibReqCalloc_Pre_Fit_Yes_Rep
  ) CStdlibReqCalloc_GetRepresentative( ctx, 3 );
}

static CStdlibReqCalloc_Pre_Fit_No_Rep
CStdlibReqCalloc_Pre_Fit_No_GetRepresentative(
  const CStdlibReqCalloc_Context *ctx
)
{
  return (
    CStdlibReqCalloc_Pre_Fit_No_Rep
  ) CStdlibReqCalloc_GetRepresentative( ctx, 3 );
}

static const uint8_t CStdlibReqCalloc_PreRepBase[] = { 0, 6, 14, 19, 24 };

static const uint8_t CStdlibReqCalloc_PreRepStates[] = { 2, 2, 2, 2, 5 };

static void CStdlibReqCalloc_ResetRepresentatives(
  CStdlibReqCalloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 30; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqCalloc_MarkRepresentatives(
  CStdlibReqCalloc_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 5; ++i ) {
    size_t rep;

    rep = CStdlibReqCalloc_PreRepBase[ i ] +
          CStdlibReqCalloc_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqCalloc_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqCalloc_CheckRepresentatives(
  const CStdlibReqCalloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 5; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqCalloc_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqCalloc_PreRepBase[ i ] ];

    for ( state = 0; state < CStdlibReqCalloc_PreRepStates[ i ]; ++state ) {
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
            CStdlibReqCalloc_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static bool IsZero( const void *ptr, size_t size )
{
  const unsigned char *bytes;
  size_t               i;

  bytes = ptr;

  for ( i = 0; i < size; ++i ) {
    if ( bytes[ i ] != 0 ) {
      return false;
    }
  }

  return true;
}

static void CallAction( void *arg )
{
  CStdlibReqCalloc_Context *ctx;

  ctx = arg;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->before );
  errno = ERRNO_SENTINEL;
  ctx->ptr = calloc( ctx->nmemb, ctx->size );
  ctx->errno_value = errno;
  HeapTakeSnapshot( &_Malloc_Heap, &ctx->after );
}

static void CStdlibReqCalloc_Pre_Nmemb_Prepare(
  CStdlibReqCalloc_Context  *ctx,
  CStdlibReqCalloc_Pre_Nmemb state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Pre_Nmemb_Zero: {
      /*
       * While the `nmemb` parameter is equal to zero.
       */
      ctx->nmemb = 0;
      break;
    }

    case CStdlibReqCalloc_Pre_Nmemb_NonZero: {
      /*
       * While the `nmemb` parameter is not equal to zero.
       */
      switch ( CStdlibReqCalloc_Pre_Nmemb_NonZero_GetRepresentative( ctx ) ) {
        case CStdlibReqCalloc_Pre_Nmemb_NonZero_Two: {
          ctx->nmemb = 2;
          break;
        }

        case CStdlibReqCalloc_Pre_Nmemb_NonZero_One: {
          ctx->nmemb = 1;
          break;
        }

        case CStdlibReqCalloc_Pre_Nmemb_NonZero_Large: {
          ctx->nmemb = 65536;
          break;
        }

        case CStdlibReqCalloc_Pre_Nmemb_NonZero_SizeMax: {
          ctx->nmemb = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqCalloc_Pre_Nmemb_NA:
      break;
  }
}

static void CStdlibReqCalloc_Pre_Size_Prepare(
  CStdlibReqCalloc_Context *ctx,
  CStdlibReqCalloc_Pre_Size state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Pre_Size_Zero: {
      /*
       * While the `size` parameter is equal to zero.
       */
      ctx->size = 0;
      break;
    }

    case CStdlibReqCalloc_Pre_Size_NonZero: {
      /*
       * While the `size` parameter is not equal to zero.
       */
      switch ( CStdlibReqCalloc_Pre_Size_NonZero_GetRepresentative( ctx ) ) {
        case CStdlibReqCalloc_Pre_Size_NonZero_One: {
          ctx->size = 1;
          break;
        }

        case CStdlibReqCalloc_Pre_Size_NonZero_MinMinusOne: {
          ctx->size = RBHEAP_MIN_SIZE - 1;
          break;
        }

        case CStdlibReqCalloc_Pre_Size_NonZero_Min: {
          ctx->size = RBHEAP_MIN_SIZE;
          break;
        }

        case CStdlibReqCalloc_Pre_Size_NonZero_MinPlusOne: {
          ctx->size = RBHEAP_MIN_SIZE + 1;
          break;
        }

        case CStdlibReqCalloc_Pre_Size_NonZero_Slab: {
          ctx->size = RBHEAP_SLAB_SIZE;
          break;
        }

        case CStdlibReqCalloc_Pre_Size_NonZero_SizeMax: {
          ctx->size = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqCalloc_Pre_Size_NA:
      break;
  }
}

static void CStdlibReqCalloc_Pre_Product_Prepare(
  CStdlibReqCalloc_Context    *ctx,
  CStdlibReqCalloc_Pre_Product state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Pre_Product_Valid: {
      /*
       * While the product of the `nmemb` and the `size` parameters is less
       * than or equal to SIZE_MAX.
       */
      switch ( CStdlibReqCalloc_Pre_Product_Valid_GetRepresentative( ctx ) ) {
        case CStdlibReqCalloc_Pre_Product_Valid_Given: {
          if ( ctx->nmemb != 0 && ctx->size > SIZE_MAX / ctx->nmemb ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case CStdlibReqCalloc_Pre_Product_Valid_Limit: {
          if ( ctx->nmemb == 0 || ctx->size == 0 ) {
            ctx->Map.skip_rep = true;
          } else {
            ctx->size = SIZE_MAX / ctx->nmemb;
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqCalloc_Pre_Product_Overflow: {
      /*
       * While the product of the `nmemb` and the `size` parameters is greater
       * than SIZE_MAX.
       */
      switch (
        CStdlibReqCalloc_Pre_Product_Overflow_GetRepresentative( ctx )
      ) {
        case CStdlibReqCalloc_Pre_Product_Overflow_JustAbove: {
          if ( ctx->nmemb < 2 ) {
            ctx->Map.skip_rep = true;
          } else {
            ctx->size = SIZE_MAX / ctx->nmemb + 1;
          }
          break;
        }

        case CStdlibReqCalloc_Pre_Product_Overflow_Max: {
          if ( ctx->nmemb < 2 ) {
            ctx->Map.skip_rep = true;
          } else {
            ctx->size = SIZE_MAX;
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqCalloc_Pre_Product_NA:
      break;
  }
}

static void CStdlibReqCalloc_Pre_Fit_Prepare(
  CStdlibReqCalloc_Context *ctx,
  CStdlibReqCalloc_Pre_Fit  state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Pre_Fit_Yes: {
      /*
       * While the C Program Heap has a free block which satisfies the request.
       */
      switch ( CStdlibReqCalloc_Pre_Fit_Yes_GetRepresentative( ctx ) ) {
        case CStdlibReqCalloc_Pre_Fit_Yes_Empty: {
          if (
            ctx->nmemb * ctx->size >
            HeapGetLargestAllocatableSize( &_Malloc_Heap )
          ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case CStdlibReqCalloc_Pre_Fit_Yes_Exact: {
          if (
            ctx->nmemb * ctx->size >
            HeapGetLargestAllocatableSize( &_Malloc_Heap )
          ) {
            ctx->Map.skip_rep = true;
          } else {
            HeapLeaveFreeBlock(
              &_Malloc_Heap,
              ctx->nmemb * ctx->size,
              RBHEAP_ALIGNMENT
            );
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqCalloc_Pre_Fit_No: {
      /*
       * While the C Program Heap has no free block which satisfies the
       * request.
       */
      switch ( CStdlibReqCalloc_Pre_Fit_No_GetRepresentative( ctx ) ) {
        case CStdlibReqCalloc_Pre_Fit_No_Exhausted: {
          HeapExhaust( &_Malloc_Heap );
          break;
        }

        case CStdlibReqCalloc_Pre_Fit_No_Short: {
          if (
            ctx->nmemb * ctx->size >= RBHEAP_MIN_SIZE + RBHEAP_ALIGNMENT &&
            ctx->nmemb * ctx->size <=
              HeapGetLargestAllocatableSize( &_Malloc_Heap )
          ) {
            HeapLeaveFreeBlock(
              &_Malloc_Heap,
              ctx->nmemb * ctx->size - RBHEAP_ALIGNMENT,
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

    case CStdlibReqCalloc_Pre_Fit_NA:
      break;
  }
}

static void CStdlibReqCalloc_Pre_Context_Prepare(
  CStdlibReqCalloc_Context    *ctx,
  CStdlibReqCalloc_Pre_Context state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Pre_Context_Static: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization did not initialize the C
       * Program Heap.
       */
      ctx->call_context = HEAP_CALL_STATIC;
      break;
    }

    case CStdlibReqCalloc_Pre_Context_SysInit: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization initialized the C Program
       * Heap.
       */
      ctx->call_context = HEAP_CALL_SYSINIT;
      break;
    }

    case CStdlibReqCalloc_Pre_Context_Task: {
      /*
       * While the function is called from within task context.
       */
      ctx->call_context = HEAP_CALL_TASK;
      break;
    }

    case CStdlibReqCalloc_Pre_Context_Isr: {
      /*
       * While the function is called from within interrupt context.
       */
      ctx->call_context = HEAP_CALL_ISR;
      break;
    }

    case CStdlibReqCalloc_Pre_Context_Fatal: {
      /*
       * While the function is called from within fatal context.
       */
      ctx->call_context = HEAP_CALL_FATAL;
      break;
    }

    case CStdlibReqCalloc_Pre_Context_NA:
      break;
  }
}

static void CStdlibReqCalloc_Post_Status_Check(
  CStdlibReqCalloc_Context    *ctx,
  CStdlibReqCalloc_Post_Status state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Post_Status_Block: {
      /*
       * The return value of calloc() shall be the begin address of a used
       * block of the C Program Heap.
       */
      T_not_null( ctx->ptr );
      break;
    }

    case CStdlibReqCalloc_Post_Status_Null: {
      /*
       * The return value of calloc() shall be equal to NULL.
       */
      T_null( ctx->ptr );
      break;
    }

    case CStdlibReqCalloc_Post_Status_NA:
      break;
  }
}

static void CStdlibReqCalloc_Post_Errno_Check(
  CStdlibReqCalloc_Context   *ctx,
  CStdlibReqCalloc_Post_Errno state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Post_Errno_Nop: {
      /*
       * The value of errno shall not be changed by the calloc() call.
       */
      T_eq_int( ctx->errno_value, ERRNO_SENTINEL );
      break;
    }

    case CStdlibReqCalloc_Post_Errno_ENOMEM: {
      /*
       * The value of errno shall be equal to ENOMEM.
       */
      T_eq_int( ctx->errno_value, ENOMEM );
      break;
    }

    case CStdlibReqCalloc_Post_Errno_NA:
      break;
  }
}

static void CStdlibReqCalloc_Post_Alignment_Check(
  CStdlibReqCalloc_Context       *ctx,
  CStdlibReqCalloc_Post_Alignment state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Post_Alignment_Heap: {
      /*
       * The begin address of the used block shall be an integral multiple of
       * the heap alignment of the target architecture.
       */
      T_eq_uptr( (uintptr_t) ctx->ptr % CPU_HEAP_ALIGNMENT, 0 );
      break;
    }

    case CStdlibReqCalloc_Post_Alignment_NA:
      break;
  }
}

static void CStdlibReqCalloc_Post_Content_Check(
  CStdlibReqCalloc_Context     *ctx,
  CStdlibReqCalloc_Post_Content state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStdlibReqCalloc_Post_Content_Zero: {
      /*
       * The used block shall begin with `nmemb` times `size` bytes of zero.
       */
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->ptr, &size ) );
      T_ge_uptr( size, ctx->nmemb * ctx->size );
      T_true( IsZero( ctx->ptr, ctx->nmemb * ctx->size ) );
      break;
    }

    case CStdlibReqCalloc_Post_Content_NA:
      break;
  }
}

static void CStdlibReqCalloc_Post_Heap_Check(
  CStdlibReqCalloc_Context  *ctx,
  CStdlibReqCalloc_Post_Heap state
)
{
  switch ( state ) {
    case CStdlibReqCalloc_Post_Heap_Allocated: {
      /*
       * The C Program Heap shall have one more used block.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks + 1 );
      break;
    }

    case CStdlibReqCalloc_Post_Heap_Nop: {
      /*
       * The used blocks and the free blocks of the C Program Heap shall not be
       * changed by the calloc() call.
       */
      T_eq_u32( ctx->after.used_blocks, ctx->before.used_blocks );
      T_eq_u32( ctx->after.free_blocks, ctx->before.free_blocks );
      T_eq_uptr( ctx->after.free_size, ctx->before.free_size );
      break;
    }

    case CStdlibReqCalloc_Post_Heap_NA:
      break;
  }
}

static void CStdlibReqCalloc_Setup( CStdlibReqCalloc_Context *ctx )
{
  HeapInstall( &ctx->heap );
}

static void CStdlibReqCalloc_Setup_Wrap( void *arg )
{
  CStdlibReqCalloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqCalloc_Setup( ctx );
}

static void CStdlibReqCalloc_Teardown( CStdlibReqCalloc_Context *ctx )
{
  HeapRestore( &ctx->heap );
}

static void CStdlibReqCalloc_Teardown_Wrap( void *arg )
{
  CStdlibReqCalloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqCalloc_Teardown( ctx );
}

static void CStdlibReqCalloc_Prepare( CStdlibReqCalloc_Context *ctx )
{
  memset( HeapGetArea(), 0xff, HEAP_AREA_SIZE );
  HeapReset( &ctx->heap );
}

static void CStdlibReqCalloc_Action( CStdlibReqCalloc_Context *ctx )
{
  HeapCallInContext( ctx->call_context, CallAction, ctx );
}

/* clang-format off */

static const CStdlibReqCalloc_Entry
CStdlibReqCalloc_Entries[] = {
  { 0, 0, 0, 0, 0, 0, CStdlibReqCalloc_Post_Status_Null,
    CStdlibReqCalloc_Post_Errno_Nop, CStdlibReqCalloc_Post_Alignment_NA,
    CStdlibReqCalloc_Post_Content_NA, CStdlibReqCalloc_Post_Heap_Nop },
  { 1, 0, 0, 0, 0, 0, CStdlibReqCalloc_Post_Status_NA,
    CStdlibReqCalloc_Post_Errno_NA, CStdlibReqCalloc_Post_Alignment_NA,
    CStdlibReqCalloc_Post_Content_NA, CStdlibReqCalloc_Post_Heap_NA },
  { 0, 0, 0, 0, 0, 0, CStdlibReqCalloc_Post_Status_Null,
    CStdlibReqCalloc_Post_Errno_ENOMEM, CStdlibReqCalloc_Post_Alignment_NA,
    CStdlibReqCalloc_Post_Content_NA, CStdlibReqCalloc_Post_Heap_Nop },
  { 0, 0, 0, 0, 0, 0, CStdlibReqCalloc_Post_Status_Block,
    CStdlibReqCalloc_Post_Errno_Nop, CStdlibReqCalloc_Post_Alignment_Heap,
    CStdlibReqCalloc_Post_Content_Zero, CStdlibReqCalloc_Post_Heap_Allocated }
};

static const uint8_t
CStdlibReqCalloc_Map[] = {
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1, 2, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
  2, 2
};

/* clang-format on */

static size_t CStdlibReqCalloc_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqCalloc_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 5 ];
    size_t i;

    for ( i = 0; i < 5; ++i ) {
      pcd[ i ] = CStdlibReqCalloc_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CStdlibReqCalloc_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqCalloc_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqCalloc_Fixture = {
  .setup = CStdlibReqCalloc_Setup_Wrap,
  .stop = NULL,
  .teardown = CStdlibReqCalloc_Teardown_Wrap,
  .scope = CStdlibReqCalloc_Scope,
  .initial_context = &CStdlibReqCalloc_Instance
};

static inline CStdlibReqCalloc_Entry CStdlibReqCalloc_PopEntry(
  CStdlibReqCalloc_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqCalloc_Entries[ CStdlibReqCalloc_Map[ index ] ];
}

static void CStdlibReqCalloc_TestVariant( CStdlibReqCalloc_Context *ctx )
{
  CStdlibReqCalloc_Pre_Nmemb_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqCalloc_Pre_Size_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStdlibReqCalloc_Pre_Product_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  CStdlibReqCalloc_Pre_Fit_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  CStdlibReqCalloc_Pre_Context_Prepare( ctx, ctx->Map.pcs[ 4 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqCalloc_Action( ctx );
  CStdlibReqCalloc_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  CStdlibReqCalloc_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
  CStdlibReqCalloc_Post_Alignment_Check( ctx, ctx->Map.entry.Post_Alignment );
  CStdlibReqCalloc_Post_Content_Check( ctx, ctx->Map.entry.Post_Content );
  CStdlibReqCalloc_Post_Heap_Check( ctx, ctx->Map.entry.Post_Heap );
}

/**
 * @fn void T_case_body_CStdlibReqCalloc( void )
 */
T_TEST_CASE_FIXTURE( CStdlibReqCalloc, &CStdlibReqCalloc_Fixture )
{
  CStdlibReqCalloc_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqCalloc_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStdlibReqCalloc_Pre_Nmemb_Zero;
    ctx->Map.pcs[ 0 ] < CStdlibReqCalloc_Pre_Nmemb_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = CStdlibReqCalloc_Pre_Size_Zero;
      ctx->Map.pcs[ 1 ] < CStdlibReqCalloc_Pre_Size_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = CStdlibReqCalloc_Pre_Product_Valid;
        ctx->Map.pcs[ 2 ] < CStdlibReqCalloc_Pre_Product_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        for (
          ctx->Map.pcs[ 3 ] = CStdlibReqCalloc_Pre_Fit_Yes;
          ctx->Map.pcs[ 3 ] < CStdlibReqCalloc_Pre_Fit_NA;
          ++ctx->Map.pcs[ 3 ]
        ) {
          for (
            ctx->Map.pcs[ 4 ] = CStdlibReqCalloc_Pre_Context_Static;
            ctx->Map.pcs[ 4 ] < CStdlibReqCalloc_Pre_Context_NA;
            ++ctx->Map.pcs[ 4 ]
          ) {
            ctx->Map.entry = CStdlibReqCalloc_PopEntry( ctx );

            if ( ctx->Map.entry.Skip ) {
              continue;
            }

            for (
              ctx->Map.rep = 0;
              ctx->Map.rep < CStdlibReqCalloc_GetRepresentativeCount( ctx );
              ++ctx->Map.rep
            ) {
              ctx->Map.skip_rep = false;
              CStdlibReqCalloc_Prepare( ctx );
              CStdlibReqCalloc_TestVariant( ctx );

              CStdlibReqCalloc_MarkRepresentatives( ctx );
            }
          }
        }
      }
    }
  }

  CStdlibReqCalloc_CheckRepresentatives( ctx );
}

/** @} */
