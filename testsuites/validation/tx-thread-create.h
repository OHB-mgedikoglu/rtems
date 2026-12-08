/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This header file provides the functions to test the thread
 *   initialization.
 *
 * The thread creation test framework validates directives which create a
 * thread, for example rtems_task_create(), rtems_task_construct(), or
 * pthread_create().  A test case validates a directive with these steps:
 *
 * - Embed a ThreadCreateContext in the context of the test case.
 *
 * - In the setup, set the handlers, the status converter, and the
 *   capabilities, then call ThreadCreateInitialize().
 *
 * - The create handler creates a thread with the attributes of the request
 *   through the directive under test.  The thread shall call
 *   ThreadCreateBody() once.  The handler sets the stack area which the
 *   directive call provided to the thread.  The handler returns the status of
 *   the directive built with STATUS_BUILD().  Use TQConvertStatusPOSIX() as the
 *   status converter of a POSIX directive and TQConvertStatusClassic() for a
 *   Classic API directive.
 *
 * - The destroy handler removes the thread after ThreadCreateBody() returned.
 *
 * - In a test action, call a reusable test run, for example
 *   ScoreThreadReqInitialize_Run(), once for each delegation of the
 *   directive.  Call ThreadCreateDestroy() after the test run.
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

#ifndef _TX_THREAD_CREATE_H
#define _TX_THREAD_CREATE_H

#include "tx-support.h"

#include <rtems/score/priority.h>
#include <rtems/score/status.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @addtogroup RTEMSTestSuitesValidation
 *
 * @{
 */

struct _Scheduler_Control;

/**
 * @brief This structure provides the attributes of a thread to create.
 */
typedef struct {
  /**
   * @brief This member specifies the priority of the thread in the numbering
   *   of the home scheduler of the thread.
   *
   * The runner sets the priority before each create handler call.  A create
   * handler of a directive which takes the priority from another source,
   * for example the calling thread, sets the member to that priority.
   */
  Priority_Control priority;

  /**
   * @brief This member specifies the home scheduler of the thread.
   *
   * A create handler of a directive which takes the home scheduler from the
   * calling thread moves the calling thread to this scheduler for the
   * directive call.
   */
  const struct _Scheduler_Control *scheduler;

  /**
   * @brief This member specifies the object name of the thread.
   *
   * A create handler of a directive which cannot specify the object name sets
   * the member to the object name which the directive uses.
   */
  uint32_t name;

  /**
   * @brief This member is true, if the thread shall have a floating-point
   *   context.
   */
  bool floating_point;

  /**
   * @brief This member is true, if the thread shall be preemptible.
   */
  bool preemptible;

  /**
   * @brief This member is true, if the thread shall start with a positive
   *   interrupt level.
   */
  bool interrupts_disabled;
} ThreadCreateRequest;

/**
 * @brief This structure provides what the created thread observed in
 *   ThreadCreateBody().
 */
typedef struct {
  /**
   * @brief This member is true, if ThreadCreateBody() ran.
   */
  bool ran;

  /**
   * @brief This member contains the priority of the thread.
   */
  Priority_Control priority;

  /**
   * @brief This member contains the home scheduler of the thread.
   */
  const struct _Scheduler_Control *home_scheduler;

  /**
   * @brief This member is true, if the home scheduler node of the thread is
   *   the scheduler node of the thread which belongs to its home scheduler.
   */
  bool home_scheduler_node;

  /**
   * @brief This member contains the floating-point indicator of the thread.
   */
  bool floating_point;

  /**
   * @brief This member contains the preemptible indicator of the thread.
   */
  bool preemptible;

  /**
   * @brief This member contains the interrupt level of the thread.
   */
  uint32_t isr_level;

  /**
   * @brief This member contains the value of an initialized thread-local
   *   object.
   */
  int tls_data;

  /**
   * @brief This member contains the value of a zero-initialized thread-local
   *   object.
   */
  int tls_bss;

  /**
   * @brief This member contains the begin of the stack of the thread.
   */
  const void *stack_begin;

  /**
   * @brief This member contains the size of the stack of the thread.
   */
  size_t stack_size;

  /**
   * @brief This member contains the address of an object on the stack of the
   *   thread.
   */
  const void *stack_object;

  /**
   * @brief This member contains the address of the initialized thread-local
   *   object.
   */
  const void *tls_object;

  /**
   * @brief This member contains the address of the floating-point context of
   *   the thread, or NULL if the thread has none.
   */
  const void *fp_context;

  /**
   * @brief This member contains the result of the floating-point calculation
   *   of the thread.
   *
   * A thread which is not a floating-point thread does not calculate.
   */
  double floating_point_result;
} ThreadCreateObservation;

/**
 * @brief This constant is the result of the floating-point calculation of a
 *   floating-point thread.
 */
#define THREAD_CREATE_FLOATING_POINT_RESULT 7.5

/**
 * @brief This structure provides the context of a thread creation test.
 */
typedef struct ThreadCreateContext {
  /**
   * @brief This member specifies the handler which creates the thread with
   *   the attributes of ThreadCreateContext::request.
   *
   * The handler returns the status of the directive built with
   * STATUS_BUILD().
   */
  Status_Control ( *create )( struct ThreadCreateContext *ctx );

  /**
   * @brief This member specifies the handler which removes the thread which
   *   the create handler created.
   */
  void ( *destroy )( struct ThreadCreateContext *ctx );

  /**
   * @brief This member specifies the handler which returns the count of free
   *   stack areas which the create handler can use.
   *
   * A stack area which the caller of the directive provides is a free stack
   * area until a thread uses it.
   */
  size_t ( *get_free_stacks )( struct ThreadCreateContext *ctx );

  /**
   * @brief This member specifies the status converter of the directive.
   */
  Status_Control ( *convert_status )( Status_Control status );

  /**
   * @brief This member is true, if the directive can create a thread without
   *   a floating-point context.
   */
  bool can_disable_floating_point;

  /**
   * @brief This member is true, if the directive can create a thread which
   *   is not preemptible.
   */
  bool can_disable_preemption;

  /**
   * @brief This member is true, if the directive can create a thread with a
   *   positive interrupt level.
   */
  bool can_disable_interrupts;

  /**
   * @brief This member contains the identifier of the runner task.
   */
  rtems_id runner_id;

  /**
   * @brief This member contains the request of the next create handler call.
   */
  ThreadCreateRequest request;

  /**
   * @brief This member contains the begin of the stack area which the last
   *   directive call provided to the thread.
   */
  const void *stack_area_begin;

  /**
   * @brief This member contains the size of the stack area which the last
   *   directive call provided to the thread.
   */
  size_t stack_area_size;

  /**
   * @brief This member contains what the created thread observed.
   */
  ThreadCreateObservation observation;
} ThreadCreateContext;

/**
 * @brief Initializes the thread creation test context.
 *
 * @param[out] ctx is the thread creation test context.
 */
void ThreadCreateInitialize( ThreadCreateContext *ctx );

/**
 * @brief Destroys the thread creation test context.
 *
 * @param[in, out] ctx is the thread creation test context.
 */
void ThreadCreateDestroy( ThreadCreateContext *ctx );

/**
 * @brief Resets the observation of the thread creation test context.
 *
 * @param[in, out] ctx is the thread creation test context.
 */
void ThreadCreateReset( ThreadCreateContext *ctx );

/**
 * @brief Records the observation of the created thread and signals the
 *   runner task.
 *
 * The thread which the create handler created shall call this function once.
 *
 * @param[in, out] ctx is the thread creation test context.
 */
void ThreadCreateBody( ThreadCreateContext *ctx );

/**
 * @brief Waits until the created thread called ThreadCreateBody().
 *
 * @param[in, out] ctx is the thread creation test context.
 */
void ThreadCreateWait( ThreadCreateContext *ctx );

/**
 * @brief Gets the value of the initialized thread-local object of
 *   ThreadCreateBody().
 *
 * @return Returns the initial value of the thread-local object.
 */
int ThreadCreateExpectedTLSData( void );

/**
 * @brief Checks if the thread initialization accepts the attributes.
 *
 * @param scheduler is the home scheduler of the thread.
 *
 * @param preemptible is true, if the thread is preemptible.
 *
 * @param interrupts_disabled is true, if the thread starts with a positive
 *   interrupt level.
 *
 * @return Returns true, if the thread initialization accepts the attributes,
 *   otherwise false.
 */
bool ThreadCreateIsAccepted(
  const struct _Scheduler_Control *scheduler,
  bool                             preemptible,
  bool                             interrupts_disabled
);

/**
 * @brief Checks if the scheduler supports the no-preempt mode.
 *
 * @param scheduler is the scheduler to check.
 *
 * @return Returns true, if the scheduler supports the no-preempt mode,
 *   otherwise false.
 */
bool ThreadCreateIsNonPreemptModeSupported(
  const struct _Scheduler_Control *scheduler
);

/**
 * @brief Checks if the system needs inter-processor interrupts.
 *
 * @return Returns true, if the system needs inter-processor interrupts,
 *   otherwise false.
 */
bool ThreadCreateNeedsIPIs( void );

/**
 * @brief Checks if the CPU port enables the robust thread dispatching.
 *
 * @return Returns true, if the CPU port enables the robust thread
 *   dispatching, otherwise false.
 */
bool ThreadCreateHasRobustDispatch( void );

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _TX_THREAD_CREATE_H */
