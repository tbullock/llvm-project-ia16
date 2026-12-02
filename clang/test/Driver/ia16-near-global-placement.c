// REQUIRES: ia16-registered-target, lld
// RUN: split-file %s %t
// DEFINE: %{cc} = %clang --target=ia16-unknown-none-elf -ffreestanding -fno-builtin -c %t/input.c -o %t/input.o
// DEFINE: %{dump} = llvm-objdump -D -z --show-all-symbols
// DEFINE: %{object} = llvm-objdump --syms %t/input.o > %t/object.txt && \
// DEFINE:   llvm-readobj --sections --relocations %t/input.o >> %t/object.txt && \
// DEFINE:   FileCheck %s --check-prefix=OBJECT < %t/object.txt && \
// DEFINE:   %{dump} --disassemble-symbols=near_alias,near_value %t/input.o | FileCheck %s --check-prefix=VALUE && \
// DEFINE:   %{dump} --disassemble-symbols=near_const %t/input.o | FileCheck %s --check-prefix=CONSTANT && \
// DEFINE:   ld.lld -m elf_i386 -r %t/input.o -o %t/partial.o
// DEFINE: %{split} = llvm-objdump --syms %t/input.o | FileCheck %s --check-prefix=SPLIT && \
// DEFINE:   llvm-readelf --sections %t/input.o | FileCheck %s --check-prefix=SPLIT-SECTIONS
// DEFINE: %{real_split} = %{split} && llvm-readelf --sections %t/input.o | FileCheck %s --check-prefix=REAL-SECTIONS
// DEFINE: %{link} = ld.lld -m elf_i386 -N --emit-relocs %t/partial.o -o %t/linked.elf
// DEFINE: %{linked} = %{dump} --disassemble-symbols=near_alias,near_value %t/linked.elf > %t/linked.txt && \
// DEFINE:   %{dump} --disassemble-symbols=near_pointer %t/linked.elf >> %t/linked.txt && \
// DEFINE:   FileCheck %s --check-prefix=LINKED < %t/linked.txt
// DEFINE: %{real_distant} = %{link} -T %t/distant.ld && %{linked} && \
// DEFINE:   llvm-objdump --syms %t/linked.elf | FileCheck %s --check-prefixes=DISTANT,REAL-DISTANT
// DEFINE: %{protected_distant} = %{link} -T %t/distinct-protected.ld && %{linked} && \
// DEFINE:   llvm-objdump --syms %t/linked.elf | FileCheck %s --check-prefixes=DISTANT,PROTECTED-DISTANT
// DEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-tiny.ld

// DEFINE: %{case} = %{cc} -mreal-mode -mcmodel=tiny
// DEFINE: %{check} = %{object} && %{link} -T %{script} && %{linked}
// RUN: %{case} -march=i8086 -O0 && %{check}
// RUN: %{case} -march=i8086 -O2 && %{check}
// RUN: %{case} -march=i8086 -Os && %{check}
// RUN: %{case} -march=i80186 -O0 && %{check}
// RUN: %{case} -march=i80186 -O2 && %{check}
// RUN: %{case} -march=i80186 -Os && %{check}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-small.ld
// REDEFINE: %{case} = %{cc} -mreal-mode -mcmodel=small
// REDEFINE: %{check} = %{object} && %{link} -T %{script} && %{linked}
// RUN: %{case} -march=i8086 -O0 && %{check}
// RUN: %{case} -march=i8086 -O2 && %{check}
// RUN: %{case} -march=i8086 -Os && %{check}
// RUN: %{case} -march=i80186 -O0 && %{check}
// RUN: %{case} -march=i80186 -O2 && %{check}
// RUN: %{case} -march=i80186 -Os && %{check}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-medium.ld
// REDEFINE: %{case} = %{cc} -mreal-mode -mcmodel=medium
// REDEFINE: %{check} = %{object} && %{link} -T %{script} && %{linked}
// RUN: %{case} -march=i8086 -O0 && %{check}
// RUN: %{case} -march=i8086 -O2 && %{check}
// RUN: %{case} -march=i8086 -Os && %{check}
// RUN: %{case} -march=i80186 -O0 && %{check}
// RUN: %{case} -march=i80186 -O2 && %{check}
// RUN: %{case} -march=i80186 -Os && %{check}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-compact.ld
// REDEFINE: %{case} = %{cc} -mreal-mode -mcmodel=compact -DSPLIT -fdata-sections
// REDEFINE: %{check} = %{object} && %{real_split} && %{link} -T %{script} && %{linked} && %{real_distant}
// RUN: %{case} -march=i8086 -O0 && %{check}
// RUN: %{case} -march=i8086 -O2 && %{check}
// RUN: %{case} -march=i8086 -Os && %{check}
// RUN: %{case} -march=i80186 -O0 && %{check}
// RUN: %{case} -march=i80186 -O2 && %{check}
// RUN: %{case} -march=i80186 -Os && %{check}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-large.ld
// REDEFINE: %{case} = %{cc} -mreal-mode -mcmodel=large -DSPLIT -fdata-sections
// REDEFINE: %{check} = %{object} && %{real_split} && %{link} -T %{script} && %{linked} && %{real_distant}
// RUN: %{case} -march=i8086 -O0 && %{check}
// RUN: %{case} -march=i8086 -O2 && %{check}
// RUN: %{case} -march=i8086 -Os && %{check}
// RUN: %{case} -march=i80186 -O0 && %{check}
// RUN: %{case} -march=i80186 -O2 && %{check}
// RUN: %{case} -march=i80186 -Os && %{check}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-huge.ld
// REDEFINE: %{case} = %{cc} -mreal-mode -mcmodel=huge
// REDEFINE: %{check} = %{object} && %{link} -T %{script} && %{linked}
// RUN: %{case} -march=i8086 -O0 && %{check}
// RUN: %{case} -march=i8086 -O2 && %{check}
// RUN: %{case} -march=i8086 -Os && %{check}
// RUN: %{case} -march=i80186 -O0 && %{check}
// RUN: %{case} -march=i80186 -O2 && %{check}
// RUN: %{case} -march=i80186 -Os && %{check}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-small.ld
// REDEFINE: %{case} = %{cc} -mprotected-mode -mcmodel=small
// REDEFINE: %{check} = %{object} && %{link} -T %{script} && %{linked}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-medium.ld
// REDEFINE: %{case} = %{cc} -mprotected-mode -mcmodel=medium
// REDEFINE: %{check} = %{object} && %{link} -T %{script} && %{linked}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-compact.ld
// REDEFINE: %{case} = %{cc} -mprotected-mode -mcmodel=compact -DSPLIT -fdata-sections -DLEGACY_PROTECTED
// REDEFINE: %{check} = %{object} && %{split} && %{link} -T %{script} && %{linked} && %{protected_distant}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %S/../../../lld/ELF/IA16/ia16-large.ld
// REDEFINE: %{case} = %{cc} -mprotected-mode -mcmodel=large -DSPLIT -fdata-sections -DLEGACY_PROTECTED
// REDEFINE: %{check} = %{object} && %{split} && %{link} -T %{script} && %{linked} && %{protected_distant}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// REDEFINE: %{script} = %t/protected-huge.ld
// REDEFINE: %{case} = %{cc} -mprotected-mode -mcmodel=huge
// REDEFINE: %{check} = %{object} && %{link} -T %{script} && %{linked}
// RUN: %{case} -march=i80286 -O0 && %{check}
// RUN: %{case} -march=i80286 -O2 && %{check}
// RUN: %{case} -march=i80286 -Os && %{check}

// OBJECT: file format elf32-i386
// OBJECT-DAG: g O [[BSS:\.[a-z._]+]] 00000002 near_zero
// OBJECT-DAG: g O [[KEEP:\.[a-z._]+]] 00000002 kept
// OBJECT: Name: [[KEEP]] (
// OBJECT-NEXT: Type: SHT_PROGBITS
// OBJECT-NEXT: Flags [
// OBJECT-NOT: ]
// OBJECT: SHF_GNU_RETAIN
// OBJECT: Name: [[BSS]] (
// OBJECT-NEXT: Type: SHT_NOBITS
// OBJECT: R_386_16 near_{{(value|alias)}}
//
// VALUE: [[#%.8x,VALUE:]] <near_alias>:
// VALUE-NEXT: [[#%.8x,VALUE]] <near_value>:
// VALUE-NEXT: {{[0-9a-f]+:}} 39 17
//
// CONSTANT: <near_const>:
// CONSTANT-NEXT: {{[0-9a-f]+:}} 4a
// CONSTANT-NEXT: {{[0-9a-f]+:}} 28
//
// SPLIT-DAG: g O .nearbss.near_zero 00000002 near_zero
// SPLIT-DAG: g O .neardata.near_value 00000002 near_value
// SPLIT-DAG: g O .neardata.near_value 00000002 near_alias
// SPLIT-DAG: g O .neardata.ro.near_const 00000002 near_const
// SPLIT-DAG: g O .neardata.ro.near_pointer 00000002 near_pointer
// SPLIT-DAG: g O .neardata.ro.near_string 00000005 near_string
// SPLIT-DAG: g O .data.ordinary_value 00000002 ordinary_value
// SPLIT-DAG: g O .neardata.zero 00000002 explicit_zero
// SPLIT-DAG: g O .nearbss.test 00000002 explicit_bss
// SPLIT-SECTIONS-DAG: .neardata.zero PROGBITS
// SPLIT-SECTIONS-DAG: .nearbss.test NOBITS
// REAL-SECTIONS: .nearbss.shared NOBITS
//
// The two bytes stored at near_pointer are the linked near address.
// LINKED: {{^}}0000[[#%.4x,NEAR:]] <near_alias>:
// LINKED-NEXT: {{^}}0000[[#%.4x,NEAR]] <near_value>:
// LINKED-NEXT: {{[0-9a-f]+:}} 39 17
// LINKED: <near_pointer>:
// LINKED-NEXT: {{[0-9a-f]+:}} [[#%.2x,sub(NEAR,mul(div(NEAR,256),256))]]{{( |[^[:cntrl:]]*[[:space:]]+[0-9a-f]+:[[:space:]]+)}}[[#%.2x,div(NEAR,256)]]
//
// DISTANT: {{^00000}}[[OFFSET:[01][0-9a-f][0-9a-f]]] g O .neardata 00000002 near_value
// REAL-DISTANT: {{^00011000}} g O .data 00000002 ordinary_value
// PROTECTED-DISTANT: {{^00500}}[[OFFSET]] g O .data 00000002 ordinary_value
//
//--- input.c
typedef unsigned short u16;
volatile u16 __near kept __attribute__((retain)) = 0x6c8e;
volatile u16 __near near_value = 0x1739;
volatile u16 __near near_zero;
const u16 __near near_const = 0x284a;
const char __near near_string[] = "near";
u16 __near * const __near near_pointer = (u16 __near *)&near_value;
extern volatile u16 __near near_alias __attribute__((alias("near_value")));
volatile u16 ordinary_value = 0x395b;
static volatile u16 __near local_near = 0x4a6c;
#ifdef SPLIT
volatile u16 __near explicit_zero __attribute__((section(".neardata.zero"))) = 0;
volatile u16 __near explicit_bss __attribute__((section(".nearbss.test")));
#ifndef LEGACY_PROTECTED
volatile u16 __far far_in_near __attribute__((section(".neardata.shared"))) = 0x5b7d;
volatile u16 __far far_in_near_zero __attribute__((section(".nearbss.shared")));
#endif
#endif
u16 __near *near_address(void) { return (u16 __near *)&near_alias; }
u16 __far *near_far_address(void) { return (u16 __far *)&near_value; }
const char *ordinary_string(void) { return "ordinary"; }
void _start(void) {
  near_alias += near_const + near_string[1] + *near_pointer;
  near_zero = local_near;
  ordinary_value += near_zero;
#ifdef SPLIT
  explicit_zero += explicit_bss;
#ifndef LEGACY_PROTECTED
  explicit_zero += far_in_near + far_in_near_zero;
#endif
#endif
}

//--- protected-huge.ld
ENTRY(_start)
PHDRS { near PT_LOAD; code PT_LOAD; far PT_LOAD; huge PT_LOAD; }
SECTIONS {
  __ia16_data_base = 0x400000;
  __ia16_near_data_base = 0x400000;
  __ia16_stack_base = 0x600000;
  . = 1;
  .neardata : AT(1) { *(.neardata .neardata.* .data .data.* .rodata .rodata.*) } :near
  .nearbss (NOLOAD) : { *(.nearbss .nearbss.* .bss .bss.* COMMON) } :near
  . = 0x280000;
  __ia16_code_base = .;
  .text : AT(0x10000) { *(.text .text.*) } :code
  . = 0x500000;
  .data : AT(0x20000) { *(.data .data.* .rodata .rodata.*) } :far
  .bss (NOLOAD) : { *(.bss .bss.* COMMON) } :far
  . = 0x70000;
  .hugedata : AT(0x30000) { *(.hugedata .hugerodata) } :huge
  .hugebss (NOLOAD) : { *(.hugebss) } :huge
}

//--- distant.ld
ENTRY(_start)
SECTIONS {
  . = 1;
  .neardata : { *(.neardata .neardata.*) }
  .nearbss (NOLOAD) : { *(.nearbss .nearbss.*) }
  . = 0x200;
  __ia16_code_base = .;
  .text : { *(.text .text.*) }
  . = 0x11000;
  __ia16_data_base = .;
  .data : { *(.data .data.* .rodata .rodata.*) }
  .bss (NOLOAD) : { *(.bss .bss.* COMMON) }
}

//--- distinct-protected.ld
ENTRY(_start)
PHDRS { near PT_LOAD; code PT_LOAD; far PT_LOAD; }
SECTIONS {
  __ia16_data_base = 0x400000;
  . = 1;
  .neardata : AT(1) { *(.neardata .neardata.*) } :near
  .nearbss (NOLOAD) : { *(.nearbss .nearbss.*) } :near
  . = 0x380000;
  __ia16_code_base = .;
  .text : AT(0x10000) { *(.text .text.*) } :code
  . = 0x500000 + near_value;
  .data : AT(0x20000) { *(.data .data.* .rodata .rodata.*) } :far
  .bss (NOLOAD) : { *(.bss .bss.* COMMON) } :far
}
