/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup CStdlibValArc4random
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

#include <stdint.h>
#include <stdlib.h>

#include <rtems/test.h>

/**
 * @defgroup CStdlibValArc4random spec:/c/stdlib/val/arc4random
 *
 * @ingroup TestsuitesValidationNoClock0
 *
 * @brief Tests the output of arc4random().
 *
 * This test case performs the following actions:
 *
 * - Call arc4random() a number of times.
 *
 *   - Check that consecutive calls returned different numbers. The probability
 *     that two consecutive numbers are equal is 2 to the power of minus 32.
 *
 * @{
 */

#define SAMPLES 1000

/**
 * @brief Call arc4random() a number of times.
 */
static void CStdlibValArc4random_Action_0( void )
{
  uint32_t last;
  uint32_t same;
  size_t   i;

  last = arc4random();
  same = 0;

  for ( i = 0; i < SAMPLES; ++i ) {
    uint32_t now;

    now = arc4random();

    if ( now == last ) {
      ++same;
    }

    last = now;
  }

  /*
   * Check that consecutive calls returned different numbers. The probability
   * that two consecutive numbers are equal is 2 to the power of minus 32.
   */
  T_step_eq_u32( 0, same, 0 );
}

/**
 * @fn void T_case_body_CStdlibValArc4random( void )
 */
T_TEST_CASE( CStdlibValArc4random )
{
  T_plan( 1 );

  CStdlibValArc4random_Action_0();
}

/** @} */
