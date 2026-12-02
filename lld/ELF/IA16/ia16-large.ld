/* IA-16 large: separate code, stack, and far-data segments. */
ENTRY(_start)
SECTIONS {
  ASSERT(DEFINED(_start), "IA-16 large requires _start")
  . = 0;
  __ia16_near_data_base = .;
  /* Near offset zero is the null pointer, never an addressable object. */
  .ia16.null : { BYTE(0) }
  .neardata : { KEEP(*(.neardata.ia16.startup)) *(.neardata .neardata.*) }
  .nearbss (NOLOAD) : {
    __ia16_near_bss_start = .;
    *(.nearbss .nearbss.*)
    __ia16_near_bss_end = .;
  }
  ASSERT(. <= 0x10000, "IA-16 large explicit near data exceeds one 64 KiB segment")

  . = MAX(ALIGN(16), 16);
  __ia16_code_base = .;
  __code_paragraph = __ia16_code_base / 16;
  .text : { *(.text .text.*) }
  ASSERT(. - __ia16_code_base <= 0x10000, "IA-16 large primary code exceeds one 64 KiB segment")
  /* Reserved pool insertion point; inert unless --ia16-auto-code-banks. */
  __ia16_auto_code_bank_pool_large = .;

  . = ALIGN(16);
  __ia16_far_code_base = .;
  .fartext : { *(.fartext .fartext.*) }
  ASSERT(. - __ia16_far_code_base <= 0x10000, "IA-16 large far code exceeds one 64 KiB segment")

  . = ALIGN(16);
  __ia16_stack_base = .;
  .stack (NOLOAD) : {
    __ia16_stack_bottom = .;
    KEEP(*(.stack .stack.*))
    __ia16_stack_top = .;
  }
  ASSERT(. - __ia16_stack_base <= 0x10000, "IA-16 large stack exceeds one 64 KiB segment")

  . = ALIGN(16);
  __ia16_data_base = .;
  __ia16_bss_base = __ia16_data_base;
  .data : { KEEP(*(.data.ia16.startup)) *(.rodata .rodata.*) *(.data .data.*) }
  .bss (NOLOAD) : {
    __ia16_bss_start = .;
    *(.bss .bss.* COMMON)
    __ia16_bss_end = .;
  }
  ASSERT(. - __ia16_data_base <= 0x10000, "IA-16 large primary far data exceeds one 64 KiB segment")

  . = ALIGN(16);
  __ia16_far_data_base = .;
  .fardata : { *(.fardata .fardata.* .far .far.*) }
  ASSERT(. - __ia16_far_data_base <= 0x10000, "IA-16 large secondary far data exceeds one 64 KiB segment")
  . = ALIGN(16);
  .hugedata : { *(.hugedata .hugedata.* .hugerodata .hugerodata.* .huge .huge.*) }
  .hugebss (NOLOAD) : {
    __ia16_huge_bss_start = .;
    *(.hugebss .hugebss.*)
    __ia16_huge_bss_end = .;
  }
  ASSERT(. <= 0x100000, "IA-16 explicit huge data exceeds the 20-bit real-mode address space")
  PROVIDE(__ia16_stack_floor = __ia16_stack_bottom - __ia16_stack_base);
  PROVIDE(__ia16_stack_reserve = 256);
  __ia16_image_paragraphs = (. + 15) / 16;
  __ia16_bss_count_low = (__ia16_bss_end - __ia16_bss_start) & 65535;
  __ia16_bss_count_high = (__ia16_bss_end - __ia16_bss_start) >> 16;
  __ia16_huge_bss_count_low = (__ia16_huge_bss_end - __ia16_huge_bss_start) & 65535;
  __ia16_huge_bss_count_high = (__ia16_huge_bss_end - __ia16_huge_bss_start) >> 16;
  .note.ia16.abi : { *(.note.ia16.abi) }
  .note.ia16.mode : { *(.note.ia16.mode) }
}
