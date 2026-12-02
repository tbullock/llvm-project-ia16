# IA-16 ELF layouts

`ia16-tiny.ld`, `ia16-small.ld`, `ia16-medium.ld`, `ia16-compact.ld`, and
`ia16-large.ld` are the supported real-mode scripts. Link
ELF32 IA-16 objects with `ld.lld -m elf_i386 -N --emit-relocs -T <script>`.
The scripts define `_start` as the entry and retain the ABI and mode notes.

Tiny starts code at PSP offset `0x100`; code, near data, and explicit far data
share one segment. Small places near data at linear zero, code at the next
paragraph (at least paragraph one), and explicit `.fardata` after code at
another paragraph. `__ia16_code_base`, `__code_paragraph`, and
`__ia16_data_base` are link-time bases used by existing IA-16 relocations.
The small-model startup must initialize DS and SS to the load base and CS is
the load base plus `__code_paragraph`.

Both scripts check `_start` and each 64 KiB segment bound. The DOS COM/MZ
packer and hosted startup have separate runtime cases; these scripts produce
linked ELF, not DOS files.

Medium keeps near data and `.stack` in the implicit data/stack segment and
places `.text` and `.fartext` in paragraph-aligned code segments. Compact
keeps `.text` in one code segment, places `.stack` in its own SS segment, and
places ordinary data and `.fardata` in separate paragraph-aligned far-data
segments. Large combines the medium code layout with the compact data and
stack layout. Explicit `.neardata` remains available in compact and large.
The hosted startup contributes retained near-data and ordinary-data marker
bytes so loader fixups can name both segment bases even when the application
has no globals. Model `.stack` inputs are retained under garbage collection;
when present, `llvm-ia16-mz` derives the MZ SS:SP pair from the linker-defined
stack symbols. Each script also defines `__ia16_bss_base`: the near-data base
for small and medium, and the ordinary-data base for compact and large. The
startup loads ES from that base and uses base-relative BSS bounds, so clearing
compact/large BSS remains valid when the data segment lies beyond 64 KiB.

The focused linker and packer tests establish layout and loader-fixup
construction. Runtime initialization remains a following runtime-case claim.

The experimental PMTEST runtime identity is
`IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small`.
It requires explicit selection with `--ia16-runtime`, protected-mode notes,
compiler ABI0.5 and matching runtime notes on every participating native object,
including extracted archive members. Other models and floating-point policies
are not admitted by this identity. These checks do not establish executable
layout, provider services or runtime qualification; PM16 packing and the OS
provider own those boundaries.

This initial runtime tuple rejects participating bitcode before LTO, including
ThinLTO, emit/index-only operations and selected fat-LTO payloads. A merged
module's assembly notes cannot prove that every original module had the matching
runtime identity. Per-module identity admission must precede enabling that path.
Unused archive members and unselected fat-LTO payloads are not participating
bitcode. Existing real DOS and DPMI identities keep their prior contracts.

Protected near function pointers use `R_386_PCODE16` (63), a two-byte ELF REL
field with an unsigned addend. Its effective target must remain inside the
selected executable input section and the primary code selector. Executable
materialization sites must use that selector too; data initializers constrain
only the target. `R_386_PCALL16` (64) is a zero-width constraint at a near
indirect call instruction, with symbol index zero and no addend. It constrains
receivers that obtain the callback through an argument or a global rather than
materializing its address. Neither relocation changes instruction bytes beyond
the PCODE16 immediate. Protected direct near tail transfers use PC-relative
relocations; indirect tail transfers are unsupported.

The primary selector comes from a defined, canonical `__ia16_code_base`, or
from the entry code selector when a legacy single-bank script omits that symbol.
A numeric entry inside an allocated executable output selects that code
selector. If the entry names no executable address, the lowest allocated
executable selector supplies the implicit bank. Far `OFF16`/`SEL16` relocations remain movable; real-mode AS4
`R_386_16`/`SUB16` expressions retain their existing contract. Consumers that do
not recognize the two new relocation types must reject them, including during
partial linking and PM16 packing, rather than treating PCODE16 as a far offset
or dropping PCALL16's placement constraint.

The linker checks each defined PCODE16 target against its available defining
input section before partial linking can merge sections, while deferring
undefined targets. Final linking repeats that check and validates executable
output sections and load-segment permissions. These checks establish bounds
for the selected input; an opaque object premerged by another producer cannot
recover its original section boundaries or permissions.
