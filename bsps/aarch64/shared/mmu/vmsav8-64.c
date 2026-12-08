/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64Shared
 *
 * @brief AArch64 MMU implementation.
 */

/*
 * Copyright (C) 2021 On-Line Applications Research Corporation (OAR)
 * Written by Kinsey Moore <kinsey.moore@oarcorp.com>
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

#include <bsp/aarch64-mmu.h>
#include <rtems/rtems/intr.h>

/*
 * The lock serializes the changes of the translation tables by several
 * processors.
 */
RTEMS_INTERRUPT_LOCK_DEFINE( static, aarch64_mmu_lock, "AArch64 MMU" );

/*
 * This must have a non-header implementation because it is used by libdebugger.
 */
rtems_status_code aarch64_mmu_map(
  uintptr_t addr,
  uint64_t size,
  uint64_t flags
)
{
  aarch64_mmu_config_entry config = {
    .begin = addr,
    .end = addr + size,
    .flags = flags
  };
  rtems_status_code sc;
  rtems_interrupt_lock_context lock_context;
  aarch64_mmu_control *control = &aarch64_mmu_instance;

  rtems_interrupt_lock_acquire( &aarch64_mmu_lock, &lock_context );

  sc = aarch64_mmu_set_translation_table_entries(
    control,
    &config
  );
  _AARCH64_Data_synchronization_barrier();
  __asm__ volatile(
    "tlbi vmalle1\n"
  );
  _AARCH64_Data_synchronization_barrier();
  _AARCH64_Instruction_synchronization_barrier();

  rtems_interrupt_lock_release( &aarch64_mmu_lock, &lock_context );

  return sc;
}
