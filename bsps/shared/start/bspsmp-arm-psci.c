/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSBSPsShared
 *
 * @brief PSCI-based BSP CPU start.
 */

/*
 * Copyright (C) 2021 On-Line Applications Research Corporation (OAR)
 * Written by Kinsey Moore <kinsey.moore@oarcorp.com>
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

#include <bsp/start.h>
#include <bsp/bspsmp-arm-psci.h>
#include <bsp.h>

#if defined(BSP_CPU_ON_USES_SMC) && \
  defined(BSP_START_ENABLE_EL3_START_SUPPORT) && \
  !defined(BSP_START_ENABLE_EL3_PSCI)
#error "After a start in EL3, no service handles the SMC of CPU_ON"
#endif

#if defined( AARCH64_MULTILIB_ARCH_V8 ) || \
  defined( AARCH64_MULTILIB_ARCH_V8_ILP32 )
#define REGISTER_PREFIX "x"
#else
#define REGISTER_PREFIX "r"
#endif

bool _CPU_SMP_Start_processor( uint32_t cpu_index )
{
  uint32_t PSCI_FN_SYSTEM_CPU_ON;
  uintptr_t target_cpu;
  uintptr_t ret;

#if defined( AARCH64_MULTILIB_ARCH_V8 ) || \
  defined( AARCH64_MULTILIB_ARCH_V8_ILP32 )
  PSCI_FN_SYSTEM_CPU_ON = 0xC4000003;
#else
  PSCI_FN_SYSTEM_CPU_ON = 0x84000003;
#endif

  target_cpu = _AArch_Get_PSCI_target_cpu( cpu_index );

  __asm__ volatile (
    "mov " REGISTER_PREFIX "0, %1\n"
    "mov " REGISTER_PREFIX "1, %2\n"
    "mov " REGISTER_PREFIX "2, %3\n"
    "mov " REGISTER_PREFIX "3, #0\n"
#ifdef BSP_CPU_ON_USES_SMC
    "smc #0\n"
#else
    "hvc #0\n"
#endif
    "mov %0, " REGISTER_PREFIX "0\n"
    : "=r" ( ret ) : "r" ( PSCI_FN_SYSTEM_CPU_ON ), "r" ( target_cpu ),
    "r" ( _start )
    : REGISTER_PREFIX "0", REGISTER_PREFIX "1", REGISTER_PREFIX "2",
    REGISTER_PREFIX "3"
  );

  return ret == 0;
}
