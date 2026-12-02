// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O1 \
// RUN:   -mllvm -verify-machineinstrs -S -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -target-cpu i8086 -O1 \
// RUN:   -mllvm -verify-machineinstrs -emit-obj -o %t.o %s
// RUN: llvm-objdump -d --triple=ia16-unknown-none-elf --mcpu=i8086 %t.o \
// RUN:   | FileCheck %s --check-prefix=OBJ

unsigned short branch_gap(unsigned short value) {
  if (value == 0x1234U)
    return 0x41U;
  __asm__ volatile(".space 256, 0x90");
  return 0x52U;
}

// An 8086 has no near conditional branch. An out-of-range conditional must
// invert its short condition and jump over a genuine 16-bit near JMP.
// ASM-LABEL: branch_gap:
// ASM:       jne [[FALLTHROUGH:.LBB[0-9_]+]]
// ASM-NEXT:  jmp [[RETURN:.LBB[0-9_]+]]
// ASM:       [[FALLTHROUGH]]:
// ASM:       .zero 256,144
// ASM:       [[RETURN]]:

// The short JNE displacement skips the three-byte E9 rel16 instruction.
// The near JMP displacement spans the 256-byte inline assembly block.
// OBJ-LABEL: <branch_gap>:
// OBJ:       75 03{{[[:space:]]+}}jne
// OBJ-NEXT:  e9 03 01{{[[:space:]]+}}jmp
// OBJ-NOT:   0f 8
// OBJ:       retw
