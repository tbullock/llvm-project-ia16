; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16 -verify-machineinstrs %s -o - | FileCheck %s
; RUN: llc -mtriple=ia16 -verify-machineinstrs -filetype=obj %s -o %t.o
; RUN: llvm-dwarfdump --eh-frame %t.o | FileCheck %s --check-prefix=ROWS
;
; Four-byte DWARF addresses do not widen saved words. Far return IP and CS
; occupy separate two-byte slots. BP rules change after the actual pushes,
; establishment and pops; multiple return blocks reset linear CFI state.

define i16 @near_frame(i16 %x) addrspace(4) uwtable "frame-pointer"="all" {
; CHECK-LABEL: near_frame:
; CHECK: .cfi_def_cfa %sp, 2
; CHECK: .cfi_offset %ip, -2
; CHECK: pushw %bp
; CHECK-NEXT: .cfi_def_cfa_offset 4
; CHECK-NEXT: .cfi_offset %bp, -4
; CHECK-NEXT: movw %sp, %bp
; CHECK-NEXT: .cfi_def_cfa_register %bp
; CHECK: .cfi_def_cfa %sp, 4
; CHECK-NEXT: popw %bp
; CHECK-NEXT: .cfi_def_cfa_offset 2
; CHECK-NEXT: .cfi_same_value %bp
; CHECK-NEXT: retw
  %r = add i16 %x, 3
  ret i16 %r
}

define i16 @far_frame(i16 %x) addrspace(5) uwtable "frame-pointer"="all" {
; CHECK-LABEL: far_frame:
; CHECK: .cfi_def_cfa %sp, 4
; CHECK: .cfi_offset %ip, -4
; CHECK: .cfi_offset %cs, -2
; CHECK: pushw %bp
; CHECK-NEXT: .cfi_def_cfa_offset 6
; CHECK-NEXT: .cfi_offset %bp, -6
; CHECK-NEXT: movw %sp, %bp
; CHECK-NEXT: .cfi_def_cfa_register %bp
; CHECK: .cfi_def_cfa %sp, 6
; CHECK-NEXT: popw %bp
; CHECK-NEXT: .cfi_def_cfa_offset 4
; CHECK-NEXT: .cfi_same_value %bp
; CHECK-NEXT: lretw
  %r = add i16 %x, 7
  ret i16 %r
}

define i16 @far_leaf() addrspace(5) uwtable {
; CHECK-LABEL: far_leaf:
; CHECK: .cfi_def_cfa %sp, 4
; CHECK: .cfi_offset %ip, -4
; CHECK: .cfi_offset %cs, -2
; CHECK-NOT: pushw %bp
; CHECK: lretw
  ret i16 19
}

define i16 @two_returns(i16 %x) addrspace(4) uwtable noinline optnone "frame-pointer"="all" {
; CHECK-LABEL: two_returns:
; CHECK: .cfi_remember_state
; CHECK: retw
; CHECK: .cfi_restore_state
; CHECK: retw
  %c = icmp eq i16 %x, 0
  br i1 %c, label %zero, label %other
zero:
  ret i16 0
other:
  ret i16 1
}

define void @aligned() addrspace(4) uwtable {
; CHECK-LABEL: aligned:
; CHECK: .cfi_undefined %ip
  %x = alloca i16, align 8, addrspace(3)
  store volatile i16 1, ptr addrspace(3) %x
  ret void
}

; ROWS: Data alignment factor: -2
; ROWS: CFA=ESP+4: EBP=[CFA-4], EIP=[CFA-2], CS=same
; ROWS: CFA=EBP+4: EBP=[CFA-4], EIP=[CFA-2], CS=same
; ROWS: CFA=ESP+2: EBP=same, EIP=[CFA-2], CS=same
; ROWS: CFA=ESP+4: EBP=same, EIP=[CFA-4], CS=[CFA-2]
; ROWS: CFA=ESP+6: EBP=[CFA-6], EIP=[CFA-4], CS=[CFA-2]
; ROWS: CFA=EBP+6: EBP=[CFA-6], EIP=[CFA-4], CS=[CFA-2]
; ROWS: CFA=ESP+4: EBP=same, EIP=[CFA-4], CS=[CFA-2]

; This far load acquires a PEI spill and BP frame. Its temporary ES push does
; not change the stable BP-based CFA; saved ES recovery is outside this subset.
define i16 @far_data_leaf() addrspace(4) uwtable {
; CHECK-LABEL: far_data_leaf:
; CHECK: .cfi_def_cfa_register %bp
; CHECK: pushw %es
; CHECK-NOT: .cfi_def_cfa
; CHECK: popw %es
  %v = load volatile i16, ptr addrspace(1) inttoptr (i32 305397760 to ptr addrspace(1))
  ret i16 %v
}

define void @asm_leaf() addrspace(4) uwtable {
; CHECK-LABEL: asm_leaf:
; CHECK: .cfi_undefined %ip
; CHECK-NOT: pushw %bp
; CHECK: retw
  call void asm sideeffect "nop", ""()
  ret void
}
