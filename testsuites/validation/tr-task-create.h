/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsTaskReqCreateTask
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

#ifndef _TR_TASK_CREATE_H
#define _TR_TASK_CREATE_H

#include "tx-task-create.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup RtemsTaskReqCreateTask
 *
 * @{
 */

typedef enum {
  RtemsTaskReqCreateTask_Pre_HomeScheduler_First,
  RtemsTaskReqCreateTask_Pre_HomeScheduler_Other,
  RtemsTaskReqCreateTask_Pre_HomeScheduler_NA
} RtemsTaskReqCreateTask_Pre_HomeScheduler;

typedef enum {
  RtemsTaskReqCreateTask_Pre_Free_Yes,
  RtemsTaskReqCreateTask_Pre_Free_No,
  RtemsTaskReqCreateTask_Pre_Free_NA
} RtemsTaskReqCreateTask_Pre_Free;

typedef enum {
  RtemsTaskReqCreateTask_Pre_Zombie_Task,
  RtemsTaskReqCreateTask_Pre_Zombie_None,
  RtemsTaskReqCreateTask_Pre_Zombie_NA
} RtemsTaskReqCreateTask_Pre_Zombie;

typedef enum {
  RtemsTaskReqCreateTask_Pre_Name_Valid,
  RtemsTaskReqCreateTask_Pre_Name_Invalid,
  RtemsTaskReqCreateTask_Pre_Name_NA
} RtemsTaskReqCreateTask_Pre_Name;

typedef enum {
  RtemsTaskReqCreateTask_Pre_Id_Valid,
  RtemsTaskReqCreateTask_Pre_Id_Null,
  RtemsTaskReqCreateTask_Pre_Id_NA
} RtemsTaskReqCreateTask_Pre_Id;

typedef enum {
  RtemsTaskReqCreateTask_Pre_SystemTask_Yes,
  RtemsTaskReqCreateTask_Pre_SystemTask_No,
  RtemsTaskReqCreateTask_Pre_SystemTask_NA
} RtemsTaskReqCreateTask_Pre_SystemTask;

typedef enum {
  RtemsTaskReqCreateTask_Pre_Priority_Valid,
  RtemsTaskReqCreateTask_Pre_Priority_Zero,
  RtemsTaskReqCreateTask_Pre_Priority_Invalid,
  RtemsTaskReqCreateTask_Pre_Priority_NA
} RtemsTaskReqCreateTask_Pre_Priority;

typedef enum {
  RtemsTaskReqCreateTask_Pre_StackPrep_Accepted,
  RtemsTaskReqCreateTask_Pre_StackPrep_Rejected,
  RtemsTaskReqCreateTask_Pre_StackPrep_NA
} RtemsTaskReqCreateTask_Pre_StackPrep;

typedef enum {
  RtemsTaskReqCreateTask_Pre_Timeslice_Yes,
  RtemsTaskReqCreateTask_Pre_Timeslice_No,
  RtemsTaskReqCreateTask_Pre_Timeslice_NA
} RtemsTaskReqCreateTask_Pre_Timeslice;

typedef enum {
  RtemsTaskReqCreateTask_Pre_ASR_Yes,
  RtemsTaskReqCreateTask_Pre_ASR_No,
  RtemsTaskReqCreateTask_Pre_ASR_NA
} RtemsTaskReqCreateTask_Pre_ASR;

typedef enum {
  RtemsTaskReqCreateTask_Pre_IntLvl_Zero,
  RtemsTaskReqCreateTask_Pre_IntLvl_Positive,
  RtemsTaskReqCreateTask_Pre_IntLvl_NA
} RtemsTaskReqCreateTask_Pre_IntLvl;

typedef enum {
  RtemsTaskReqCreateTask_Pre_ThreadInit_Accepted,
  RtemsTaskReqCreateTask_Pre_ThreadInit_Rejected,
  RtemsTaskReqCreateTask_Pre_ThreadInit_NA
} RtemsTaskReqCreateTask_Pre_ThreadInit;

typedef enum {
  RtemsTaskReqCreateTask_Post_Status_Ok,
  RtemsTaskReqCreateTask_Post_Status_InvAddr,
  RtemsTaskReqCreateTask_Post_Status_InvName,
  RtemsTaskReqCreateTask_Post_Status_InvPrio,
  RtemsTaskReqCreateTask_Post_Status_TooMany,
  RtemsTaskReqCreateTask_Post_Status_Rejected,
  RtemsTaskReqCreateTask_Post_Status_Unsat,
  RtemsTaskReqCreateTask_Post_Status_NA
} RtemsTaskReqCreateTask_Post_Status;

typedef enum {
  RtemsTaskReqCreateTask_Post_Name_Valid,
  RtemsTaskReqCreateTask_Post_Name_Invalid,
  RtemsTaskReqCreateTask_Post_Name_NA
} RtemsTaskReqCreateTask_Post_Name;

typedef enum {
  RtemsTaskReqCreateTask_Post_IdObj_Set,
  RtemsTaskReqCreateTask_Post_IdObj_Nop,
  RtemsTaskReqCreateTask_Post_IdObj_NA
} RtemsTaskReqCreateTask_Post_IdObj;

typedef enum {
  RtemsTaskReqCreateTask_Post_Priority_Config,
  RtemsTaskReqCreateTask_Post_Priority_NA
} RtemsTaskReqCreateTask_Post_Priority;

typedef enum {
  RtemsTaskReqCreateTask_Post_KillZombies_Yes,
  RtemsTaskReqCreateTask_Post_KillZombies_No,
  RtemsTaskReqCreateTask_Post_KillZombies_NA
} RtemsTaskReqCreateTask_Post_KillZombies;

typedef enum {
  RtemsTaskReqCreateTask_Post_Timeslice_Yes,
  RtemsTaskReqCreateTask_Post_Timeslice_No,
  RtemsTaskReqCreateTask_Post_Timeslice_NA
} RtemsTaskReqCreateTask_Post_Timeslice;

typedef enum {
  RtemsTaskReqCreateTask_Post_ASR_Yes,
  RtemsTaskReqCreateTask_Post_ASR_No,
  RtemsTaskReqCreateTask_Post_ASR_NA
} RtemsTaskReqCreateTask_Post_ASR;

typedef enum {
  RtemsTaskReqCreateTask_Post_IntLvl_Config,
  RtemsTaskReqCreateTask_Post_IntLvl_NA
} RtemsTaskReqCreateTask_Post_IntLvl;

typedef enum {
  RtemsTaskReqCreateTask_Post_StackFree_No,
  RtemsTaskReqCreateTask_Post_StackFree_NA
} RtemsTaskReqCreateTask_Post_StackFree;

/**
 * @brief Runs the parameterized test case.
 *
 * @param[in,out] tc_ctx is the Classic API task creation test context.
 */
void RtemsTaskReqCreateTask_Run( TaskCreateContext *tc_ctx );

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _TR_TASK_CREATE_H */
