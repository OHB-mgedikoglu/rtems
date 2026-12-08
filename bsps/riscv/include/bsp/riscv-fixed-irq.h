/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsRISCVShared
 *
 * @brief This header file provides the interrupt controller and timer
 *   interfaces of the shared drivers for BSPs with fixed addresses.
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

#ifndef _BSP_RISCV_FIXED_IRQ_H
#define _BSP_RISCV_FIXED_IRQ_H

#include <bspopts.h>

#include <rtems/score/basedefs.h>
#include <rtems/score/cpuimpl.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @addtogroup RTEMSBSPsRISCVShared
 *
 * @{
 */

/**
 * @brief This define indicates that the BSP provides the interrupt
 *   controller and timer facts at fixed addresses.
 */
#define RISCV_FIXED_IRQ

/**
 * @brief Gets the CLINT register block.
 *
 * @return Returns the CLINT register block at RISCV_CLINT_BASE.
 */
static inline volatile RISCV_CLINT_regs *riscv_clint_get( void )
{
  return (volatile RISCV_CLINT_regs *) RISCV_CLINT_BASE;
}

/**
 * @brief This define indicates that a processor may have no CLINT index.
 */
#define RISCV_CLINT_INDEX_MAY_BE_INVALID

/**
 * @brief Gets the CLINT index of the processor.
 *
 * @param cpu_index is the index of the processor.
 *
 * @return Returns the CLINT index of the processor from
 *   RISCV_CLINT_HART_MAP.  The value UINT32_MAX indicates a processor
 *   without an entry in the map.
 */
static inline uint32_t riscv_clint_get_index( uint32_t cpu_index )
{
  static const uint32_t hart_map[] = RISCV_CLINT_HART_MAP;

  if ( cpu_index >= RTEMS_ARRAY_SIZE( hart_map ) ) {
    return UINT32_MAX;
  }

  return hart_map[ cpu_index ];
}

/**
 * @brief Gets the PLIC register block.
 *
 * @return Returns the PLIC register block at RISCV_PLIC_BASE.
 */
static inline volatile RISCV_PLIC_regs *riscv_plic_get( void )
{
  return (volatile RISCV_PLIC_regs *) RISCV_PLIC_BASE;
}

/**
 * @brief This define indicates that a processor may have no PLIC context.
 */
#define RISCV_PLIC_CONTEXT_MAY_BE_INVALID

/**
 * @brief Gets the PLIC context of the processor.
 *
 * @param cpu_index is the index of the processor.
 *
 * @return Returns the PLIC context of the processor from
 *   RISCV_PLIC_HART_MAP.  The value UINT32_MAX indicates a processor
 *   without an entry in the map.
 */
static inline uint32_t riscv_plic_get_context( uint32_t cpu_index )
{
  static const uint32_t hart_map[] = RISCV_PLIC_HART_MAP;

  if ( cpu_index >= RTEMS_ARRAY_SIZE( hart_map ) ) {
    return UINT32_MAX;
  }

  return hart_map[ cpu_index ];
}

/**
 * @brief Gets the number of PLIC interrupt sources.
 *
 * The interrupt ID zero is reserved, so RISCV_MAXIMUM_EXTERNAL_INTERRUPTS
 * counts one more than the interrupt sources.
 *
 * @return Returns the number of PLIC interrupt sources.
 */
static inline uint32_t riscv_plic_get_interrupt_count( void )
{
  return RISCV_MAXIMUM_EXTERNAL_INTERRUPTS - 1;
}

/**
 * @brief Gets the timebase frequency.
 *
 * @return Returns RISCV_TIMEBASE_FREQUENCY in Hz.
 */
static inline uint32_t riscv_get_timebase_frequency( void )
{
  return RISCV_TIMEBASE_FREQUENCY;
}

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _BSP_RISCV_FIXED_IRQ_H */
