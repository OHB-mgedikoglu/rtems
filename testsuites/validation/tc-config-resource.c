/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RtemsConfigValResource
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

#include <rtems/test.h>

/**
 * @defgroup RtemsConfigValResource spec:/rtems/config/val/resource
 *
 * @ingroup TestsuitesValidationNoClock0
 *
 * @brief Tests the macros which augment and evaluate resource numbers.
 *
 * This test case performs the following actions:
 *
 * - Augment a set of valid object allocation count values so that they
 *   indicate an unlimited objects configuration.
 *
 *   - Check that rtems_resource_is_unlimited() indicates an unlimited objects
 *     configuration for the bitwise or of each count and
 *     RTEMS_UNLIMITED_OBJECTS.
 *
 *   - Check that the result of rtems_resource_unlimited() for each count
 *     indicates an unlimited objects configuration with this count.
 *
 * @{
 */

/**
 * @brief Augment a set of valid object allocation count values so that they
 *   indicate an unlimited objects configuration.
 */
static void RtemsConfigValResource_Action_0( void )
{
  static const uint32_t counts[] = { 1, 5, 0xffff };
  size_t                i;

  /*
   * Check that rtems_resource_is_unlimited() indicates an unlimited objects
   * configuration for the bitwise or of each count and
   * RTEMS_UNLIMITED_OBJECTS.
   */
  for ( i = 0; i < RTEMS_ARRAY_SIZE( counts ); ++i ) {
    T_true(
      rtems_resource_is_unlimited( RTEMS_UNLIMITED_OBJECTS | counts[ i ] )
    );
  }

  /*
   * Check that the result of rtems_resource_unlimited() for each count
   * indicates an unlimited objects configuration with this count.
   */
  for ( i = 0; i < RTEMS_ARRAY_SIZE( counts ); ++i ) {
    uint32_t resource;

    resource = rtems_resource_unlimited( counts[ i ] );
    T_true( rtems_resource_is_unlimited( resource ) );
    T_eq_u32( rtems_resource_maximum_per_allocation( resource ), counts[ i ] );
  }
}

/**
 * @fn void T_case_body_RtemsConfigValResource( void )
 */
T_TEST_CASE( RtemsConfigValResource )
{
  RtemsConfigValResource_Action_0();
}

/** @} */
