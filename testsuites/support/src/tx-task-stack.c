/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This source file contains the implementation of the task stack
 *   allocator of the validation test suites.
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <rtems/test-support.h>

#include <rtems/chain.h>
#include <rtems/test.h>

static rtems_chain_control free_task_storage =
  RTEMS_CHAIN_INITIALIZER_EMPTY( free_task_storage );

static bool task_storage_is_initialized;

static const void *last_stack_begin;

static size_t last_stack_size;

static size_t deallocate_count;

/*
 * The allocator provides the stack of the Classic API initialization task
 * before the task runs, where the application configuration defines its task
 * stack size.
 */
static void InitializeTaskStorage( void )
{
  if ( !task_storage_is_initialized ) {
    task_storage_is_initialized = true;
    rtems_chain_initialize(
      &free_task_storage,
      test_task_storage,
      test_task_storage_count,
      test_task_storage_size
    );
  }
}

void *test_task_stack_allocate( size_t size )
{
  void *stack;

  if ( size > test_task_storage_size ) {
    return NULL;
  }

  T_quiet_ge_sz( size, test_task_stack_minimum_size );
  InitializeTaskStorage();
  stack = rtems_chain_get_unprotected( &free_task_storage );

  if ( stack != NULL ) {
    last_stack_begin = stack;
    last_stack_size = size;
  }

  return stack;
}

void test_task_stack_deallocate( void *stack )
{
  rtems_chain_node *node;

  /* The stack checker overwrites the start of the stack area */
  node = stack;
  rtems_chain_set_off_chain( node );
  rtems_chain_append_unprotected( &free_task_storage, node );
  ++deallocate_count;
}

size_t test_task_stack_deallocate_count( void )
{
  return deallocate_count;
}

size_t test_task_stack_free_count( void )
{
  const rtems_chain_node *node;
  size_t                  count;

  InitializeTaskStorage();
  count = 0;
  node = rtems_chain_immutable_first( &free_task_storage );

  while ( !rtems_chain_is_tail( &free_task_storage, node ) ) {
    ++count;
    node = rtems_chain_immutable_next( node );
  }

  return count;
}

void test_task_stack_get_last( const void **begin, size_t *size )
{
  *begin = last_stack_begin;
  *size = last_stack_size;
}
