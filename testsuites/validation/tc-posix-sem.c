/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CSemaphoreValSemaphore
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

#include <semaphore.h>
#include <string.h>
#include <time.h>

#include "tr-tq-timeout.h"
#include "tx-support.h"
#include "tx-thread-queue.h"

#include <rtems/test.h>

/**
 * @defgroup CSemaphoreValSemaphore spec:/c/semaphore/val/semaphore
 *
 * @ingroup TestsuitesValidationNoClock1
 *
 * @brief Tests the timeout of the unnamed semaphore functions.
 *
 * This test case performs the following actions:
 *
 * - Initialize a semaphore with a value of one.
 *
 *   - Validate the timeout behaviour of sem_timedwait().
 *
 *   - Destroy the semaphore.
 *
 * @{
 */

/**
 * @brief Test context for spec:/c/semaphore/val/semaphore test case.
 */
typedef struct {
  /**
   * @brief This member contains the thread queue test context.
   */
  TQContext tq_ctx;

  /**
   * @brief This member contains the semaphore object.
   */
  sem_t sem;
} CSemaphoreValSemaphore_Context;

static CSemaphoreValSemaphore_Context CSemaphoreValSemaphore_Instance;

static void CSemaphoreValSemaphore_Setup( CSemaphoreValSemaphore_Context *ctx )
{
  memset( ctx, 0, sizeof( *ctx ) );
  ctx->tq_ctx.enqueue_variant = TQ_ENQUEUE_BLOCKS;
  ctx->tq_ctx.discipline = TQ_PRIORITY;
  ctx->tq_ctx.enqueue_prepare = TQEnqueuePrepareDefault;
  ctx->tq_ctx.enqueue_done = TQEnqueueDoneDefault;
  ctx->tq_ctx.enqueue = TQEnqueuePOSIXSem;
  ctx->tq_ctx.surrender = TQSurrenderPOSIXSem;
  ctx->tq_ctx.convert_status = TQConvertStatusPOSIX;
  TQInitialize( &ctx->tq_ctx );
}

static void CSemaphoreValSemaphore_Setup_Wrap( void *arg )
{
  CSemaphoreValSemaphore_Context *ctx;

  ctx = arg;
  CSemaphoreValSemaphore_Setup( ctx );
}

static void CSemaphoreValSemaphore_Teardown(
  CSemaphoreValSemaphore_Context *ctx
)
{
  TQDestroy( &ctx->tq_ctx );
}

static void CSemaphoreValSemaphore_Teardown_Wrap( void *arg )
{
  CSemaphoreValSemaphore_Context *ctx;

  ctx = arg;
  CSemaphoreValSemaphore_Teardown( ctx );
}

static T_fixture CSemaphoreValSemaphore_Fixture = {
  .setup = CSemaphoreValSemaphore_Setup_Wrap,
  .stop = NULL,
  .teardown = CSemaphoreValSemaphore_Teardown_Wrap,
  .scope = NULL,
  .initial_context = &CSemaphoreValSemaphore_Instance
};

/**
 * @brief Initialize a semaphore with a value of one.
 */
static void CSemaphoreValSemaphore_Action_0(
  CSemaphoreValSemaphore_Context *ctx
)
{
  T_eq_int( sem_init( &ctx->sem, 0, 1 ), 0 );
  ctx->tq_ctx.thread_queue_object = &ctx->sem;

  /*
   * Validate the timeout behaviour of sem_timedwait().
   */
  T_eq_int(
    clock_gettime( CLOCK_REALTIME, &ctx->tq_ctx.timeout_realtime ),
    0
  );
  ctx->tq_ctx.timeout_realtime.tv_sec += 3600;
  ctx->tq_ctx.wait = TQ_WAIT_REALTIME;
  ScoreTqReqTimeout_Run( &ctx->tq_ctx );

  /*
   * Destroy the semaphore.
   */
  T_eq_int( sem_destroy( &ctx->sem ), 0 );
}

/**
 * @fn void T_case_body_CSemaphoreValSemaphore( void )
 */
T_TEST_CASE_FIXTURE( CSemaphoreValSemaphore, &CSemaphoreValSemaphore_Fixture )
{
  CSemaphoreValSemaphore_Context *ctx;

  ctx = T_fixture_context();

  CSemaphoreValSemaphore_Action_0( ctx );
}

/** @} */
