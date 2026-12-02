// RUN: %clang_cc1 -triple ia16-unknown-none-elf -emit-llvm -o - %s | FileCheck %s
int __attribute__((cdecl)) cdecl_fn(int x) { return x; }
int __attribute__((stdcall)) stdcall_fn(int x) { return x; }
int __attribute__((regparmcall)) regparm_fn(int x) { return x; }
int __attribute__((stdcall)) stdcall_var(int x, ...) { return x; }
int __attribute__((regparmcall)) regparm_var(int x, ...) { return x; }
void __attribute__((interrupt)) irq(void) {}
void __attribute__((restore_ds, no_assume_ds_data)) save_ds(void) {}
void __attribute__((assume_ds_data)) assume_ds(void) {}
void far_text(void) __far __attribute__((far_section)) {}
void near_text(void) __far __attribute__((near_section)) {}
// CHECK: define{{.*}} i16 @cdecl_fn(
// CHECK: define{{.*}} x86_stdcallcc i16 @stdcall_fn(
// CHECK: define{{.*}} x86_regcallcc i16 @regparm_fn(
// CHECK: define{{.*}} i16 @stdcall_var(
// CHECK: define{{.*}} i16 @regparm_var(
// CHECK: define{{.*}} void @irq(){{.*}} #[[IRQ:[0-9]+]]
// CHECK: define{{.*}} void @save_ds(){{.*}} #[[DS:[0-9]+]]
// CHECK: define{{.*}} void @assume_ds(){{.*}} #[[ASSUME:[0-9]+]]
// CHECK: define{{.*}} void @far_text(){{.*}} #[[FAR:[0-9]+]] section ".fartext.far_text"
// CHECK: define{{.*}} void @near_text(){{.*}} #[[NEAR:[0-9]+]]
// CHECK: attributes #[[IRQ]] = {{.*}}"ia16-interrupt"
// CHECK: attributes #[[DS]] = {{.*}}"ia16-no-assume-ds-data" "ia16-restore-ds"
// CHECK: attributes #[[ASSUME]] = {{.*}}"ia16-assume-ds-data"
// CHECK: attributes #[[FAR]] = {{.*}}"ia16-far-section"
// CHECK: attributes #[[NEAR]] = {{.*}}"ia16-near-section"
