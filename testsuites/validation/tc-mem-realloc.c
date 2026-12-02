/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibReqRealloc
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
 * @defgroup CStdlibReqRealloc spec:/c/stdlib/req/realloc
 *
 * @ingroup TestsuitesValidation0
 *
 * @brief Tests the action requirement of realloc().
 *
 * @{
 */

typedef enum {
  CStdlibReqRealloc_Pre_Ptr_Null,
  CStdlibReqRealloc_Pre_Ptr_Used,
  CStdlibReqRealloc_Pre_Ptr_Invalid,
  CStdlibReqRealloc_Pre_Ptr_NA
} CStdlibReqRealloc_Pre_Ptr;

typedef enum {
  CStdlibReqRealloc_Pre_Size_Zero,
  CStdlibReqRealloc_Pre_Size_Smaller,
  CStdlibReqRealloc_Pre_Size_Larger,
  CStdlibReqRealloc_Pre_Size_NA
} CStdlibReqRealloc_Pre_Size;

typedef enum {
  CStdlibReqRealloc_Pre_Neighbour_Suffices,
  CStdlibReqRealloc_Pre_Neighbour_Insufficient,
  CStdlibReqRealloc_Pre_Neighbour_NA
} CStdlibReqRealloc_Pre_Neighbour;

typedef enum {
  CStdlibReqRealloc_Pre_Fit_Yes,
  CStdlibReqRealloc_Pre_Fit_No,
  CStdlibReqRealloc_Pre_Fit_NA
} CStdlibReqRealloc_Pre_Fit;

typedef enum {
  CStdlibReqRealloc_Pre_Context_Static,
  CStdlibReqRealloc_Pre_Context_SysInit,
  CStdlibReqRealloc_Pre_Context_Task,
  CStdlibReqRealloc_Pre_Context_Isr,
  CStdlibReqRealloc_Pre_Context_Fatal,
  CStdlibReqRealloc_Pre_Context_NA
} CStdlibReqRealloc_Pre_Context;

typedef enum {
  CStdlibReqRealloc_Post_Status_Same,
  CStdlibReqRealloc_Post_Status_Other,
  CStdlibReqRealloc_Post_Status_Null,
  CStdlibReqRealloc_Post_Status_NA
} CStdlibReqRealloc_Post_Status;

typedef enum {
  CStdlibReqRealloc_Post_Errno_Nop,
  CStdlibReqRealloc_Post_Errno_ENOMEM,
  CStdlibReqRealloc_Post_Errno_EINVAL,
  CStdlibReqRealloc_Post_Errno_NA
} CStdlibReqRealloc_Post_Errno;

typedef enum {
  CStdlibReqRealloc_Post_Content_Kept,
  CStdlibReqRealloc_Post_Content_NA
} CStdlibReqRealloc_Post_Content;

typedef enum {
  CStdlibReqRealloc_Post_Size_Valid,
  CStdlibReqRealloc_Post_Size_NA
} CStdlibReqRealloc_Post_Size;

typedef enum {
  CStdlibReqRealloc_Post_Old_Kept,
  CStdlibReqRealloc_Post_Old_Freed,
  CStdlibReqRealloc_Post_Old_NA
} CStdlibReqRealloc_Post_Old;

typedef struct {
  uint16_t Skip : 1;
  uint16_t Pre_Ptr_NA : 1;
  uint16_t Pre_Size_NA : 1;
  uint16_t Pre_Neighbour_NA : 1;
  uint16_t Pre_Fit_NA : 1;
  uint16_t Pre_Context_NA : 1;
  uint16_t Post_Status : 2;
  uint16_t Post_Errno : 2;
  uint16_t Post_Content : 1;
  uint16_t Post_Size : 1;
  uint16_t Post_Old : 2;
} CStdlibReqRealloc_Entry;

#define ERRNO_SENTINEL -1

#define OLD_SIZE 32

#define PATTERN 0x5a

/**
 * @brief Test context for spec:/c/stdlib/req/realloc test case.
 */
typedef struct {
  /**
   * @brief This member contains the heap of the test.
   */
  HeapContext heap;

  /**
   * @brief This member contains the return value of the realloc() call.
   */
  void *ptr;

  /**
   * @brief This member contains the block after the memory area referenced by
   *   the `ptr` parameter.
   */
  void *neighbour;

  /**
   * @brief This member contains the size of the block referenced by the `ptr`
   *   parameter.
   */
  uintptr_t old_size;

  /**
   * @brief This member contains the value of errno after the realloc() call.
   */
  int errno_value;

  /**
   * @brief This member specifies the `ptr` parameter value.
   */
  void *old;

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
    bool rep_ran[ 27 ];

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
    CStdlibReqRealloc_Entry entry;

    /**
     * @brief If this member is true, then the current transition variant
     *   should be skipped.
     */
    bool skip;
  } Map;
} CStdlibReqRealloc_Context;

static CStdlibReqRealloc_Context CStdlibReqRealloc_Instance;

static const char *const CStdlibReqRealloc_PreDesc_Ptr[] =
  { "Null", "Used", "Invalid", "NA" };

static const char *const CStdlibReqRealloc_PreDesc_Size[] = {
  "Zero",
  "SmallerOne",
  "SmallerHalf",
  "SmallerUsable",
  "LargerUsablePlusOne",
  "LargerTwiceOld",
  "LargerSlab",
  "LargerSizeMax",
  "NA"
};

static const char *const CStdlibReqRealloc_PreDesc_Neighbour[] =
  { "Suffices", "Insufficient", "NA" };

static const char *const CStdlibReqRealloc_PreDesc_Fit[] =
  { "YesFree", "YesExact", "NoExhausted", "NoShort", "NA" };

static const char *const CStdlibReqRealloc_PreDesc_Context[] =
  { "Static", "SysInit", "Task", "Isr", "Fatal", "NA" };

static const char *const *const CStdlibReqRealloc_PreDesc[] = {
  CStdlibReqRealloc_PreDesc_Ptr,
  CStdlibReqRealloc_PreDesc_Size,
  CStdlibReqRealloc_PreDesc_Neighbour,
  CStdlibReqRealloc_PreDesc_Fit,
  CStdlibReqRealloc_PreDesc_Context,
  NULL
};

typedef enum {
  CStdlibReqRealloc_Pre_Size_Smaller_One,
  CStdlibReqRealloc_Pre_Size_Smaller_Half,
  CStdlibReqRealloc_Pre_Size_Smaller_Usable
} CStdlibReqRealloc_Pre_Size_Smaller_Rep;

typedef enum {
  CStdlibReqRealloc_Pre_Size_Larger_UsablePlusOne,
  CStdlibReqRealloc_Pre_Size_Larger_TwiceOld,
  CStdlibReqRealloc_Pre_Size_Larger_Slab,
  CStdlibReqRealloc_Pre_Size_Larger_SizeMax
} CStdlibReqRealloc_Pre_Size_Larger_Rep;

typedef enum {
  CStdlibReqRealloc_Pre_Fit_Yes_Free,
  CStdlibReqRealloc_Pre_Fit_Yes_Exact
} CStdlibReqRealloc_Pre_Fit_Yes_Rep;

typedef enum {
  CStdlibReqRealloc_Pre_Fit_No_Exhausted,
  CStdlibReqRealloc_Pre_Fit_No_Short
} CStdlibReqRealloc_Pre_Fit_No_Rep;

static const uint8_t CStdlibReqRealloc_PreRepOffset_Ptr[] = { 0, 1, 2, 3, 4 };

static const uint8_t CStdlibReqRealloc_PreRepOffset_Size[] = { 0, 1, 4, 8, 9 };

static const uint8_t CStdlibReqRealloc_PreRepOffset_Neighbour[] =
  { 0, 1, 2, 3 };

static const uint8_t CStdlibReqRealloc_PreRepOffset_Fit[] = { 0, 2, 4, 5 };

static const uint8_t CStdlibReqRealloc_PreRepOffset_Context[] =
  { 0, 1, 2, 3, 4, 5, 6 };

static const uint8_t *const CStdlibReqRealloc_PreRepOffset[] = {
  CStdlibReqRealloc_PreRepOffset_Ptr,
  CStdlibReqRealloc_PreRepOffset_Size,
  CStdlibReqRealloc_PreRepOffset_Neighbour,
  CStdlibReqRealloc_PreRepOffset_Fit,
  CStdlibReqRealloc_PreRepOffset_Context
};

static size_t CStdlibReqRealloc_GetRepresentativeCountOf(
  const CStdlibReqRealloc_Context *ctx,
  size_t                           index
)
{
  const uint8_t *offsets;
  size_t         state;

  offsets = CStdlibReqRealloc_PreRepOffset[ index ];
  state = ctx->Map.pcs[ index ];

  return offsets[ state + 1 ] - offsets[ state ];
}

static size_t CStdlibReqRealloc_GetRepresentative(
  const CStdlibReqRealloc_Context *ctx,
  size_t                           index
)
{
  size_t count;

  count = CStdlibReqRealloc_GetRepresentativeCountOf( ctx, index );

  if ( ctx->Map.rep < count ) {
    return ctx->Map.rep;
  }

  return count - 1;
}

static size_t CStdlibReqRealloc_GetRepresentativeCount(
  const CStdlibReqRealloc_Context *ctx
)
{
  size_t count;
  size_t i;

  count = 1;

  for ( i = 0; i < 5; ++i ) {
    size_t count_of_condition;

    count_of_condition = CStdlibReqRealloc_GetRepresentativeCountOf( ctx, i );

    if ( count_of_condition > count ) {
      count = count_of_condition;
    }
  }

  return count;
}

static CStdlibReqRealloc_Pre_Size_Smaller_Rep
CStdlibReqRealloc_Pre_Size_Smaller_GetRepresentative(
  const CStdlibReqRealloc_Context *ctx
)
{
  return (
    CStdlibReqRealloc_Pre_Size_Smaller_Rep
  ) CStdlibReqRealloc_GetRepresentative( ctx, 1 );
}

static CStdlibReqRealloc_Pre_Size_Larger_Rep
CStdlibReqRealloc_Pre_Size_Larger_GetRepresentative(
  const CStdlibReqRealloc_Context *ctx
)
{
  return (
    CStdlibReqRealloc_Pre_Size_Larger_Rep
  ) CStdlibReqRealloc_GetRepresentative( ctx, 1 );
}

static CStdlibReqRealloc_Pre_Fit_Yes_Rep
CStdlibReqRealloc_Pre_Fit_Yes_GetRepresentative(
  const CStdlibReqRealloc_Context *ctx
)
{
  return (
    CStdlibReqRealloc_Pre_Fit_Yes_Rep
  ) CStdlibReqRealloc_GetRepresentative( ctx, 3 );
}

static CStdlibReqRealloc_Pre_Fit_No_Rep
CStdlibReqRealloc_Pre_Fit_No_GetRepresentative(
  const CStdlibReqRealloc_Context *ctx
)
{
  return (
    CStdlibReqRealloc_Pre_Fit_No_Rep
  ) CStdlibReqRealloc_GetRepresentative( ctx, 3 );
}

static const uint8_t CStdlibReqRealloc_PreRepBase[] = { 0, 4, 13, 16, 21 };

static const uint8_t CStdlibReqRealloc_PreRepStates[] = { 3, 3, 2, 2, 5 };

static void CStdlibReqRealloc_ResetRepresentatives(
  CStdlibReqRealloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 27; ++i ) {
    ctx->Map.rep_ran[ i ] = false;
  }
}

static void CStdlibReqRealloc_MarkRepresentatives(
  CStdlibReqRealloc_Context *ctx
)
{
  size_t i;

  if ( ctx->Map.skip_rep ) {
    return;
  }

  for ( i = 0; i < 5; ++i ) {
    size_t rep;

    rep = CStdlibReqRealloc_PreRepBase[ i ] +
          CStdlibReqRealloc_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
          CStdlibReqRealloc_GetRepresentative( ctx, i );
    ctx->Map.rep_ran[ rep ] = true;
  }
}

static void CStdlibReqRealloc_CheckRepresentatives(
  const CStdlibReqRealloc_Context *ctx
)
{
  size_t i;

  for ( i = 0; i < 5; ++i ) {
    const uint8_t *offsets;
    const bool    *ran;
    size_t         state;

    offsets = CStdlibReqRealloc_PreRepOffset[ i ];
    ran = &ctx->Map.rep_ran[ CStdlibReqRealloc_PreRepBase[ i ] ];

    for ( state = 0; state < CStdlibReqRealloc_PreRepStates[ i ]; ++state ) {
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
            CStdlibReqRealloc_PreDesc[ i ][ k ]
          );
        }
      }
    }
  }
}

static bool HasPattern( const void *ptr, size_t size )
{
  const unsigned char *bytes;
  size_t               i;

  bytes = ptr;

  for ( i = 0; i < size; ++i ) {
    if ( bytes[ i ] != PATTERN ) {
      return false;
    }
  }

  return true;
}

static void CallAction( void *arg )
{
  CStdlibReqRealloc_Context *ctx;

  ctx = arg;
  errno = ERRNO_SENTINEL;
  ctx->ptr = realloc( ctx->old, ctx->size );
  ctx->errno_value = errno;
}

static void CStdlibReqRealloc_Pre_Ptr_Prepare(
  CStdlibReqRealloc_Context *ctx,
  CStdlibReqRealloc_Pre_Ptr  state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Pre_Ptr_Null: {
      /*
       * While the `ptr` parameter is equal to NULL.
       */
      ctx->old = NULL;
      break;
    }

    case CStdlibReqRealloc_Pre_Ptr_Used: {
      /*
       * While the `ptr` parameter is the begin address of a used block of the
       * C Program Heap.
       */
      ctx->old = malloc( OLD_SIZE );
      T_quiet_not_null( ctx->old );
      memset( ctx->old, PATTERN, OLD_SIZE );
      T_quiet_true(
        _RBHeap_Size_of_block( &_Malloc_Heap, ctx->old, &ctx->old_size )
      );
      break;
    }

    case CStdlibReqRealloc_Pre_Ptr_Invalid: {
      /*
       * While the `ptr` parameter is not equal to NULL, while the `ptr`
       * parameter is not the begin address of a used block of the C Program
       * Heap.
       */
      ctx->old = HeapGetArea();
      break;
    }

    case CStdlibReqRealloc_Pre_Ptr_NA:
      break;
  }
}

static void CStdlibReqRealloc_Pre_Size_Prepare(
  CStdlibReqRealloc_Context *ctx,
  CStdlibReqRealloc_Pre_Size state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Pre_Size_Zero: {
      /*
       * While the `size` parameter is equal to zero.
       */
      ctx->size = 0;
      break;
    }

    case CStdlibReqRealloc_Pre_Size_Smaller: {
      /*
       * While the `size` parameter is not equal to zero, while the `size`
       * parameter is less than or equal to the size of the memory area
       * referenced by the `ptr` parameter.
       */
      switch ( CStdlibReqRealloc_Pre_Size_Smaller_GetRepresentative( ctx ) ) {
        case CStdlibReqRealloc_Pre_Size_Smaller_One: {
          ctx->size = 1;
          break;
        }

        case CStdlibReqRealloc_Pre_Size_Smaller_Half: {
          ctx->size = OLD_SIZE / 2;
          break;
        }

        case CStdlibReqRealloc_Pre_Size_Smaller_Usable: {
          ctx->size = ( ctx->old_size != 0 ? ctx->old_size : OLD_SIZE );
          break;
        }
      }
      break;
    }

    case CStdlibReqRealloc_Pre_Size_Larger: {
      /*
       * While the `size` parameter is greater than the size of the memory area
       * referenced by the `ptr` parameter.
       */
      switch ( CStdlibReqRealloc_Pre_Size_Larger_GetRepresentative( ctx ) ) {
        case CStdlibReqRealloc_Pre_Size_Larger_UsablePlusOne: {
          ctx->size = ( ctx->old_size != 0 ? ctx->old_size : OLD_SIZE ) + 1;
          break;
        }

        case CStdlibReqRealloc_Pre_Size_Larger_TwiceOld: {
          ctx->size = 2 * OLD_SIZE;
          break;
        }

        case CStdlibReqRealloc_Pre_Size_Larger_Slab: {
          ctx->size = RBHEAP_SLAB_SIZE;
          break;
        }

        case CStdlibReqRealloc_Pre_Size_Larger_SizeMax: {
          ctx->size = SIZE_MAX;
          break;
        }
      }
      break;
    }

    case CStdlibReqRealloc_Pre_Size_NA:
      break;
  }
}

static void CStdlibReqRealloc_Pre_Neighbour_Prepare(
  CStdlibReqRealloc_Context      *ctx,
  CStdlibReqRealloc_Pre_Neighbour state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Pre_Neighbour_Suffices: {
      /*
       * While the C Program Heap has a free block which begins at the end of
       * the memory area referenced by the `ptr` parameter and which holds the
       * growth of the memory area.
       */
      /* The free block after the block is large */
      break;
    }

    case CStdlibReqRealloc_Pre_Neighbour_Insufficient: {
      /*
       * While the C Program Heap has no free block which begins at the end of
       * the memory area referenced by the `ptr` parameter and which holds the
       * growth of the memory area.
       */
      ctx->neighbour = malloc( 1 );
      T_quiet_not_null( ctx->neighbour );
      break;
    }

    case CStdlibReqRealloc_Pre_Neighbour_NA:
      break;
  }
}

static void CStdlibReqRealloc_Pre_Fit_Prepare(
  CStdlibReqRealloc_Context *ctx,
  CStdlibReqRealloc_Pre_Fit  state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Pre_Fit_Yes: {
      /*
       * While the C Program Heap has a free block which satisfies a request of
       * the size specified by the `size` parameter.
       */
      switch ( CStdlibReqRealloc_Pre_Fit_Yes_GetRepresentative( ctx ) ) {
        case CStdlibReqRealloc_Pre_Fit_Yes_Free: {
          if ( ctx->size > HeapGetLargestAllocatableSize( &_Malloc_Heap ) ) {
            ctx->Map.skip_rep = true;
          }
          break;
        }

        case CStdlibReqRealloc_Pre_Fit_Yes_Exact: {
          if (
            ctx->neighbour == NULL ||
            ctx->size > HeapGetLargestAllocatableSize( &_Malloc_Heap )
          ) {
            ctx->Map.skip_rep = true;
          } else {
            HeapLeaveFreeBlock( &_Malloc_Heap, ctx->size, RBHEAP_ALIGNMENT );
          }
          break;
        }
      }
      break;
    }

    case CStdlibReqRealloc_Pre_Fit_No: {
      /*
       * While the C Program Heap has no free block which satisfies a request
       * of the size specified by the `size` parameter.
       */
      switch ( CStdlibReqRealloc_Pre_Fit_No_GetRepresentative( ctx ) ) {
        case CStdlibReqRealloc_Pre_Fit_No_Exhausted: {
          HeapExhaust( &_Malloc_Heap );
          break;
        }

        case CStdlibReqRealloc_Pre_Fit_No_Short: {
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

    case CStdlibReqRealloc_Pre_Fit_NA:
      break;
  }
}

static void CStdlibReqRealloc_Pre_Context_Prepare(
  CStdlibReqRealloc_Context    *ctx,
  CStdlibReqRealloc_Pre_Context state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Pre_Context_Static: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization did not initialize the C
       * Program Heap.
       */
      ctx->call_context = HEAP_CALL_STATIC;
      break;
    }

    case CStdlibReqRealloc_Pre_Context_SysInit: {
      /*
       * While the function is called from within system initialization
       * context, while the system initialization initialized the C Program
       * Heap.
       */
      ctx->call_context = HEAP_CALL_SYSINIT;
      break;
    }

    case CStdlibReqRealloc_Pre_Context_Task: {
      /*
       * While the function is called from within task context.
       */
      ctx->call_context = HEAP_CALL_TASK;
      break;
    }

    case CStdlibReqRealloc_Pre_Context_Isr: {
      /*
       * While the function is called from within interrupt context.
       */
      ctx->call_context = HEAP_CALL_ISR;
      break;
    }

    case CStdlibReqRealloc_Pre_Context_Fatal: {
      /*
       * While the function is called from within fatal context.
       */
      ctx->call_context = HEAP_CALL_FATAL;
      break;
    }

    case CStdlibReqRealloc_Pre_Context_NA:
      break;
  }
}

static void CStdlibReqRealloc_Post_Status_Check(
  CStdlibReqRealloc_Context    *ctx,
  CStdlibReqRealloc_Post_Status state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Post_Status_Same: {
      /*
       * The return value of realloc() shall be equal to the `ptr` parameter.
       */
      T_eq_ptr( ctx->ptr, ctx->old );
      break;
    }

    case CStdlibReqRealloc_Post_Status_Other: {
      /*
       * The return value of realloc() shall be the begin address of a used
       * block of the C Program Heap other than the memory area referenced by
       * the `ptr` parameter.
       */
      T_not_null( ctx->ptr );
      T_ne_ptr( ctx->ptr, ctx->old );
      break;
    }

    case CStdlibReqRealloc_Post_Status_Null: {
      /*
       * The return value of realloc() shall be equal to NULL.
       */
      T_null( ctx->ptr );
      break;
    }

    case CStdlibReqRealloc_Post_Status_NA:
      break;
  }
}

static void CStdlibReqRealloc_Post_Errno_Check(
  CStdlibReqRealloc_Context   *ctx,
  CStdlibReqRealloc_Post_Errno state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Post_Errno_Nop: {
      /*
       * The value of errno shall not be changed by the realloc() call.
       */
      T_eq_int( ctx->errno_value, ERRNO_SENTINEL );
      break;
    }

    case CStdlibReqRealloc_Post_Errno_ENOMEM: {
      /*
       * The value of errno shall be equal to ENOMEM.
       */
      T_eq_int( ctx->errno_value, ENOMEM );
      break;
    }

    case CStdlibReqRealloc_Post_Errno_EINVAL: {
      /*
       * The value of errno shall be equal to EINVAL.
       */
      T_eq_int( ctx->errno_value, EINVAL );
      break;
    }

    case CStdlibReqRealloc_Post_Errno_NA:
      break;
  }
}

static void CStdlibReqRealloc_Post_Content_Check(
  CStdlibReqRealloc_Context     *ctx,
  CStdlibReqRealloc_Post_Content state
)
{
  switch ( state ) {
    case CStdlibReqRealloc_Post_Content_Kept: {
      /*
       * The memory area referenced by the return value shall begin with the
       * content of the memory area referenced by the `ptr` parameter up to the
       * lesser of the old and the new size.
       */
      T_true(
        HasPattern( ctx->ptr, OLD_SIZE < ctx->size ? OLD_SIZE : ctx->size )
      );
      break;
    }

    case CStdlibReqRealloc_Post_Content_NA:
      break;
  }
}

static void CStdlibReqRealloc_Post_Size_Check(
  CStdlibReqRealloc_Context  *ctx,
  CStdlibReqRealloc_Post_Size state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStdlibReqRealloc_Post_Size_Valid: {
      /*
       * The size of the used block referenced by the return value shall be
       * greater than or equal to the `size` parameter.
       */
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->ptr, &size ) );
      T_ge_uptr( size, ctx->size );
      break;
    }

    case CStdlibReqRealloc_Post_Size_NA:
      break;
  }
}

static void CStdlibReqRealloc_Post_Old_Check(
  CStdlibReqRealloc_Context *ctx,
  CStdlibReqRealloc_Post_Old state
)
{
  uintptr_t size;

  switch ( state ) {
    case CStdlibReqRealloc_Post_Old_Kept: {
      /*
       * The memory area referenced by the `ptr` parameter shall be a used
       * block of unchanged size and content.
       */
      T_true( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->old, &size ) );
      T_eq_uptr( size, ctx->old_size );
      T_true( HasPattern( ctx->old, OLD_SIZE ) );
      break;
    }

    case CStdlibReqRealloc_Post_Old_Freed: {
      /*
       * The memory area referenced by the `ptr` parameter shall not be a used
       * block.
       */
      T_false( _RBHeap_Size_of_block( &_Malloc_Heap, ctx->old, &size ) );
      break;
    }

    case CStdlibReqRealloc_Post_Old_NA:
      break;
  }
}

static void CStdlibReqRealloc_Setup( CStdlibReqRealloc_Context *ctx )
{
  HeapInstall( &ctx->heap );
}

static void CStdlibReqRealloc_Setup_Wrap( void *arg )
{
  CStdlibReqRealloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqRealloc_Setup( ctx );
}

static void CStdlibReqRealloc_Teardown( CStdlibReqRealloc_Context *ctx )
{
  HeapRestore( &ctx->heap );
}

static void CStdlibReqRealloc_Teardown_Wrap( void *arg )
{
  CStdlibReqRealloc_Context *ctx;

  ctx = arg;
  ctx->Map.in_action_loop = false;
  CStdlibReqRealloc_Teardown( ctx );
}

static void CStdlibReqRealloc_Prepare( CStdlibReqRealloc_Context *ctx )
{
  HeapReset( &ctx->heap );
  ctx->neighbour = NULL;
  ctx->old_size = 0;
}

static void CStdlibReqRealloc_Action( CStdlibReqRealloc_Context *ctx )
{
  HeapCallInContext( ctx->call_context, CallAction, ctx );
}

/* clang-format off */

static const CStdlibReqRealloc_Entry
CStdlibReqRealloc_Entries[] = {
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Null,
    CStdlibReqRealloc_Post_Errno_EINVAL, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_NA },
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Null,
    CStdlibReqRealloc_Post_Errno_ENOMEM, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_NA },
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Null,
    CStdlibReqRealloc_Post_Errno_Nop, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_NA },
  { 1, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_NA,
    CStdlibReqRealloc_Post_Errno_NA, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_NA },
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Other,
    CStdlibReqRealloc_Post_Errno_Nop, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_Valid, CStdlibReqRealloc_Post_Old_NA },
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Same,
    CStdlibReqRealloc_Post_Errno_Nop, CStdlibReqRealloc_Post_Content_Kept,
    CStdlibReqRealloc_Post_Size_Valid, CStdlibReqRealloc_Post_Old_NA },
  { 1, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_NA,
    CStdlibReqRealloc_Post_Errno_NA, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_NA },
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Null,
    CStdlibReqRealloc_Post_Errno_Nop, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_Freed },
  { 1, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_NA,
    CStdlibReqRealloc_Post_Errno_NA, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_NA },
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Other,
    CStdlibReqRealloc_Post_Errno_Nop, CStdlibReqRealloc_Post_Content_Kept,
    CStdlibReqRealloc_Post_Size_Valid, CStdlibReqRealloc_Post_Old_Freed },
  { 0, 0, 0, 0, 0, 0, CStdlibReqRealloc_Post_Status_Null,
    CStdlibReqRealloc_Post_Errno_ENOMEM, CStdlibReqRealloc_Post_Content_NA,
    CStdlibReqRealloc_Post_Size_NA, CStdlibReqRealloc_Post_Old_Kept }
};

static const uint8_t
CStdlibReqRealloc_Map[] = {
  2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 4, 4, 4, 4, 1,
  1, 1, 1, 1, 1, 4, 4, 4, 4, 1, 1, 1, 1, 1, 1, 4, 4, 4, 4, 1, 1, 1, 1, 1, 1, 4,
  4, 4, 4, 1, 1, 1, 1, 1, 6, 7, 7, 7, 7, 6, 8, 8, 8, 8, 6, 7, 7, 7, 7, 6, 7, 7,
  7, 7, 6, 5, 5, 5, 5, 6, 8, 8, 8, 8, 6, 5, 5, 5, 5, 6, 5, 5, 5, 5, 6, 5, 5, 5,
  5, 6, 8, 8, 8, 8, 6, 9, 9, 9, 9, 6, 10, 10, 10, 10, 3, 3, 3, 3, 3, 3, 3, 3,
  3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

/* clang-format on */

static size_t CStdlibReqRealloc_Scope( void *arg, char *buf, size_t n )
{
  CStdlibReqRealloc_Context *ctx;

  ctx = arg;

  if ( ctx->Map.in_action_loop ) {
    size_t pcd[ 5 ];
    size_t i;

    for ( i = 0; i < 5; ++i ) {
      pcd[ i ] = CStdlibReqRealloc_PreRepOffset[ i ][ ctx->Map.pcs[ i ] ] +
                 CStdlibReqRealloc_GetRepresentative( ctx, i );
    }

    return T_get_scope( CStdlibReqRealloc_PreDesc, buf, n, pcd );
  }

  return 0;
}

static T_fixture CStdlibReqRealloc_Fixture = {
  .setup = CStdlibReqRealloc_Setup_Wrap,
  .stop = NULL,
  .teardown = CStdlibReqRealloc_Teardown_Wrap,
  .scope = CStdlibReqRealloc_Scope,
  .initial_context = &CStdlibReqRealloc_Instance
};

static inline CStdlibReqRealloc_Entry CStdlibReqRealloc_PopEntry(
  CStdlibReqRealloc_Context *ctx
)
{
  size_t index;

  index = ctx->Map.index;
  ctx->Map.index = index + 1;
  return CStdlibReqRealloc_Entries[ CStdlibReqRealloc_Map[ index ] ];
}

static void CStdlibReqRealloc_TestVariant( CStdlibReqRealloc_Context *ctx )
{
  CStdlibReqRealloc_Pre_Ptr_Prepare( ctx, ctx->Map.pcs[ 0 ] );
  CStdlibReqRealloc_Pre_Size_Prepare( ctx, ctx->Map.pcs[ 1 ] );
  CStdlibReqRealloc_Pre_Neighbour_Prepare( ctx, ctx->Map.pcs[ 2 ] );
  CStdlibReqRealloc_Pre_Fit_Prepare( ctx, ctx->Map.pcs[ 3 ] );
  CStdlibReqRealloc_Pre_Context_Prepare( ctx, ctx->Map.pcs[ 4 ] );

  if ( ctx->Map.skip_rep ) {
    return;
  }

  CStdlibReqRealloc_Action( ctx );
  CStdlibReqRealloc_Post_Status_Check( ctx, ctx->Map.entry.Post_Status );
  CStdlibReqRealloc_Post_Errno_Check( ctx, ctx->Map.entry.Post_Errno );
  CStdlibReqRealloc_Post_Content_Check( ctx, ctx->Map.entry.Post_Content );
  CStdlibReqRealloc_Post_Size_Check( ctx, ctx->Map.entry.Post_Size );
  CStdlibReqRealloc_Post_Old_Check( ctx, ctx->Map.entry.Post_Old );
}

/**
 * @fn void T_case_body_CStdlibReqRealloc( void )
 */
T_TEST_CASE_FIXTURE( CStdlibReqRealloc, &CStdlibReqRealloc_Fixture )
{
  CStdlibReqRealloc_Context *ctx;

  ctx = T_fixture_context();
  ctx->Map.in_action_loop = true;
  ctx->Map.index = 0;
  CStdlibReqRealloc_ResetRepresentatives( ctx );

  for (
    ctx->Map.pcs[ 0 ] = CStdlibReqRealloc_Pre_Ptr_Null;
    ctx->Map.pcs[ 0 ] < CStdlibReqRealloc_Pre_Ptr_NA;
    ++ctx->Map.pcs[ 0 ]
  ) {
    for (
      ctx->Map.pcs[ 1 ] = CStdlibReqRealloc_Pre_Size_Zero;
      ctx->Map.pcs[ 1 ] < CStdlibReqRealloc_Pre_Size_NA;
      ++ctx->Map.pcs[ 1 ]
    ) {
      for (
        ctx->Map.pcs[ 2 ] = CStdlibReqRealloc_Pre_Neighbour_Suffices;
        ctx->Map.pcs[ 2 ] < CStdlibReqRealloc_Pre_Neighbour_NA;
        ++ctx->Map.pcs[ 2 ]
      ) {
        for (
          ctx->Map.pcs[ 3 ] = CStdlibReqRealloc_Pre_Fit_Yes;
          ctx->Map.pcs[ 3 ] < CStdlibReqRealloc_Pre_Fit_NA;
          ++ctx->Map.pcs[ 3 ]
        ) {
          for (
            ctx->Map.pcs[ 4 ] = CStdlibReqRealloc_Pre_Context_Static;
            ctx->Map.pcs[ 4 ] < CStdlibReqRealloc_Pre_Context_NA;
            ++ctx->Map.pcs[ 4 ]
          ) {
            ctx->Map.entry = CStdlibReqRealloc_PopEntry( ctx );

            if ( ctx->Map.entry.Skip ) {
              continue;
            }

            for (
              ctx->Map.rep = 0;
              ctx->Map.rep < CStdlibReqRealloc_GetRepresentativeCount( ctx );
              ++ctx->Map.rep
            ) {
              ctx->Map.skip_rep = false;
              CStdlibReqRealloc_Prepare( ctx );
              CStdlibReqRealloc_TestVariant( ctx );

              CStdlibReqRealloc_MarkRepresentatives( ctx );
            }
          }
        }
      }
    }
  }

  CStdlibReqRealloc_CheckRepresentatives( ctx );
}

/** @} */
