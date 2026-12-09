/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64LS1046A
 *
 * @brief Console configuration.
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

#include <rtems/console.h>

#include <libchip/ns16550.h>

#include <bsp.h>
#include <bsp/console-termios.h>
#include <bsp/irq.h>
#include <stdint.h>

static uint8_t ls1046a_uart_get_register( uintptr_t addr, uint8_t i )
{
  volatile uint8_t *reg = (volatile uint8_t *) addr;
  return reg[ i ];
}

static void ls1046a_uart_set_register( uintptr_t addr, uint8_t i, uint8_t val )
{
  volatile uint8_t *reg = (volatile uint8_t *) addr;
  reg[ i ] = val;
}

#ifdef LS1046A_ENABLE_UART_1
static ns16550_context ls1046a_uart_context_1 = {
  .base = RTEMS_TERMIOS_DEVICE_CONTEXT_INITIALIZER( "UART 1" ),
  .get_reg = ls1046a_uart_get_register,
  .set_reg = ls1046a_uart_set_register,
  .port = UART1_BASE_ADDR,
  .irq = BSP_IRQ_DUART1,
  .clock = BSP_PLATFORM_CLOCK_FREQ / 2,
  .initial_baud = BSP_CONSOLE_BAUD,
  .has_fractional_divider_register = false
};
#endif

#ifdef LS1046A_ENABLE_UART_2
static ns16550_context ls1046a_uart_context_2 = {
  .base = RTEMS_TERMIOS_DEVICE_CONTEXT_INITIALIZER( "UART 2" ),
  .get_reg = ls1046a_uart_get_register,
  .set_reg = ls1046a_uart_set_register,
  .port = UART2_BASE_ADDR,
  .irq = BSP_IRQ_DUART1,
  .clock = BSP_PLATFORM_CLOCK_FREQ / 2,
  .initial_baud = BSP_CONSOLE_BAUD,
  .has_fractional_divider_register = false
};
#endif

#ifdef LS1046A_ENABLE_UART_3
static ns16550_context ls1046a_uart_context_3 = {
  .base = RTEMS_TERMIOS_DEVICE_CONTEXT_INITIALIZER( "UART 3" ),
  .get_reg = ls1046a_uart_get_register,
  .set_reg = ls1046a_uart_set_register,
  .port = UART3_BASE_ADDR,
  .irq = BSP_IRQ_DUART2,
  .clock = BSP_PLATFORM_CLOCK_FREQ / 2,
  .initial_baud = BSP_CONSOLE_BAUD,
  .has_fractional_divider_register = false
};
#endif

#ifdef LS1046A_ENABLE_UART_4
static ns16550_context ls1046a_uart_context_4 = {
  .base = RTEMS_TERMIOS_DEVICE_CONTEXT_INITIALIZER( "UART 4" ),
  .get_reg = ls1046a_uart_get_register,
  .set_reg = ls1046a_uart_set_register,
  .port = UART4_BASE_ADDR,
  .irq = BSP_IRQ_DUART2,
  .clock = BSP_PLATFORM_CLOCK_FREQ / 2,
  .initial_baud = BSP_CONSOLE_BAUD,
  .has_fractional_divider_register = false
};
#endif

const console_device console_device_table[] = {
#ifdef LS1046A_ENABLE_UART_1
  { .device_file = "/dev/ttyS0",
    .probe = ns16550_probe,
    .handler = &ns16550_handler_interrupt,
    .context = &ls1046a_uart_context_1.base },
#endif
#ifdef LS1046A_ENABLE_UART_2
  { .device_file = "/dev/ttyS1",
    .probe = ns16550_probe,
    .handler = &ns16550_handler_interrupt,
    .context = &ls1046a_uart_context_2.base },
#endif
#ifdef LS1046A_ENABLE_UART_3
  { .device_file = "/dev/ttyS2",
    .probe = ns16550_probe,
    .handler = &ns16550_handler_interrupt,
    .context = &ls1046a_uart_context_3.base },
#endif
#ifdef LS1046A_ENABLE_UART_4
  { .device_file = "/dev/ttyS3",
    .probe = ns16550_probe,
    .handler = &ns16550_handler_interrupt,
    .context = &ls1046a_uart_context_4.base },
#endif
};

const size_t console_device_count = RTEMS_ARRAY_SIZE( console_device_table );
