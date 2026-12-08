/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSDeviceSerialCMSDKAPBUART
 *
 * @brief This header file provides the interfaces of the Arm CMSDK APB UART
 *   driver.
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

#ifndef _DEV_SERIAL_CMSDK_APB_UART_H
#define _DEV_SERIAL_CMSDK_APB_UART_H

#include <rtems/termiosdevice.h>

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup RTEMSDeviceSerialCMSDKAPBUART Arm CMSDK APB UART Driver
 *
 * @ingroup RTEMSDeviceConsole
 *
 * @brief This group contains the Arm CMSDK APB UART driver.
 *
 * The UART has a transmit buffer and a receive buffer of one character each.
 * It transmits and receives eight data bits, no parity bit and one stop bit.
 * The driver operates the device in polled mode.
 *
 * @{
 */

typedef struct {
  uint32_t data;
  uint32_t state;
  uint32_t ctrl;
  uint32_t intstatus;
  uint32_t bauddiv;
} cmsdk_apb_uart;

#define CMSDK_APB_UART_STATE_TXFULL 0x1U

#define CMSDK_APB_UART_STATE_RXFULL 0x2U

#define CMSDK_APB_UART_STATE_TXOVERRUN 0x4U

#define CMSDK_APB_UART_STATE_RXOVERRUN 0x8U

#define CMSDK_APB_UART_CTRL_TX_EN 0x1U

#define CMSDK_APB_UART_CTRL_RX_EN 0x2U

#define CMSDK_APB_UART_BAUDDIV_MIN 16U

/**
 * @brief This structure provides the context of a device.
 */
typedef struct {
  /**
   * @brief This member is the Termios device context.
   */
  rtems_termios_device_context base;

  /**
   * @brief This member references the registers of the device.
   */
  volatile cmsdk_apb_uart *regs;

  /**
   * @brief This member contains the frequency in Hz of the APB clock of the
   *   device.
   */
  uint32_t clock;

  /**
   * @brief This member contains the baud rate which
   *   cmsdk_apb_uart_initialize() sets.
   */
  uint32_t initial_baud;
} cmsdk_apb_uart_context;

/**
 * @brief This member provides the Termios device handler of the driver.
 *
 * The device context of an installed device shall be a
 * ::cmsdk_apb_uart_context.
 */
extern const rtems_termios_device_handler cmsdk_apb_uart_handler;

/**
 * @brief Sets the baud rate of the device and enables the transmitter and the
 *   receiver.
 *
 * @param[in, out] ctx is the device context.
 */
void cmsdk_apb_uart_initialize( cmsdk_apb_uart_context *ctx );

/**
 * @brief Outputs the character to the device.
 *
 * The function implements the interface of ::BSP_output_char.  The device has
 * no status which shows the end of a transmission, so the function returns
 * minus one for a request with ::RTEMS_OUTPUT_CHAR_DRAIN.
 *
 * @param[in, out] regs references the registers of the device.
 *
 * @param c is the parameter of ::BSP_output_char.
 *
 * @retval 0 The function performed the request.
 *
 * @retval -1 The function performed nothing.
 */
int cmsdk_apb_uart_output_char( volatile cmsdk_apb_uart *regs, int c );

/**
 * @brief Gets a character from the device.
 *
 * @param[in, out] regs references the registers of the device.
 *
 * @return Returns the character received by the device, if one is available,
 *   otherwise minus one.
 */
int cmsdk_apb_uart_poll_char( volatile cmsdk_apb_uart *regs );

/** @} */

#ifdef __cplusplus
}
#endif

#endif /* _DEV_SERIAL_CMSDK_APB_UART_H */
