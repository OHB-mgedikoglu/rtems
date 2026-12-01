/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup TestsuitesValidationPosixThreads0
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "ts-config.h"

#include <rtems/test.h>

/**
 * @defgroup TestsuitesValidationPosixThreads0 \
 *   spec:/testsuites/validation-posix-threads-0
 *
 * @ingroup RTEMSTestSuitesValidation
 *
 * @brief This validation test suite provides two POSIX threads and no Clock
 *   Driver.
 *
 * The test cases of this test suite create POSIX threads. The suite configures
 * two POSIX threads, so that a POSIX thread can call a directive which creates
 * a POSIX thread, and so that a test case can use up the inactive thread
 * objects. The minimum stack size of POSIX threads is the minimum task stack
 * size, so that the task storage areas of the test suite can provide the
 * stacks. The stack checker is enabled, so that a thread which overruns its
 * stack stops the test suite. In SMP configurations, up to three scheduler
 * instances using the SMP EDF scheduler are provided using up to four
 * processors.
 *
 * @{
 */

const char rtems_test_name[] = "TestsuitesValidationPosixThreads0";

#define CONFIGURE_MAXIMUM_PROCESSORS 5

#define CONFIGURE_APPLICATION_DOES_NOT_NEED_CLOCK_DRIVER

#define CONFIGURE_MAXIMUM_POSIX_THREADS 2

#define CONFIGURE_MINIMUM_POSIX_THREAD_STACK_SIZE TEST_MINIMUM_STACK_SIZE

#define CONFIGURE_STACK_CHECKER_ENABLED

#include "ts-default.h"

/** @} */
