/* SPDX-License-Identifier: BSD-2-Clause */

/*
 * Copyright (C) 2023, 2025 embedded brains GmbH & Co. KG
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
 * @ingroup RTEMSExamplesAda
 *
 * @brief This source file provides the application of the Ada example.
 */

/**
 * @defgroup RTEMSExamplesAda Ada Example
 *
 * @ingroup Examples
 *
 * @brief This group contains an application in Ada whose tasks print a text
 *   in a rendezvous.
 *
 * The initialization task calls main(), which runs the Ada main program
 * `Hello` of hello.adb.  The main program calls the entry `Start` of a task.
 * In the rendezvous, this task prints "Hello," and calls the entry of a
 * second task, which prints " Ada world!".  The example shows that the Ada
 * tasking of GNAT runs on RTEMS.
 *
 * The Ada runtime of GNAT uses signals.  RTEMS provides no signal delivery
 * which the runtime can use, so main.c replaces sigaction() and
 * pthread_kill() with functions which return an error.  An application which
 * aborts Ada tasks or maps processor exceptions to Ada exceptions needs
 * another solution.
 *
 * ### Configuration
 *
 * Each option has its documentation in @ref RTEMSApplConfig.
 *
 * | Option | Why the example sets it |
 * | ------ | ----------------------- |
 * | #CONFIGURE_APPLICATION_NEEDS_CLOCK_DRIVER, #CONFIGURE_MICROSECONDS_PER_TICK | The Ada runtime implements the delay statements with the clock of RTEMS.  The clock tick is 1 ms. |
 * | #CONFIGURE_APPLICATION_NEEDS_CONSOLE_DRIVER | Ada.Text_IO prints to the standard output. |
 * | #CONFIGURE_STACK_CHECKER_ENABLED | The stack checker detects a task which overflows its stack. |
 * | #CONFIGURE_UNLIMITED_OBJECTS, #CONFIGURE_UNIFIED_WORK_AREAS | The Ada runtime creates a POSIX thread, a mutex and a condition variable for each Ada task and a mutex for each protected object at run time.  The number of these objects depends on the Ada program, so RTEMS allocates them on demand from one memory area. |
 * | #CONFIGURE_MAXIMUM_USER_EXTENSIONS | The application can create up to four user extensions at run time. |
 * | #CONFIGURE_RTEMS_INIT_TASKS_TABLE, #CONFIGURE_INIT_TASK_ATTRIBUTES, #CONFIGURE_INIT_TASK_INITIAL_MODES | The initialization task runs the Ada main program.  The task is preemptible and may use the floating-point unit. |
 */

#include <errno.h>
#include <pthread.h>
#include <signal.h>

#include "appl-config.h"

/* Defined by the -Mgnat_main option of gnatmake */
extern int gnat_main(int argc, char **argv, char **envp);

/*
 * Unfortunately, the Ada runtime library support for RTEMS uses signals.  This
 * is something which should be change if Ada is used in a serious application.
 * The sigaction() is used by __gnat_install_handler().  The pthread_kill() is
 * used by System.Task_Primitives.Operations.Abort_Task().
 */

int sigaction(int sig, const struct sigaction *restrict act, struct sigaction *restrict oact)
{
	(void)sig;
	(void)act;
	(void)oact;
	errno = EINVAL;
	return -1;
}

int pthread_kill(pthread_t thread, int sig)
{
	(void)thread;
	(void)sig;
	return EINVAL;
}

int main(void)
{
	return gnat_main(0, NULL, NULL);
}
