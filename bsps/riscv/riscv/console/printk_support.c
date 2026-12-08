/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsRISCVGeneric
 *
 * @brief This source file contains the kernel I/O support of an NS16550
 *   device at a fixed base address.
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
#include <rtems/bspIo.h>
#include <rtems/sysinit.h>

#include <libchip/ns16550.h>

#ifdef RISCV_CONSOLE_KERNEL_IO_BASE

static ns16550_context riscv_kernel_io_instance;

#if RISCV_CONSOLE_KERNEL_IO_REG_SHIFT == 2

static uint8_t riscv_kernel_io_get_reg(uintptr_t addr, uint8_t i)
{
  volatile uint32_t *reg;

  reg = (volatile uint32_t *) addr;
  return (uint8_t) reg[i];
}

static void riscv_kernel_io_set_reg(uintptr_t addr, uint8_t i, uint8_t val)
{
  volatile uint32_t *reg;

  reg = (volatile uint32_t *) addr;
  reg[i] = val;
}

#else /* RISCV_CONSOLE_KERNEL_IO_REG_SHIFT */

static uint8_t riscv_kernel_io_get_reg(uintptr_t addr, uint8_t i)
{
  volatile uint8_t *reg;

  reg = (volatile uint8_t *) addr;
  return reg[i];
}

static void riscv_kernel_io_set_reg(uintptr_t addr, uint8_t i, uint8_t val)
{
  volatile uint8_t *reg;

  reg = (volatile uint8_t *) addr;
  reg[i] = val;
}

#endif /* RISCV_CONSOLE_KERNEL_IO_REG_SHIFT */

static int riscv_kernel_io_early_init(int c);

static int riscv_kernel_io_output_char(int c)
{
  return ns16550_polled_output_char(&riscv_kernel_io_instance.base, c);
}

static int riscv_kernel_io_poll_char(void)
{
  return ns16550_polled_getchar(&riscv_kernel_io_instance.base);
}

static void riscv_kernel_io_init(void)
{
  ns16550_context *ctx;

  if (BSP_output_char != riscv_kernel_io_early_init) {
    return;
  }

  ctx = &riscv_kernel_io_instance;
  ctx->port = (uintptr_t) RISCV_CONSOLE_KERNEL_IO_BASE;
  ctx->clock = RISCV_CONSOLE_KERNEL_IO_CLOCK;
  ctx->initial_baud = BSP_CONSOLE_BAUD;
  ctx->get_reg = riscv_kernel_io_get_reg;
  ctx->set_reg = riscv_kernel_io_set_reg;
  rtems_termios_device_context_initialize(&ctx->base, "KernelIo");
  ns16550_probe(&ctx->base);

  BSP_poll_char = riscv_kernel_io_poll_char;
  BSP_output_char = riscv_kernel_io_output_char;
}

static int riscv_kernel_io_early_init(int c)
{
  riscv_kernel_io_init();
  return (*BSP_output_char)(c);
}

RTEMS_SYSINIT_ITEM(
  riscv_kernel_io_init,
  RTEMS_SYSINIT_BSP_START,
  RTEMS_SYSINIT_ORDER_FOURTH
);

BSP_output_char_function_type BSP_output_char = riscv_kernel_io_early_init;

BSP_polling_getchar_function_type BSP_poll_char;

#endif /* RISCV_CONSOLE_KERNEL_IO_BASE */
