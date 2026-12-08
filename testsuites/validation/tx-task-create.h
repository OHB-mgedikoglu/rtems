/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This header file provides the functions to test the Classic API
 *   task creation.
 *
 * TaskCreateInitialize() sets the handlers of the embedded thread creation
 * test context.  They map the request to a task configuration, call the
 * create handler of the Classic API task creation test context, and start the
 * task.  The free stack handler returns the count of free task storage areas
 * of the task stack allocator.  A test case which provides the task storage
 * overrides it after the call.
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

#ifndef _TX_TASK_CREATE_H
#define _TX_TASK_CREATE_H

#include "tx-thread-create.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup RTEMSTestSuitesValidation
 *
 * @{
 */

/**
 * @brief This structure provides the context of a Classic API task creation
 *   test.
 */
typedef struct TaskCreateContext {
  /**
   * @brief This member contains the thread creation test context.
   */
  ThreadCreateContext thread;

  /**
   * @brief This member specifies the handler which creates a task with the
   *   task configuration through the directive under test.
   *
   * The handler returns the status of the directive.  It sets the stack area
   * of the thread creation test context to the stack area which the
   * directive call provided.
   */
  rtems_status_code ( *create )(
    struct TaskCreateContext *ctx,
    const rtems_task_config  *config,
    rtems_id                 *id
  );

  /**
   * @brief This member references the task configuration on which the create
   *   handler of the thread creation test context bases the task
   *   configuration of its directive call.
   *
   * The handler replaces the name, the initial priority, the preemption mode,
   * the interrupt level, and the floating-point attribute by the request.  If
   * the member is NULL, then the handler starts with a zero-initialized task
   * configuration.
   */
  const rtems_task_config *config;

  /**
   * @brief This member contains the identifier of the task which the handlers
   *   of the thread creation test context created.
   */
  rtems_id thread_id;

  /**
   * @brief This member is true, if the create handler shall provide a task
   *   stack which the task stack preparation of the directive rejects.
   *
   * The Classic API task creation runner sets this member before each create
   * handler call.
   */
  bool reject_stack;

  /**
   * @brief This member contains the status of the directive if it rejects the
   *   task stack.
   */
  rtems_status_code stack_status;
} TaskCreateContext;

/**
 * @brief Initializes the Classic API task creation test context.
 *
 * @param[out] ctx is the Classic API task creation test context.
 */
void TaskCreateInitialize( TaskCreateContext *ctx );

/**
 * @brief Checks if the attributes of the task configuration specify a task
 *   with a floating-point context.
 *
 * @param attributes are the attributes of the task configuration.
 *
 * @return Returns true, if the task has a floating-point context, otherwise
 *   false.
 */
bool TaskCreateIsFloatingPoint( rtems_attribute attributes );

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _TX_TASK_CREATE_H */
