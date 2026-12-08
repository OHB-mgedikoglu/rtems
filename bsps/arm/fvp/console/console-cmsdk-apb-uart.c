/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsARMFVP
 *
 * @brief This source file contains the console implementation which uses an
 *   Arm CMSDK APB UART.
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

#include <bspopts.h>

#ifdef ARM_FVP_CONSOLE_CMSDK_APB_UART_BASE

#include <dev/serial/cmsdk-apb-uart.h>

#include <rtems/bspIo.h>
#include <rtems/console.h>
#include <rtems/termiostypes.h>

static cmsdk_apb_uart_context arm_fvp_console_instance = {
  .base = RTEMS_TERMIOS_DEVICE_CONTEXT_INITIALIZER( "CMSDK APB UART" ),
  .regs = (volatile cmsdk_apb_uart *) ARM_FVP_CONSOLE_CMSDK_APB_UART_BASE,
  .clock = ARM_FVP_CONSOLE_CMSDK_APB_UART_CLOCK,
  .initial_baud = BSP_CONSOLE_BAUD
};

static int arm_fvp_console_output( int c )
{
  return cmsdk_apb_uart_output_char( arm_fvp_console_instance.regs, c );
}

static int arm_fvp_console_output_init( int c )
{
  cmsdk_apb_uart_initialize( &arm_fvp_console_instance );
  BSP_output_char = arm_fvp_console_output;

  return arm_fvp_console_output( c );
}

static int arm_fvp_console_input( void )
{
  return cmsdk_apb_uart_poll_char( arm_fvp_console_instance.regs );
}

BSP_output_char_function_type BSP_output_char = arm_fvp_console_output_init;

BSP_polling_getchar_function_type BSP_poll_char = arm_fvp_console_input;

rtems_status_code console_initialize(
  rtems_device_major_number major,
  rtems_device_minor_number minor,
  void                     *arg
)
{
  (void) major;
  (void) minor;
  (void) arg;

  rtems_termios_initialize();

  (void) rtems_termios_device_install(
    CONSOLE_DEVICE_NAME,
    &cmsdk_apb_uart_handler,
    NULL,
    &arm_fvp_console_instance.base
  );

  return RTEMS_SUCCESSFUL;
}

#endif /* ARM_FVP_CONSOLE_CMSDK_APB_UART_BASE */
