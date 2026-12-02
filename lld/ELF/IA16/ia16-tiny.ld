/* IA-16 tiny: the PSP, code, near data and stack share one segment. */
ENTRY(_start)
SECTIONS {
  ASSERT(DEFINED(_start), "IA-16 tiny requires _start")
  __ia16_code_base = 0;
  __ia16_data_base = 0;
  __code_paragraph = 0;
  . = 0x100;
  .text : { *(.text .text.*) }
  .rodata : { *(.rodata .rodata.*) }
  .data : { *(.data .data.*) }
  .fardata : { *(.fardata .fardata.*) }
  .bss (NOLOAD) : {
    __ia16_bss_start = .;
    *(.bss .bss.* .nearbss .nearbss.* COMMON)
    __ia16_bss_end = .;
  }
  .hugedata : { *(.hugedata .hugedata.* .hugerodata .hugerodata.* .huge .huge.*) }
  .hugebss (NOLOAD) : {
    __ia16_huge_bss_start = .;
    *(.hugebss .hugebss.*)
    __ia16_huge_bss_end = .;
  }
  PROVIDE(__ia16_stack_floor = .);
  __ia16_near_bss_start = __ia16_bss_start;
  __ia16_near_bss_end = __ia16_bss_end;
  PROVIDE(__ia16_stack_reserve = 256);
  __ia16_image_paragraphs = (. + 15) / 16;
  __ia16_bss_count_low = (__ia16_bss_end - __ia16_bss_start) & 65535;
  __ia16_bss_count_high = (__ia16_bss_end - __ia16_bss_start) >> 16;
  __ia16_huge_bss_count_low = (__ia16_huge_bss_end - __ia16_huge_bss_start) & 65535;
  __ia16_huge_bss_count_high = (__ia16_huge_bss_end - __ia16_huge_bss_start) >> 16;
  .note.ia16.abi : { *(.note.ia16.abi) }
  .note.ia16.mode : { *(.note.ia16.mode) }
  ASSERT(. <= 0x10000, "IA-16 tiny image exceeds one 64 KiB segment")
}
