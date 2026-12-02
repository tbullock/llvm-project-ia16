# IA-16 private arithmetic helper contracts

These helpers implement compiler-generated calls. Their pointer arguments can
have contracts different from an ordinary C function with a model-default
pointer. Keep those contracts explicit; public application pointers still use
the selected memory model.

## Signed 32-bit checked multiplication

`mulosi4.c` supplies `__mulosi4` for the existing IA-16 lowering of signed
32-bit multiplication with overflow, including C23 checked multiplication and
some huge indexed address calculations. It does not change that lowering or
the public C ABI.

The generated call passes two signed 32-bit values and a two-byte offset into
the caller's stack segment. The status cell is a native 16-bit integer. The
SelectionDAG expansion creates, initializes and reads the cell using its
default pointer value type, which is i16 here. The arguments occupy ten bytes.
Code calls and returns follow the selected near/far code model; the product
returns in DX:AX.

The implementation uses the target-private `int __seg_ss *` parameter to write
the actual caller-stack cell. A model-default pointer would be four bytes in
far-data models, and a plain near data pointer would use DS rather than SS.
Neither describes this private call. The qualified pointer is confined to the
helper; callers of `ckd_mul` use ordinary C pointers.

The exact product of two signed32 operands fits signed64: its magnitude is at
most 2^62. The helper uses the existing `__muldi3` implementation, reports
whether that product lies outside the signed32 range, and returns its low32
bits. This avoids introducing an additional division dependency. The signed
conversion follows compiler-rt's two's-complement representation contract.
Upstream's general `mulosi4.c` and `int_mulo_impl.inc` remain unchanged.

Validate all six models at O0/O2/Os with actual checked operations, both status
values, exact result bits, and a DS!=SS stack-status control. Object/IR review
alone does not establish linked or executed helper compatibility.
