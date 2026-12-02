/* IA-16 medium: near data and stack, with separate code segments. */
ENTRY(_start)
SECTIONS {
  ASSERT(DEFINED(_start), "IA-16 medium requires _start")
  . = 0;
  __ia16_near_data_base = .;
  /* Near offset zero is the null pointer, never an addressable object. */
  .ia16.null : { BYTE(0) }
  .neardata : { KEEP(*(.neardata.ia16.startup)) *(.neardata .neardata.*) }
  .rodata : { *(.rodata .rodata.*) }
  .data : { KEEP(*(.data.ia16.startup)) *(.data .data.*) }
  __llvm_prf_data : {
    PROVIDE_HIDDEN(__start___llvm_prf_data = .);
    KEEP(*(__llvm_prf_data))
    . = ALIGN(. > ADDR(__llvm_prf_data) ? 8 : 1);
    PROVIDE_HIDDEN(__stop___llvm_prf_data = .);
  }
  __llvm_prf_cnts : {
    PROVIDE_HIDDEN(__start___llvm_prf_cnts = .);
    KEEP(*(__llvm_prf_cnts))
    PROVIDE_HIDDEN(__stop___llvm_prf_cnts = .);
  }
  __llvm_prf_names : {
    PROVIDE_HIDDEN(__start___llvm_prf_names = .);
    KEEP(*(__llvm_prf_names))
    PROVIDE_HIDDEN(__stop___llvm_prf_names = .);
  }
  ASSERT(ADDR(__llvm_prf_cnts) + SIZEOF(__llvm_prf_cnts) - ADDR(__llvm_prf_data) <= 32767,
         "IA-16 profile metadata and counters exceed near relative-pointer span")
  ASSERT(SIZEOF(__llvm_prf_names) <= 32767,
         "IA-16 profile names exceed near pointer-difference span")
  ASSERT(SIZEOF(__llvm_prf_data) + SIZEOF(__llvm_prf_cnts) + SIZEOF(__llvm_prf_names) == 0 ||
         ADDR(__llvm_prf_names) + SIZEOF(__llvm_prf_names) < 0x10000,
         "IA-16 profile section end is not a representable near pointer")
  __ia16_bss_base = __ia16_near_data_base;
  .bss (NOLOAD) : {
    __ia16_bss_start = .;
    *(.bss .bss.* .nearbss .nearbss.* COMMON)
    __ia16_bss_end = .;
  }
  . = ALIGN(2);
  __ia16_stack_base = 0;
  .stack (NOLOAD) : {
    __ia16_stack_bottom = .;
    KEEP(*(.stack .stack.*))
    __ia16_stack_top = .;
  }
  ASSERT(. <= 0x10000, "IA-16 medium near data and stack exceed one 64 KiB segment")

  . = MAX(ALIGN(16), 16);
  __ia16_code_base = .;
  __code_paragraph = __ia16_code_base / 16;
  .text : { *(.text .text.*) }
  ASSERT(. - __ia16_code_base <= 0x10000, "IA-16 medium primary code exceeds one 64 KiB segment")
  /* Reserved pool insertion point; inert unless --ia16-auto-code-banks. */
  __ia16_auto_code_bank_pool_medium = .;

  . = ALIGN(16);
  __ia16_far_code_base = .;
  .fartext : { *(.fartext .fartext.*) }
  ASSERT(. - __ia16_far_code_base <= 0x10000, "IA-16 medium far code exceeds one 64 KiB segment")

  . = ALIGN(16);
  __ia16_data_base = .;
  .fardata : { *(.fardata .fardata.* .far .far.*) }
  ASSERT(. - __ia16_data_base <= 0x10000, "IA-16 medium explicit far data exceeds one 64 KiB segment")
  . = ALIGN(16);
  .hugedata : { *(.hugedata .hugedata.* .hugerodata .hugerodata.* .huge .huge.*) }
  .hugebss (NOLOAD) : {
    __ia16_huge_bss_start = .;
    *(.hugebss .hugebss.*)
    __ia16_huge_bss_end = .;
  }
  ASSERT(. <= 0x100000, "IA-16 explicit huge data exceeds the 20-bit real-mode address space")
  PROVIDE(__ia16_stack_floor = __ia16_stack_bottom - __ia16_stack_base);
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
}
