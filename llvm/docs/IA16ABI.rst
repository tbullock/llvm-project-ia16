====================================
IA-16 C and Segmented ELF ABI, v0.5
====================================

:Status: Experimental
:Applies to: ``ia16-unknown-none-elf`` and ``ia16-pc-dos-elf``
:Baseline CPU: Intel 8086
:Object format: ELFCLASS32, little endian, ``EM_386``, static linking

This document is the normative ABI contract for the experimental IA-16 LLVM
target.  The target is distinct from X86 ``-m16``: it has a 16-bit C data
model, 16-bit stack ABI, segmented pointers, and an instruction set that is
valid on the selected pre-386 processor.

Building the target
===================

Configure from the root of the LLVM source tree with CMake and Ninja::

  cmake -S llvm -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DLLVM_ENABLE_PROJECTS='clang;lld' -DLLVM_TARGETS_TO_BUILD='X86;host' \
    -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=IA16
  cmake --build build --target clang lld llc llvm-ia16-mz
  cmake --build build --target check-llvm check-clang check-lld

Clang accepts ``--target=ia16-unknown-none-elf`` for freestanding C and
``--target=ia16-pc-dos-elf`` for DOS.  A hosted program also needs the headers,
libraries, and startup objects for its environment.

Version identification
======================

The compiler defines ``__IA16_ABI_VERSION__`` as ``0x000500`` for this ABI.
Compiler-generated objects add an ELF ``.note.ia16.abi`` note with owner
``IA16``, type ``1``, and the NUL-ended ASCII descriptor
``IA16-ABI:0.5``.  LLD retains these notes and diagnoses a link that combines
different recorded IA-16 ABI versions.  An object without this note, such as
handwritten startup assembly, remains linkable and does not establish a
version.

Scalar data model
=================

All quantities are little endian.  A byte is eight bits.  The size and ABI
alignment, in bits, are:

==================  ====  =========
C type              Size  Alignment
==================  ====  =========
``_Bool``              8          8
``char``                8          8
``short``              16         16
``int``                16         16
``long``               32         16
``long long``          64         16
``float``              32         16
``double``             64         16
``long double``        64         16
==================  ====  =========

``char`` is signed by default.  Plain enums use the smallest 8- or 16-bit
integer type that represents all enumerators; ``-fno-short-enums`` forces a
16-bit underlying type.  IEEE binary32 and binary64 operations are implemented
in software unless a later ABI supplement selects an 8087/80287 convention.

``size_t`` is ``unsigned long``, 32 bits with 16-bit alignment, in every
model, retaining the v0.4 size contract. ``ptrdiff_t`` remains 16 bits in
all models except huge, where it is 32 bits. ``intptr_t`` and ``uintptr_t``
match the default object pointer representation: signed/unsigned int in tiny,
small and medium; signed/unsigned long in compact, large and huge. Version 0.5
widens these integer-pointer types in compact/large and corrects complete
regparm aggregate transport. Rebuild callers, callees and libraries; v0.4 and
v0.5 objects must not be mixed. Wider counts do not change
pointer representation, GEP index width, object limits or the undefined
subtraction boundary when its result cannot fit ``ptrdiff_t``.  ``wchar_t`` is a signed 16-bit type; ``wint_t`` is an unsigned 16-bit
type.

Struct members use their natural ABI alignment from the table.  Aggregate
alignment is at most 16 bits.  There is no tail-padding reuse across base
objects.  Bit-fields are allocated from the low bit upward in 8- or 16-bit
containers and never straddle a container boundary.  Zero-width bit-fields
force the next 16-bit boundary.

LLVM address spaces and pointers
================================

Address-space numbers are ABI and IR-linking interfaces; they must not be
renumbered.

==  ===========  ==============  ===========  =============================
AS  Source name  Representation  GEP index    Meaning
==  ===========  ==============  ===========  =============================
 0  ``__near``          16 bits      16 bits  DS-relative data
 1  ``__far``           32 bits      16 bits  segment/selector plus offset
 2  ``__huge``          32 bits      32 bits  normalized real-mode data
 3  ``__seg_ss``        16 bits      16 bits  SS-relative data
 4  near code           16 bits      16 bits  CS-relative function
 5  far code            32 bits      16 bits  segment/selector plus offset
==  ===========  ==============  ===========  =============================

The canonical near-default DataLayout is::

  e-m:e-P4-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3

``P4`` selects the existing near-code ABI for generated function declarations;
medium, large and huge use ``P5`` for the existing far-code ABI. This is also
the address space of frontend function declarations. Without this upstream
DataLayout field, optimizer-generated library calls could acquire an AS0
near-call frame in a far-code model and corrupt the return stack. Public C
types, object notes and representations are unchanged. Re-emit old IR that
has already synthesized incorrect declarations; changing its layout alone
cannot change the address space of existing functions. Inline assembly text
is a symbolic descriptor, not an executable code pointer; the IA-16 DAG uses
a legal word-sized token for that descriptor while real calls retain P4/P5.

``A3`` places fixed and dynamic stack allocations in SS-relative AS3.
Frontend-generated bridges retain each model's ordinary C pointer space.
Explicit inputs using the older A0 layout must be re-emitted; consumers
continue to require the canonical layout even with current ABI version flags.

Compact and large insert ``G1-`` after the program address-space field. Their optimizer-created
globals must use AS1, just like ordinary source globals. All pointer widths,
indexes and alignments remain the same. The upstream ``target-abi`` Error
module flag records the actual memory model; CodeModel alone cannot distinguish
small from compact or large from huge. Frontend, llc and supported modern LTO
consumers resolve that flag before target construction and reject conflicting
command, model or layout identities. Legacy compact/large bitcode must be
re-emitted: changing its layout cannot repair already generated AS0 objects.
Legacy ThinLTO far-default input is explicitly unsupported; use ``llvm-lto2``.
This IR migration does not change public C layouts or the object ABI version.
Huge currently retains the near-default layout; its optimizer-created globals
and non-integral pointer contract remain separately unaccepted.

Address space 2 is non-integral in LLVM IR because its normalized huge
segment:offset encoding is not a linear integer address.  IA-16 lowering
performs the explicit linear conversion for huge arithmetic; generic pointer
arithmetic and constant folding must preserve the address-space distinction.

A far or huge representation stores the offset in bits 0--15 and the segment
or selector in bits 16--31.  The null value in every address space is all zero
bits.  Near-to-far data conversions obtain the segment from DS, except that
SS pointers obtain it from SS; near-to-far code conversions obtain it from CS.
Far-to-near conversion discards the segment only when it matches the expected
implicit segment.  A mismatch is undefined behavior unless a checked target
builtin is used.
Huge-to-near conversions recover the offset relative to the destination's
implicit DS, SS or CS base, since normalization may have changed the stored
segment. The physical address must lie within that implicit segment; an
all-zero huge pointer converts to an all-zero near pointer.

In real mode, far arithmetic changes only the 16-bit offset.  Arithmetic that
would carry out of that offset, or an access that crosses the 64 KiB segment
limit, is undefined behavior.  Huge pointers denote a 20-bit linear address
and are normalized after construction and arithmetic so that the offset is in
the range 0--15 and ``linear = segment * 16 + offset``.  Huge arithmetic may
cross segment boundaries but must remain within the C object.
Real-mode far and huge equality compares physical addresses, so distinct
segment:offset encodings of the same byte compare equal. Ordering and pointer
subtraction likewise use physical addresses, subject to C's same-object rules;
element scaling precedes conversion to the public ``ptrdiff_t`` width.

In 80286 protected mode, the upper word of a far pointer is a selector.
Arithmetic may change only an offset while remaining within that selector's
descriptor limit.  ``__huge`` construction, conversion, and arithmetic that
could require a selector change are rejected at compile time.  There is no
protected-mode huge-pointer ABI in version 0.5.

Memory models
=============

.. list-table::
   :header-rows: 1

   * - Model
     - Code pointers
     - Data pointers
     - Required segment invariant
   * - tiny
     - near, 16-bit
     - near, 16-bit
     - CS = DS = SS; total image <= 64 KiB
   * - small
     - near, 16-bit
     - near, 16-bit
     - one code and one data/stack segment
   * - medium
     - far, 32-bit
     - near, 16-bit
     - multiple code segments
   * - compact
     - near, 16-bit
     - far, 32-bit
     - multiple data segments
   * - large
     - far, 32-bit
     - far, 32-bit
     - multiple code and data segments
   * - huge
     - far, 32-bit
     - huge, 32-bit
     - normalized real-mode data

Explicit qualifiers override a model's default pointer kind.  Object layout
still follows the destination address space and section. Each AS0, AS1 or AS3
allocated object is at most 32,767 bytes, the signed maximum of its 16-bit pointer
index type, in every real/protected memory model. A 32,767-byte object's final
byte is index32,766 and its legal one-past index is32,767. Sections, descriptor
windows, raw DOS arenas and complete stack frames can contain multiple objects;
they retain separate segment/capacity limits. AS2 huge objects retain their
larger logical domain, subject to linker layout and the20-bit real-mode limit.

Storage definitions and original IR admission diagnose known oversized narrow
objects before optimization. Array types, extern declarations and nonallocating
``sizeof`` queries do not allocate storage. Compiler-emitted C VLA/alloca IR
checks the original size before IPO can discard the allocation, and uses the
existing stack failure hook for an out-of-domain size. The backend also guards
surviving dynamic allocas before narrowing, including stack capacity/alignment.
Raw IR producers retain LLVM's dynamic allocated-object size precondition;
invalid raw IR does not promise deterministic failure after arbitrary IPO.
None of these checks change public types, DataLayout or calling conventions.
Each defined AS2 object carries a type-4 ``IA16`` record in
``.note.ia16.abi``, with a NUL-terminated ``IA16-HUGE:<ELF symbol name>``
descriptor. This preserves explicit huge storage independently of the model
and permits the linker to retain near/far per-object limits. The declaration
does not relax image, segment or 20-bit address limits.

Registers and call frame
========================

SP is always reserved.  BP is a frame pointer when required.  AX, BX, CX, DX,
and FLAGS are call-clobbered.  SI, DI, BP, ES, and SS are call-preserved.  CS
is changed only by far control transfer.  In the default compatibility mode DS
is call-used, but a function assumes DS names its near-data segment on entry
and restores that value before return.  ``restore_ds`` requires preservation
even when ``no_assume_ds_data`` removes the entry assumption.

The stack grows downward and is aligned to two bytes at every public call
boundary.  Arguments are assigned from right to left.  Each scalar stack slot
is rounded up to an even byte count.  Aggregates are copied by value with an
even-byte round-up.  A near call leaves return IP at ``[SS:SP]`` on callee
entry.  A far call leaves return IP at ``[SS:SP]`` and return CS at
``[SS:SP+2]``.  A frame pointer, when used, is established after saving the
caller's BP; the first stack argument is then at BP+4 for near functions and
BP+6 for far functions.

``cdecl`` uses caller cleanup.  ``stdcall`` uses callee cleanup for fixed
prototypes and caller cleanup for variadic functions.  ``regparmcall`` assigns
successive complete 16-bit argument words to AX, DX, and CX.  A 32-bit scalar
uses the next two available registers only when the pair is AX:DX, with the low
word in AX; otherwise it and all remaining words are passed on the stack.
Stack-resident fixed arguments are callee-popped.  Variadic arguments are all
stack-resident and caller-popped. Complete one- and two-byte aggregates use
one register. Exactly four-byte aggregates use AX:DX or DX:CX when the whole
payload fits; three-byte and larger-than-four-byte aggregates use the stack.
A value never splits between registers and stack. When a value cannot fit,
it and all subsequent values remain on the stack.

Return values are placed as follows:

* 8- and 16-bit integers and near pointers: AX (8-bit values in AL).
* 32-bit integers, ``float``, far/huge pointers, and far function pointers:
  DX:AX, with the low or offset word in AX.
* 64-bit integers, ``double``, ``long double``, complex values, and aggregates
  larger than four bytes: a caller-provided result buffer addressed by a
  16-bit SS-relative pointer (address space 3), passed as a hidden first
  argument in every memory model.
* Aggregates of one or two bytes: AX.  Aggregates of exactly four bytes:
  DX:AX, with memory byte order preserved from low to high.  Three-byte and
  larger-than-four-byte aggregates use the caller-provided result pointer.

The hidden result pointer is also returned in AX as the same SS-relative
offset. The caller provides result storage addressable through SS; an ordinary
far/huge object pointer is not the hidden result-pointer representation.
An interrupt function takes no ordinary arguments, saves
all general and segment registers it uses, restores the incoming segment
state, and returns with IRET.  The hardware interrupt frame is IP, CS, FLAGS at
successive words starting at the entry SP.

Variadic access advances through even-sized stack slots.  Default argument
promotions use 16-bit ``int``/``unsigned int`` and 64-bit ``double``.  A
variadic function may not use callee cleanup or register arguments.
In near-data models the public 16-bit ``va_list`` cursor is an SS-relative
offset. Accessing an unnamed argument must therefore use SS, including when
``no_assume_ds_data`` permits DS to differ from SS. Far/huge model cursors
carry the full stack address. This does not change the cursor's public type
or representation.

Dynamic stack allocation calls ``__ia16_check_stack_extent`` before narrowing
the count or changing SP. Its cdecl arguments are the original unsigned 64-bit
count, unsigned 64-bit element extent, 16-bit power-of-two alignment, and
16-bit outgoing-call headroom. Headroom covers the caller's largest explicit
argument block plus a far return address and saved BP. The guard checks the
full product, two-byte size rounding, aligned resulting SP, and the live
SS-relative floor plus headroom and the configured reserve. It conservatively
retains its own arguments, return address and saved BP in that calculation.

The runtime startup must establish the stack whose SS-relative lower bound is
the absolute linker symbol ``__ia16_stack_floor``. The absolute
``__ia16_stack_reserve`` defaults to 256 bytes and may be overridden by a
linker definition for the admitted call graph's remaining nested frame and
interrupt needs. Scalar compiler-generated helper argument blocks fit within
that baseline reserve; unbounded recursion is not a stack-availability promise.
Invalid extents, alignment or available space terminate the rt1 DOS program
with status 127. Other runtimes require their own failure policy and stack
bounds; absence of the guard remains a link error.

Debug return records
====================

DWARF address records are four bytes and describe linked ELF addresses. This
does not widen a source pointer, saved register or return-stack word. Ordinary
near return records contain a two-byte IP; far records contain two-byte IP and
CS words. IA16 uses DWARF register numbers 4 (SP), 5 (BP), 8 (IP) and 41 (CS).

For a return record of R bytes, the entry CFA is SP+R. IP is saved at CFA-R;
far CS is saved at CFA-2, while near CS retains its current value. After saving
BP the CFA is SP+(R+2) and saved BP is at CFA-(R+2). Establishing BP changes the
CFA base to BP. The epilogue restores an SP-based rule before popping BP, then
returns to SP+R with BP holding the caller's value. Each saved word is two
bytes, independently of the DWARF address size.

These records describe ordinary static BP frames and stackless leaves without
transient SP changes. Interrupt, aligned/dynamic, tail-transfer and unframed
stack-changing cases mark IP undefined rather than advertising an incorrect
return rule. This subset does not establish arbitrary callee-save recovery,
exception handling or general unwinder support. External consumers must select
the actual instruction's CFI row and validate the observed stack and caller.

Segmented ELF contract
======================

Objects use ELFCLASS32, ELFDATA2LSB, ``EM_386``, REL relocations, and static
linking.  ELF symbol values are 32-bit link addresses: real-mode values are
linear addresses, while protected-mode far symbols use the selector:offset
encoding described below.  These relocation numbers and calculations are
frozen, where ``S`` is symbol value, ``A`` the implicit addend, and ``P`` the
relocation place:

=================  ======  ====  =====================
Relocation         Number  Bits  Calculation
=================  ======  ====  =====================
``R_386_16``           20    16  ``S + A``
``R_386_PC16``         21    16  ``S + A - P``
``R_386_SEG16``        45    16  ``(S + A) >> 4``
``R_386_SUB16``        46    16  ``A - S``
``R_386_SUB32``        47    32  ``A - S``
``R_386_HUGE8``        49     8  ``(S + A) & 15``
``R_386_OFF16``         50    16  ``(S & 0xffff) + A``
``R_386_SEL16``         51    16  ``(S >> 16) + A``
``R_386_FAR32``         52    32  ``((S >> 4) << 16) | ((S & 15) + A)``
``R_386_HUGE32``        53    32  ``(((S + A) >> 4) << 16) | ((S + A) & 15)``
``R_386_CODEOFF16``     54    16  ``S + A - B``
``R_386_CODESEG16``     55    16  ``B >> 4``
``R_386_PCODE16``       63    16  ``(S & 0xffff) + A``
``R_386_PCALL16``       64     0  Primary code placement
=================  ======  ====  =====================

Number 44 remains reserved by the Intel386 psABI.  Number 48 is left available
for the existing binutils-ia16 ``R_386_SEGRELATIVE`` convention, which this
static-only ABI does not emit.  ``R_386_HUGE8`` is the LLVM IA-16 extension at
number 49; its calculation follows the published SEGELF normalization design.
``R_386_OFF16`` and ``R_386_SEL16`` are protected-mode-only extensions.  A
protected symbol value encodes its selector in bits 16--31 and descriptor
offset in bits 0--15.  A far-pointer pair names the same symbol: the offset
word carries the object-relative addend and the selector word has a zero
implicit addend.  Offset overflow is diagnosed rather than carried into the
selector.

A protected AS4 function pointer contains only a 16-bit offset. Protected
code may pass this pointer through memory or between functions. Three sites
therefore agree on a primary code selector: the executable code that forms
the pointer, its target, and the code that calls through it.
``R_386_PCODE16`` identifies the offset in an instruction or a static
initializer. Its unsigned REL addend must keep the effective target in the
defining executable section. An initializer in data constrains the target's
code selector while leaving the initializer in its data segment.

``R_386_PCALL16`` marks the instruction in a function making an indirect
near call. It has symbol index zero, has no addend and changes no instruction
bytes. The planner can thus place a separately compiled caller even when
it receives the pointer as an argument. A placement conflict is a link
error. Both records apply to protected-mode ELF. They do not change function
pointer size, calling convention or the bytes required by the PM16 loader.
Older protected objects using a generic offset for an AS4 reference must be
rebuilt to obtain this check. A generic offset alone cannot distinguish a
near pointer from the offset word of a far pointer.

``R_386_FAR32`` and ``R_386_HUGE32`` are real-mode data initializer
extensions. Their four-byte REL field contains a signed 32-bit byte addend
before relocation. FAR32 preserves the symbol's paragraph segment and checks
that the resulting offset fits 16 bits. HUGE32 normalizes the complete linear
address. Both check the 20-bit real-mode range, reject protected-mode output,
and require an MZ loader base fixup at the segment word two bytes into the
field. Unlike HUGE8, these relocations retain addends beyond one byte and
beyond one segment. COM cannot contain these loader-dependent initializers.

``R_386_CODEOFF16`` and ``R_386_CODESEG16`` materialize real-mode far
function addresses, including separately scheduled offset/segment instructions.
Both name the target; ``B`` is the paragraph-aligned base of its final executable
output section. CODEOFF16 has a signed 16-bit byte addend and checks the
resulting offset in 0..65535 and address in the 20-bit range. CODESEG16 requires
a zero field addend and an MZ loader fixup at that field. Both reject protected
output and targets outside executable output sections. Existing contiguous
R_386_16/SUB16/SEG16 code references remain supported with the same pointer bits.
No pointer representation or calling convention changes. Partial links retain
the symbol and field addends for final section selection.

Relocations at the same offset are processed in section order and are
cumulative: after the first relocation, ``A`` is the value written by the
previous relocation.  Overflow is diagnosed except for the conventional adjacent
``R_386_16``/``R_386_SUB16`` pair at one offset.  Segment relocations are
invalid in protected-mode output.

Program-entry contracts
=======================

For DOS COM, the linker emits a relocation-free image loaded at PSP offset
0x100.  The initial invariant is CS = DS = ES = SS.  The combined load image,
PSP, and required stack must fit in one 64 KiB segment.

For DOS MZ, load segments are paragraph aligned.  The header records entry
CS:IP, initial SS:SP, and every word requiring loader base relocation.  Startup
code establishes the memory-model invariants before calling C ``main``.
Initial CS selects the paragraph floor of the executable output section
containing the entry; IP is the entry's offset from that base. This preserves
the same 64 KiB code window as code-address relocations, including when hot/cold
layout places functions before the entry. Normalizing the entry's linear
address itself would change the window and can wrap backward near transfers.

The freestanding 80286 protected-mode runtime owns GDT construction and mode
entry.  C entry receives valid code, near-data, and stack selectors already
loaded.  The ABI does not prescribe DOS services once protected mode is active.

Excluded from v0.5
==================

C++, exceptions, RTTI, atomics, TLS, dynamic linking, PIC, sanitizers, JIT,
OMF, hardware floating point, and cross-selector huge-pointer arithmetic have
no ABI in this version.  Clang defines ``__STDC_NO_ATOMICS__`` and diagnoses
attempts to use unsupported target facilities.

Protected huge profile, ABI 0.6
===============================

The ``huge-pm`` target ABI is selected by the huge C memory model with
``-mprotected-mode`` on an 80286. This is a separate representation contract;
existing real-mode models and protected small/medium/compact/large remain 0.5.
The bounded PM16 v3 implementation passes native and emulator tests described
in the qualification record below. This does not imply an installed hosted SDK,
generic DPMI compatibility, or physical hardware qualification.

AS2 storage is an integral, stable logical byte address L32. Zero is null;
nonnull values are in [0x10000, 0x10000000), further restricted to the provider's
mapped objects and valid one-past positions. GEP, comparison, difference and
integer observation use ordinary linear values. The data layout uses P5, G2
and the existing AS2 index width of 32, and omits ``ni:2``. Select this layout
before optimization; repairing a conflicting layout afterward is invalid.

An AS2 memory access materializes selector ``(L >> 15) << 3`` and offset
``L & 0x7fff``. Consecutive GDT descriptors advance by 8 and map backing bases
32768 bytes apart, with limits at most 65535. Their overlapping bytes alias.
The provider preserves these immutable mappings while pointers are live.
Physical backing must preserve the low four address bits. Explicit placement
alignment above 16 bytes is outside this initial profile; stronger inferred
logical alignment must not become a physical alignment assumption.

AS1 remains a selector:offset encoding. Canonical data selectors are nonzero
multiples of 16, GDT, RPL0. Odd companion descriptors are internal AS2 access
windows, not valid source AS1 values. Conversion from AS1 to AS2 is
``(selector << 12) + offset``; the reverse is
``((L & 0xffff0000) << 4) | (L & 0xffff)``. AS1 arithmetic updates only its
16-bit offset. Each AS0, AS1 or AS3 allocated object is at most 32767
bytes, the signed maximum of its 16-bit pointer index type. A valid AS1
object, including its one-past value, also fits in its descriptor window.
Known oversized narrow globals and stack allocations are rejected before
optimization; dynamically sized allocations must obey the same bound.
Descriptor windows, sections and aggregate stack frames may contain multiple
objects and are not subject to this per-object limit. Large objects use AS2
throughout; casting a pointer does not create a smaller allocated object. Near/SS widening uses ``(DS/SS << 12) + offset``, preserving all-zero
null; narrowing requires representability in the requested arena. Live
near/SS objects do not begin at zero. Data/code conversions are unsupported.
FP_SEG/FP_OFF on AS2 expose the canonical AS1 selector and low 16-bit offset,
not the odd companion descriptor used for a particular hardware access.

The compiler macro is 0x000600 and the object descriptor is ``IA16-ABI:0.6``.
IR flags ``target-abi=huge-pm``, ``ia16-abi-version=1536`` and
``ia16-protected-mode=1`` use Error merge behavior; when present, the C memory
model flag is ``huge`` and also uses Error. Every input object, including
assembly and helper members, carries the ABI/mode notes and an allocated,
GNU-retained ``.ia16.phuge`` section with zero-addend R_386_PHUGE_ABI against
symbol zero. It resolves to 0x50480600. Older final linkers reject the unknown
relocation even for an otherwise trivial program. Archives and opaque partial
links may preserve the requirement without understanding it. New final and
partial consumers reject missing or inconsistent identities.

The following ELF32 EM_386 relocations are specific to ABI 0.6:

====================== ==== ===== ==========================================
Name                   Type Bits Operation
====================== ==== ===== ==========================================
R_386_PHUGE32             56    32 Logical address of S plus signed A
R_386_PFAR32              57    32 Canonical AS1 encoding of the logical address
R_386_PDATASEL16          58    16 Canonical AS1 data selector, zero addend
R_386_PLINEARHI16         59    16 Logical high word, zero addend
R_386_PHUGE_ABI           60    32 Mandatory feature word, zero symbol/addend
R_386_PLOW8               61     8 Low byte of S+A modulo 256
R_386_PLOW16              62    16 Low word of S+A modulo 65536
====================== ==== ===== ==========================================

AS2 data symbols use logical VMAs. Near symbols remain offset-only; their
logical address adds the canonical DS base described by ``__ia16_data_base``
in the existing selector:offset linker coordinate system. Static implicit SS
construction analogously uses ``__ia16_stack_base``. Full-width fields preserve
signed addends; narrow integer initializers retain their modular addend in the
field and refer directly to the data symbol, including external/common symbols.
Narrow observations validate the base but do not claim bounds for discarded
full-width arithmetic. Cast/GEP
stages preserve their individual 16/32-bit arithmetic, rather than flattening
all arithmetic according to the final pointer type. In-object narrow offsets
are normalized before widening without requiring a complete local declaration.
Symbolic initializers that perform logical arithmetic and then narrow for more
arithmetic are currently diagnosed rather than silently flattened. Code relocations and AS5
remain unchanged. These relocation numbers have no meaning on other machines.

A protected-mode loader must establish the logical data window before
transferring control to an ABI 0.6 program. It must preserve the relation
between logical addresses and their overlapping selectors for the lifetime
of the program.

Narrow static PLOW fields support raw IR, assembly and optimizer-generated
expressions. They do not extend Clang's C constant-expression rules: static
pointer-to-integer casts narrower than the pointer remain rejected. Supported
full-width C pointer initializers can be observed through ordinary runtime
unsigned narrowing.

Static narrow storage
=====================

In compact and large models AS0 definitions must inhabit the selected DS
window. Automatic ELF selection uses ``.neardata`` for initialized storage,
``.nearbss`` for zero storage and ``.neardata.ro`` / ``.neardata.rel.ro`` for
constants. Normal ELF merge, COMDAT, retention, alignment and data-section
properties still apply. Ordinary far-default strings retain AS1 storage;
compiler-created globals follow their actual IR address space. Other models
retain their established ordinary near-data sections. AS1 may address the same
DS storage through a far pointer; separate address spaces do not require
physically disjoint storage. AS2 retains its existing huge storage contract.

Explicit compact/large AS0 sections must be ``.neardata`` or ``.nearbss`` or
subsections of those families. In every model, explicit AS0/AS1 ``.nearbss``
requires a zero initializer and emits NOBITS; explicit ``.neardata`` zero
initialization emits initialized storage. Other compact/large AS0 custom names
cannot establish DS reachability and are diagnosed. Custom scripts in other
models must preserve DS reachability and startup zero-initialization bounds.

Real-mode AS1 definitions may deliberately occupy near sections. Legacy
protected-mode static AS1 definitions in near sections are unsupported because
those sections do not construct a static far selector; small/medium default
AS1 storage has the same restriction and requires a selector-bearing far
section. Dynamically formed far views of AS0 storage remain supported. The
huge protected-mode mapping retains its existing contract. Same-AS0 aliases
inherit storage. In compact/large, original-input admission rejects cross-address-space near
aliases even when
the aliasee has explicit near placement; other models retain their generic
emission rejection. Use a pointer view. Externally declared
objects and definitions in separate translation units must agree on their
storage and address-space contract.

ELF COMMON carries no near-domain identity. AS0 COMMON in compact/large is
unsupported and diagnoses with ``-fno-common`` guidance; converting it to strong
or weak storage would change coalescing semantics. Ordinary near-model and AS1
COMMON and existing AS2 huge COMMON retain their behavior, except for the
legacy protected small/medium default AS1 restriction above. Static AS3 definitions
are unsupported until an SS-relative placement and initialization contract is
provided; a ``.stack`` section or equal pointer widths is insufficient.
Admission checks original IR before optimization and independently at codegen.
These rules do not change object-size bounds, source types or relocations.
