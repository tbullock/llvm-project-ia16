// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=large -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i80286 -target-feature +protected-mode -mcmodel=large -O0 -emit-llvm -o - %s | FileCheck %s --check-prefixes=IR,PROTECTED
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O0 -S -mllvm -verify-machineinstrs -o - %s | FileCheck %s --check-prefix=ASM
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O0 -emit-obj -mllvm -verify-machineinstrs -o %t.o0 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -O2 -emit-obj -mllvm -verify-machineinstrs -o %t.o2 %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -mcmodel=large -Os -emit-obj -mllvm -verify-machineinstrs -o %t.os %s
// RUN: llvm-readobj --file-headers --relocations --symbols %t.o0 | FileCheck %s --check-prefix=OBJ
// RUN: not %clang_cc1 -triple ia16-pc-dos-elf -target-cpu i8086 -target-feature +protected-mode -mcmodel=large -fsyntax-only %s 2>&1 | FileCheck %s --check-prefix=BAD-PROTECTED

typedef __SIZE_TYPE__ size_type;
typedef __PTRDIFF_TYPE__ difference_type;
typedef __INTPTR_TYPE__ integer_pointer_type;
typedef __UINTPTR_TYPE__ unsigned_integer_pointer_type;

_Static_assert(sizeof(size_type) == 4, "large size_t is 32-bit in ABI v0.4");
_Static_assert(sizeof(difference_type) == 2, "large ptrdiff_t remains 16-bit");
_Static_assert(sizeof(integer_pointer_type) == 4, "large intptr_t preserves 32-bit far encoding");
_Static_assert(sizeof(unsigned_integer_pointer_type) == 4,
               "large uintptr_t preserves 32-bit far encoding");
_Static_assert(sizeof(void *) == 4, "large data pointer is far");

typedef int *default_dp;
typedef int __near *near_dp;
typedef int __far *far_dp;
typedef int (*default_fp)(int);
typedef int (__near *near_fp)(int);
typedef int (__far *far_fp)(int);
typedef int (*consumer_fp)(default_dp, int);

default_dp default_pointer;
near_dp explicit_near_pointer;
far_dp explicit_far_pointer;
default_fp default_function_pointer;
near_fp explicit_near_function_pointer;
far_fp explicit_far_function_pointer;

extern int external_consumer(default_dp, int);
extern int __near near_external(int);
extern int __far far_external(int);

__attribute__((noinline)) int default_function(int x) { return x + 1; }
__attribute__((noinline)) int consume_default(default_dp p, int y) {
  return *p + y;
}
__attribute__((noinline)) int consume_near(near_dp p, int y) {
  return *p + y;
}
__attribute__((noinline)) int consume_far(far_dp p, int y) {
  return *p + y;
}

int direct_pointer(default_dp p, int y) { return external_consumer(p, y); }
int indirect_pointer(consumer_fp f, default_dp p, int y) { return f(p, y); }
int direct_near(int x) { return near_external(x); }
int direct_far(int x) { return far_external(x); }
int indirect_near(near_fp f, int x) { return f(x); }
int indirect_far(far_fp f, int x) { return f(x); }
default_dp return_default(default_dp p) { return p; }
near_dp return_near(near_dp p) { return p; }
far_dp return_far(far_dp p) { return p; }
int after_default(default_dp p, int y) { return y; }
int __attribute__((regparmcall, noinline)) reg_default(default_dp p, int y) {
  return *p + y;
}
int call_reg(default_dp p, int y) { return reg_default(p, y); }

// IR: @default_pointer = addrspace(1) global ptr addrspace(1) null, align 2
// IR: @explicit_near_pointer = addrspace(1) global ptr null, align 2
// IR: @explicit_far_pointer = addrspace(1) global ptr addrspace(1) null, align 2
// IR: @default_function_pointer = addrspace(1) global ptr addrspace(5) null, align 2
// IR: @explicit_near_function_pointer = addrspace(1) global ptr addrspace(4) null, align 2
// IR: @explicit_far_function_pointer = addrspace(1) global ptr addrspace(5) null, align 2
// IR: define{{.*}} i16 @default_function(i16 noundef %x) addrspace(5)
// IR: define{{.*}} i16 @consume_default(ptr addrspace(1) noundef %p, i16 noundef %y) addrspace(5)
// IR: load i16, ptr addrspace(1)
// IR: define{{.*}} i16 @consume_near(ptr noundef %p, i16 noundef %y) addrspace(5)
// IR: load i16, ptr %
// IR: define{{.*}} i16 @consume_far(ptr addrspace(1) noundef %p, i16 noundef %y) addrspace(5)
// IR: define{{.*}} i16 @direct_pointer(ptr addrspace(1) noundef %p, i16 noundef %y) addrspace(5)
// IR: call addrspace(5) i16 @external_consumer(ptr addrspace(1) noundef
// IR: declare i16 @external_consumer(ptr addrspace(1) noundef, i16 noundef) addrspace(5)
// IR: define{{.*}} i16 @indirect_pointer(ptr addrspace(5) noundef %f, ptr addrspace(1) noundef %p, i16 noundef %y) addrspace(5)
// IR: call addrspace(5) i16 %
// IR: call addrspace(4) i16 @near_external
// IR: call addrspace(5) i16 @far_external
// IR: define{{.*}} i16 @indirect_near(ptr addrspace(4) noundef %f, i16 noundef %x) addrspace(5)
// IR: define{{.*}} i16 @indirect_far(ptr addrspace(5) noundef %f, i16 noundef %x) addrspace(5)
// IR: define{{.*}} ptr addrspace(1) @return_default(ptr addrspace(1) noundef %p) addrspace(5)
// IR: ret ptr addrspace(1)
// IR: define{{.*}} ptr @return_near(ptr noundef %p) addrspace(5)
// IR: define{{.*}} ptr addrspace(1) @return_far(ptr addrspace(1) noundef %p) addrspace(5)
// IR: define{{.*}} i16 @after_default(ptr addrspace(1) noundef %p, i16 noundef %y) addrspace(5)
// IR: define{{.*}} x86_regcallcc i16 @reg_default(ptr addrspace(1) noundef %p, i16 noundef %y) addrspace(5)
// IR: call x86_regcallcc addrspace(5) i16 @reg_default(ptr addrspace(1) noundef
// IR: !{i32 1, !"ia16-memory-model", !"large"}
// PROTECTED: !{i32 1, !"ia16-protected-mode", i32 1}

// ASM-LABEL: default_function:
// ASM: movw 6(%bp),
// ASM: lretw
// ASM-LABEL: consume_default:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM-DAG: movw 10(%bp),
// ASM-DAG: movw %es:
// ASM: lretw
// ASM-LABEL: consume_near:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM: lretw
// ASM-LABEL: consume_far:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM-DAG: movw 10(%bp),
// ASM-DAG: movw %es:
// ASM: lretw
// ASM-LABEL: direct_pointer:
// ASM: .reloc {{.*}}, R_386_16, external_consumer
// ASM-NEXT: .reloc {{.*}}, R_386_SUB16, __ia16_code_base
// ASM: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// ASM: addw $6, %sp
// ASM: lretw
// ASM-LABEL: indirect_pointer:
// ASM-DAG: movw 8(%bp),
// ASM-DAG: movw 10(%bp),
// ASM-DAG: movw 12(%bp),
// ASM-DAG: movw 14(%bp),
// ASM: lcallw *%ss:
// ASM: addw $6, %sp
// ASM: lretw
// ASM-LABEL: direct_near:
// ASM: callw near_external
// ASM: lretw
// ASM-LABEL: direct_far:
// ASM: .reloc {{.*}}, R_386_16, far_external
// ASM: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// ASM: lretw
// ASM-LABEL: indirect_near:
// ASM: callw *%
// ASM: lretw
// ASM-LABEL: indirect_far:
// ASM: lcallw *%ss:
// ASM: lretw
// ASM-LABEL: return_default:
// ASM: movw 6(%bp), %ax
// ASM: movw -2(%bp), %dx
// ASM: lretw
// ASM-LABEL: return_near:
// ASM: movw 6(%bp), %ax
// ASM: lretw
// ASM-LABEL: return_far:
// ASM: movw 6(%bp), %ax
// ASM: movw -2(%bp), %dx
// ASM: lretw
// ASM-LABEL: after_default:
// ASM: movw 10(%bp), %ax
// ASM: lretw
// ASM-LABEL: reg_default:
// ASM-DAG: movw %ax,
// ASM-DAG: movw %dx,
// ASM-DAG: movw %cx,
// ASM: lretw
// ASM-LABEL: call_reg:
// ASM-DAG: movw 6(%bp),
// ASM-DAG: movw 8(%bp),
// ASM: movw -2(%bp), %dx
// ASM: movw -4(%bp), %ax
// ASM: movw 10(%bp), %cx
// ASM: .reloc {{.*}}, R_386_16, reg_default
// ASM: .reloc {{.*}}, R_386_SEG16, __ia16_code_base
// ASM: lretw

// OBJ: Format: elf32-i386
// OBJ: Machine: EM_386
// OBJ-DAG: R_386_16 external_consumer
// OBJ-DAG: R_386_SUB16 __ia16_code_base
// OBJ-DAG: R_386_SEG16 __ia16_code_base
// OBJ-DAG: R_386_PC16 near_external
// OBJ-DAG: R_386_16 far_external
// OBJ-DAG: R_386_16 reg_default
// OBJ-DAG: Name: default_function
// OBJ-DAG: Name: consume_default
// OBJ-DAG: Name: indirect_pointer
// OBJ-DAG: Name: default_pointer
// OBJ-DAG: Name: default_function_pointer
// OBJ-DAG: Name: explicit_near_function_pointer
// OBJ-DAG: Name: explicit_far_function_pointer

// BAD-PROTECTED: error: invalid feature combination: IA-16 protected mode requires -march=i80286 or -march=i286
