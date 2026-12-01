/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup AcfgReqFatalStackCheckerSwitchStackPointerSmp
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

#include <rtems.h>
#include <string.h>
#include <rtems/bspIo.h>
#include <rtems/stackchkimpl.h>
#include <rtems/sysinit.h>
#include <rtems/test-info.h>
#include <rtems/test-support.h>
#include <rtems/testopts.h>
#include <rtems/score/atomic.h>
#include <rtems/score/threadimpl.h>

#include "tx-support.h"

#include <rtems/test.h>

/**
 * @defgroup AcfgReqFatalStackCheckerSwitchStackPointerSmp \
 *   spec:/acfg/req/fatal-stack-checker-switch-stack-pointer-smp
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This validation test suite contains a test case which triggers the
 *   fatal error of the RTEMS_FATAL_SOURCE_STACK_CHECKER fatal source with the
 *   object name of the thread as the fatal code.
 *
 * The task replaces its allocated stack area by an area which does not contain
 * its stack pointer and suspends itself. The idle thread resumes the task. The
 * thread switch from the idle thread to the task triggers the fatal error.
 *
 * @{
 */

static void FatalErrorTestCase(
  rtems_fatal_source source,
  rtems_fatal_code   code
)
{
  T_eq_int( source, RTEMS_FATAL_SOURCE_STACK_CHECKER );
  T_eq_ulong( code, rtems_build_name( 'T', 'A', 'S', 'K' ) );
}

static RTEMS_ALIGNED( RTEMS_TASK_STORAGE_ALIGNMENT ) char task_storage
  [ RTEMS_TASK_STORAGE_SIZE(
    TEST_MAXIMUM_TLS_SIZE + RTEMS_MINIMUM_STACK_SIZE,
    RTEMS_DEFAULT_ATTRIBUTES
  ) ];

static const rtems_task_config task_config = {
  .name = rtems_build_name( 'T', 'A', 'S', 'K' ),
  .initial_priority = 1,
  .storage_area = task_storage,
  .storage_size = sizeof( task_storage ),
  .maximum_thread_local_storage_size = TEST_MAXIMUM_TLS_SIZE,
  .initial_modes = RTEMS_DEFAULT_MODES,
  .attributes = RTEMS_DEFAULT_ATTRIBUTES
};

static rtems_id task_id;

#define AREA_SIZE 1024

static RTEMS_ALIGNED( CPU_STACK_ALIGNMENT ) uint8_t area[ AREA_SIZE ];

/*
 * Replace the allocated stack area of the task by an area which does not
 * contain the stack pointer.  The area holds the pattern of the stack
 * checker, so that only the check of the stack pointer fails.
 */
static void Arrange( void )
{
  Thread_Control *executing;
  Stack_Control   stack;

  executing = _Thread_Get_executing();
  stack.area = area;
  stack.size = sizeof( area );
  memcpy(
    _Stack_check_Get_pattern( &stack ),
    _Stack_check_Get_pattern( &executing->Start.Initial_stack ),
    STACK_CHECK_PATTERN_SIZE
  );
  executing->Start.Initial_stack = stack;
}

static void *ResumeTheTask( uintptr_t ignored )
{
  (void) ignored;

  while ( true ) {
    (void) rtems_task_resume( task_id );
  }

  return NULL;
}

#define CONFIGURE_IDLE_TASK_BODY ResumeTheTask

static void TaskBody( rtems_task_argument arg )
{
  (void) arg;
  Arrange();
  (void) rtems_task_suspend( RTEMS_SELF );
}

static void ConstructAndStartTask( void )
{
  rtems_status_code sc;

  sc = rtems_task_construct( &task_config, &task_id );
  T_quiet_rsc_success( sc );

  sc = rtems_task_start( task_id, TaskBody, 0 );
  T_quiet_rsc_success( sc );
}

RTEMS_SYSINIT_ITEM(
  ConstructAndStartTask,
  RTEMS_SYSINIT_LAST,
  RTEMS_SYSINIT_ORDER_MIDDLE
);

#define CONFIGURE_APPLICATION_DOES_NOT_NEED_CLOCK_DRIVER

#define CONFIGURE_STACK_CHECKER_ENABLED

#define CONFIGURE_MAXIMUM_TASKS 1

#define CONFIGURE_MINIMUM_TASKS_WITH_USER_PROVIDED_STORAGE 1

#define CONFIGURE_IDLE_TASK_STORAGE_SIZE \
  ( TEST_MAXIMUM_TLS_SIZE + RTEMS_MINIMUM_STACK_SIZE )

static rtems_fatal_source fatal_error_test_source;

static rtems_fatal_code fatal_error_test_code;

T_TEST_CASE( AcfgReqFatalStackCheckerSwitchStackPointerSmp )
{
  FatalErrorTestCase( fatal_error_test_source, fatal_error_test_code );
}

const char rtems_test_name[] = "AcfgReqFatalStackCheckerSwitchStackPointerSmp";

static char fatal_error_test_buffer[ 512 ];

static const T_action fatal_error_test_actions[] = { T_report_hash_sha256 };

static const T_config fatal_error_test_config = {
  .name = rtems_test_name,
  .buf = fatal_error_test_buffer,
  .buf_size = sizeof( fatal_error_test_buffer ),
  .putchar = rtems_put_char,
  .verbosity = RTEMS_TEST_VERBOSITY,
#if defined( CONFIGURE_APPLICATION_NEEDS_CLOCK_DRIVER )
  .now = T_now_clock,
#else
  .now = T_now_tick,
#endif
  .allocate = T_memory_allocate,
  .deallocate = T_memory_deallocate,
  .action_count = T_ARRAY_SIZE( fatal_error_test_actions ),
  .actions = fatal_error_test_actions
};

static bool fatal_error_test_initialized;

static void FatalErrorTestInitialize( void )
{
  if ( !fatal_error_test_initialized ) {
    fatal_error_test_initialized = true;
    rtems_test_begin( rtems_test_name, TEST_STATE );
    T_register();
    T_run_initialize( &fatal_error_test_config );
  }
}

static Atomic_Uint fatal_error_test_counter;

static void FatalErrorTestExtension(
  rtems_fatal_source source,
  bool               always_set_to_false,
  rtems_fatal_code   code
)
{
  rtems_fatal_code exit_code;

  (void) always_set_to_false;

  if ( source == RTEMS_FATAL_SOURCE_EXIT ) {
    return;
  }

  if (
    _Atomic_Fetch_add_uint(
      &fatal_error_test_counter,
      1,
      ATOMIC_ORDER_RELAXED
    ) != 0
  ) {
    return;
  }

  fatal_error_test_source = source;
  fatal_error_test_code = code;
  FatalErrorTestInitialize();
  T_make_runner();
  T_run_all();

  if ( T_run_finalize() ) {
    rtems_test_end( rtems_test_name );
    exit_code = 0;
  } else {
    exit_code = 1;
  }

  rtems_fatal( RTEMS_FATAL_SOURCE_EXIT, exit_code );
}

RTEMS_SYSINIT_ITEM(
  FatalErrorTestInitialize,
  RTEMS_SYSINIT_BSP_EARLY,
  RTEMS_SYSINIT_ORDER_FIRST
);

#if !defined( CONFIGURE_MAXIMUM_FILE_DESCRIPTORS )
#define CONFIGURE_MAXIMUM_FILE_DESCRIPTORS 0

#define CONFIGURE_APPLICATION_DISABLE_FILESYSTEM
#endif

#define CONFIGURE_DISABLE_NEWLIB_REENTRANCY

#ifdef FATAL_ERROR_TEST_INITIAL_EXTENSION
#define OPTIONAL_FATAL_ERROR_TEST_INITIAL_EXTENSION \
  FATAL_ERROR_TEST_INITIAL_EXTENSION,
#else
#define OPTIONAL_FATAL_ERROR_TEST_INITIAL_EXTENSION
#endif

#define CONFIGURE_INITIAL_EXTENSIONS           \
  OPTIONAL_FATAL_ERROR_TEST_INITIAL_EXTENSION{ \
    .fatal = FatalInitialExtension             \
  },                                           \
  {                                            \
    .fatal = FatalErrorTestExtension           \
  }

#if !defined( CONFIGURE_RTEMS_INIT_TASKS_TABLE )

#define CONFIGURE_IDLE_TASK_INITIALIZES_APPLICATION

#if !defined( CONFIGURE_IDLE_TASK_BODY )

#define CONFIGURE_IDLE_TASK_BODY IdleBody

void *IdleBody( uintptr_t ignored )
{
  (void) ignored;

  rtems_fatal( RTEMS_FATAL_SOURCE_EXIT, 1 );
}

#endif /* CONFIGURE_IDLE_TASK_BODY */

#endif /* CONFIGURE_IDLE_TASK_INITIALIZES_APPLICATION */

#define CONFIGURE_INIT

#include <rtems/confdefs.h>

/** @} */
