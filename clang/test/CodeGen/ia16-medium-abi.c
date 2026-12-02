// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i80286 -target-feature +protected-mode -mcmodel=medium -O0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=IR,PROTECTED
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O0 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O0 -emit-obj -mllvm -verify-machineinstrs -o %t.o0 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -O2 -emit-obj -mllvm -verify-machineinstrs -o %t.o2 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=medium -Os -emit-obj -mllvm -verify-machineinstrs -o %t.os %s
// RUN: llvm-readobj --file-headers --relocations --symbols %t.o0 | FileCheck %s --check-prefix=OBJ
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 -target-feature +protected-mode -mcmodel=medium -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=BAD-PROTECTED

typedef int (*default_fp)(int, long);
typedef int (__near *near_fp)(int);
typedef int (__far *far_fp)(int, long);

default_fp default_pointer;
int *data_pointer;

extern int default_external(int, long);
extern int __near near_external(int);
extern int __far far_external(int, long);

__attribute__((noinline)) int default_callee(int a, long b) {
  return a + (int)b;
}
__attribute__((noinline)) int __near near_callee(int a) { return a + 1; }
__attribute__((noinline)) int __far far_callee(int a, long b) {
  return a + (int)b;
}

int direct_default(int a) { return default_external(a, 0x12345678L); }
int direct_near(int a) { return near_external(a); }
int direct_far(int a) { return far_external(a, 0x12345678L); }
int indirect_default(default_fp f, int a) { return f(a, 0x12345678L); }
int indirect_near(near_fp f, int a) { return f(a); }
int indirect_far(far_fp f, int a) { return f(a, 0x12345678L); }

default_fp return_default(void) { return default_callee; }
near_fp return_near(void) { return near_callee; }
far_fp return_far(void) { return far_callee; }
int *return_data(int *p) { return p; }
int after_default(int x, default_fp f, int y) { return y; }
int __attribute__((regparmcall, noinline)) reg_default(default_fp f, int y) {
  return y;
}

// IR: @default_pointer = global ptr addrspace(5) null, align 2
// IR: @data_pointer = global ptr null, align 2
// IR: define{{.*}} i16 @default_callee(i16 noundef %a, i32 noundef %b) addrspace(5)
// IR: define{{.*}} i16 @near_callee(i16 noundef %a) addrspace(4)
// IR: define{{.*}} i16 @far_callee(i16 noundef %a, i32 noundef %b) addrspace(5)
// IR: call addrspace(5) i16 @default_external
// IR: declare i16 @default_external{{.*}}addrspace(5)
// IR: call addrspace(4) i16 @near_external
// IR: call addrspace(5) i16 @far_external
// IR: define{{.*}} i16 @indirect_default(ptr addrspace(5) noundef %f, i16 noundef %a) addrspace(5)
// IR: call addrspace(5) i16 %
// IR: define{{.*}} i16 @indirect_near(ptr addrspace(4) noundef %f, i16 noundef %a) addrspace(5)
// IR: call addrspace(4) i16 %
// IR: define{{.*}} ptr addrspace(5) @return_default() addrspace(5)
// IR: ret ptr addrspace(5) @default_callee
// IR: define{{.*}} ptr @return_data(ptr noundef %p) addrspace(5)
// IR: define{{.*}} x86_regcallcc i16 @reg_default(ptr addrspace(5) noundef %f, i16 noundef %y) addrspace(5)
// IR: !{i32 1, !"ia16-memory-model", !"medium"}
// PROTECTED: !{i32 1, !"ia16-protected-mode", i32 1}

// ASM-LABEL: default_callee:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM-DAG: movw 10(%bp),
// ASM: lretw
// ASM-LABEL: near_callee:
// ASM: movw 4(%bp),
// ASM: retw
// ASM-LABEL: direct_default:
// ASM: .reloc {{.*}}, R_386_16, default_external
// ASM-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// ASM: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// ASM: addw $6, %sp
// ASM: lretw
// ASM-LABEL: direct_near:
// ASM: callw near_external
// ASM: addw $2, %sp
// ASM: lretw
// ASM-LABEL: indirect_default:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM-DAG: movw 10(%bp),
// ASM: lcallw *%ss:
// ASM: addw $6, %sp
// ASM: lretw
// ASM-LABEL: indirect_near:
// ASM: callw *%
// ASM: addw $2, %sp
// ASM: lretw
// ASM-LABEL: return_default:
// ASM: .reloc {{.*}}, R_386_CODEOFF16, default_callee
// ASM: .reloc {{.*}}, R_386_CODESEG16, default_callee
// ASM: lretw
// ASM-LABEL: return_near:
// ASM: .reloc {{.*}}, R_386_16, near_callee
// ASM-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// ASM-NOT: R_386_SEG16
// ASM: lretw
// ASM-LABEL: return_data:
// ASM: movw 6(%bp), %ax
// ASM: lretw
// ASM-LABEL: after_default:
// ASM: movw 12(%bp), %ax
// ASM: lretw
// ASM-LABEL: reg_default:
// ASM-DAG: movw %ax,
// ASM-DAG: movw %dx,
// ASM-DAG: movw %cx,
// ASM: lretw

// OBJ: Format: elf32-i386
// OBJ: Machine: EM_386
// OBJ-DAG: R_386_16 default_external
// OBJ-DAG: R_386_SUB16 __ia16_code_base
// OBJ-DAG: R_386_SEG16 __ia16_code_base
// OBJ-DAG: R_386_PC16 near_external
// OBJ-DAG: Name: default_callee
// OBJ-DAG: Name: return_default
// OBJ-DAG: Name: data_pointer

// BAD-PROTECTED: error: invalid feature combination: IA-16 protected mode requires -march=i80286 or -march=i286
