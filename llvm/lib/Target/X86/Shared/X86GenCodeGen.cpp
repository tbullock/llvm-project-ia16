// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "X86CalleeSaved.h"
#include "X86InstrInfo.h"
#include "X86Subtarget.h"
#include "llvm/CodeGen/MachineFrameInfo.h"
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/IR/Function.h"
#include "llvm/Support/Debug.h"
using namespace llvm;
#define DEBUG_TYPE "x86-subtarget"

#define GET_INSTRINFO_CTOR_DTOR
#include "X86GenInstrInfo.inc"

#define GET_INSTRINFO_HELPERS
#include "X86GenInstrInfo.inc"

#define GET_REGINFO_TARGET_DESC
#include "X86GenRegisterInfo.inc"

#define GET_SUBTARGETINFO_TARGET_DESC
#define GET_SUBTARGETINFO_CTOR
#include "X86GenSubtargetInfo.inc"

namespace {
struct CalleeSavedTables {
  const MCPhysReg *SaveList;
  const uint32_t *RegMask;
};
constexpr CalleeSavedTables Tables[] = {
#define X86_CSR(Name) {Name##_SaveList, Name##_RegMask},
#include "X86CalleeSaved.def"
#undef X86_CSR
};
static_assert(std::size(Tables) ==
              static_cast<unsigned>(X86CalleeSavedSet::Count));
const CalleeSavedTables &getTables(X86CalleeSavedSet Set) {
  unsigned Index = static_cast<unsigned>(Set);
  assert(Index < std::size(Tables));
  return Tables[Index];
}
} // namespace
const MCPhysReg *llvm::getX86CalleeSavedList(X86CalleeSavedSet Set) {
  return getTables(Set).SaveList;
}
const uint32_t *llvm::getX86CalleeSavedMask(X86CalleeSavedSet Set) {
  return getTables(Set).RegMask;
}

/// Return the inverse of the specified branch condition.
X86::CondCode X86::GetOppositeBranchCondition(X86::CondCode CC) {
  switch (CC) {
  default:
    llvm_unreachable("Illegal condition code!");
  case X86::COND_E:
    return X86::COND_NE;
  case X86::COND_NE:
    return X86::COND_E;
  case X86::COND_L:
    return X86::COND_GE;
  case X86::COND_LE:
    return X86::COND_G;
  case X86::COND_G:
    return X86::COND_LE;
  case X86::COND_GE:
    return X86::COND_L;
  case X86::COND_B:
    return X86::COND_AE;
  case X86::COND_BE:
    return X86::COND_A;
  case X86::COND_A:
    return X86::COND_BE;
  case X86::COND_AE:
    return X86::COND_B;
  case X86::COND_S:
    return X86::COND_NS;
  case X86::COND_NS:
    return X86::COND_S;
  case X86::COND_P:
    return X86::COND_NP;
  case X86::COND_NP:
    return X86::COND_P;
  case X86::COND_O:
    return X86::COND_NO;
  case X86::COND_NO:
    return X86::COND_O;
  case X86::COND_NE_OR_P:
    return X86::COND_E_AND_NP;
  case X86::COND_E_AND_NP:
    return X86::COND_NE_OR_P;
  }
}
