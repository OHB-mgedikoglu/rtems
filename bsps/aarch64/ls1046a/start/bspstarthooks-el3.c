/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64LS1046A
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
#include <bsp/ls1046-regs.h>
#include <bsp/start.h>
#include <dev/irq/arm-gicv2-el3.h>
#include <rtems/score/aarch64-system-registers.h>
#include <rtems/score/cpu.h>
#include <sys/endian.h>

/*
 * The reset value of CPUECTLR_EL1 with SMPEN set, see the Cortex-A72 TRM
 * section 4.3.67.
 */
#define LS1046A_CPUECTLR_EL1 UINT64_C( 0x1b00000040 )

/* The RCW field SYSCLK_FREQ has the RCW bits 472 to 481 */
#define LS1046A_RCWSR_SYSCLK_FREQ_HIGH 15

#define LS1046A_RCWSR_SYSCLK_FREQ_LOW 16

static inline uint32_t ls1046a_read( uintptr_t address )
{
  return be32toh( *(volatile uint32_t *) address );
}

static inline void ls1046a_write( uintptr_t address, uint32_t value )
{
  *(volatile uint32_t *) address = htobe32( value );
}

static inline void ls1046a_write_cpuectlr_el1( uint64_t value )
{
  __asm__ volatile ( "msr S3_1_C15_C2_1, %0" : : "r" ( value ) : "memory" );
}

/*
 * The generic timer runs at SYSCLK / 4.  The RCW field SYSCLK_FREQ holds
 * SYSCLK in units of 1 / 6 MHz.
 */
static uint32_t ls1046a_get_counter_frequency( void )
{
  uint32_t high;
  uint32_t low;
  uint32_t sysclk_freq;

  high = ls1046a_read(
    NXP_DCFG_ADDR + DCFG_RCWSR_OFFSET( LS1046A_RCWSR_SYSCLK_FREQ_HIGH )
  );
  low = ls1046a_read(
    NXP_DCFG_ADDR + DCFG_RCWSR_OFFSET( LS1046A_RCWSR_SYSCLK_FREQ_LOW )
  );
  sysclk_freq = ( ( high & 0xff ) << 2 ) | ( low >> 30 );

  return sysclk_freq * 500000 / 12;
}

BSP_START_TEXT_SECTION void bsp_start_hook_el3( void )
{
  ls1046a_write_cpuectlr_el1( LS1046A_CPUECTLR_EL1 );
  _AARCH64_Instruction_synchronization_barrier();
  _AArch64_Write_actlr_el3( 0 );
  aarch64_start_el3_initialize();
  _AArch64_Write_cntfrq_el0( ls1046a_get_counter_frequency() );
  arm_gic_el3_initialize_processor();
}

/*
 * The reset value of L2ACTLR_EL1 with the clean and evict push disabled, see
 * the Cortex-A72 TRM sections 4.3.65 and 7.7.11.
 */
#define LS1046A_L2ACTLR_EL1 UINT64_C( 0x18 )

static inline void ls1046a_write_l2actlr_el1( uint64_t value )
{
  __asm__ volatile ( "msr S3_1_C15_C0_0, %0" : : "r" ( value ) : "memory" );
}

BSP_START_TEXT_SECTION void bsp_start_hook_0( void )
{
#ifdef BSP_LS1046A_NO_SECURE_MONITOR
  uintptr_t snpcnfgcr;
  uintptr_t ddr_eor;
  uint64_t  boot_location;
  volatile uint32_t *cci_status;
  volatile uint32_t *cci_control_override;

  /* The SEC accesses are snoopable */
  snpcnfgcr = NXP_SCFG_ADDR + SCFG_SNPCNFGCR_OFFSET;
  ls1046a_write(
    snpcnfgcr,
    ls1046a_read( snpcnfgcr ) | SCFG_SNPCNFGCR_SECRDSNP |
      SCFG_SNPCNFGCR_SECWRSNP
  );

  /* The CCI-400 forwards the snoop and DVM requests of the processors */
  *(volatile uint32_t *) ( NXP_CCI_ADDR + CCI_SNOOP_CTRL_OFFSET( 4 ) ) =
    CCI_SNOOP_CTRL_ENABLE_EN_SNOOP | CCI_SNOOP_CTRL_ENABLE_EN_DVMs;
  _AARCH64_Data_synchronization_barrier();
  cci_status = (volatile uint32_t *) ( NXP_CCI_ADDR + CCI_STATUS_OFFSET );

  while ( ( *cci_status & CCI_STATUS_CHANGE_PEND ) != 0 ) {
    /* Wait */
  }

  /* RTEMS in the Non-secure EL1 accesses the CCI-400 registers */
  *(volatile uint32_t *) ( NXP_CCI_ADDR + CCI_SECURE_ACCESS_OFFSET ) =
    CCI_SECURE_ACCESS_CONTROL;

  /*
   * The boot loader configured the DDR controller and left the settings of
   * the erratum A-008850 workaround in place.  Forward the barriers to the DDR
   * controller before it may reorder transactions.
   */
  cci_control_override =
    (volatile uint32_t *) ( NXP_CCI_ADDR + CCI_CONTROL_OVERRIDE_OFFSET );
  *cci_control_override &= ~CCI_CONTROL_OVERRIDE_TERMINATE_BARRIERS;
  _AARCH64_Data_synchronization_barrier();
  ddr_eor = NXP_DDR_ADDR + DDR_EOR_OFFSET;
  ls1046a_write(
    ddr_eor,
    ls1046a_read( ddr_eor ) & ~( DDR_EOR_RD_REOD_DIS | DDR_EOR_WR_REOD_DIS )
  );
  _AARCH64_Data_synchronization_barrier();

  /*
   * The secondary processors wait in the boot hold-off, the caches are off,
   * and no DMA master runs, so the L2 cache is idle.
   */
  ls1046a_write_l2actlr_el1( LS1046A_L2ACTLR_EL1 );
  _AARCH64_Instruction_synchronization_barrier();

  arm_gic_el3_initialize_distributor();

  boot_location = (uint64_t) (uintptr_t) _start;
  ls1046a_write(
    NXP_SCFG_ADDR + SCFG_SCRATCHRW1_OFFSET,
    (uint32_t) ( boot_location >> 32 )
  );
  ls1046a_write(
    NXP_SCFG_ADDR + SCFG_SCRATCHRW2_OFFSET,
    (uint32_t) boot_location
  );
#endif /* BSP_LS1046A_NO_SECURE_MONITOR */
}

#ifdef BSP_START_ENABLE_EL3_PSCI

#define PSCI_SUCCESS 0

#define PSCI_INVALID_PARAMETERS ( -2 )

#define PSCI_ALREADY_ON ( -4 )

/* The affinity fields Aff3, Aff2, and Aff1 of each core are zero */
#define PSCI_TARGET_CPU_AFF0_MASK 0xff

int32_t bsp_start_el3_psci_cpu_on( uint64_t mpidr )
{
  uint32_t core;
  uint32_t mask;
  uint32_t brr;

  if ( ( mpidr & ~(uint64_t) PSCI_TARGET_CPU_AFF0_MASK ) != 0 ) {
    return PSCI_INVALID_PARAMETERS;
  }

  core = (uint32_t) mpidr;

  if ( core >= LS1046_CORES || core >= BSP_START_MAXIMUM_PROCESSORS ) {
    return PSCI_INVALID_PARAMETERS;
  }

  mask = UINT32_C( 1 ) << core;
  brr = ls1046a_read( NXP_DCFG_ADDR + DCFG_BRR_OFFSET );

  if ( ( brr & mask ) != 0 ) {
    return PSCI_ALREADY_ON;
  }

  /* The bits of SCFG_COREBCR are write one to clear */
  ls1046a_write( NXP_SCFG_ADDR + SCFG_COREBCR_OFFSET, mask );
  _AARCH64_Data_synchronization_barrier();
  ls1046a_write( NXP_DCFG_ADDR + DCFG_BRR_OFFSET, brr | mask );
  _AARCH64_Data_synchronization_barrier();

  /* A core which started before the write of SCFG_COREBCR waits for an event */
  __asm__ volatile ( "sev" );

  return PSCI_SUCCESS;
}

void bsp_start_el3_psci_system_reset( void )
{
  ls1046a_write( NXP_DCFG_ADDR + DCFG_RSTCR_OFFSET, DCFG_RSTCR_RESET_REQ );

  /*
   * The WFI instruction issues each preceding store to the L2 memory system,
   * see the Cortex-A72 TRM section "Core Wait for Interrupt".
   */
  _CPU_Thread_Idle_body( 0 );
}

#endif /* BSP_START_ENABLE_EL3_PSCI */
