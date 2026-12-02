//===-- X86ScheduleIA16.td - IA-16 relative work descriptions -*- tablegen -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
// Bounded descriptions of 8086/8088 through 80286 work, not CPU cycles.
// One serialized resource avoids inventing independent execution/bus overlap.
// Prefetch occupancy, fetch starvation, branch refill, effective addresses and
// wait states are not modeled. Unknown opcodes retain LLVM's incomplete-model
// fallback; these descriptions do not qualify llvm-mca or a whole processor.
// They do not enable a new machine scheduler or instruction-set feature.

// Capture the shared writes before defining the bounded local descriptions.
// Mark unqualified classes unsupported rather than inventing scalar/vector
// costs from the shared instruction set. Opcode overrides below qualify only
// their explicitly listed operations.
defvar IA16UnqualifiedWrites = !filter(w, !instances<SchedWrite>(".*"),
    !not(!or(!isa<WriteSequence>(w), !isa<SchedWriteVariant>(w))));
defvar IA16SharedReads = !instances<SchedRead>(".*");

class IA16InOrderModel : SchedMachineModel {
  let IssueWidth = 1;
  let MicroOpBufferSize = 0;
  let LoopMicroOpBufferSize = 0;
  let LoadLatency = 2;
  let HighLatency = 10;
  let MispredictPenalty = 0; // No prediction model.
  let PostRAScheduler = 0;
  let CompleteModel = 0;
}
def IA16Model8086 : IA16InOrderModel;
def IA16Model8088 : IA16InOrderModel { let LoadLatency = 3; }
def IA16Model80186 : IA16InOrderModel;
def IA16Model80188 : IA16InOrderModel { let LoadLatency = 3; }
def IA16Model80286 : IA16InOrderModel;

multiclass IA16Work<SchedMachineModel Model, int WordPenalty,
                   bit ImmediateForms = 0, bit ProtectedForms = 0> {
  let SchedModel = Model in {
    foreach W = IA16UnqualifiedWrites in {
      def : WriteRes<W, []> { let Unsupported = 1; }
    }
    foreach R = IA16SharedReads in {
      def : ReadAdvance<R, 0>;
    }
    def EU : ProcResource<1> { let BufferSize = 0; }
    def ALU : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]>;
    def ByteMem : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = 2; let ReleaseAtCycles = [2];
    }
    def WordMem : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(2, WordPenalty);
      let ReleaseAtCycles = [!add(2, WordPenalty)];
    }
    def Mul : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = 4; let ReleaseAtCycles = [4];
    }
    def Div : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = 8; let ReleaseAtCycles = [8];
    }
    // CL is dynamic: this nominal class does not predict the actual count.
    def ShiftCL : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = 5; let ReleaseAtCycles = [5];
    }
    def NearCall : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(4, WordPenalty);
      let ReleaseAtCycles = [!add(4, WordPenalty)];
    }
    def FarCall : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(8, !mul(2, WordPenalty));
      let ReleaseAtCycles = [!add(8, !mul(2, WordPenalty))];
    }
    // The memory call reads two pointer words; preceding pointer stores are
    // separate instructions and are not duplicated in this opcode's weight.
    def FarCallMem : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(10, !mul(4, WordPenalty));
      let ReleaseAtCycles = [!add(10, !mul(4, WordPenalty))];
    }
    def FarByte : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(7, !mul(2, WordPenalty));
      let ReleaseAtCycles = [!add(7, !mul(2, WordPenalty))];
      let NumMicroOps = 4;
    }
    def FarWord : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(7, !mul(3, WordPenalty));
      let ReleaseAtCycles = [!add(7, !mul(3, WordPenalty))];
      let NumMicroOps = 4;
    }
    def FarRet : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(4, !mul(2, WordPenalty));
      let ReleaseAtCycles = [!add(4, !mul(2, WordPenalty))];
    }
    def InterruptRet : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = !add(12, !mul(3, WordPenalty));
      let ReleaseAtCycles = [!add(12, !mul(3, WordPenalty))];
    }
    def ExtendByte : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
      let Latency = 2; let ReleaseAtCycles = [2]; let NumMicroOps = 2;
    }
    def : InstRW<[!cast<SchedWrite>(NAME#"ALU")],
      (instrs ADD8rr, ADD16rr, ADD16ri, ADC16rr, SUB8rr, SUB16rr, SUB16ri, SBB16rr,
              AND8rr, AND16rr, OR8rr, OR16rr, XOR8rr, XOR16rr,
              CMP8rr, CMP16rr, TEST8rr, TEST16rr, MOV8rr, MOV16rr,
              MOV8ri, MOV16ri, SHL8r1, SHL16r1, SHR8r1, SHR16r1,
              SAR8r1, SAR16r1, RCL16r1, RCR16r1, MOV16rs,
              JCC_1, JMP_2, IA16_TCRETURN, IA16_BSWAP16,
              IA16_TRUNC16_8)>;
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"ALU")],
                   (instrs MOV16sr)>;
    }
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"WordMem")],
                   (instrs POPES16)>;
    }
    def : InstRW<[!cast<SchedWrite>(NAME#"ExtendByte")],
      (instrs IA16_ZEXT8_16)>;
    def : InstRW<[!cast<SchedWrite>(NAME#"ByteMem")],
      (instrs MOV8rm, MOV8mr)>;
    def : InstRW<[!cast<SchedWrite>(NAME#"WordMem")],
      (instrs MOV16rm, MOV16mr, PUSH16r, POP16r, IA16_PUSH16r, IA16_POP16r,
              PUSHES16,
              PUSHCS16, RET16, RETI16)>;
    def : InstRW<[!cast<SchedWrite>(NAME#"Mul")],
      (instrs MUL8r, MUL16r, IMUL8r, IMUL16r)>;
    def : InstRW<[!cast<SchedWrite>(NAME#"Div")],
      (instrs DIV8r, DIV16r, IDIV8r, IDIV16r)>;
    def : InstRW<[!cast<SchedWrite>(NAME#"ShiftCL")],
      (instrs SHL8rCL, SHL16rCL, SHR8rCL, SHR16rCL, SAR8rCL, SAR16rCL)>;
    def : InstRW<[!cast<SchedWrite>(NAME#"NearCall")],
      (instrs IA16_CALLpcrel16, IA16_CALL16r, CALLpcrel16, CALL16r)>;
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"FarCall")],
        (instrs IA16_FARCALL, FARCALL16i)>;
    }
    // Tiny expands to PUSH CS and a near CALL, without reloading CS.
    def : InstRW<[!cast<SchedWrite>(NAME#"FarCall")],
                 (instrs IA16_FARCALLtiny)>;
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"FarCallMem")],
        (instrs IA16_FARCALL16m, FARCALL16m)>;
    }
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"FarByte")],
        (instrs IA16_FARLOAD8, IA16_FARSTORE8)>;
    }
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"FarWord")],
        (instrs IA16_FARLOAD16, IA16_FARSTORE16)>;
    }
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"FarRet")], (instrs LRET16, LRETI16)>;
    }
    if !not(ProtectedForms) then {
      def : InstRW<[!cast<SchedWrite>(NAME#"InterruptRet")], (instrs IRET16)>;
    }
    // ISA admission is independent of these descriptions. The current selector
    // emits immediate shifts, but not immediate PUSH/IMUL. Describe those MC
    // forms without claiming a new selection optimization or complete 186 ISA
    // coverage. ENTER/PUSHA/string I/O remain outside this subset.
    if ImmediateForms then {
      def ShiftImmediate : SchedWriteRes<[!cast<ProcResource>(NAME#"EU")]> {
        let Latency = 2; let ReleaseAtCycles = [2];
      }
      def : InstRW<[!cast<SchedWrite>(NAME#"ShiftImmediate")],
        (instrs SHL8ri, SHL16ri, SHR8ri, SHR16ri, SAR8ri, SAR16ri)>;
      def : InstRW<[!cast<SchedWrite>(NAME#"WordMem")],
        (instrs PUSH16i, PUSH16i8)>;
      def : InstRW<[!cast<SchedWrite>(NAME#"Mul")],
        (instrs IMUL16rri, IMUL16rri8)>;
    }
  }
}
defm IA16Work8086 : IA16Work<IA16Model8086, 0>;
defm IA16Work8088 : IA16Work<IA16Model8088, 1>;
defm IA16Work80186 : IA16Work<IA16Model80186, 0, 1>;
defm IA16Work80188 : IA16Work<IA16Model80188, 1, 1>;
defm IA16Work80286 : IA16Work<IA16Model80286, 0, 1, 1>;

// Data-segment reload work is distinct from nominal same-privilege far control
// transfer work. These are relative categories, not CPU cycles; gates, privilege
// changes, task switches and fault handling remain outside this description.
let SchedModel = IA16Model80286 in {
  def IA16SegmentProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 3; let ReleaseAtCycles = [3]; let NumMicroOps = 1;
  }
  def IA16SegmentMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16SegmentProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286ALU]>]>;
  def : InstRW<[IA16SegmentMode], (instrs MOV16sr)>;
  def IA16PopSegmentProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 4; let ReleaseAtCycles = [4]; let NumMicroOps = 1;
  }
  def IA16PopSegmentMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16PopSegmentProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286WordMem]>]>;
  def : InstRW<[IA16PopSegmentMode], (instrs POPES16, POPDS16)>;
  def IA16FarByteProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 11; let ReleaseAtCycles = [11]; let NumMicroOps = 4;
  }
  def IA16FarByteMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16FarByteProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286FarByte]>]>;
  def : InstRW<[IA16FarByteMode], (instrs IA16_FARLOAD8, IA16_FARSTORE8)>;
  def IA16FarWordProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 11; let ReleaseAtCycles = [11]; let NumMicroOps = 4;
  }
  def IA16FarWordMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16FarWordProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286FarWord]>]>;
  def : InstRW<[IA16FarWordMode], (instrs IA16_FARLOAD16, IA16_FARSTORE16)>;
  def IA16FarCallProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 12; let ReleaseAtCycles = [12]; let NumMicroOps = 1;
  }
  def IA16FarCallMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16FarCallProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286FarCall]>]>;
  def : InstRW<[IA16FarCallMode], (instrs IA16_FARCALL, FARCALL16i)>;
  def IA16FarCallMemProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 14; let ReleaseAtCycles = [14]; let NumMicroOps = 1;
  }
  def IA16FarCallMemMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16FarCallMemProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286FarCallMem]>]>;
  def : InstRW<[IA16FarCallMemMode], (instrs IA16_FARCALL16m, FARCALL16m)>;
  def IA16FarRetProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 8; let ReleaseAtCycles = [8]; let NumMicroOps = 1;
  }
  def IA16FarRetMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16FarRetProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286FarRet]>]>;
  def : InstRW<[IA16FarRetMode], (instrs LRET16, LRETI16)>;
  def IA16InterruptRetProtected : SchedWriteRes<[IA16Work80286EU]> {
    let Latency = 16; let ReleaseAtCycles = [16]; let NumMicroOps = 1;
  }
  def IA16InterruptRetMode : SchedWriteVariant<[
    SchedVar<FeatureSchedPredicate<IsProtectedMode>, [IA16InterruptRetProtected]>,
    SchedVar<NoSchedPred, [IA16Work80286InterruptRet]>]>;
  def : InstRW<[IA16InterruptRetMode], (instrs IRET16)>;
  def : InstRW<[IA16Work80286WordMem], (instrs PUSHDS16)>;
  def : InstRW<[IA16Work80286ALU], (instrs IA16_DATA_SELECTOR, CLD)>;
}
