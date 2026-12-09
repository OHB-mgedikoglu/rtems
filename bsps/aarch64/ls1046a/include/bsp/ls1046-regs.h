/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsAArch64LS1046A
 *
 * @brief Provides important register definitions for the LS1046.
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

#ifndef BSP_LS1046_REGS_H
#define BSP_LS1046_REGS_H

/**
 * @ingroup RTEMSBSPsAArch64LS1046A
 *
 * @{
 */

#define LS1046_CORES 4

#define NXP_SCFG_ADDR           0x01570000
#define SCFG_SNPCNFGCR_OFFSET   0x01A4
#define SCFG_SCRATCHRW1_OFFSET  0x0600
#define SCFG_SCRATCHRW2_OFFSET  0x0604
#define SCFG_COREBCR_OFFSET     0x0680

#define SCFG_SNPCNFGCR_SECRDSNP (1ul << (31-0))
#define SCFG_SNPCNFGCR_SECWRSNP (1ul << (31-1))

#define NXP_DCFG_ADDR     0x01EE0000
#define DCFG_BRR_OFFSET   0x0E4
#define DCFG_RSTCR_OFFSET 0x0B0

/* The register numbers n of DCFG_CCSR_RCWSRn start at 1 */
#define DCFG_RCWSR_OFFSET(n) (0x100 + 4 * ((n) - 1))

#define DCFG_RSTCR_RESET_REQ (1ul << 1)

#define NXP_WDOG1_ADDR    0x2AD00000
#define WDOG_WCR_OFFSET   0x0

#define NXP_CCI_ADDR              0x01180000
#define CCI_CONTROL_OVERRIDE_OFFSET 0x00
#define CCI_SECURE_ACCESS_OFFSET  0x08
#define CCI_STATUS_OFFSET         0x0C
#define CCI_SNOOP_CTRL_OFFSET(x)  (0x1000 * ((x)+1))

#define CCI_CONTROL_OVERRIDE_TERMINATE_BARRIERS (1ul << 3)

#define CCI_SECURE_ACCESS_CONTROL      (1ul << 0)
#define CCI_STATUS_CHANGE_PEND         (1ul << 0)
#define CCI_SNOOP_CTRL_ENABLE_EN_SNOOP (1ul << 0)
#define CCI_SNOOP_CTRL_ENABLE_EN_DVMs  (1ul << 1)

/*
 * The DDR controller registers are big-endian.  The field masks use the bit
 * numbering of the value after a byte swap.
 */
#define NXP_DDR_ADDR              0x01080000
#define DDR_EOR_OFFSET            0x0C00

#define DDR_EOR_RD_REOD_DIS       (0x7ul << (31-7))
#define DDR_EOR_WR_REOD_DIS       (1ul << (31-11))

/** @} */

#endif /* BSP_LS1046_REGS_H */
