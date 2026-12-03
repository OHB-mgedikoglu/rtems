/* SPDX-License-Identifier: BSD-2-Clause */

/*
 * Copyright (C) 2020, 2025 embedded brains GmbH & Co. KG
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
 * @ingroup RTEMSExamplesBase
 *
 * @brief This header file provides the configuration of the basic example.
 */

#ifndef APPL_CONFIG_H
#define APPL_CONFIG_H

#include <rtems.h>

/**
 * @defgroup RTEMSExamplesBase Basic example
 *
 * @ingroup Examples
 *
 * @brief This group contains the basic example application.
 */

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define APPL_NAME "EXAMPLE"

int main(void);

/* No task of the example waits for a timeout, so it needs no clock tick. */
#define CONFIGURE_APPLICATION_DOES_NOT_NEED_CLOCK_DRIVER

/* An SMP build of RTEMS runs the example on up to four processors. */
#define CONFIGURE_MAXIMUM_PROCESSORS 4

/* The tasks are the initialization task and the message consumer task. */
#define CONFIGURE_MAXIMUM_TASKS 2

/* The application provides the storage of each task. */
#define CONFIGURE_MINIMUM_TASKS_WITH_USER_PROVIDED_STORAGE CONFIGURE_MAXIMUM_TASKS

#define CONFIGURE_MAXIMUM_MESSAGE_QUEUES 1

#define CONFIGURE_MAXIMUM_SEMAPHORES 1

/* The example opens no file. */
#define CONFIGURE_MAXIMUM_FILE_DESCRIPTORS 0

#define CONFIGURE_APPLICATION_DISABLE_FILESYSTEM

#define CONFIGURE_DISABLE_NEWLIB_REENTRANCY

#define CONFIGURE_MAXIMUM_THREAD_LOCAL_STORAGE_SIZE RTEMS_ALIGN_UP(64, RTEMS_TASK_STORAGE_ALIGNMENT)

#define CONFIGURE_RTEMS_INIT_TASKS_TABLE

#define CONFIGURE_INIT_TASK_ATTRIBUTES RTEMS_FLOATING_POINT

/* The initialization task is preemptible, like the message consumer task. */
#define CONFIGURE_INIT_TASK_INITIAL_MODES RTEMS_DEFAULT_MODES

#define CONFIGURE_INIT_TASK_CONSTRUCT_STORAGE_SIZE \
	RTEMS_TASK_STORAGE_SIZE(2 * CONFIGURE_MAXIMUM_THREAD_LOCAL_STORAGE_SIZE + RTEMS_MINIMUM_STACK_SIZE,                  \
				CONFIGURE_INIT_TASK_ATTRIBUTES)

#define CONFIGURE_IDLE_TASK_STORAGE_SIZE (CONFIGURE_MAXIMUM_THREAD_LOCAL_STORAGE_SIZE + RTEMS_MINIMUM_STACK_SIZE)

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* APPL_CONFIG_H */
