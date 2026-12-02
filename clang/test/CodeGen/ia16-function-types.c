// RUN: %clang_cc1 -triple ia16-unknown-none-elf -emit-llvm -o - %s | FileCheck %s --check-prefix=NEAR
// RUN: %clang_cc1 -triple ia16-unknown-none-elf -mcmodel=medium -emit-llvm -o - %s | FileCheck %s --check-prefix=FAR

typedef int Near(void) __near;
typedef int Far(void) __far;
Near *near_pointer;
Far *far_pointer;
int (*default_pointer)(void);
int near_function(void) __near { return 1; }
int far_function(void) __far { return 2; }
Near *get_near(void) { return near_function; }
Far *get_far(void) { return far_function; }
int call_far(Far *f) { return f(); }
// NEAR: @near_pointer = {{.*}}global ptr addrspace(4) null
// NEAR: @far_pointer = {{.*}}global ptr addrspace(5) null
// NEAR: @default_pointer = {{.*}}global ptr addrspace(4) null
// NEAR: define{{.*}} @near_function(){{.*}}addrspace(4)
// NEAR: define{{.*}} @far_function(){{.*}}addrspace(5)
// NEAR: ret ptr addrspace(4) @near_function
// NEAR: ret ptr addrspace(5) @far_function
// NEAR: call addrspace(5) i16 %
// FAR: @near_pointer = {{.*}}global ptr addrspace(4) null
// FAR: @far_pointer = {{.*}}global ptr addrspace(5) null
// FAR: @default_pointer = {{.*}}global ptr addrspace(5) null
// FAR: define{{.*}} @near_function(){{.*}}addrspace(4)
// FAR: define{{.*}} @far_function(){{.*}}addrspace(5)

int repeated_far(void) __far;
int repeated_far(void) __far { return 3; }
int repeated_near(void) __near;
int repeated_near(void) __near { return 4; }
int __attribute__((stdcall)) inherited_cc(void) __far;
int inherited_cc(void) __far { return 5; }
// NEAR: define{{.*}} @repeated_far(){{.*}}addrspace(5)
// NEAR: define{{.*}} @repeated_near(){{.*}}addrspace(4)
// NEAR: define{{.*}} x86_stdcallcc i16 @inherited_cc(){{.*}}addrspace(5)
// FAR: define{{.*}} @repeated_far(){{.*}}addrspace(5)
// FAR: define{{.*}} @repeated_near(){{.*}}addrspace(4)
// FAR: define{{.*}} x86_stdcallcc i16 @inherited_cc(){{.*}}addrspace(5)
