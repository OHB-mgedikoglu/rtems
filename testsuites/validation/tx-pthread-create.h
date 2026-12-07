/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This header file provides the functions to test the POSIX thread
 *   creation.
 *
 * PthreadCreateInitialize() sets the handlers of the embedded thread creation
 * test context.  They map the request to a POSIX thread attributes object,
 * call pthread_create(), and end the created thread.  The free stack handler
 * counts the stack buffer of the attributes object as a stack.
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

#ifndef _TX_PTHREAD_CREATE_H
#define _TX_PTHREAD_CREATE_H

#include <pthread.h>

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
 * @brief This structure provides the context of a POSIX thread creation test.
 */
typedef struct {
  /**
   * @brief This member contains the thread creation test context.
   */
  ThreadCreateContext thread;

  /**
   * @brief This member references the attributes object on which the create
   *   handler of the thread creation test context bases the attributes object
   *   of its pthread_create() call.
   *
   * The handler replaces the priority by the request, if the attributes
   * object specifies the explicit scheduling.  If the member is NULL, then the
   * handler uses the default attributes.
   */
  const pthread_attr_t *attr;

  /**
   * @brief This member contains the identifier of the thread which the
   *   handlers of the thread creation test context created.
   */
  pthread_t thread_id;

  /**
   * @brief This member is true, if the thread created by the create handler
   *   is detached.
   */
  bool detached;

  /**
   * @brief This member is true, if the thread created by the create handler
   *   uses the stack buffer of the attributes object.
   */
  bool stack_buffer_in_use;
} PthreadCreateContext;

/**
 * @brief Initializes the POSIX thread creation test context.
 *
 * @param[out] ctx is the POSIX thread creation test context.
 */
void PthreadCreateInitialize( PthreadCreateContext *ctx );

/**
 * @brief Gets the count of inactive POSIX thread objects.
 *
 * @return Returns the count of inactive POSIX thread objects.
 */
size_t PthreadCreateCountInactiveThreads( void );

/**
 * @brief Waits until the system reclaimed all POSIX thread objects.
 *
 * A detached thread may still terminate on another processor.
 */
void PthreadCreateReclaimThreads( void );

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _TX_PTHREAD_CREATE_H */
