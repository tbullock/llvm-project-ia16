// REQUIRES: ia16-registered-target
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O0 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR0
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -emit-llvm -o - %s | FileCheck %s --check-prefix=IR2
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -Os -emit-llvm -o - %s | FileCheck %s --check-prefix=IRS
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O0 -mllvm -verify-machineinstrs -emit-obj -o %t.o %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -O2 -mllvm -verify-machineinstrs -emit-obj -o %t.o %s
// RUN: %clang_cc1 -triple ia16-pc-dos-elf -Os -mllvm -verify-machineinstrs -emit-obj -o %t.o %s

int equal_near_far(void __near *p, void __far *q) {
  return (void __far *)p == q;
}

void __far *data_to_far(void __near *p) { return (void __far *)p; }
void __far *stack_to_far(void __seg_ss *p) { return (void __far *)p; }
void __near *far_to_near(void __far *p) { return (void __near *)p; }

// IR0-LABEL: define{{.*}} @equal_near_far(
// IR0: addrspacecast ptr {{.*}} to ptr addrspace(1)
// IR0: icmp eq i32
// IR0-LABEL: define{{.*}} @data_to_far(
// IR0: addrspacecast ptr {{.*}} to ptr addrspace(1)
// IR0-LABEL: define{{.*}} @stack_to_far(
// IR0: addrspacecast ptr addrspace(3) {{.*}} to ptr addrspace(1)
// IR0-LABEL: define{{.*}} @far_to_near(
// IR0: addrspacecast ptr addrspace(1) {{.*}} to ptr
// IR2-LABEL: define{{.*}} @equal_near_far(
// IR2: addrspacecast ptr {{.*}} to ptr addrspace(1)
// IR2: icmp eq i32
// IR2-LABEL: define{{.*}} @data_to_far(
// IR2: addrspacecast ptr {{.*}} to ptr addrspace(1)
// IR2-LABEL: define{{.*}} @stack_to_far(
// IR2: addrspacecast ptr addrspace(3) {{.*}} to ptr addrspace(1)
// IR2-LABEL: define{{.*}} @far_to_near(
// IR2: addrspacecast ptr addrspace(1) {{.*}} to ptr
// IRS-LABEL: define{{.*}} @equal_near_far(
// IRS: addrspacecast ptr {{.*}} to ptr addrspace(1)
// IRS: icmp eq i32
// IRS-LABEL: define{{.*}} @data_to_far(
// IRS: addrspacecast ptr {{.*}} to ptr addrspace(1)
// IRS-LABEL: define{{.*}} @stack_to_far(
// IRS: addrspacecast ptr addrspace(3) {{.*}} to ptr addrspace(1)
// IRS-LABEL: define{{.*}} @far_to_near(
// IRS: addrspacecast ptr addrspace(1) {{.*}} to ptr
