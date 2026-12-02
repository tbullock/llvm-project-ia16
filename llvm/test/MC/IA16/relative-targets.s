# REQUIRES: ia16-registered-target
# RUN: llvm-mc -triple=ia16 -filetype=obj %s -o %t
# RUN: llvm-objdump -d --triple=ia16 %t | FileCheck %s
# RUN: llvm-objdump -d --triple=ia16 -M intel %t | FileCheck %s
# RUN: llvm-objdump -d --triple=ia16 --symbolize-operands %t | FileCheck %s --check-prefix=SYMBOL

# Numeric operands must agree with symbol annotations, using actual next PC.
# CHECK: 0: e9 00 00{{.*}}jmp{{.*}}0x3 <relative_target+0x3>
# CHECK: 3: 75 00{{.*}}jne{{.*}}0x5 <relative_target+0x5>
# CHECK: 6: e8 40 9c{{.*}}call{{.*}}0x9c49 <distant>
# CHECK: 9c49: e8 ba 63{{.*}}call{{.*}}0x6 <relative_target+0x6>
# SYMBOL: jmp <L0>
# SYMBOL: <L0>:
# SYMBOL: jne <L1>
# SYMBOL: <L1>:

.code16
.globl relative_target
relative_target:
.byte 0xe9, 0, 0, 0x75, 0, 0xc3
.Lback:
callw distant
.space 40000, 0x90
distant:
callw .Lback
retw
