/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64LS1046A
 *
 * @brief This header file provides core definitions for the Layerscape LS1046A.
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

#ifndef LIBBSP_AARCH64_LS1046A_BSP_H
#define LIBBSP_AARCH64_LS1046A_BSP_H

/**
 * @defgroup RTEMSBSPsAArch64LS1046A
 *
 * @ingroup RTEMSBSPsAArch64
 *
 * @brief This group contains the BSP for Layerscape LS1046A.
 *
 * @{
 */

#include <bspopts.h>

#define BSP_FEATURE_IRQ_EXTENSION

#define BSP_CPU_ON_USES_SMC

#define BSP_RESET_SMC

#ifndef ASM

#include <bsp/default-initial-extension.h>
#include <bsp/start.h>

#include <rtems.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

LINKER_SYMBOL(bsp_dram1_base)
LINKER_SYMBOL(bsp_dram1_end)
LINKER_SYMBOL(bsp_dram2_base)
LINKER_SYMBOL(bsp_dram2_end)
LINKER_SYMBOL(bsp_dram3_base)
LINKER_SYMBOL(bsp_dram3_end)

#define BSP_ARM_GIC_CPUIF_BASE 0x01420000
#define BSP_ARM_GIC_DIST_BASE  0x01410000

#define DUART1_BASE_ADDR 0x21C0000
#define DUART2_BASE_ADDR 0x21D0000

#define UART1_BASE_ADDR ( DUART1_BASE_ADDR + 0x500 )
#define UART2_BASE_ADDR ( DUART1_BASE_ADDR + 0x600 )
#define UART3_BASE_ADDR ( DUART2_BASE_ADDR + 0x500 )
#define UART4_BASE_ADDR ( DUART2_BASE_ADDR + 0x600 )

#define BSP_CONSOLE_UART_BASE UART1_BASE_ADDR

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* ASM */

/** @} */ /* RTEMSBSPsAArch64RaspberryPi5 */

#endif /* LIBBSP_AARCH64_LS1046A_BSP_H */
