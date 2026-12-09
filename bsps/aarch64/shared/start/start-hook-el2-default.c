/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64Shared
 *
 * @brief This source file contains the default implementation of
 *   bsp_start_hook_el2().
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

#include <bsp/start.h>
#include <rtems/score/aarch64-system-registers.h>
#include <rtems/score/cpu.h>

/*
 * The RES1 fields, and SA set.  The MMU and the caches are off.
 */
#define START_SCTLR_EL2 0x30c50838

/*
 * The RES1 bits 13, 12, and 9 to 0.  No trap of FP and SIMD.
 */
#define START_CPTR_EL2 0x33ff

/* SRE and Enable */
#define START_ICC_SRE_EL2 0x9

void _AArch64_Exception_table_el2( void );

BSP_START_TEXT_SECTION void bsp_start_hook_el2( void )
{
  uint64_t pmu_version;
  uint64_t pmcr_n;

  _AArch64_Write_hcr_el2( AARCH64_HCR_EL2_RW );
  _AArch64_Write_sctlr_el2( START_SCTLR_EL2 );
  _AArch64_Write_cptr_el2( START_CPTR_EL2 );

  /* The PMU registers exist only with PMUv3 */
  pmu_version =
    AARCH64_ID_AA64DFR0_EL1_PMUVER_GET( _AArch64_Read_id_aa64dfr0_el1() );

  if ( pmu_version != 0 && pmu_version != 0xf ) {
    pmcr_n = AARCH64_PMCR_EL0_N_GET( _AArch64_Read_pmcr_el0() );
  } else {
    pmcr_n = 0;
  }

  _AArch64_Write_mdcr_el2( AARCH64_MDCR_EL2_HPMN( pmcr_n ) );

  if ( AARCH64_ID_AA64PFR0_EL1_GIC_GET( _AArch64_Read_id_aa64pfr0_el1() ) != 0 ) {
    __asm__ volatile (
      "msr ICC_SRE_EL2, %0" : : "r" ( (uint64_t) START_ICC_SRE_EL2 )
    );
  }

  _AArch64_Write_cnthctl_el2(
    AARCH64_CNTHCTL_EL2_EL1PCTEN_0 | AARCH64_CNTHCTL_EL2_EL1PCEN
  );
  __asm__ volatile ( "msr CNTVOFF_EL2, xzr" );
  _AArch64_Write_hstr_el2( 0 );
  _AArch64_Write_vpidr_el2( (uint32_t) _AArch64_Read_midr_el1() );
  _AArch64_Write_vmpidr_el2( _AArch64_Read_mpidr_el1() );
  _AArch64_Write_cnthp_ctl_el2( 0 );
  _AArch64_Write_vbar_el2( (uint64_t) (uintptr_t) _AArch64_Exception_table_el2 );
  _AARCH64_Instruction_synchronization_barrier();
}
