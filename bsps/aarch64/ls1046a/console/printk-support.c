/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64LS1046A
 *
 * @brief This source file contains the kernel character output.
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

#include <rtems/bspIo.h>

#include <libchip/ns16550.h>

#include <bsp.h>

static uint8_t ls1046a_kernel_io_get_register( uintptr_t addr, uint8_t i )
{
  volatile uint8_t *reg = (volatile uint8_t *) addr;
  return reg[ i ];
}

static void ls1046a_kernel_io_set_register(
  uintptr_t addr,
  uint8_t   i,
  uint8_t   val
)
{
  volatile uint8_t *reg = (volatile uint8_t *) addr;
  reg[ i ] = val;
}

static ns16550_context ls1046a_kernel_io_context = {
  .base = RTEMS_TERMIOS_DEVICE_CONTEXT_INITIALIZER( "Kernel I/O" ),
  .get_reg = ls1046a_kernel_io_get_register,
  .set_reg = ls1046a_kernel_io_set_register,
  .port = BSP_CONSOLE_UART_BASE,
  .clock = BSP_PLATFORM_CLOCK_FREQ / 2,
  .initial_baud = BSP_CONSOLE_BAUD,
  .has_fractional_divider_register = false
};

static int ls1046a_output_char( int c )
{
  return ns16550_polled_output_char( &ls1046a_kernel_io_context.base, c );
}

static int ls1046a_poll_char( void )
{
  return ns16550_polled_getchar( &ls1046a_kernel_io_context.base );
}

BSP_output_char_function_type     BSP_output_char = ls1046a_output_char;
BSP_polling_getchar_function_type BSP_poll_char = ls1046a_poll_char;
