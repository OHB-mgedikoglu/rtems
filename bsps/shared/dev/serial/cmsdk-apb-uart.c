/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSDeviceSerialCMSDKAPBUART
 *
 * @brief This source file contains the implementation of the Arm CMSDK APB
 *   UART driver.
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

#include <dev/serial/cmsdk-apb-uart.h>

#include <rtems/bspIo.h>
#include <rtems/dev/io.h>
#include <rtems/termiostypes.h>

static bool cmsdk_apb_uart_set_baud(
  cmsdk_apb_uart_context *ctx,
  uint32_t                baud
)
{
  uint32_t bauddiv;

  if ( baud == 0 ) {
    return false;
  }

  bauddiv = ctx->clock / baud;

  if ( bauddiv < CMSDK_APB_UART_BAUDDIV_MIN ) {
    return false;
  }

  ctx->regs->bauddiv = bauddiv;
  return true;
}

void cmsdk_apb_uart_initialize( cmsdk_apb_uart_context *ctx )
{
  volatile cmsdk_apb_uart *regs;

  regs = ctx->regs;
  regs->ctrl = 0;
  (void) cmsdk_apb_uart_set_baud( ctx, ctx->initial_baud );
  regs->state = CMSDK_APB_UART_STATE_TXOVERRUN |
                CMSDK_APB_UART_STATE_RXOVERRUN;
  regs->ctrl = CMSDK_APB_UART_CTRL_TX_EN | CMSDK_APB_UART_CTRL_RX_EN;
}

int cmsdk_apb_uart_output_char( volatile cmsdk_apb_uart *regs, int c )
{
  if ( rtems_output_char_is_drain( c ) ) {
    return -1;
  }

  if ( rtems_output_char_is_try( c ) ) {
    if ( ( regs->state & CMSDK_APB_UART_STATE_TXFULL ) != 0 ) {
      return -1;
    }
  } else {
    while ( ( regs->state & CMSDK_APB_UART_STATE_TXFULL ) != 0 ) {
      _IO_Relax();
    }
  }

  regs->data = (uint32_t) c & RTEMS_OUTPUT_CHAR_MASK;
  return 0;
}

int cmsdk_apb_uart_poll_char( volatile cmsdk_apb_uart *regs )
{
  uint32_t state;

  state = regs->state;

  if ( ( state & CMSDK_APB_UART_STATE_RXOVERRUN ) != 0 ) {
    regs->state = CMSDK_APB_UART_STATE_RXOVERRUN;
  }

  if ( ( state & CMSDK_APB_UART_STATE_RXFULL ) == 0 ) {
    return -1;
  }

  return (int) ( regs->data & RTEMS_OUTPUT_CHAR_MASK );
}

static bool cmsdk_apb_uart_first_open(
  rtems_termios_tty             *tty,
  rtems_termios_device_context  *base,
  struct termios                *term,
  rtems_libio_open_close_args_t *args
)
{
  cmsdk_apb_uart_context *ctx;

  (void) term;
  (void) args;

  ctx = (cmsdk_apb_uart_context *) base;
  cmsdk_apb_uart_initialize( ctx );

  return rtems_termios_set_initial_baud( tty, ctx->initial_baud ) == 0;
}

static int cmsdk_apb_uart_read_polled( rtems_termios_device_context *base )
{
  cmsdk_apb_uart_context *ctx;

  ctx = (cmsdk_apb_uart_context *) base;

  return cmsdk_apb_uart_poll_char( ctx->regs );
}

static void cmsdk_apb_uart_write_polled(
  rtems_termios_device_context *base,
  const char                   *buf,
  size_t                        len
)
{
  cmsdk_apb_uart_context *ctx;
  size_t                  i;

  ctx = (cmsdk_apb_uart_context *) base;

  for ( i = 0; i < len; ++i ) {
    (void) cmsdk_apb_uart_output_char( ctx->regs, (unsigned char) buf[ i ] );
  }
}

static bool cmsdk_apb_uart_set_attributes(
  rtems_termios_device_context *base,
  const struct termios         *term
)
{
  cmsdk_apb_uart_context *ctx;
  rtems_termios_baud_t    baud;

  if (
    ( term->c_cflag & CSIZE ) != CS8 ||
    ( term->c_cflag & ( PARENB | CSTOPB ) ) != 0
  ) {
    return false;
  }

  ctx = (cmsdk_apb_uart_context *) base;
  baud = rtems_termios_baud_to_number( term->c_ospeed );

  return cmsdk_apb_uart_set_baud( ctx, (uint32_t) baud );
}

const rtems_termios_device_handler cmsdk_apb_uart_handler = {
  .first_open = cmsdk_apb_uart_first_open,
  .poll_read = cmsdk_apb_uart_read_polled,
  .write = cmsdk_apb_uart_write_polled,
  .set_attributes = cmsdk_apb_uart_set_attributes,
  .mode = TERMIOS_POLLED
};
