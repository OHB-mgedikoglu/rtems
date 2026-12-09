/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsShared
 *
 * @brief This source file contains the implementation of the configuration
 *   of the Secure state of a GICv2 in EL3.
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
#include <bsp/start.h>
#include <dev/irq/arm-gic-regs.h>
#include <dev/irq/arm-gicv2-el3.h>

#define GIC_CPUIF_ICCICR_FIQ_BYP_DIS_GRP0 BSP_BIT32(5)
#define GIC_CPUIF_ICCICR_IRQ_BYP_DIS_GRP0 BSP_BIT32(6)
#define GIC_CPUIF_ICCICR_FIQ_BYP_DIS_GRP1 BSP_BIT32(7)
#define GIC_CPUIF_ICCICR_IRQ_BYP_DIS_GRP1 BSP_BIT32(8)

/*
 * A Secure access of the banked GICD_IGROUPR0 reaches the register of the
 * executing processor.
 */
BSP_START_TEXT_SECTION void arm_gic_el3_initialize_processor( void )
{
  volatile gic_dist  *dist = (volatile gic_dist *) BSP_ARM_GIC_DIST_BASE;
  volatile gic_cpuif *cpuif = (volatile gic_cpuif *) BSP_ARM_GIC_CPUIF_BASE;

  dist->icdigr[ 0 ] = 0xffffffff;
  cpuif->iccpmr = GIC_CPUIF_ICCPMR_PRIORITY( 0xff );
  cpuif->iccicr = GIC_CPUIF_ICCICR_ENABLE | GIC_CPUIF_ICCICR_ENABLE_GRP_1 |
    GIC_CPUIF_ICCICR_FIQ_EN | GIC_CPUIF_ICCICR_FIQ_BYP_DIS_GRP0 |
    GIC_CPUIF_ICCICR_IRQ_BYP_DIS_GRP0 | GIC_CPUIF_ICCICR_FIQ_BYP_DIS_GRP1 |
    GIC_CPUIF_ICCICR_IRQ_BYP_DIS_GRP1;
}

BSP_START_TEXT_SECTION void arm_gic_el3_initialize_distributor( void )
{
  volatile gic_dist *dist = (volatile gic_dist *) BSP_ARM_GIC_DIST_BASE;
  uint32_t           lines;
  uint32_t           i;

  lines = GIC_DIST_ICDICTR_IT_LINES_NUMBER_GET( dist->icdictr );

  for ( i = 1; i <= lines; ++i ) {
    dist->icdigr[ i ] = 0xffffffff;
  }

  dist->icddcr = GIC_DIST_ICDDCR_ENABLE | GIC_DIST_ICDDCR_ENABLE_GRP_1;
}
