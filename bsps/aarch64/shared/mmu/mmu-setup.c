/* SPDX-License-Identifier: BSD-2-Clause */

/**
 * @file
 *
 * @ingroup aarch64_start
 *
 * @brief AArch64 MMU configuration.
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

#include <bsp/aarch64-mmu.h>

#include <bsp/fatal.h>
#include <bsp/linker-symbols.h>
#include <bsp/start.h>
#include <rtems/score/aarch64-system-registers.h>
#include <rtems/score/assert.h>

/*
 * Some BSPs set up the MMU before the start code clears the .bss section, so
 * the object is in the .data section.
 */
RTEMS_SECTION( ".data.aarch64_mmu_instance" )
aarch64_mmu_control aarch64_mmu_instance;

/*
 * With the 64 KiB granule, the walk uses levels 1, 2, and 3.  This code
 * numbers them 0, 1, and 2.  A descriptor of level 1 cannot be a block.
 */
#define MMU_MAX_SUBTABLE_PAGE_BITS ( 2 * MMU_BITS_PER_LEVEL + MMU_PAGE_BITS )

#define MMU_ENTRIES_PER_TABLE ( 1U << MMU_BITS_PER_LEVEL )

/*
 * These descriptor fields select the output address, the memory attributes,
 * the shareability, and the descriptor type.  A change of one of them in a
 * valid descriptor needs the break-before-make sequence of the Arm
 * Architecture Reference Manual, section D5.10.1.
 */
#define MMU_DESC_BREAK_MASK \
  ( MMU_DESC_PAGE_TABLE_MASK | MMU_DESC_MAIR_ATTR( 0x3 ) | \
    MMU_DESC_SH_INNER | MMU_DESC_TYPE_TABLE | MMU_DESC_VALID )

/* The attribute indices 2 and 3 select Normal memory */
BSP_START_TEXT_SECTION static inline bool aarch64_mmu_is_normal( uint64_t flags )
{
  return ( flags & MMU_DESC_VALID ) != 0 &&
    ( flags & MMU_DESC_MAIR_ATTR( 0x2 ) ) != 0;
}

BSP_START_TEXT_SECTION static inline bool aarch64_mmu_is_valid( uint64_t descriptor )
{
  return ( descriptor & MMU_DESC_VALID ) != 0;
}

/*
 * In a descriptor of level 1 or 2, the bit selects a table.  In a descriptor
 * of level 3, the same bit selects a page, so the walk never calls this
 * function for a descriptor of level 3.
 */
BSP_START_TEXT_SECTION static inline bool aarch64_mmu_is_table( uint64_t descriptor )
{
  return ( descriptor & ( MMU_DESC_TYPE_TABLE | MMU_DESC_VALID ) ) ==
    ( MMU_DESC_TYPE_TABLE | MMU_DESC_VALID );
}

BSP_START_TEXT_SECTION static inline uint64_t *aarch64_mmu_get_table( uint64_t descriptor )
{
  return (uint64_t *) (uintptr_t) ( descriptor & MMU_DESC_PAGE_TABLE_MASK );
}

/*
 * The function fills the page table with the descriptors of a split block.
 * The descriptors keep the attributes of the block.  A page table below an
 * invalid descriptor gets invalid descriptors.
 */
BSP_START_TEXT_SECTION static void aarch64_mmu_page_table_set_blocks(
  uint64_t *page_table,
  uint64_t  base,
  uint32_t  bits_offset,
  uint64_t  default_attr
)
{
  uint64_t page_flag;
  uint32_t i;

  if ( !aarch64_mmu_is_valid( default_attr ) ) {
    /*
     * With the MMU off, the table is Device memory.  A call of memset() may
     * use DC ZVA, which raises an alignment fault on Device memory.
     */
    volatile uint64_t *entries = page_table;

    for ( i = 0; i < MMU_ENTRIES_PER_TABLE; ++i ) {
      entries[ i ] = 0;
    }

    return;
  }

  page_flag = 0;

  if ( bits_offset == MMU_PAGE_BITS ) {
    page_flag = MMU_DESC_TYPE_PAGE;
  }

  for ( i = 0; i < MMU_ENTRIES_PER_TABLE; ++i ) {
    page_table[ i ] = base | ( (uint64_t) i << bits_offset ) | default_attr |
      page_flag;
  }
}

/*
 * The invalidation reaches the TLB of each processor of the inner shareable
 * domain.  The ISB after each DSB is the workaround of the Cortex-A72 erratum
 * 1387635.
 */
BSP_START_TEXT_SECTION static void aarch64_mmu_invalidate_tlb( void )
{
  __asm__ volatile (
    "dsb ishst\n"
    "tlbi vmalle1is\n"
    "dsb ish\n"
    "isb"
    : : : "memory"
  );
}

/*
 * The translation tables map each address with global entries, so the
 * invalidation covers all address space identifiers.
 */
BSP_START_TEXT_SECTION static void aarch64_mmu_invalidate_tlb_by_address(
  uint64_t address
)
{
  __asm__ volatile (
    "dsb ishst\n"
    "tlbi vaae1is, %0\n"
    "dsb ish\n"
    "isb"
    : : "r" ( address >> 12 ) : "memory"
  );
}

BSP_START_TEXT_SECTION static void aarch64_mmu_clean_and_invalidate_data_cache(
  uint64_t begin,
  uint64_t size
)
{
  uint64_t line_size;
  uint64_t address;
  uint64_t end;

  line_size = UINT32_C( 4 ) <<
    AARCH64_CTR_EL0_DMINLINE_GET( _AArch64_Read_ctr_el0() );
  end = begin + size;

  for ( address = begin; address < end; address += line_size ) {
    __asm__ volatile ( "dc civac, %0" : : "r" ( address ) : "memory" );
  }

  __asm__ volatile ( "dsb ish" : : : "memory" );
}

/*
 * The function writes a page, block, or invalid descriptor which maps the
 * memory area of the address and the size.  While the translation tables are
 * live, a change of a field of MMU_DESC_BREAK_MASK from one valid descriptor
 * to another uses the break-before-make sequence.  Each other change takes
 * effect with the TLB invalidation at the end of the mapping.
 *
 * Lines of the memory area may be in the data caches.  They conflict with a
 * new memory type, so the function cleans and invalidates them through the
 * new translation.  The cache maintenance by address applies to each memory
 * type.
 */
BSP_START_TEXT_SECTION static void aarch64_mmu_set_descriptor(
  aarch64_mmu_control *control,
  uint64_t            *descriptor,
  uint64_t             value,
  uint64_t             address,
  uint64_t             size
)
{
  uint64_t old;

  old = *descriptor;

  if ( old == value ) {
    return;
  }

  if (
    control->live && aarch64_mmu_is_valid( old ) &&
    aarch64_mmu_is_valid( value ) &&
    ( ( old ^ value ) & MMU_DESC_BREAK_MASK ) != 0
  ) {
    *descriptor = 0;
    aarch64_mmu_invalidate_tlb_by_address( address );
    *descriptor = value;

    if (
      aarch64_mmu_is_valid( value ) &&
      ( ( old ^ value ) & MMU_DESC_MAIR_ATTR( 0x3 ) ) != 0
    ) {
      __asm__ volatile ( "dsb ishst\nisb" : : : "memory" );
      aarch64_mmu_clean_and_invalidate_data_cache( address, size );
    }

    return;
  }

  *descriptor = value;
  control->invalidate = true;
}

/*
 * The function writes the table descriptor of a new page table to an invalid
 * descriptor or, without a live translation table, to a block descriptor.
 * The entries of the new page table are visible before its table descriptor.
 */
BSP_START_TEXT_SECTION static void aarch64_mmu_set_table_descriptor(
  aarch64_mmu_control *control,
  uint64_t            *descriptor,
  const uint64_t      *page_table
)
{
  __asm__ volatile ( "dsb ishst" : : : "memory" );
  *descriptor = (uintptr_t) page_table | MMU_DESC_TYPE_TABLE | MMU_DESC_VALID;
  control->invalidate = true;
}

BSP_START_TEXT_SECTION static void aarch64_mmu_complete_change(
  aarch64_mmu_control *control
)
{
  if ( control->live && control->invalidate ) {
    aarch64_mmu_invalidate_tlb();
  }

  control->invalidate = false;
}

BSP_START_TEXT_SECTION static size_t aarch64_mmu_page_table_available(
  const aarch64_mmu_control *control
)
{
  return ( control->page_table_next - control->page_table_limit ) >>
    MMU_PAGE_BITS;
}

BSP_START_TEXT_SECTION static uint64_t *aarch64_mmu_page_table_alloc(
  aarch64_mmu_control *control
)
{
  uintptr_t page_table;

  _Assert( aarch64_mmu_page_table_available( control ) > 0 );
  page_table = control->page_table_next - MMU_PAGE_SIZE;
  control->page_table_next = page_table;

  return (uint64_t *) page_table;
}

BSP_START_TEXT_SECTION static inline uintptr_t aarch64_mmu_get_index(
  uint64_t root_address,
  uint64_t vaddr,
  uint32_t shift
)
{
  return (uintptr_t)
    ( ( ( vaddr - root_address ) >> shift ) & ( MMU_ENTRIES_PER_TABLE - 1 ) );
}

/*
 * The count object of a mapping without a change of a descriptor.  The
 * page_tables member is the count of page tables which the mapping allocates.
 * The split member is true, if and only if the mapping splits a valid block.
 */
typedef struct {
  size_t page_tables;
  bool   split;
} aarch64_mmu_count;

/*
 * With a count object, the function changes no descriptor.  It records the
 * changes in the object.  A page table of NULL stands for a new page table.
 * Each of its entries is the descriptor of the fill parameter.
 *
 * A page table stays in place once a table descriptor references it.  A
 * mapping of a whole block below a table descriptor changes the entries of the
 * page table.  So the mapping never replaces a table descriptor and never
 * frees a page table.
 */
BSP_START_TEXT_SECTION static void aarch64_mmu_map_block(
  aarch64_mmu_control *control,
  uint64_t            *page_table,
  uint64_t             root_address,
  uint64_t             addr,
  uint64_t             size,
  int8_t               level,
  uint64_t             flags,
  aarch64_mmu_count   *count,
  uint64_t             fill
)
{
  uint32_t shift = ( 2 - level ) * MMU_BITS_PER_LEVEL + MMU_PAGE_BITS;
  uint64_t granularity = UINT64_C( 1 ) << shift;

  do {
    uintptr_t index = aarch64_mmu_get_index( root_address, addr, shift );
    uint64_t  block_bottom = RTEMS_ALIGN_DOWN( addr, granularity );
    uint64_t  chunk_size = block_bottom + granularity - addr;
    uint64_t  descriptor;

    if ( chunk_size > size ) {
      chunk_size = size;
    }

    if ( page_table != NULL ) {
      descriptor = page_table[ index ];
    } else {
      descriptor = fill;
    }

    if (
      !aarch64_mmu_is_valid( descriptor ) && !aarch64_mmu_is_valid( flags )
    ) {
      /* The chunk is not mapped and stays unmapped */
    } else if (
      level == 2 ||
      ( level == 1 && chunk_size == granularity &&
        !aarch64_mmu_is_table( descriptor ) && !aarch64_mmu_is_normal( flags ) )
    ) {
      /* A page or block descriptor maps the chunk */
      if ( count == NULL ) {
        uint64_t page_flag = 0;

        if ( level == 2 ) {
          page_flag = MMU_DESC_TYPE_PAGE;
        }

        aarch64_mmu_set_descriptor(
          control,
          &page_table[ index ],
          aarch64_mmu_is_valid( flags ) ? ( addr | flags | page_flag ) : 0,
          addr,
          chunk_size
        );
      }
    } else if (
      level == 0 || aarch64_mmu_is_table( descriptor ) ||
      !aarch64_mmu_is_valid( descriptor ) ||
      ( ( descriptor ^ flags ) &
        ~( MMU_DESC_PAGE_TABLE_MASK | MMU_DESC_TYPE_TABLE ) ) != 0
    ) {
      /*
       * A page table maps the chunk.  A block with the attributes of the
       * mapping needs no page table.
       */
      uint64_t  new_root_address = root_address + index * granularity;
      uint64_t *sub_table;
      uint64_t  sub_fill;

      if ( aarch64_mmu_is_table( descriptor ) ) {
        sub_fill = 0;

        if ( page_table != NULL ) {
          sub_table = aarch64_mmu_get_table( descriptor );
        } else {
          sub_table = NULL;
        }
      } else {
        sub_fill = descriptor & ~MMU_DESC_PAGE_TABLE_MASK;

        if ( count == NULL ) {
          sub_table = aarch64_mmu_page_table_alloc( control );
          aarch64_mmu_page_table_set_blocks(
            sub_table,
            new_root_address,
            shift - MMU_BITS_PER_LEVEL,
            sub_fill
          );
          aarch64_mmu_set_table_descriptor(
            control,
            &page_table[ index ],
            sub_table
          );
        } else {
          sub_table = NULL;
          ++count->page_tables;

          if ( aarch64_mmu_is_valid( descriptor ) ) {
            count->split = true;
          }
        }
      }

      aarch64_mmu_map_block(
        control,
        sub_table,
        new_root_address,
        addr,
        chunk_size,
        level + 1,
        flags,
        count,
        sub_fill
      );
    }

    size -= chunk_size;
    addr += chunk_size;
  } while ( size > 0 );
}

/* Get the maximum number of bits supported by this hardware */
BSP_START_TEXT_SECTION static inline uint64_t
aarch64_mmu_get_cpu_pa_bits( void )
{
#ifdef AARCH64_MMU_PHYSICAL_ADDRESS_RANGE_BITS
  return AARCH64_MMU_PHYSICAL_ADDRESS_RANGE_BITS;
#else
  uint64_t id_reg = _AArch64_Read_id_aa64mmfr0_el1();

  switch ( AARCH64_ID_AA64MMFR0_EL1_PARANGE_GET( id_reg ) ) {
  case 0:
	  return 32;
  case 1:
	  return 36;
  case 2:
	  return 40;
  case 3:
	  return 42;
  case 4:
	  return 44;
  case 5:
	  return 48;
  case 6:
	  return 52;
  default:
	  return 48;
  }
  return 48;
#endif
}

BSP_START_TEXT_SECTION rtems_status_code
aarch64_mmu_set_translation_table_entries(
  aarch64_mmu_control *control,
  const aarch64_mmu_config_entry *config
)
{
  uint64_t max_mappable = 1LLU << aarch64_mmu_get_cpu_pa_bits();
  /* Align to page boundaries */
  uint64_t begin = RTEMS_ALIGN_DOWN( config->begin, MMU_PAGE_SIZE );
  uint64_t end = RTEMS_ALIGN_UP( (uint64_t) config->end, MMU_PAGE_SIZE );
  uint64_t size = end - begin;
  aarch64_mmu_count count;

  if ( config->begin == config->end ) {
    return RTEMS_SUCCESSFUL;
  }

  if ( begin >= max_mappable ) {
    return RTEMS_INVALID_ADDRESS;
  }

  if ( size > max_mappable - begin ) {
    return RTEMS_INVALID_SIZE;
  }

  control->live = ( _AArch64_Read_sctlr_el1() & AARCH64_SCTLR_EL1_M ) != 0;
  count.page_tables = 0;
  count.split = false;
  aarch64_mmu_map_block(
    control,
    control->ttb,
    0x0,
    begin,
    size,
    0,
    config->flags,
    &count,
    0
  );

  if ( control->live && count.split ) {
    return RTEMS_INCORRECT_STATE;
  }

  if ( count.page_tables > aarch64_mmu_page_table_available( control ) ) {
    return RTEMS_TOO_MANY;
  }

  aarch64_mmu_map_block(
    control,
    control->ttb,
    0x0,
    begin,
    size,
    0,
    config->flags,
    NULL,
    0
  );
  aarch64_mmu_complete_change( control );

  return RTEMS_SUCCESSFUL;
}

BSP_START_TEXT_SECTION static void aarch64_mmu_invalidate_data_cache(
  const void *begin,
  const void *end
)
{
  uintptr_t line_size;
  uintptr_t address;

  line_size = UINT32_C( 4 ) <<
    AARCH64_CTR_EL0_DMINLINE_GET( _AArch64_Read_ctr_el0() );
  address = RTEMS_ALIGN_DOWN( (uintptr_t) begin, line_size );

  while ( address < (uintptr_t) end ) {
    __asm__ volatile ( "dc ivac, %0" : : "r" ( address ) : "memory" );
    address += line_size;
  }
}

/*
 * The boot processor wrote these areas with the data cache off.  A line of the
 * previous stage in the data cache would return the old content after the MMU
 * enable.  The function discards the lines of these areas.
 */
BSP_START_TEXT_SECTION static void aarch64_mmu_invalidate_start_areas(
  const aarch64_mmu_control *control
)
{
  aarch64_mmu_invalidate_data_cache(
    bsp_section_fast_text_begin,
    bsp_section_fast_text_end
  );
  aarch64_mmu_invalidate_data_cache(
    bsp_section_fast_data_begin,
    bsp_section_fast_data_end
  );
  aarch64_mmu_invalidate_data_cache(
    bsp_section_vector_begin,
    bsp_section_vector_end
  );
  aarch64_mmu_invalidate_data_cache(
    bsp_section_data_begin,
    bsp_section_data_end
  );
  aarch64_mmu_invalidate_data_cache(
    bsp_section_bss_begin,
    bsp_section_bss_end
  );
  aarch64_mmu_invalidate_data_cache(
    bsp_section_rtemsstack_begin,
    bsp_section_rtemsstack_end
  );
  aarch64_mmu_invalidate_data_cache(
    (const void *) control->page_table_next,
    bsp_section_work_end
  );
#ifdef BSP_START_ENABLE_EL3_PSCI
  aarch64_mmu_invalidate_data_cache(
    bsp_section_el3_stack_begin,
    bsp_section_el3_stack_end
  );
#endif
  __asm__ volatile ( "dsb sy" : : : "memory" );
}

BSP_START_TEXT_SECTION void aarch64_mmu_setup_translation_table(
  aarch64_mmu_control *control,
  const aarch64_mmu_config_entry *config_table,
  size_t config_count
)
{
  uintptr_t spare;
  size_t    i;

  control->page_table_next =
    RTEMS_ALIGN_DOWN( (uintptr_t) bsp_section_work_end, MMU_PAGE_SIZE );
  control->page_table_limit =
    RTEMS_ALIGN_UP( (uintptr_t) bsp_section_work_begin, MMU_PAGE_SIZE );

  if ( aarch64_mmu_page_table_available( control ) == 0 ) {
    bsp_fatal( AARCH64_FATAL_MMU_CANNOT_MAP_BLOCK );
  }

  control->ttb = aarch64_mmu_page_table_alloc( control );
  aarch64_mmu_page_table_set_blocks(
    control->ttb,
    (uintptr_t) NULL,
    MMU_MAX_SUBTABLE_PAGE_BITS,
    0
  );

  /* Configure entries required for each memory section */
  for ( i = 0; i < config_count; ++i ) {
    rtems_status_code sc;

    sc = aarch64_mmu_set_translation_table_entries( control, &config_table[i] );

    if ( sc != RTEMS_SUCCESSFUL ) {
      bsp_fatal( AARCH64_FATAL_MMU_CANNOT_MAP_BLOCK );
    }
  }

  spare = (uintptr_t) AARCH64_MMU_TRANSLATION_TABLE_PAGES << MMU_PAGE_BITS;

  if ( aarch64_mmu_page_table_available( control ) <
       AARCH64_MMU_TRANSLATION_TABLE_PAGES ) {
    bsp_fatal( AARCH64_FATAL_MMU_CANNOT_MAP_BLOCK );
  }

  control->page_table_limit = control->page_table_next - spare;
  aarch64_mmu_invalidate_start_areas( control );
}
