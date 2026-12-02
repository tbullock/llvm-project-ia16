# REQUIRES: x86
# RUN: rm -rf %t && split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj %t/positive.s -o %t/positive.o
# RUN: ld.lld -m elf_i386 --entry=0 --defsym=first=32 --defsym=second=16 \
# RUN:   --emit-relocs %t/positive.o -o %t/positive
# RUN: llvm-objdump -s -j .data -j .nonalloc %t/positive | FileCheck %s --check-prefix=BYTES
# RUN: llvm-readobj -r %t/positive | FileCheck %s --check-prefix=RETAINED
# RUN: llvm-mc -triple=i386 -filetype=obj %t/overflow.s -o %t/overflow.o
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=first=32 \
# RUN:   --defsym=large=65536 %t/overflow.o -o %t/bad 2>&1 | \
# RUN:   FileCheck %s --check-prefix=OVERFLOW
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=first=32 \
# RUN:   --defsym=large=0xffffffff %t/overflow.o -o %t/bad-high 2>&1 | \
# RUN:   FileCheck %s --check-prefix=HIGH-OVERFLOW
# RUN: llvm-mc -triple=i386 -filetype=obj %t/standalone.s -o %t/standalone.o
# RUN: not ld.lld -m elf_i386 --entry=0 --defsym=large=0xffffffff \
# RUN:   %t/standalone.o -o %t/bad-standalone 2>&1 | \
# RUN:   FileCheck %s --check-prefix=STANDALONE-OVERFLOW

# Same-offset R_386_SEG16 uses the value written by R_386_16:
# (32 + 16) >> 4 = 3 in both section paths.
# BYTES: Contents of section .data:
# BYTES-NEXT: {{[0-9a-f]+}} 0300
# BYTES: Contents of section .nonalloc:
# BYTES-NEXT: {{[0-9a-f]+}} 0300
# RETAINED: .rel.data {
# RETAINED: R_386_16 first
# RETAINED-NEXT: {{.*}} R_386_SEG16 second
# RETAINED: .rel.nonalloc {
# RETAINED: R_386_16 first
# RETAINED-NEXT: {{.*}} R_386_SEG16 second

# SEG16(first=32) writes 2; following SUB16(large=65536) is -65534,
# outside the signed 16-bit range. Only R_386_16/SUB16 is exempt.
# OVERFLOW-DAG: error: {{.*}}:(.data+0x0): relocation R_386_SUB16 out of range: -65534
# OVERFLOW-DAG: error: {{.*}}:(.nonalloc+0x0): relocation R_386_SUB16 out of range: -65534
# HIGH-OVERFLOW-DAG: error: {{.*}}:(.data+0x0): relocation R_386_SUB16 out of range: -4294967293
# HIGH-OVERFLOW-DAG: error: {{.*}}:(.nonalloc+0x0): relocation R_386_SUB16 out of range: -4294967293
# STANDALONE-OVERFLOW-DAG: error: {{.*}}:(.data+0x0): relocation R_386_SUB16 out of range: -4294967295
# STANDALONE-OVERFLOW-DAG: error: {{.*}}:(.nonalloc+0x0): relocation R_386_SUB16 out of range: -4294967295

#--- positive.s
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_16, first
.reloc .-2, R_386_SEG16, second
.section .nonalloc,"",@progbits
.short 0
.reloc .-2, R_386_16, first
.reloc .-2, R_386_SEG16, second

#--- overflow.s
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_SEG16, first
.reloc .-2, R_386_SUB16, large
.section .nonalloc,"",@progbits
.short 0
.reloc .-2, R_386_SEG16, first
.reloc .-2, R_386_SUB16, large

#--- standalone.s
.section .data,"a",@progbits
.short 0
.reloc .-2, R_386_SUB16, large
.section .nonalloc,"",@progbits
.short 0
.reloc .-2, R_386_SUB16, large
