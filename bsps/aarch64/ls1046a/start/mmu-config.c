/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64LS1046A
 *
 * @brief This source file contains the definition of ::aarch64_mmu_config_table
 *   and ::aarch64_mmu_config_table_size.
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
#include <bsp/start.h>
#include <bsp/aarch64-mmu.h>
#include <libcpu/mmu-vmsav8-64.h>

BSP_START_DATA_SECTION const aarch64_mmu_config_entry
  aarch64_mmu_config_table[] = {
    AARCH64_MMU_DEFAULT_SECTIONS,
    {
      /*
       * Configuration, control and status registers of the peripherals.
       * Device-nGnRnE memory.
       */
      .begin = 0x01000000ULL,
      .end = 0x10000000ULL,
      .flags = AARCH64_MMU_DEVICE
    },
    {
      /*
       * QMan software portals: rings, ring indices and management registers
       * for accesses of 64 bytes.  Normal memory, Inner and Outer
       * Non-cacheable.
       */
      .begin = 0x0500000000ULL,
      .end = 0x0504000000ULL,
      .flags = AARCH64_MMU_DATA_RW
    },
    {
      /*
       * QMan software portals: rings, ring indices and management registers
       * for accesses of 32 bits, dequeue command, configuration and interrupt
       * registers.  Device-nGnRnE memory.
       */
      .begin = 0x0504000000ULL,
      .end = 0x0508000000ULL,
      .flags = AARCH64_MMU_DEVICE
    },
    {
      /*
       * BMan software portals: release command rings, ring indices and
       * management registers for accesses of 64 bytes.  Normal memory, Inner
       * and Outer Non-cacheable.
       */
      .begin = 0x0508000000ULL,
      .end = 0x050c000000ULL,
      .flags = AARCH64_MMU_DATA_RW
    },
    {
      /*
       * BMan software portals: release command rings, ring indices and
       * management registers for accesses of 32 bits, configuration,
       * depletion state change notification and interrupt registers.
       * Device-nGnRnE memory.
       */
      .begin = 0x050c000000ULL,
      .end = 0x0510000000ULL,
      .flags = AARCH64_MMU_DEVICE
    },
    {
      /*
       * Private memory which the DPAA accesses non-coherently.  Normal memory,
       * Inner and Outer Non-cacheable.  This entry replaces the Device-nGnRnE
       * mapping of the default sections.
       */
      .begin = (uintptr_t) bsp_section_nocache_begin,
      .end = (uintptr_t) bsp_section_nocache_end,
      .flags = AARCH64_MMU_DATA_RW
    },
    {
      /*
       * Address spaces of PCI Express 1 to 3.  Device-nGnRnE memory.
       */
      .begin = 0x4000000000ULL,
      .end = 0x5800000000ULL,
      .flags = AARCH64_MMU_DEVICE
    },
    {
      /*
       * DRAM2.  The entry is empty if the BSP does not use DRAM2.  Normal
       * memory, Inner and Outer Write-Back Non-transient, Read-Allocate and
       * Write-Allocate.
       */
      .begin = (uintptr_t) bsp_dram2_base,
      .end = (uintptr_t) bsp_dram2_end,
      .flags = AARCH64_MMU_DATA_RW_CACHED
    },
    {
      /*
       * DRAM3.  The entry is empty if the BSP does not use DRAM3.  Normal
       * memory, Inner and Outer Write-Back Non-transient, Read-Allocate and
       * Write-Allocate.
       */
      .begin = (uintptr_t) bsp_dram3_base,
      .end = (uintptr_t) bsp_dram3_end,
      .flags = AARCH64_MMU_DATA_RW_CACHED
    },
};

BSP_START_DATA_SECTION const size_t
  aarch64_mmu_config_table_size = RTEMS_ARRAY_SIZE( aarch64_mmu_config_table );
