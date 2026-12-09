/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64Shared
 *
 * @brief This source file contains the implementation of
 *   aarch64_start_el3_initialize().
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

#include <bsp.h>
#include <bsp/start.h>
#include <rtems/score/aarch64-system-registers.h>
#include <rtems/score/cpu.h>

/*
 * The RES1 fields, and SA set.  The MMU and the caches are off.
 */
#define START_SCTLR_EL3 0x30c50838

/*
 * NS, the RES1 bits 5 and 4, SIF, and RW.  IRQ, FIQ, and SError reach EL1.
 * Without the PSCI service, SMD makes an SMC undefined.
 */
#ifdef BSP_START_ENABLE_EL3_PSCI
#define START_SCR_EL3 0x631
#else
#define START_SCR_EL3 0x6b1
#endif

/* SRE and Enable */
#define START_ICC_SRE_EL3 0x9

void _AArch64_Exception_table_el3( void );

void _AArch64_Exception_table_el3_psci( void );

BSP_START_TEXT_SECTION void aarch64_start_el3_initialize( void )
{
  _AArch64_Write_sctlr_el3( START_SCTLR_EL3 );
  _AARCH64_Instruction_synchronization_barrier();
  _AArch64_Write_scr_el3( START_SCR_EL3 );
  _AArch64_Write_cptr_el3( 0 );
  _AArch64_Write_mdcr_el3( 0 );
  _AArch64_Write_cntps_ctl_el1( 0 );

  if ( AARCH64_ID_AA64PFR0_EL1_GIC_GET( _AArch64_Read_id_aa64pfr0_el1() ) != 0 ) {
    __asm__ volatile (
      "msr ICC_SRE_EL3, %0" : : "r" ( (uint64_t) START_ICC_SRE_EL3 )
    );
  }

#ifdef BSP_START_ENABLE_EL3_PSCI
  _AArch64_Write_vbar_el3( (uint64_t) (uintptr_t) _AArch64_Exception_table_el3_psci );
#else
  _AArch64_Write_vbar_el3( (uint64_t) (uintptr_t) _AArch64_Exception_table_el3 );
#endif
  _AARCH64_Instruction_synchronization_barrier();
}
