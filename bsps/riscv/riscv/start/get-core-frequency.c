/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsRISCVGeneric
 *
 * @brief This source file contains the implementation of
 *   riscv_get_core_frequency() of the generic RISC-V BSP.
 */

/*
 * Copyright (c) 2018, 2026 embedded brains GmbH & Co. KG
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

#include <bsp.h>
#include <bsp/fatal.h>
#include <bsp/fdt.h>
#include <bsp/riscv.h>
#include <rtems/sysinit.h>

#include <libfdt.h>
#include <string.h>

static uint32_t riscv_core_freq;

#if RISCV_ENABLE_KENDRYTE_K210_SUPPORT != 0
uint32_t k210_get_frequency(void)
{
  k210_sysctl_t *sysctl = (k210_sysctl_t *)K210_SYSCTL_BASE;
  uint32_t cpu_clock = 0;
  uint32_t clk_freq;
  uint32_t pll0, nr, nf, od;
  uint32_t node;
  const void *fdt;
  const fdt32_t *val;
  int len;

  fdt = bsp_fdt_get();
  node = fdt_node_offset_by_compatible(fdt, -1,"fixed-clock");
  val = fdt_getprop(fdt, node, "clock-frequency", &len);
  if (val != NULL && len == 4) {
    clk_freq = fdt32_to_cpu(*val);

    if (CLKSEL0_ACLK_SEL(sysctl->clk_sel0) == 1) {
       /* PLL0 selected */
       pll0 = sysctl->pll0;
       nr = PLL_CLK_R(pll0) + 1;
       nf = PLL_CLK_F(pll0) + 1;
       od = PLL_CLK_OD(pll0) + 1;
       cpu_clock = (clk_freq / nr * nf / od)/2;
    } else {
       /* OSC selected */
       cpu_clock = clk_freq;
    }
  }
  return cpu_clock;
}
#endif

static uint32_t get_core_frequency(void)
{
#if RISCV_ENABLE_FRDME310ARTY_SUPPORT != 0 || RISCV_ENABLE_MPFS_SUPPORT != 0
  uint32_t node;
  const void *fdt;
  const char *tlclk;
  int len;
  const fdt32_t *val;

  fdt = bsp_fdt_get();
  node = fdt_node_offset_by_compatible(fdt, -1,"fixed-clock");
  tlclk = fdt_getprop(fdt, node, "clock-output-names", &len);

#if RISCV_ENABLE_FRDME310ARTY_SUPPORT != 0
  if (strcmp(tlclk,"tlclk") != 0)
#endif
#if RISCV_ENABLE_MPFS_SUPPORT != 0
  if (strcmp(tlclk,"msspllclk") != 0)
#endif
  {
    bsp_fatal(RISCV_FATAL_NO_TLCLOCK_FREQUENCY_IN_DEVICE_TREE);
  }

  val = fdt_getprop(fdt, node, "clock-frequency", &len);
  if (val != NULL && len == 4) {
    return fdt32_to_cpu(*val);
  }
#endif

#if RISCV_ENABLE_KENDRYTE_K210_SUPPORT != 0
  uint32_t cpu_clock;

  cpu_clock = k210_get_frequency();
  return cpu_clock;
#else
  return 0;
#endif

}

static void riscv_init_core_frequency(void)
{
  riscv_core_freq = get_core_frequency();
}

uint32_t riscv_get_core_frequency(void)
{
  return riscv_core_freq;
}

RTEMS_SYSINIT_ITEM(
  riscv_init_core_frequency,
  RTEMS_SYSINIT_BSP_START,
  RTEMS_SYSINIT_ORDER_THIRD
);
