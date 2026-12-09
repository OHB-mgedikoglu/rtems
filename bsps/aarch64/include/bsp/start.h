/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup aarch64_start
 *
 * @brief Aarch64 system low level start.
 */

/*
 * Copyright (C) 2020 On-Line Applications Research Corporation (OAR)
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

#ifndef LIBBSP_AARCH64_SHARED_START_H
#define LIBBSP_AARCH64_SHARED_START_H

#include <string.h>

#include <bsp/linker-symbols.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @defgroup aarch64_start System Start
 *
 * @ingroup RTEMSBSPsAArch64Shared
 *
 * @brief Aarch64 system low level start.
 *
 * @{
 */

#define BSP_START_TEXT_SECTION __attribute__((section(".bsp_start_text")))

#define BSP_START_DATA_SECTION __attribute__((section(".bsp_start_data")))

/**
* @brief System start entry.
*/
void _start(void);

/**
 * @brief Start hook of each processor in EL3.
 *
 * The start code calls this hook on each processor which starts in EL3.  The
 * MMU and the caches of EL3 are off.  TPIDR_EL1 references the per-CPU control
 * of the processor.  If BSP_START_ENABLE_EL3_PSCI is defined, then the hook
 * runs on the EL3 stack of the processor, otherwise on the interrupt stack of
 * the processor.
 */
void bsp_start_hook_el3(void);

/**
 * @brief Start hook of the boot processor in EL3.
 *
 * The start code calls this hook on the boot processor after
 * bsp_start_hook_el3(), if the system starts in EL3.  The hook runs on the
 * stack of bsp_start_hook_el3().
 */
void bsp_start_hook_0(void);

/**
 * @brief Start hook of each processor in EL2.
 *
 * The start code calls this hook on each processor which starts in EL3 or
 * EL2, before it returns to EL1.  The MMU and the caches of EL2 are off.
 * TPIDR_EL1 references the per-CPU control of the processor.  The hook runs on
 * the interrupt stack of the processor.
 */
void bsp_start_hook_el2(void);

/**
 * @brief Initializes the controls of EL3 with the values of the default
 *   bsp_start_hook_el3().
 *
 * The function writes SCTLR_EL3, SCR_EL3, CPTR_EL3, MDCR_EL3, CNTPS_CTL_EL1,
 * and VBAR_EL3.  If ID_AA64PFR0_EL1 reports the system register interface of
 * the GIC CPU interface, then the function writes ICC_SRE_EL3.  If
 * BSP_START_ENABLE_EL3_PSCI is defined, then the EL3 vector table serves the
 * PSCI calls CPU_ON and SYSTEM_RESET.
 */
void aarch64_start_el3_initialize(void);

/**
 * @brief Releases the processor with the MPIDR_EL1 value so that it enters
 *   _start in EL3.
 *
 * The BSP provides this function, if BSP_START_ENABLE_EL3_PSCI is defined.
 *
 * @param mpidr is the MPIDR_EL1 value of the processor.
 *
 * @return Returns the PSCI status of the call.
 */
int32_t bsp_start_el3_psci_cpu_on(uint64_t mpidr);

/**
 * @brief Resets the system.
 *
 * The BSP provides this function, if BSP_START_ENABLE_EL3_PSCI is defined.
 */
RTEMS_NO_RETURN void bsp_start_el3_psci_system_reset(void);

/**
 * @brief Start hook of each processor in EL1.
 *
 * The start code calls this hook on each processor in EL1 before the call to
 * boot_card().
 */
void bsp_start_hook_1(void);

BSP_START_TEXT_SECTION static inline void
bsp_start_memcpy_libc(void *dest, const void *src, size_t n)
{
  if (dest != src) {
    memcpy(dest, src, n);
  }
}

/**
 * @brief Copies all standard sections from the load to the runtime area.
 */
BSP_START_TEXT_SECTION static inline void bsp_start_copy_sections(void)
{
  /* Copy .text section */
  bsp_start_memcpy_libc(
    (int *) bsp_section_text_begin,
    (const int *) bsp_section_text_load_begin,
    (size_t) bsp_section_text_size
  );

  /* Copy .rodata section */
  bsp_start_memcpy_libc(
    (int *) bsp_section_rodata_begin,
    (const int *) bsp_section_rodata_load_begin,
    (size_t) bsp_section_rodata_size
  );

  /* Copy .data section */
  bsp_start_memcpy_libc(
    (int *) bsp_section_data_begin,
    (const int *) bsp_section_data_load_begin,
    (size_t) bsp_section_data_size
  );

  /* Copy .fast_text section */
  bsp_start_memcpy_libc(
    (int *) bsp_section_fast_text_begin,
    (const int *) bsp_section_fast_text_load_begin,
    (size_t) bsp_section_fast_text_size
  );

  /* Copy .fast_data section */
  bsp_start_memcpy_libc(
    (int *) bsp_section_fast_data_begin,
    (const int *) bsp_section_fast_data_load_begin,
    (size_t) bsp_section_fast_data_size
  );
}

/**
 * @brief Copies the .data, .fast_text and .fast_data sections from the load to
 * the runtime area using the C library memcpy().
 *
 * Works only in case the .start, .text and .rodata sections reside in one
 * memory region.
 */
BSP_START_TEXT_SECTION static inline void bsp_start_copy_sections_compact(void)
{
  /* Copy .data section */
  bsp_start_memcpy_libc(
    bsp_section_data_begin,
    bsp_section_data_load_begin,
    (size_t) bsp_section_data_size
  );

  /* Copy .fast_text section */
  bsp_start_memcpy_libc(
    bsp_section_fast_text_begin,
    bsp_section_fast_text_load_begin,
    (size_t) bsp_section_fast_text_size
  );

  /* Copy .fast_data section */
  bsp_start_memcpy_libc(
    bsp_section_fast_data_begin,
    bsp_section_fast_data_load_begin,
    (size_t) bsp_section_fast_data_size
  );
}

BSP_START_TEXT_SECTION static inline void bsp_start_clear_bss(void)
{
  memset(bsp_section_bss_begin, 0, (size_t) bsp_section_bss_size);
}

BSP_START_TEXT_SECTION static inline void
AArch64_start_set_vector_base(void)
{
  __asm__ volatile (
    "msr VBAR_EL1, %[vtable]\n"
    : : [vtable] "r" (bsp_start_vector_table_begin)
  );
}

/** @} */

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* LIBBSP_AARCH64_SHARED_START_H */
