/* SPDX-License-Identifier: BSD-2-Clause */

/*
 * Copyright (C) 2021, 2025 embedded brains GmbH & Co. KG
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

/**
 * @file
 *
 * @ingroup RTEMSExamplesCxx
 *
 * @brief This source file provides the application of the C++ example.
 */

#include <mutex>

#include <rtems/bspIo.h>

#include "appl-config.h"

/**
 * @defgroup RTEMSExamplesCxx C++ Example
 *
 * @ingroup Examples
 *
 * @brief This group contains an application in C++ which prints a text while
 *   it owns a std::mutex.
 *
 * The initialization task calls main(), which prints "Hello, C++ world!".  The
 * example shows that an application in C++ uses the synchronization of the
 * C++ standard library on RTEMS.
 *
 * ### Configuration
 *
 * The application configuration contains only what the example uses.  Each
 * option has its documentation in @ref RTEMSApplConfig.
 *
 * | Option | Why the example sets it |
 * | ------ | ----------------------- |
 * | #CONFIGURE_APPLICATION_DOES_NOT_NEED_CLOCK_DRIVER | No task waits for a timeout, so the example needs no clock tick. |
 * | #CONFIGURE_MAXIMUM_PROCESSORS | An SMP build of RTEMS uses up to four processors. |
 * | #CONFIGURE_MAXIMUM_TASKS | The only task is the initialization task.  The std::mutex is a self-contained object, so it needs no option of the application configuration. |
 * | #CONFIGURE_MINIMUM_TASKS_WITH_USER_PROVIDED_STORAGE | The application provides the storage of the task, so RTEMS allocates no task stack. |
 * | #CONFIGURE_MAXIMUM_FILE_DESCRIPTORS, #CONFIGURE_APPLICATION_DISABLE_FILESYSTEM | The example opens no file. |
 * | #CONFIGURE_DISABLE_NEWLIB_REENTRANCY | The task uses no state of the C library which needs a copy for each task. |
 * | #CONFIGURE_MAXIMUM_THREAD_LOCAL_STORAGE_SIZE | The storage of a task which the application provides has to hold the thread-local storage. |
 * | #CONFIGURE_RTEMS_INIT_TASKS_TABLE, #CONFIGURE_INIT_TASK_ATTRIBUTES, #CONFIGURE_INIT_TASK_INITIAL_MODES, #CONFIGURE_INIT_TASK_CONSTRUCT_STORAGE_SIZE | RTEMS constructs the initialization task in storage of the application.  The task is preemptible and may use the floating-point unit. |
 * | #CONFIGURE_IDLE_TASK_STORAGE_SIZE | The storage of the idle task is a statically allocated area. |
 */

static const char hello_world[] = "Hello, C++ world!\n";

static std::mutex mtx;

static void print(const char *str)
{
	std::lock_guard<std::mutex> guard(mtx);

	while (*str != '\0') {
		rtems_putc(*str);
		++str;
	}
}

int main(void)
{
	print(hello_world);
	return 0;
}
