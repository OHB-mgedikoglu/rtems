/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64LS1046A
 *
 * @brief This source file contains the implementation of _Memory_Get().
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
#include <bsp/aarch64-mmu.h>
#include <bsp/linker-symbols.h>

#include <rtems/score/memory.h>
#include <rtems/sysinit.h>

/*
 * DRAM2 and DRAM3 are empty areas if BSP_LS1046A_RAM_LENGTH does not reach
 * them.
 */
static Memory_Area _Memory_Areas[] = {
  MEMORY_INITIALIZER( bsp_section_work_begin, bsp_section_work_end ),
  MEMORY_INITIALIZER( bsp_dram2_base, bsp_dram2_end ),
  MEMORY_INITIALIZER( bsp_dram3_base, bsp_dram3_end )
};

static const Memory_Information _Memory_Information =
  MEMORY_INFORMATION_INITIALIZER( _Memory_Areas );

/*
 * The MMU setup allocates the page tables from the top of the work section.
 * The first area ends at the lowest page table.
 */
static void ls1046a_memory_initialize( void )
{
  _Memory_Initialize(
    &_Memory_Areas[ 0 ],
    bsp_section_work_begin,
    (void *) aarch64_mmu_instance.page_table_limit
  );
}

RTEMS_SYSINIT_ITEM(
  ls1046a_memory_initialize,
  RTEMS_SYSINIT_MEMORY,
  RTEMS_SYSINIT_ORDER_MIDDLE
);

const Memory_Information *_Memory_Get( void )
{
  return &_Memory_Information;
}
