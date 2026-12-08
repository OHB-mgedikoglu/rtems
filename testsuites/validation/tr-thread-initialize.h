/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup ScoreThreadReqInitialize
 */

/*
 * Copyright (C) 2020, 2026 embedded brains GmbH & Co. KG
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

#ifndef _TR_THREAD_INITIALIZE_H
#define _TR_THREAD_INITIALIZE_H

#include "tx-thread-create.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup ScoreThreadReqInitialize
 *
 * @{
 */

typedef enum {
  ScoreThreadReqInitialize_Pre_FPContext_Dedicated,
  ScoreThreadReqInitialize_Pre_FPContext_None,
  ScoreThreadReqInitialize_Pre_FPContext_NA
} ScoreThreadReqInitialize_Pre_FPContext;

typedef enum {
  ScoreThreadReqInitialize_Pre_RobustDispatch_Yes,
  ScoreThreadReqInitialize_Pre_RobustDispatch_No,
  ScoreThreadReqInitialize_Pre_RobustDispatch_NA
} ScoreThreadReqInitialize_Pre_RobustDispatch;

typedef enum {
  ScoreThreadReqInitialize_Pre_IPI_Needed,
  ScoreThreadReqInitialize_Pre_IPI_NotNeeded,
  ScoreThreadReqInitialize_Pre_IPI_NA
} ScoreThreadReqInitialize_Pre_IPI;

typedef enum {
  ScoreThreadReqInitialize_Pre_Scheduler_First,
  ScoreThreadReqInitialize_Pre_Scheduler_Other,
  ScoreThreadReqInitialize_Pre_Scheduler_NA
} ScoreThreadReqInitialize_Pre_Scheduler;

typedef enum {
  ScoreThreadReqInitialize_Pre_NonPreempt_Supported,
  ScoreThreadReqInitialize_Pre_NonPreempt_Unsupported,
  ScoreThreadReqInitialize_Pre_NonPreempt_NA
} ScoreThreadReqInitialize_Pre_NonPreempt;

typedef enum {
  ScoreThreadReqInitialize_Pre_FloatingPoint_Yes,
  ScoreThreadReqInitialize_Pre_FloatingPoint_No,
  ScoreThreadReqInitialize_Pre_FloatingPoint_NA
} ScoreThreadReqInitialize_Pre_FloatingPoint;

typedef enum {
  ScoreThreadReqInitialize_Pre_Preempt_Yes,
  ScoreThreadReqInitialize_Pre_Preempt_No,
  ScoreThreadReqInitialize_Pre_Preempt_NA
} ScoreThreadReqInitialize_Pre_Preempt;

typedef enum {
  ScoreThreadReqInitialize_Pre_IntLvl_Zero,
  ScoreThreadReqInitialize_Pre_IntLvl_Positive,
  ScoreThreadReqInitialize_Pre_IntLvl_NA
} ScoreThreadReqInitialize_Pre_IntLvl;

typedef enum {
  ScoreThreadReqInitialize_Pre_CreateExt_Ok,
  ScoreThreadReqInitialize_Pre_CreateExt_Error,
  ScoreThreadReqInitialize_Pre_CreateExt_NA
} ScoreThreadReqInitialize_Pre_CreateExt;

typedef enum {
  ScoreThreadReqInitialize_Post_Status_Ok,
  ScoreThreadReqInitialize_Post_Status_Unsat,
  ScoreThreadReqInitialize_Post_Status_NA
} ScoreThreadReqInitialize_Post_Status;

typedef enum {
  ScoreThreadReqInitialize_Post_Object_Open,
  ScoreThreadReqInitialize_Post_Object_Closed,
  ScoreThreadReqInitialize_Post_Object_NA
} ScoreThreadReqInitialize_Post_Object;

typedef enum {
  ScoreThreadReqInitialize_Post_Free_Yes,
  ScoreThreadReqInitialize_Post_Free_No,
  ScoreThreadReqInitialize_Post_Free_NA
} ScoreThreadReqInitialize_Post_Free;

typedef enum {
  ScoreThreadReqInitialize_Post_Priority_Request,
  ScoreThreadReqInitialize_Post_Priority_NA
} ScoreThreadReqInitialize_Post_Priority;

typedef enum {
  ScoreThreadReqInitialize_Post_HomeScheduler_Request,
  ScoreThreadReqInitialize_Post_HomeScheduler_NA
} ScoreThreadReqInitialize_Post_HomeScheduler;

typedef enum {
  ScoreThreadReqInitialize_Post_FloatingPoint_Context,
  ScoreThreadReqInitialize_Post_FloatingPoint_None,
  ScoreThreadReqInitialize_Post_FloatingPoint_NA
} ScoreThreadReqInitialize_Post_FloatingPoint;

typedef enum {
  ScoreThreadReqInitialize_Post_FPThread_Yes,
  ScoreThreadReqInitialize_Post_FPThread_No,
  ScoreThreadReqInitialize_Post_FPThread_NA
} ScoreThreadReqInitialize_Post_FPThread;

typedef enum {
  ScoreThreadReqInitialize_Post_Preempt_Yes,
  ScoreThreadReqInitialize_Post_Preempt_No,
  ScoreThreadReqInitialize_Post_Preempt_NA
} ScoreThreadReqInitialize_Post_Preempt;

typedef enum {
  ScoreThreadReqInitialize_Post_IntLvl_Zero,
  ScoreThreadReqInitialize_Post_IntLvl_Positive,
  ScoreThreadReqInitialize_Post_IntLvl_NA
} ScoreThreadReqInitialize_Post_IntLvl;

typedef enum {
  ScoreThreadReqInitialize_Post_TLS_Initialized,
  ScoreThreadReqInitialize_Post_TLS_NA
} ScoreThreadReqInitialize_Post_TLS;

typedef enum {
  ScoreThreadReqInitialize_Post_Stack_Used,
  ScoreThreadReqInitialize_Post_Stack_Freed,
  ScoreThreadReqInitialize_Post_Stack_NA
} ScoreThreadReqInitialize_Post_Stack;

typedef enum {
  ScoreThreadReqInitialize_Post_CreateNew_All,
  ScoreThreadReqInitialize_Post_CreateNew_UpToFailing,
  ScoreThreadReqInitialize_Post_CreateNew_Nop,
  ScoreThreadReqInitialize_Post_CreateNew_NA
} ScoreThreadReqInitialize_Post_CreateNew;

typedef enum {
  ScoreThreadReqInitialize_Post_DeleteNew_All,
  ScoreThreadReqInitialize_Post_DeleteNew_Nop,
  ScoreThreadReqInitialize_Post_DeleteNew_NA
} ScoreThreadReqInitialize_Post_DeleteNew;

/**
 * @brief Runs the parameterized test case.
 *
 * @param[in,out] tc_ctx is the thread creation test context.
 */
void ScoreThreadReqInitialize_Run( ThreadCreateContext *tc_ctx );

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _TR_THREAD_INITIALIZE_H */
