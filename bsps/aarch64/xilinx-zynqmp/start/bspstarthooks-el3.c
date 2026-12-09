/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64XilinxZynqMP
 *
 * @brief This source file contains the start hooks of EL3 and the back ends
 *   of the PSCI service in EL3.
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
#include <dev/irq/arm-gicv2-el3.h>
#include <rtems/score/cpu.h>

/* Cortex-A53 TRM, CPU Extended Control Register, EL1 */
#define ZYNQMP_CPUECTLR_EL1_SMPEN ( UINT64_C( 1 ) << 6 )

BSP_START_TEXT_SECTION void bsp_start_hook_el3( void )
{
  uint64_t cpuectlr;

  /*
   * The processor takes part in the coherency of the data caches only with
   * SMPEN set.  The bit has to be set before the caches and the MMU are
   * enabled.  It is writable in EL3, and its reset value is zero.
   */
  __asm__ volatile ( "mrs %0, S3_1_C15_C2_1" : "=r" ( cpuectlr ) );
  cpuectlr |= ZYNQMP_CPUECTLR_EL1_SMPEN;
  __asm__ volatile ( "msr S3_1_C15_C2_1, %0\nisb" : : "r" ( cpuectlr ) );

  aarch64_start_el3_initialize();
  arm_gic_el3_initialize_processor();
}

BSP_START_TEXT_SECTION void bsp_start_hook_0( void )
{
  arm_gic_el3_initialize_distributor();
}

#ifdef BSP_START_ENABLE_EL3_PSCI

/* UG1087, APU module */
#define ZYNQMP_APU_RVBARADDR_L( n ) ( 0xfd5c0040 + 8 * ( n ) )

#define ZYNQMP_APU_RVBARADDR_H( n ) ( 0xfd5c0044 + 8 * ( n ) )

/* UG1087, CRF_APB module */
#define ZYNQMP_CRF_APB_CRF_WPROT 0xfd1a001c

#define ZYNQMP_CRF_APB_RST_FPD_APU 0xfd1a0104

#define ZYNQMP_RST_FPD_APU_ACPU_RESET( n ) ( UINT32_C( 1 ) << ( n ) )

#define ZYNQMP_RST_FPD_APU_ACPU_PWRON_RESET( n ) ( UINT32_C( 1 ) << ( 10 + ( n ) ) )

/* UG1087, CRL_APB module */
#define ZYNQMP_CRL_APB_CRL_WPROT 0xff5e001c

#define ZYNQMP_CRL_APB_RESET_CTRL 0xff5e0218

#define ZYNQMP_RESET_CTRL_SOFT_RESET ( UINT32_C( 1 ) << 4 )

#define PSCI_SUCCESS 0

#define PSCI_INVALID_PARAMETERS ( -2 )

#define PSCI_ALREADY_ON ( -4 )

/* The affinity fields Aff3, Aff2, and Aff1 of each APU core are zero */
#define PSCI_TARGET_CPU_AFF0_MASK 0xff

static inline void zynqmp_write( uintptr_t address, uint32_t value )
{
  *(volatile uint32_t *) address = value;
}

static inline uint32_t zynqmp_read( uintptr_t address )
{
  return *(volatile uint32_t *) address;
}

int32_t bsp_start_el3_psci_cpu_on( uint64_t mpidr )
{
  uint64_t entry;
  uint32_t core;
  uint32_t rst;
  uint32_t wprot;

  if ( ( mpidr & ~(uint64_t) PSCI_TARGET_CPU_AFF0_MASK ) != 0 ) {
    return PSCI_INVALID_PARAMETERS;
  }

  core = (uint32_t) mpidr;

  if ( core >= BSP_START_MAXIMUM_PROCESSORS ) {
    return PSCI_INVALID_PARAMETERS;
  }

  rst = zynqmp_read( ZYNQMP_CRF_APB_RST_FPD_APU );

  if ( ( rst & ZYNQMP_RST_FPD_APU_ACPU_RESET( core ) ) == 0 ) {
    return PSCI_ALREADY_ON;
  }

  /* The reset vector of a core may change only while the core is in reset */
  entry = (uint64_t) (uintptr_t) _start;
  zynqmp_write( ZYNQMP_APU_RVBARADDR_L( core ), (uint32_t) entry );
  zynqmp_write( ZYNQMP_APU_RVBARADDR_H( core ), (uint32_t) ( entry >> 32 ) );
  _AARCH64_Data_synchronization_barrier();

  wprot = zynqmp_read( ZYNQMP_CRF_APB_CRF_WPROT );
  zynqmp_write( ZYNQMP_CRF_APB_CRF_WPROT, 0 );
  rst &= ~( ZYNQMP_RST_FPD_APU_ACPU_RESET( core ) |
    ZYNQMP_RST_FPD_APU_ACPU_PWRON_RESET( core ) );
  zynqmp_write( ZYNQMP_CRF_APB_RST_FPD_APU, rst );
  zynqmp_write( ZYNQMP_CRF_APB_CRF_WPROT, wprot );
  _AARCH64_Data_synchronization_barrier();

  return PSCI_SUCCESS;
}

void bsp_start_el3_psci_system_reset( void )
{
  uint32_t ctrl;

  /* A previous stage may have enabled the write protection */
  zynqmp_write( ZYNQMP_CRL_APB_CRL_WPROT, 0 );
  ctrl = zynqmp_read( ZYNQMP_CRL_APB_RESET_CTRL );
  zynqmp_write( ZYNQMP_CRL_APB_RESET_CTRL, ctrl | ZYNQMP_RESET_CTRL_SOFT_RESET );

  while ( true ) {
    _AARCH64_Data_synchronization_barrier();
    __asm__ volatile ( "wfi" );
  }
}

#endif /* BSP_START_ENABLE_EL3_PSCI */
