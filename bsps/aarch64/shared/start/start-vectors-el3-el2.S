/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64Shared
 *
 * @brief This source file contains the default vector tables of EL3 and EL2.
 *   Each entry ends in the fatal error handling of RTEMS.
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
#include <rtems/asm.h>
#include <rtems/score/cpu.h>

/* The value of RTEMS_FATAL_SOURCE_EXCEPTION */
#define FATAL_SOURCE_EXCEPTION 9

/* The value of AARCH64_EXCEPTION_EL2_BASE */
#define VECTOR_BASE_EL2 16

/* The value of AARCH64_EXCEPTION_EL3_BASE */
#define VECTOR_BASE_EL3 32

.macro VECTOR_ENTRY handler, vector
	.balign 0x80
	sub	sp, sp, #AARCH64_EXCEPTION_FRAME_SIZE
	stp	x0, x1, [sp, #0x00]
	mov	x0, #\vector
	b	\handler
.endm

.macro VECTOR_TABLE name, handler, base
	.section ".text"
	.balign 0x800
	.globl	\name
\name:
	.irp	entry, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
	VECTOR_ENTRY \handler, \base + \entry
	.endr
.endm

/*
 * On entry, x0 holds the vector and the stack pointer points to the
 * exception frame, which holds x0 and x1 already.
 */
.macro SAVE_FRAME el
	str	x0, [sp, #AARCH64_EXCEPTION_FRAME_REGISTER_VECTOR_OFFSET]
	stp	x2, x3, [sp, #0x10]
	stp	x4, x5, [sp, #0x20]
	stp	x6, x7, [sp, #0x30]
	stp	x8, x9, [sp, #0x40]
	stp	x10, x11, [sp, #0x50]
	stp	x12, x13, [sp, #0x60]
	stp	x14, x15, [sp, #0x70]
	stp	x16, x17, [sp, #0x80]
	stp	x18, x19, [sp, #0x90]
	stp	x20, x21, [sp, #0xa0]
	stp	x22, x23, [sp, #0xb0]
	stp	x24, x25, [sp, #0xc0]
	stp	x26, x27, [sp, #0xd0]
	stp	x28, x29, [sp, #0xe0]
	add	x0, sp, #AARCH64_EXCEPTION_FRAME_SIZE
	stp	lr, x0, [sp, #AARCH64_EXCEPTION_FRAME_REGISTER_LR_OFFSET]
	mrs	x0, ELR_EL\el
	mrs	x1, DAIF
	stp	x0, x1, [sp, #0x100]
	mrs	x0, SPSR_EL\el
	mrs	x1, ESR_EL\el
	stp	x0, x1, [sp, #0x110]
	mrs	x0, FAR_EL\el
	str	x0, [sp, #0x120]
	mrs	x0, FPSR
	mrs	x1, FPCR
	stp	x0, x1, [sp, #AARCH64_EXCEPTION_FRAME_REGISTER_FPSR_OFFSET]
	stp	q0, q1, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x000)]
	stp	q2, q3, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x020)]
	stp	q4, q5, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x040)]
	stp	q6, q7, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x060)]
	stp	q8, q9, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x080)]
	stp	q10, q11, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x0a0)]
	stp	q12, q13, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x0c0)]
	stp	q14, q15, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x0e0)]
	stp	q16, q17, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x100)]
	stp	q18, q19, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x120)]
	stp	q20, q21, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x140)]
	stp	q22, q23, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x160)]
	stp	q24, q25, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x180)]
	stp	q26, q27, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x1a0)]
	stp	q28, q29, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x1c0)]
	stp	q30, q31, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x1e0)]
.endm

.macro VECTOR_HANDLER name, el
	.section ".text"
\name:
	SAVE_FRAME \el
	mov	x0, #FATAL_SOURCE_EXCEPTION
	mov	x1, sp
	bl	_Terminate
.endm

#ifdef BSP_START_ENABLE_EL3_PSCI
/*
 * The synchronous exception of a lower EL in AArch64 goes to the PSCI
 * dispatcher.  Each other entry ends in the fatal error handling.
 */
	.section ".text"
	.balign 0x800
	.globl	_AArch64_Exception_table_el3_psci
_AArch64_Exception_table_el3_psci:
	.irp	entry, 0, 1, 2, 3, 4, 5, 6, 7
	VECTOR_ENTRY .Lhandler_el3, VECTOR_BASE_EL3 + \entry
	.endr
	VECTOR_ENTRY .Lhandler_el3_psci, VECTOR_BASE_EL3 + 8
	.irp	entry, 9, 10, 11, 12, 13, 14, 15
	VECTOR_ENTRY .Lhandler_el3, VECTOR_BASE_EL3 + \entry
	.endr

/*
 * The dispatcher returns for a served call.  The handler then restores the
 * registers from the frame and returns behind the SMC.  SMCCC requires that
 * the call preserves the SIMD and floating-point registers.
 */
	.section ".text"
.Lhandler_el3_psci:
	SAVE_FRAME 3
	mov	x0, sp
	bl	_AArch64_Exception_el3_psci_dispatch
	ldp	q0, q1, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x000)]
	ldp	q2, q3, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x020)]
	ldp	q4, q5, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x040)]
	ldp	q6, q7, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x060)]
	ldp	q8, q9, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x080)]
	ldp	q10, q11, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x0a0)]
	ldp	q12, q13, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x0c0)]
	ldp	q14, q15, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x0e0)]
	ldp	q16, q17, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x100)]
	ldp	q18, q19, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x120)]
	ldp	q20, q21, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x140)]
	ldp	q22, q23, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x160)]
	ldp	q24, q25, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x180)]
	ldp	q26, q27, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x1a0)]
	ldp	q28, q29, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x1c0)]
	ldp	q30, q31, [sp, #(AARCH64_EXCEPTION_FRAME_REGISTER_Q0_OFFSET + 0x1e0)]
	ldp	x0, x1, [sp, #AARCH64_EXCEPTION_FRAME_REGISTER_FPSR_OFFSET]
	msr	FPSR, x0
	msr	FPCR, x1
	ldp	x0, x1, [sp, #0x00]
	ldp	x2, x3, [sp, #0x10]
	ldp	x4, x5, [sp, #0x20]
	ldp	x6, x7, [sp, #0x30]
	ldp	x8, x9, [sp, #0x40]
	ldp	x10, x11, [sp, #0x50]
	ldp	x12, x13, [sp, #0x60]
	ldp	x14, x15, [sp, #0x70]
	ldp	x16, x17, [sp, #0x80]
	ldp	x18, x19, [sp, #0x90]
	ldp	x20, x21, [sp, #0xa0]
	ldp	x22, x23, [sp, #0xb0]
	ldp	x24, x25, [sp, #0xc0]
	ldp	x26, x27, [sp, #0xd0]
	ldp	x28, x29, [sp, #0xe0]
	ldr	lr, [sp, #AARCH64_EXCEPTION_FRAME_REGISTER_LR_OFFSET]
	add	sp, sp, #AARCH64_EXCEPTION_FRAME_SIZE
	eret

#endif /* BSP_START_ENABLE_EL3_PSCI */

	VECTOR_TABLE _AArch64_Exception_table_el3, .Lhandler_el3, VECTOR_BASE_EL3
	VECTOR_TABLE _AArch64_Exception_table_el2, .Lhandler_el2, VECTOR_BASE_EL2
	VECTOR_HANDLER .Lhandler_el3, 3
	VECTOR_HANDLER .Lhandler_el2, 2
