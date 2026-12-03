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
 * @brief This source file provides the application of the basic example.
 */

#include <assert.h>

#include <rtems.h>
#include <rtems/bspIo.h>

#include "appl-config.h"

/**
 * @defgroup RTEMSExamplesBase Basic Example
 *
 * @ingroup Examples
 *
 * @brief This group contains an application which passes a text from one task
 *   to another through a message queue.
 *
 * Start your own application from this example.
 *
 * ### How it works
 *
 * @image html example-sequence.svg "Basic example on one processor"
 *
 * The initialization task sends the text "Hello, world!" to the message queue,
 * one character in each message.  The queue holds up to four messages.  The
 * initialization task therefore waits on a counting semaphore while four
 * characters are pending.  The consumer task msg_task() receives each
 * character, prints it with rtems_putc() and releases the semaphore.  In an
 * SMP configuration, the consumer task runs on another processor at the same
 * time.
 *
 * The application provides the storage of the consumer task and of the message
 * queue.  RTEMS therefore allocates no memory for them at run time.
 *
 * The initialization task prints a begin line before and an end line after
 * the output of main(), because the test runner of RTEMS needs them.  Remove
 * the two printk() calls in appl-config.c from your own application.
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
 * | #CONFIGURE_MAXIMUM_TASKS | The tasks are the initialization task and the consumer task. |
 * | #CONFIGURE_MINIMUM_TASKS_WITH_USER_PROVIDED_STORAGE | The application provides the storage of both tasks, so RTEMS allocates no task stack. |
 * | #CONFIGURE_MAXIMUM_MESSAGE_QUEUES | The example uses one message queue. |
 * | #CONFIGURE_MAXIMUM_SEMAPHORES | The example uses one semaphore. |
 * | #CONFIGURE_MAXIMUM_FILE_DESCRIPTORS, #CONFIGURE_APPLICATION_DISABLE_FILESYSTEM | The example opens no file. |
 * | #CONFIGURE_DISABLE_NEWLIB_REENTRANCY | The tasks use no state of the C library which needs a copy for each task. |
 * | #CONFIGURE_MAXIMUM_THREAD_LOCAL_STORAGE_SIZE | The storage of a task which the application provides has to hold the thread-local storage. |
 * | #CONFIGURE_RTEMS_INIT_TASKS_TABLE, #CONFIGURE_INIT_TASK_ATTRIBUTES, #CONFIGURE_INIT_TASK_INITIAL_MODES, #CONFIGURE_INIT_TASK_CONSTRUCT_STORAGE_SIZE | RTEMS constructs the initialization task in storage of the application.  The task is preemptible and may use the floating-point unit. |
 * | #CONFIGURE_IDLE_TASK_STORAGE_SIZE | The storage of the idle task is a statically allocated area. |
 *
 * ### Try a change
 *
 * Set #CONFIGURE_MAXIMUM_MESSAGE_QUEUES to 0 and run the example again.
 * rtems_message_queue_construct() then returns ::RTEMS_TOO_MANY.  The
 * assertion on its status in main() fails and stops the example.
 */

#define MSG_MAX_PENDING 4

#define MSG_SIZE sizeof(char)

static const char hello_world[] = "Hello, world!\n";

static rtems_id putc_done;

static rtems_id msg_queue;

RTEMS_ALIGNED(RTEMS_TASK_STORAGE_ALIGNMENT)
static char msg_task_storage[CONFIGURE_INIT_TASK_CONSTRUCT_STORAGE_SIZE];

static const rtems_task_config msg_task_config = {.name = rtems_build_name('R', 'U', 'N', ' '),
						  .initial_priority = 2,
						  .storage_area = msg_task_storage,
						  .storage_size = sizeof(msg_task_storage),
						  .maximum_thread_local_storage_size =
							  CONFIGURE_MAXIMUM_THREAD_LOCAL_STORAGE_SIZE,
						  .initial_modes = RTEMS_DEFAULT_MODES,
						  .attributes = CONFIGURE_INIT_TASK_ATTRIBUTES};

static RTEMS_MESSAGE_QUEUE_BUFFER(MSG_SIZE) msg_buffers[MSG_MAX_PENDING];

static const rtems_message_queue_config msg_queue_config = {
	.name = rtems_build_name('M', 'S', 'G', 'Q'),
	.maximum_pending_messages = RTEMS_ARRAY_SIZE(msg_buffers),
	.maximum_message_size = MSG_SIZE,
	.storage_area = msg_buffers,
	.storage_size = sizeof(msg_buffers),
	.attributes = RTEMS_DEFAULT_ATTRIBUTES};

static void msg_task(rtems_task_argument arg)
{
	(void)arg;

	while (true) {
		rtems_status_code sc;
		char c;
		size_t n;

		n = 0;
		sc = rtems_message_queue_receive(msg_queue, &c, &n, RTEMS_WAIT, RTEMS_NO_TIMEOUT);
		assert(sc == RTEMS_SUCCESSFUL);
		assert(n == sizeof(c));

		rtems_putc(c);

		sc = rtems_semaphore_release(putc_done);
		assert(sc == RTEMS_SUCCESSFUL);
	}
}

static void wait_putc_done(void)
{
	rtems_status_code sc;

	sc = rtems_semaphore_obtain(putc_done, RTEMS_WAIT, RTEMS_NO_TIMEOUT);
	assert(sc == RTEMS_SUCCESSFUL);
}

int main(void)
{
	rtems_id id;
	rtems_status_code sc;
	const char *c;
	size_t putc_count;

	sc = rtems_semaphore_create(rtems_build_name('P', 'U', 'T', 'C'), 0,
				    RTEMS_COUNTING_SEMAPHORE, 0, &putc_done);
	assert(sc == RTEMS_SUCCESSFUL);

	sc = rtems_message_queue_construct(&msg_queue_config, &msg_queue);
	assert(sc == RTEMS_SUCCESSFUL);

	sc = rtems_task_construct(&msg_task_config, &id);
	assert(sc == RTEMS_SUCCESSFUL);

	sc = rtems_task_start(id, msg_task, 0);
	assert(sc == RTEMS_SUCCESSFUL);

	c = hello_world;
	putc_count = 0;

	while (*c != '\0') {
		if (putc_count >= MSG_MAX_PENDING) {
			wait_putc_done();
			--putc_count;
		}

		sc = rtems_message_queue_send(msg_queue, c, sizeof(*c));
		assert(sc == RTEMS_SUCCESSFUL);

		++c;
		++putc_count;
	}

	while (putc_count > 0) {
		wait_putc_done();
		--putc_count;
	}

	return 0;
}
