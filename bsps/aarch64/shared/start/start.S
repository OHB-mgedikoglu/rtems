/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64Shared
 *
 * @brief Boot and system start code.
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

#include <rtems/asm.h>
#include <rtems/score/cpu.h>
#include <rtems/score/percpu.h>

#include <bsp.h>
#include <bspopts.h>
#include <rtems/score/elfnotesbuild.h>

  /* Global symbols */
  .globl _start
  .section ".bsp_start_text", "ax"

#ifdef BSP_START_IMAGE_HEADER
  /*
   * This format is defined by:
   * https://www.kernel.org/doc/Documentation/arm64/booting.txt
   */
  mov	x0, x0
  b	_start
  /*
   * This must be defined by the BSP as different environments may not treat it
   * the same. Xen treats it as an offset from 0x40000000 while QEMU treats it
   * as an absolute offset (RAM origin + load offset).
   */
  .dword  BSP_START_IMAGE_HEADER_LOAD_OFFSET
  .dword  0 /* image size */
  .dword  0 /* kernel flags, LE, page size unspecified, place near RAM start */
  .dword  0 /* reserved 2 */
  .dword  0 /* reserved 3 */
  .dword  0 /* reserved 4 */
  .word   0x644d5241 /* magic, ascii ['A', 'R', 'M', 64] LE */
  .word   0 /* reserved 5, PE COFF offset */
#endif /* BSP_START_IMAGE_HEADER */

/*
 * The SCTLR_EL1 value has the RES1 bits 29, 28, 23, 22, 20, and 11 set.
 */
#if defined(RTEMS_DEBUG)
#define AARCH64_START_SCTLR_EL1 0x30d00808
#else
#define AARCH64_START_SCTLR_EL1 0x30d00800
#endif

/*
 * The SCTLR_EL3 and SCTLR_EL2 values have the RES1 fields and SA set.  The
 * MMU and the caches are off.
 */
#define AARCH64_START_SCTLR_EL3 0x30c50838

#define AARCH64_START_SCTLR_EL2 0x30c50838

#ifdef BSP_START_ENABLE_EL3_PSCI
#ifndef BSP_START_MAXIMUM_PROCESSORS
#error "The PSCI service in EL3 needs BSP_START_MAXIMUM_PROCESSORS"
#endif

#define AARCH64_START_EL3_STACK_SIZE 4096

  /* The EL3 stacks occupy MMU pages of their own */
  .pushsection ".bsp_el3_stack", "aw", %nobits
  .balign 65536
_AArch64_Start_el3_stacks:
  .space BSP_START_MAXIMUM_PROCESSORS * AARCH64_START_EL3_STACK_SIZE
  .balign 65536
  .popsection
#endif

/*
 * Writes the start value to SCTLR_ELx, so that the MMU and the caches of the
 * exception level are off.  With check set to 1, the macro cleans and
 * invalidates the data and unified caches by set and way, if the previous
 * SCTLR_ELx value enabled the MMU or the data cache.  PSCI enters a secondary
 * processor with the MMU and the caches off, so only the boot processor
 * performs this maintenance.  The macro preserves x0 to x6.
 */
.macro START_DISABLE_MMU_AND_CACHES el, sctlr, check
.if \check
  mrs x7, SCTLR_EL\el
.endif
  ldr x8, =\sctlr
  msr SCTLR_EL\el, x8
  isb
.if \check
  mov x8, #((1 << 2) | (1 << 0))
  tst x7, x8
  b.eq 1f
  bl .L_clean_and_invalidate_data_caches
1:
.endif
  ic iallu
.if \el == 1
  tlbi vmalle1
.else
  tlbi alle\el
.endif
  dsb sy
  isb
.endm

/*
 * Stores the per-CPU control of the processor with the index in x0 in
 * TPIDR_EL1.  The macro uses x2.
 */
.macro SET_PER_CPU_CONTROL
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w2, =_Per_CPU_Information
#else
  ldr x2, =_Per_CPU_Information
#endif
#ifdef RTEMS_SMP
  add x2, x2, x0, lsl #PER_CPU_CONTROL_SIZE_LOG2
#endif
  msr TPIDR_EL1, x2
.endm

/*
 * Returns the processor index in x0 and the end of the interrupt stack of the
 * processor in x1.  A processor which is not configured waits forever.
 */
.macro GET_INTERRUPT_STACK_END
#ifdef RTEMS_SMP
  bl _AArch64_Get_current_processor_for_system_start
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w1, =_SMP_Processor_configured_maximum
#else
  ldr x1, =_SMP_Processor_configured_maximum
#endif
  ldr w1, [x1]
  cmp x1, x0
  b.gt 1f
2:
  wfe
  b 2b
1:
#else
  mov x0, #0
#endif
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w1, =_ISR_Stack_size
  ldr w2, =_ISR_Stack_area_begin
#else
  ldr x1, =_ISR_Stack_size
  ldr x2, =_ISR_Stack_area_begin
#endif
  add x3, x0, #1
  mul x1, x1, x3
  add x1, x1, x2
.endm

/* Start entry */

_start:

  /*
   * We do not save the context since we do not return to the boot
   * loader but preserve x1 and x2 to allow access to bootloader parameters
   */
#ifndef BSP_START_NEEDS_REGISTER_INITIALIZATION
  mov x5, x1    /* machine type number or ~0 for DT boot */
  mov x6, x2    /* physical address of ATAGs or DTB */
#else /* BSP_START_NEEDS_REGISTER_INITIALIZATION */
  /*
   * This block is dead code. No aarch64 targets require this. It might be
   * needed for hardware simulations or in future processor variants with
   * lock-step cores.
   */
  mov x0, XZR
  mov x1, XZR
  mov x2, XZR
  mov x3, XZR
  mov x4, XZR
  mov x5, XZR
  mov x6, XZR
  mov x7, XZR
  mov x8, XZR
  mov x9, XZR
  mov x10, XZR
  mov x11, XZR
  mov x12, XZR
  mov x13, XZR
  mov x14, XZR
  mov x15, XZR
  mov x16, XZR
  mov x17, XZR
  mov x18, XZR
  mov x19, XZR
  mov x20, XZR
  mov x21, XZR
  mov x22, XZR
  mov x23, XZR
  mov x24, XZR
  mov x25, XZR
  mov x26, XZR
  mov x27, XZR
  mov x28, XZR
  mov x29, XZR
  mov x30, XZR
#ifdef AARCH64_MULTILIB_VFP
  mov CPTR_EL3, XZR
  mov CPTR_EL2, XZR
  mov d0, XZR
  mov d1, XZR
  mov d2, XZR
  mov d3, XZR
  mov d4, XZR
  mov d5, XZR
  mov d6, XZR
  mov d7, XZR
  mov d8, XZR
  mov d9, XZR
  mov d10, XZR
  mov d11, XZR
  mov d12, XZR
  mov d13, XZR
  mov d14, XZR
  mov d15, XZR
  mov d16, XZR
  mov d17, XZR
  mov d18, XZR
  mov d19, XZR
  mov d20, XZR
  mov d21, XZR
  mov d22, XZR
  mov d23, XZR
  mov d24, XZR
  mov d25, XZR
  mov d26, XZR
  mov d27, XZR
  mov d28, XZR
  mov d29, XZR
  mov d30, XZR
  mov d31, XZR
#endif /* AARCH64_MULTILIB_VFP */
#endif /* BSP_START_NEEDS_REGISTER_INITIALIZATION */

#if defined(BSP_START_ENABLE_EL2_START_SUPPORT) || \
  defined(BSP_START_ENABLE_EL3_START_SUPPORT)
  mrs x0, CurrentEL
  cmp x0, #(1<<2)
  b.eq .L_entry_el1
#endif

#if defined(BSP_START_ENABLE_EL3_START_SUPPORT)
  cmp x0, #(2<<2)
  b.eq .L_entry_el2

  START_DISABLE_MMU_AND_CACHES 3, AARCH64_START_SCTLR_EL3, 1
  GET_INTERRUPT_STACK_END
  SET_PER_CPU_CONTROL

#ifdef BSP_START_ENABLE_EL3_PSCI
  /* The PSCI service runs on the EL3 stack of the processor */
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w1, =_AArch64_Start_el3_stacks
#else
  ldr x1, =_AArch64_Start_el3_stacks
#endif
  add x2, x0, #1
  mov x3, #AARCH64_START_EL3_STACK_SIZE
  madd x1, x2, x3, x1
#endif

  /* Without the PSCI service, the EL3 stack is the interrupt stack */
  msr spsel, #1
  mov sp, x1
  mov x19, x0

  bl bsp_start_hook_el3

  cbnz x19, .L_el3_no_boot_processor
  bl bsp_start_hook_0
.L_el3_no_boot_processor:
  /* EL2 starts with the MMU and the caches off */
  ldr x0, =AARCH64_START_SCTLR_EL2
  msr SCTLR_EL2, x0

  /* Return to EL2h with all exceptions masked */
  mov x0, #0x3c9
  msr SPSR_EL3, x0
  adr x0, .L_el2_from_el3
  msr ELR_EL3, x0
  eret
#endif

#if defined(BSP_START_ENABLE_EL2_START_SUPPORT) || \
  defined(BSP_START_ENABLE_EL3_START_SUPPORT)
.L_entry_el2:
  START_DISABLE_MMU_AND_CACHES 2, AARCH64_START_SCTLR_EL2, 1
  b .L_el2_start

.L_el2_from_el3:
  ic iallu
  tlbi alle2
  dsb sy
  isb

.L_el2_start:
  GET_INTERRUPT_STACK_END
  SET_PER_CPU_CONTROL

  /* The EL2 stack is the interrupt stack */
  msr spsel, #1
  mov sp, x1

  bl bsp_start_hook_el2

  /* Return to EL1h with all exceptions masked */
  mov x0, #0x3c5
  msr SPSR_EL2, x0
  adr x0, .L_el1_from_el2
  msr ELR_EL2, x0
  eret

.L_entry_el1:
#endif

  START_DISABLE_MMU_AND_CACHES 1, AARCH64_START_SCTLR_EL1, 1

#if defined(BSP_START_ENABLE_EL2_START_SUPPORT) || \
  defined(BSP_START_ENABLE_EL3_START_SUPPORT)
  b .L_el1_start

.L_el1_from_el2:
  START_DISABLE_MMU_AND_CACHES 1, AARCH64_START_SCTLR_EL1, 0

.L_el1_start:
#endif

  /*
   * Initialize the EL1 and EL0 controls which have no architectural reset
   * value or which the previous stage may have changed.  The PMU registers
   * exist only with PMUv3.
   */
  msr CNTV_CTL_EL0, XZR
  msr CNTP_CTL_EL0, XZR
  msr MDSCR_EL1, XZR
  msr CNTKCTL_EL1, XZR
  mrs x0, ID_AA64DFR0_EL1
  ubfx x0, x0, #8, #4
  cbz x0, .L_no_pmu
  cmp x0, #0xf
  b.eq .L_no_pmu
  mov x0, #0xffffffff
  msr PMCNTENCLR_EL0, x0
  msr PMINTENCLR_EL1, x0
  msr PMCR_EL0, XZR
.L_no_pmu:
  isb

#ifdef RTEMS_SMP
  bl _AArch64_Get_current_processor_for_system_start

  /*
   * Check that this is a configured processor.  If not, then there is
   * not much that can be done since we do not have a stack available for
   * this processor.  Just loop forever in this case.
   */
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w1, =_SMP_Processor_configured_maximum
#else
  ldr x1, =_SMP_Processor_configured_maximum
#endif
  ldr w1, [x1]
  cmp x1, x0
  bgt .Lconfigured_processor
.Linvalid_processor_wait_for_ever:
  wfe
  b .Linvalid_processor_wait_for_ever
.Lconfigured_processor:

  SET_PER_CPU_CONTROL
#else
  mov x0, #0
  SET_PER_CPU_CONTROL
#endif

  /* Calculate interrupt stack area end for current processor */
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w1, =_ISR_Stack_size
#else
  ldr x1, =_ISR_Stack_size
#endif
#ifdef RTEMS_SMP
  add x3, x0, #1
  mul x1, x1, x3
#endif
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w2, =_ISR_Stack_area_begin
#else
  ldr x2, =_ISR_Stack_area_begin
#endif
  add x3, x1, x2

  /* Disable interrupts and debug */
  msr DAIFSet, #0xa

#ifdef BSP_START_NEEDS_REGISTER_INITIALIZATION
  mov x8, XZR
  mov x9, XZR
  mov x10, XZR
  mov x11, XZR
  mov x12, XZR
  mov x13, XZR
  mov x14, XZR
  mov x15, XZR
#endif

  /*
   * SPx: the stack pointer corresponding to the current exception level
   * Normal operation for RTEMS on AArch64 uses SPx and runs on EL1
   * Exception operation (synchronous errors, IRQ, FIQ, System Errors) uses SP0
  */
#ifdef AARCH64_MULTILIB_ARCH_V8_ILP32
  ldr w1, =bsp_stack_exception_size
#else
  ldr x1, =bsp_stack_exception_size
#endif

  /* Switch to SP0 and set exception stack */
  msr spsel, #0
  mov sp, x3
  /* Switch back to SPx for normal operation */
  msr spsel, #1
  sub x3, x3, x1

  /* Set SP1 stack used for normal operation */
  mov sp, x3

  /* Stay in EL1 mode */

#ifdef AARCH64_MULTILIB_VFP
#ifdef AARCH64_MULTILIB_HAS_CPACR
  /* Read CPACR */
  mrs x0, CPACR_EL1

  /* Enable EL1 access permissions for CP10 */
  orr x0, x0, #(1 << 20)

  /* Write CPACR */
  msr CPACR_EL1, x0
  isb
#endif

  /* FPU does not need to be enabled on AArch64 */

  /* Ensure FPU traps are disabled by default */
  mrs x0, FPCR
  bic x0, x0, #((1 << 8) | (1 << 9) | (1 << 10) | (1 << 11) | (1 << 12))
  bic x0, x0, #(1 << 15)
  msr FPCR, x0

#endif /* AARCH64_MULTILIB_VFP */

  /* Branch to start hook 1 */
  bl bsp_start_hook_1

  /* Branch to boot card */
  mov x0, #0
  bl boot_card

/*
 * Cleans and invalidates each data and unified cache level up to the Level of
 * Coherency by set and way.  The function uses x7 to x17 and no memory.
 */
.L_clean_and_invalidate_data_caches:
  mrs x7, CLIDR_EL1
  ubfx x8, x7, #24, #3
  mov x9, #0
  cbz x8, .L_caches_done
.L_cache_level:
  add x10, x9, x9, lsl #1
  lsr x11, x7, x10
  and x11, x11, #7
  cmp x11, #2
  b.lt .L_next_cache_level
  lsl x12, x9, #1
  msr CSSELR_EL1, x12
  isb
  mrs x13, CCSIDR_EL1
  and x14, x13, #7
  add x14, x14, #4
  ubfx x15, x13, #3, #10
  ubfx x16, x13, #13, #15
  clz w17, w15
.L_cache_way:
  mov x10, x16
.L_cache_set:
  lsl x11, x15, x17
  orr x11, x12, x11
  lsl x13, x10, x14
  orr x11, x11, x13
  dc cisw, x11
  subs x10, x10, #1
  b.ge .L_cache_set
  subs x15, x15, #1
  b.ge .L_cache_way
.L_next_cache_level:
  add x9, x9, #1
  cmp x9, x8
  b.lt .L_cache_level
.L_caches_done:
  dsb sy
  ret

  RTEMS_ELF_NOTES
