/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64XilinxZynqMP
 *
 * @brief This source file contains the implementation of bsp_reset().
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

#include <bsp.h>
#include <bsp/bootcard.h>
#include <bsp/start.h>

void bsp_reset( rtems_fatal_source source, rtems_fatal_code code )
{
  /* CRL_APB_CRL_WPROT */
  volatile uint32_t *crl_wprot = (volatile uint32_t *) 0xff5e001c;

  (void) source;
  (void) code;

#ifdef BSP_START_ENABLE_EL3_PSCI
  {
    uint64_t current_el;

    /* A fatal error of the PSCI service calls this function in EL3 */
    __asm__ volatile ( "mrs %0, CurrentEL" : "=r" ( current_el ) );

    if ( current_el == ( UINT64_C( 3 ) << 2 ) ) {
      bsp_start_el3_psci_system_reset();
    }
  }
#endif

  while ( true ) {
    /*
     * The clock control driver sets the write protection after each write of
     * CRL_APB.  A set protection blocks the write of RESET_CTRL by the
     * firmware.  The reset clears it without the lock of that driver.
     */
    *crl_wprot = 0;

    /*
     * PSCI_FN_SYSTEM_RESET.  SMCCC 1.0 allows the callee to change x0 to
     * x17.
     */
    __asm__ volatile (
      "mov x0, #9\n"
      "movk x0, #0x8400, lsl #16\n"
      "smc #0\n"
      : : : "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9",
      "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17", "memory"
    );
  }
}
