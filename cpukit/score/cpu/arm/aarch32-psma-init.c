/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup RTEMSScoreCPUARMPMSAv8
 *
 * @brief This source file contains the implementation of
 *   _AArch32_PMSA_Initialize() and _AArch32_PMSA_Map_sections_to_regions().
 */

/*
 * Copyright (C) 2020, 2022 embedded brains GmbH & Co. KG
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

#include <rtems/score/aarch32-pmsa.h>

#if __ARM_ARCH >= 8 && __ARM_ARCH_PROFILE == 'R'

#include <rtems/score/aarch32-system-registers.h>
#include <rtems/score/assert.h>
#include <rtems/score/cpu.h>

#define AARCH32_PMSA_REGION_MAX \
  ( ( AARCH32_MPUIR_REGION_MASK >> AARCH32_MPUIR_REGION_SHIFT ) + 1 )

#define AARCH32_PMSA_ATTR_SHIFT 6

#define AARCH32_PMSA_ATTR_BITS ( ( UINT32_C( 1 ) << AARCH32_PMSA_ATTR_SHIFT ) - 1 )

static size_t _AArch32_PMSA_Get_region_maximum( void )
{
  return ( _AArch32_Read_mpuir() & AARCH32_MPUIR_REGION_MASK ) >>
    AARCH32_MPUIR_REGION_SHIFT;
}

void _AArch32_PMSA_Get_region(
  size_t               region_index,
  AArch32_PMSA_Region *region
)
{
  uint32_t attr_bits;
  uint32_t prbar;
  uint32_t prlar;

  _Assert( region_index < _AArch32_PMSA_Get_region_maximum() );

  _AArch32_Write_prselr( region_index );
  _ARM_Instruction_synchronization_barrier();
  prbar = _AArch32_Read_prbar();
  prlar = _AArch32_Read_prlar();

  attr_bits = AARCH32_PMSA_ATTR_BITS;
  region->base = prbar & ~attr_bits;
  region->limit = prlar & ~attr_bits;
  region->attributes = ( prlar & attr_bits ) |
    ( ( prbar & attr_bits ) << AARCH32_PMSA_ATTR_SHIFT );
}

void _AArch32_PMSA_Set_region(
  size_t                     region_index,
  const AArch32_PMSA_Region *region
)
{
  uint32_t prbar;
  uint32_t prlar;
  uint32_t attr;

  _Assert( region_index < _AArch32_PMSA_Get_region_maximum() );
  _Assert( ( region->base & AARCH32_PMSA_ATTR_BITS ) == 0 );
  _Assert( ( region->limit & AARCH32_PMSA_ATTR_BITS ) == 0 );

  prbar = region->base;
  prlar = region->limit;
  attr = region->attributes;

  prbar |= ( attr >> AARCH32_PMSA_ATTR_SHIFT ) & AARCH32_PMSA_ATTR_BITS;
  prlar |= attr & AARCH32_PMSA_ATTR_BITS;

  _AArch32_Write_prselr( region_index );
  _ARM_Instruction_synchronization_barrier();

  /*
   * The region is disabled while PRBAR and PRLAR change, so that the MPU
   * never uses the new base with the old limit.
   */
  _AArch32_Write_prlar( 0 );
  _AArch32_Write_prbar( prbar );
  _AArch32_Write_prlar( prlar );
}

void _AArch32_PMSA_Disable_region( size_t region_index )
{
  _Assert( region_index < _AArch32_PMSA_Get_region_maximum() );

  _AArch32_Write_prselr( region_index );
  _ARM_Instruction_synchronization_barrier();
  _AArch32_Write_prlar( 0 );
  _AArch32_Write_prbar( 0 );
}

static void _AArch32_PMSA_Configure(
  const AArch32_PMSA_Region *regions,
  size_t                     region_used,
  size_t                     region_max
)
{
  size_t   ri;
  uint32_t sctlr;

  for ( ri = 0 ; ri < region_used; ++ri ) {
    _AArch32_PMSA_Set_region( ri, &regions[ ri ] );
  }

  for ( ri = region_used ; ri < region_max; ++ri ) {
    _AArch32_PMSA_Disable_region( ri );
  }

  _ARM_Data_synchronization_barrier();
  sctlr = _AArch32_Read_sctlr();
  sctlr |= AARCH32_SCTLR_M | AARCH32_SCTLR_I | AARCH32_SCTLR_C;
  sctlr &= ~( AARCH32_SCTLR_A | AARCH32_SCTLR_BR );
  _AArch32_Write_sctlr( sctlr );
  _ARM_Instruction_synchronization_barrier();
}

size_t _AArch32_PMSA_Map_sections_to_regions(
  const AArch32_PMSA_Section *sections,
  size_t                      section_count,
  AArch32_PMSA_Region        *regions,
  size_t                      region_max
)
{
  size_t ri;
  size_t si;
  size_t region_used;

  region_used = 0;

  for ( si = 0; si < section_count; ++si ) {
    uint32_t base;
    uint32_t end;
    uint32_t attr;
    uint32_t limit;

    base = sections[ si ].begin;
    end = sections[ si ].end;
    attr = sections[ si ].attributes;

    if ( base == end ) {
      continue;
    }

    base = RTEMS_ALIGN_DOWN( base, AARCH32_PMSA_MIN_REGION_ALIGN );
    end = RTEMS_ALIGN_UP( end, AARCH32_PMSA_MIN_REGION_ALIGN );
    limit = end - AARCH32_PMSA_MIN_REGION_ALIGN;

    for ( ri = 0; ri < region_used; ++ri ) {
      uint32_t region_base;
      uint32_t region_limit;
      uint32_t region_attr;

      region_base = regions[ ri ].base;
      region_limit = regions[ ri ].limit;
      region_attr = regions[ ri ].attributes;

      if ( attr == region_attr ) {
        uint32_t region_end;

        if ( end - region_base <= AARCH32_PMSA_MIN_REGION_ALIGN ) {
          /* Extend the region */
          regions[ ri ].base = base;
          break;
        }

        region_end = region_limit + AARCH32_PMSA_MIN_REGION_ALIGN;

        if ( region_end - base <= AARCH32_PMSA_MIN_REGION_ALIGN ) {
          /* Extend the region */
          regions[ ri ].limit = limit;
          break;
        }

        if ( base >= region_base && end <= region_end ) {
          /* The section is contained in the region */
          break;
        }
      }

      if ( base <= region_base ) {
        size_t i;

        if ( region_used >= region_max ) {
          return 0;
        }

        for ( i = region_used; i > ri; --i ) {
          regions[ i ] = regions[ i - 1 ];
        }

        /* New first region */
        ++region_used;
        regions[ ri ].base = base;
        regions[ ri ].limit = limit;
        regions[ ri ].attributes = attr;
        break;
      }
    }

    if ( ri == region_used ) {
      if ( region_used >= region_max ) {
        return 0;
      }

      /* New last region */
      ++region_used;
      regions[ ri ].base = base;
      regions[ ri ].limit = limit;
      regions[ ri ].attributes = attr;
    }
  }

  return region_used;
}

void _AArch32_PMSA_Initialize(
  uint32_t                    memory_attributes_0,
  uint32_t                    memory_attributes_1,
  const AArch32_PMSA_Section *sections,
  size_t                      section_count
)
{
  AArch32_PMSA_Region regions[ AARCH32_PMSA_REGION_MAX ];
  size_t region_max;
  size_t region_used;

  _AArch32_Write_mair0( memory_attributes_0 );
  _AArch32_Write_mair1( memory_attributes_1 );

  region_max = _AArch32_PMSA_Get_region_maximum();
  region_used = _AArch32_PMSA_Map_sections_to_regions(
    sections,
    section_count,
    regions,
    region_max
  );

  if ( region_used > 0 ) {
    _AArch32_PMSA_Configure( regions, region_used, region_max );
  }
}

size_t _AArch32_PMSA_Find_unused_region( void )
{
  size_t region_max;
  size_t ri;

  region_max = _AArch32_PMSA_Get_region_maximum();

  for ( ri = 0; ri < region_max; ++ri ) {
    uint32_t prlar;

    _AArch32_Write_prselr( ri );
    _ARM_Instruction_synchronization_barrier();
    prlar = _AArch32_Read_prlar( );

    if ( ( prlar & AARCH32_PRLAR_EN ) == 0 ) {
      return ri;
    }
  }

  return SIZE_MAX;
}

size_t _AArch32_PMSA_Find_region( const volatile void *address )
{
  uint32_t addr;
  size_t   region_max;
  size_t   ri;

  addr = RTEMS_ALIGN_DOWN( (uintptr_t) address, AARCH32_PMSA_MIN_REGION_ALIGN );
  region_max = _AArch32_PMSA_Get_region_maximum();

  for ( ri = 0; ri < region_max; ++ri ) {
    uint32_t prlar;

    _AArch32_Write_prselr( ri );
    _ARM_Instruction_synchronization_barrier();
    prlar = _AArch32_Read_prlar( );

    if ( ( prlar & AARCH32_PRLAR_EN ) != 0 ) {
      uint32_t prbar;

      prbar = _AArch32_Read_prbar( );
      prbar &= ~AARCH32_PMSA_ATTR_BITS;
      prlar &= ~AARCH32_PMSA_ATTR_BITS;

      if ( prbar <= addr && addr <= prlar ) {
        return ri;
      }
    }
  }

  return SIZE_MAX;
}

#endif
