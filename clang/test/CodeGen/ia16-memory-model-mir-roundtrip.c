// REQUIRES: ia16-registered-target
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=compact -O0 -S -emit-llvm %s -o %t.compact.ll
// RUN: llc -enable-new-pm=false -O0 -verify-machineinstrs -stop-after=finalize-isel %t.compact.ll -o %t.compact.mir
// RUN: FileCheck %s --check-prefixes=FAR,COMPACT,BODY < %t.compact.mir
// RUN: llc -enable-new-pm=false -x mir -run-pass=none -verify-machineinstrs %t.compact.mir -o %t.compact.rt.mir
// RUN: FileCheck %s --check-prefixes=FAR,COMPACT,BODY < %t.compact.rt.mir
// RUN: llc -enable-new-pm=false -x mir -O0 -verify-machineinstrs -start-after=finalize-isel -filetype=obj %t.compact.rt.mir -o %t.compact.o
// RUN: llvm-readobj --symbols %t.compact.o | FileCheck %s --check-prefix=OBJ
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=large -O0 -S -emit-llvm %s -o %t.large.ll
// RUN: llc -enable-new-pm=false -O0 -verify-machineinstrs -stop-after=finalize-isel %t.large.ll -o %t.large.mir
// RUN: FileCheck %s --check-prefixes=FAR,LARGE,BODY < %t.large.mir
// RUN: llc -enable-new-pm=false -x mir -run-pass=none -verify-machineinstrs %t.large.mir -o %t.large.rt.mir
// RUN: FileCheck %s --check-prefixes=FAR,LARGE,BODY < %t.large.rt.mir
// RUN: llc -enable-new-pm=false -x mir -O0 -verify-machineinstrs -start-after=finalize-isel -filetype=obj %t.large.rt.mir -o %t.large.o
// RUN: llvm-readobj --symbols %t.large.o | FileCheck %s --check-prefix=OBJ
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=small -O0 -S -emit-llvm %s -o %t.small.ll
// RUN: llc -enable-new-pm=false -O0 -verify-machineinstrs -stop-after=finalize-isel %t.small.ll -o %t.small.mir
// RUN: FileCheck %s --check-prefixes=NEAR,SMALL,BODY < %t.small.mir
// RUN: llc -enable-new-pm=false -x mir -run-pass=none -verify-machineinstrs %t.small.mir -o %t.small.rt.mir
// RUN: FileCheck %s --check-prefixes=NEAR,SMALL,BODY < %t.small.rt.mir
// RUN: llc -enable-new-pm=false -x mir -O0 -verify-machineinstrs -start-after=finalize-isel -filetype=obj %t.small.rt.mir -o %t.small.o
// RUN: llvm-readobj --symbols %t.small.o | FileCheck %s --check-prefix=OBJ
// RUN: %clang --target=ia16-pc-dos-elf -ffreestanding -mcmodel=huge -O0 -S -emit-llvm %s -o %t.huge.ll
// RUN: llc -enable-new-pm=false -O0 -verify-machineinstrs -stop-after=finalize-isel %t.huge.ll -o %t.huge.mir
// RUN: FileCheck %s --check-prefixes=NEAR,HUGE,BODY < %t.huge.mir
// RUN: llc -enable-new-pm=false -x mir -run-pass=none -verify-machineinstrs %t.huge.mir -o %t.huge.rt.mir
// RUN: FileCheck %s --check-prefixes=NEAR,HUGE,BODY < %t.huge.rt.mir
// RUN: llc -enable-new-pm=false -x mir -O0 -verify-machineinstrs -start-after=finalize-isel -filetype=obj %t.huge.rt.mir -o %t.huge.o
// RUN: llvm-readobj --symbols %t.huge.o | FileCheck %s --check-prefix=OBJ
// RUN: not llc -enable-new-pm=false -x mir -run-pass=none -target-abi=large %t.compact.rt.mir -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI-CONFLICT
// RUN: not llc -enable-new-pm=false -x mir -run-pass=none -target-abi=compact %t.large.rt.mir -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI-CONFLICT
// RUN: not --crash llc -enable-new-pm=false -x mir -run-pass=none -code-model=large %t.compact.rt.mir -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODEL-CONFLICT
// RUN: not --crash llc -enable-new-pm=false -x mir -run-pass=none -code-model=small %t.large.rt.mir -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODEL-CONFLICT

// The real Clang producer fixes function code AS and ordinary data AS. llc is
// deliberately given no ABI/model override in positive MIR consumers: embedded
// module metadata must resolve its immutable target before machine functions
// are parsed. No hand-written machine instructions or fake success output.
// FAR: target datalayout = "e-m:e-P{{[45]}}-G1-p:16:16-{{.*}}-S16-A3"
// FAR: @global_cell = {{.*}}addrspace(1) global i16 7
// COMPACT: define {{.*}}@read_cell() addrspace(4)
// LARGE: define {{.*}}@read_cell() addrspace(5)
// COMPACT-DAG: !{{[0-9]+}} = !{i32 1, !"target-abi", !"compact"}
// COMPACT-DAG: !{{[0-9]+}} = !{i32 1, !"Code Model", i32 1}
// LARGE-DAG: !{{[0-9]+}} = !{i32 1, !"target-abi", !"large"}
// LARGE-DAG: !{{[0-9]+}} = !{i32 1, !"Code Model", i32 4}
// NEAR: target datalayout = "e-m:e-P{{[45]}}-p:16:16-{{.*}}-S16-A3"
// SMALL: @global_cell = {{.*}}global i16 7
// SMALL: define {{.*}}@read_cell() addrspace(4)
// SMALL-DAG: !{{[0-9]+}} = !{i32 1, !"target-abi", !"small"}
// SMALL-DAG: !{{[0-9]+}} = !{i32 1, !"Code Model", i32 1}
// HUGE: @global_cell = {{.*}}addrspace(2) global i16 7
// HUGE: define {{.*}}@read_cell() addrspace(5)
// HUGE-DAG: !{{[0-9]+}} = !{i32 1, !"target-abi", !"huge"}
// HUGE-DAG: !{{[0-9]+}} = !{i32 1, !"Code Model", i32 4}
// BODY-LABEL: name: {{ *}}read_cell
// BODY: body: |
// BODY-LABEL: name: {{ *}}write_cell
// BODY: body: |
// OBJ: Name: read_cell
// OBJ: Size: {{[1-9][0-9]*}}
// OBJ: Type: Function
// OBJ: Name: write_cell
// OBJ: Size: {{[1-9][0-9]*}}
// OBJ: Type: Function
// ABI-CONFLICT: IA-16 target-abi option differs from module flag
// MODEL-CONFLICT: IA-16 code model differs from memory-model ABI

volatile unsigned global_cell = 7;
unsigned read_cell(void) { return global_cell; }
void write_cell(unsigned value) { global_cell = value; }

// BODY-LABEL: name: {{ *}}stack_cell
// BODY: body: |
// OBJ: Name: stack_cell
// OBJ: Size: {{[1-9][0-9]*}}
// OBJ: Type: Function
void escape_cell(unsigned *);
unsigned stack_cell(void) {
  unsigned local = 19;
  escape_cell(&local);
  return local;
}
