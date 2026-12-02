/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsRISCVGeneric
 *
 * @brief Interrupt definitions.
 */

/*
 * Copyright (C) 2018, 2026 embedded brains GmbH & Co. KG
 *
 * Copyright (c) 2015 University of York.
 * Hesham Almatary <hesham@alumni.york.ac.uk>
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
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#ifndef LIBBSP_GENERIC_RISCV_IRQ_H
#define LIBBSP_GENERIC_RISCV_IRQ_H

#ifndef ASM

#include <bsp.h>

#ifdef RISCV_INTERRUPT_EXCEPTION_COUNT
#define RISCV_INTERRUPT_VECTOR_SOFTWARE RISCV_INTERRUPT_SOFTWARE_MACHINE

#define RISCV_INTERRUPT_VECTOR_TIMER RISCV_INTERRUPT_TIMER_MACHINE

#define RISCV_INTERRUPT_VECTOR_EXTERNAL(x) \
  ((x) + RISCV_INTERRUPT_EXCEPTION_COUNT)

#define RISCV_INTERRUPT_VECTOR_IS_EXTERNAL(x) \
  ((x) >= RISCV_INTERRUPT_EXCEPTION_COUNT)

#define RISCV_INTERRUPT_VECTOR_EXTERNAL_TO_INDEX(x) \
  ((x) - RISCV_INTERRUPT_EXCEPTION_COUNT)
#else
#define RISCV_INTERRUPT_VECTOR_SOFTWARE 0

#define RISCV_INTERRUPT_VECTOR_TIMER 1

#define RISCV_INTERRUPT_VECTOR_EXTERNAL(x) ((x) + 2)

#define RISCV_INTERRUPT_VECTOR_IS_EXTERNAL(x) ((x) >= 2)

#define RISCV_INTERRUPT_VECTOR_EXTERNAL_TO_INDEX(x) ((x) - 2)
#endif

#define BSP_INTERRUPT_VECTOR_COUNT \
  RISCV_INTERRUPT_VECTOR_EXTERNAL(RISCV_MAXIMUM_EXTERNAL_INTERRUPTS)

#define BSP_INTERRUPT_CUSTOM_VALID_VECTOR

#ifdef RTEMS_SMP
/*
 * In SMP configurations, the interrupt handler dispatches the software
 * interrupt vector with bsp_interrupt_handler_dispatch_unlikely() after each
 * inter-processor interrupt.
 */
#define bsp_interrupt_record_is_spurious( vector ) \
  ( ( vector ) != RISCV_INTERRUPT_VECTOR_SOFTWARE )
#endif

#endif /* ASM */

#endif /* LIBBSP_GENERIC_RISCV_IRQ_H */
