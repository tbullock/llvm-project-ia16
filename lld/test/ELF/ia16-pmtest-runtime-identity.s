# REQUIRES: x86
# PMTEST runtime tuples require explicit matching native protected ABI0.5 identities.
# RUN: split-file %s %t
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/valid.s -o %t/valid.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/real.s -o %t/real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/no-mode.s -o %t/no-mode.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/no-abi.s -o %t/no-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/old-abi.s -o %t/old-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-abi.s -o %t/huge-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/no-runtime.s -o %t/no-runtime.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/medium.s -o %t/medium.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/compact.s -o %t/compact.o
# RUN: not ld.lld -m elf_i386 -r %t/compact.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/medium.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/hardware-fp.s -o %t/hardware-fp.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/dos.s -o %t/dos.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/dpmi.s -o %t/dpmi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/member.s -o %t/member.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/member-missing.s -o %t/member-missing.o
# RUN: llvm-ar crs %t/good.a %t/member.o
# RUN: llvm-ar crs %t/missing.a %t/member-missing.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/valid.o -o %t/partial.o
# RUN: ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/partial.o -o %t/final
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/valid.o -u leaf %t/good.a -o %t/archive.o
# An unextracted member is not a participating input.
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/valid.o %t/missing.a -o %t/unused.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/valid.o -u leaf %t/missing.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/no-mode.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/no-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/old-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/huge-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r %t/valid.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm %t/valid.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r %t/medium.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
# RUN: not ld.lld -m elf_i386 -r %t/hardware-fp.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/valid.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: ld.lld -m elf_i386 -r %t/dos.o -o %t/dos-valid.o
# RUN: ld.lld -m elf_i386 -r %t/dpmi.o -o %t/dpmi-valid.o
# RUN: llvm-as %t/input.ll -o %t/input.bc
# RUN: opt --module-summary %t/input.ll -o %t/thin.bc
# RUN: llvm-ar crs %t/bitcode.a %t/input.bc
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/valid.o %t/bitcode.a -o %t/unused-bitcode.o
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/input.bc -o %t/rejected 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not test -e %t/rejected
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/valid.o -u leaf %t/bitcode.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/thin.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-objcopy --add-section=.llvm.lto=%t/thin.bc --set-section-flags=.llvm.lto=exclude --set-section-type=.llvm.lto=0x6fff4c0c %t/valid.o %t/fat.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/fat.o -o %t/native-fat.o
# RUN: not ld.lld -m elf_i386 --fat-lto-objects '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small' %t/fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# Protected floating-point dispatch uses only the small native PMTEST tuple.
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/auto.s -o %t/auto.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/required.s -o %t/required.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/auto-real.s -o %t/auto-real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/auto-no-mode.s -o %t/auto-no-mode.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/auto-no-abi.s -o %t/auto-no-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/auto-huge-abi.s -o %t/auto-huge-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/auto-medium.s -o %t/auto-medium.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/required-large.s -o %t/required-large.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/auto.o -o %t/auto-partial.o
# RUN: ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/auto-partial.o -o %t/auto-exe
# RUN: not ld.lld -m elf_i386 -r %t/auto.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=required;model=small' %t/required.o -o %t/required-partial.o
# RUN: ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=required;model=small' %t/required-partial.o -o %t/required-exe
# RUN: not ld.lld -m elf_i386 -r %t/required.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=EXPLICIT
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=required;model=small' %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/valid.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/required.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/auto-real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/auto-no-mode.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/auto-no-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/auto-huge-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r %t/auto-medium.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 -r %t/required-large.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=UNKNOWN
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small' %t/thin.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --fat-lto-objects '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=required;model=small' %t/fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/medium-member.s -o %t/medium-member.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/medium-real.s -o %t/medium-real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/medium-no-mode.s -o %t/medium-no-mode.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/medium-no-abi.s -o %t/medium-no-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/medium-old-abi.s -o %t/medium-old-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/medium-huge-abi.s -o %t/medium-huge-abi.o
# RUN: llvm-ar crs %t/medium-good.a %t/medium-member.o
# RUN: llvm-objcopy --add-section=.llvm.lto=%t/thin.bc --set-section-flags=.llvm.lto=exclude --set-section-type=.llvm.lto=0x6fff4c0c %t/medium.o %t/medium-fat.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium.o -o %t/medium-partial.o
# RUN: ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-partial.o -o %t/final
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium.o -u leaf %t/medium-good.a -o %t/archive.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium.o %t/missing.a -o %t/unused.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium.o -u leaf %t/missing.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-no-mode.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-no-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-old-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-huge-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium.o %t/bitcode.a -o %t/unused-bitcode.o
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/input.bc -o %t/medium-rejected 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not test -e %t/medium-rejected
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium.o -u leaf %t/bitcode.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/thin.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-fat.o -o %t/native-fat.o
# RUN: not ld.lld -m elf_i386 --fat-lto-objects '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium' %t/medium-fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/compact-member.s -o %t/compact-member.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/compact-real.s -o %t/compact-real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/compact-no-mode.s -o %t/compact-no-mode.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/compact-no-abi.s -o %t/compact-no-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/compact-old-abi.s -o %t/compact-old-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/compact-huge-abi.s -o %t/compact-huge-abi.o
# RUN: llvm-ar crs %t/compact-good.a %t/compact-member.o
# RUN: llvm-objcopy --add-section=.llvm.lto=%t/thin.bc --set-section-flags=.llvm.lto=exclude --set-section-type=.llvm.lto=0x6fff4c0c %t/compact.o %t/compact-fat.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact.o -o %t/compact-partial.o
# RUN: ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-partial.o -o %t/final
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact.o -u leaf %t/compact-good.a -o %t/archive.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact.o %t/missing.a -o %t/unused.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact.o -u leaf %t/missing.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-no-mode.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-no-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-old-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-huge-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact.o %t/bitcode.a -o %t/unused-bitcode.o
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/input.bc -o %t/compact-rejected 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not test -e %t/compact-rejected
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact.o -u leaf %t/bitcode.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/thin.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-fat.o -o %t/native-fat.o
# RUN: not ld.lld -m elf_i386 --fat-lto-objects '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact' %t/compact-fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/large.s -o %t/large.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/large-member.s -o %t/large-member.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/large-real.s -o %t/large-real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/large-no-mode.s -o %t/large-no-mode.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/large-no-abi.s -o %t/large-no-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/large-old-abi.s -o %t/large-old-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/large-huge-abi.s -o %t/large-huge-abi.o
# RUN: llvm-ar crs %t/large-good.a %t/large-member.o
# RUN: llvm-objcopy --add-section=.llvm.lto=%t/thin.bc --set-section-flags=.llvm.lto=exclude --set-section-type=.llvm.lto=0x6fff4c0c %t/large.o %t/large-fat.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large.o -o %t/large-partial.o
# RUN: ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-partial.o -o %t/final
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large.o -u leaf %t/large-good.a -o %t/archive.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large.o %t/missing.a -o %t/unused.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large.o -u leaf %t/missing.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-no-mode.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-no-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-old-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-huge-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large.o %t/bitcode.a -o %t/unused-bitcode.o
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/input.bc -o %t/large-rejected 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not test -e %t/large-rejected
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large.o -u leaf %t/bitcode.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/thin.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-fat.o -o %t/native-fat.o
# RUN: not ld.lld -m elf_i386 --fat-lto-objects '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large' %t/large-fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge.s -o %t/huge.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-member.s -o %t/huge-member.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-real.s -o %t/huge-real.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-no-mode.s -o %t/huge-no-mode.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-no-abi.s -o %t/huge-no-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-old-abi.s -o %t/huge-old-abi.o
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-wrong-abi.s -o %t/huge-wrong-abi.o
# RUN: llvm-ar crs %t/huge-good.a %t/huge-member.o
# RUN: llvm-objcopy --add-section=.llvm.lto=%t/thin.bc --set-section-flags=.llvm.lto=exclude --set-section-type=.llvm.lto=0x6fff4c0c %t/huge.o %t/huge-fat.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge.o -o %t/huge-partial.o
# RUN: ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-partial.o -o %t/final
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge.o -u leaf %t/huge-good.a -o %t/archive.o
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge.o %t/missing.a -o %t/unused.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge.o -u leaf %t/missing.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-real.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-no-mode.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MODE
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-no-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI6
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-old-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI6
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-wrong-abi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=ABI6
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/no-runtime.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISSING
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/dos.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/dpmi.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=MISMATCH
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge.o %t/bitcode.a -o %t/unused-bitcode.o
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/input.bc -o %t/huge-rejected 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not test -e %t/huge-rejected
# RUN: not ld.lld -m elf_i386 '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge.o -u leaf %t/bitcode.a -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --plugin-opt=emit-llvm '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/input.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: not ld.lld -m elf_i386 --thinlto-index-only '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/thin.bc -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-fat.o -o %t/native-fat.o
# RUN: not ld.lld -m elf_i386 --fat-lto-objects '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-fat.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=BITCODE
# RUN: llvm-mc -triple=i386 -filetype=obj -I%t %t/huge-no-marker.s -o %t/huge-no-marker.o
# RUN: not ld.lld -m elf_i386 -r '--ia16-runtime=IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge' %t/huge-no-marker.o -o /dev/null 2>&1 | FileCheck %s --check-prefix=PHUGE
# MODE: IA-16 PMTEST runtime requires protected mode
# ABI: IA-16 PMTEST runtime requires compiler ABI 0.5
# ABI6: IA-16 PMTEST runtime requires compiler ABI 0.6
# PHUGE: missing retained protected huge feature relocation
# MISSING: missing IA-16 runtime identity
# EXPLICIT: IA-16 PMTEST runtime requires explicit matching --ia16-runtime
# UNKNOWN: unknown IA-16 runtime descriptor
# EXPECTED: invalid expected IA-16 runtime identity
# MISMATCH: is incompatible with expected
# BITCODE: missing validated original-module IA-16 PMTEST runtime identity

#--- common.inc
.code16
.text
.ifdef MEMBER
.globl leaf
leaf:
.else
.globl _start
_start:
.endif
retw
.ifndef NOABI
.section .note.ia16.abi,"",@note
.balign 4
.long 5,13,1
.asciz "IA16"
.balign 4
.ifdef OLDABI
.asciz "IA16-ABI:0.4"
.else
.ifdef FORCEABI5
.asciz "IA16-ABI:0.5"
.else
.ifdef HUGEABI
.asciz "IA16-ABI:0.6"
.else
.asciz "IA16-ABI:0.5"
.endif
.endif
.endif
.balign 4
.endif
.ifndef NOMODE
.section .note.ia16.mode,"",@note
.balign 4
.long 5,2f-1f,2
.asciz "IA16"
.balign 4
1:
.ifdef REAL
.asciz "IA16-MODE:real"
.else
.asciz "IA16-MODE:protected"
.endif
2:
.balign 4
.endif
.macro RT identity:vararg
.pushsection .note.ia16.runtime,"",@note
.balign 4
.long 5,2f-1f,3
.asciz "IA16"
.balign 4
1:
.asciz \identity
2:
.balign 4
.popsection
.endm
#--- valid.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=small"
#--- real.s
.set REAL,1
.include "valid.s"
#--- no-mode.s
.set NOMODE,1
.include "valid.s"
#--- no-abi.s
.set NOABI,1
.include "valid.s"
#--- old-abi.s
.set OLDABI,1
.include "valid.s"
#--- huge-abi.s
.set HUGEABI,1
.include "valid.s"
#--- no-runtime.s
.include "common.inc"
#--- medium.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=medium"
#--- hardware-fp.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=287;model=small"
#--- dos.s
.set REAL,1
.include "common.inc"
RT "IA16-RT:1;provider=dos33;machine=pc;fp=soft;model=small"
#--- dpmi.s
.include "common.inc"
RT "IA16-RT:PM1;provider=dpmi09;machine=pc386host;fp=soft;model=large"
#--- member.s
.set MEMBER,1
.include "valid.s"
#--- member-missing.s
.set MEMBER,1
.include "common.inc"
#--- input.ll
target triple = "i386-unknown-linux-gnu"
target datalayout = "e-m:e-p:32:32-i64:64-f80:32-n8:16:32-S128"
define void @leaf() { ret void }

#--- medium-member.s
.set MEMBER,1
.include "medium.s"

#--- medium-real.s
.set REAL,1
.include "medium.s"

#--- medium-no-mode.s
.set NOMODE,1
.include "medium.s"

#--- medium-no-abi.s
.set NOABI,1
.include "medium.s"

#--- medium-old-abi.s
.set OLDABI,1
.include "medium.s"

#--- medium-huge-abi.s
.set HUGEABI,1
.include "medium.s"

#--- compact.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=compact"

#--- compact-member.s
.set MEMBER,1
.include "compact.s"

#--- compact-real.s
.set REAL,1
.include "compact.s"

#--- compact-no-mode.s
.set NOMODE,1
.include "compact.s"

#--- compact-no-abi.s
.set NOABI,1
.include "compact.s"

#--- compact-old-abi.s
.set OLDABI,1
.include "compact.s"

#--- compact-huge-abi.s
.set HUGEABI,1
.include "compact.s"


#--- large.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=large"

#--- large-member.s
.set MEMBER,1
.include "large.s"

#--- large-real.s
.set REAL,1
.include "large.s"

#--- large-no-mode.s
.set NOMODE,1
.include "large.s"

#--- large-no-abi.s
.set NOABI,1
.include "large.s"

#--- large-old-abi.s
.set OLDABI,1
.include "large.s"

#--- large-huge-abi.s
.set HUGEABI,1
.include "large.s"


#--- huge.s
.set HUGEABI,1
.include "common.inc"
.ifndef NOMARKER
.ifndef FORCEABI5
.ifndef OLDABI
.ifndef NOABI
.pushsection .ia16.phuge,"aR",@progbits
.p2align 2
.long 0
.reloc .-4,R_386_PHUGE_ABI,0
.popsection
.endif
.endif
.endif
.endif
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=soft;model=huge"

#--- huge-member.s
.set MEMBER,1
.include "huge.s"

#--- huge-real.s
.set REAL,1
.include "huge.s"

#--- huge-no-mode.s
.set NOMODE,1
.include "huge.s"

#--- huge-no-abi.s
.set NOABI,1
.include "huge.s"

#--- huge-old-abi.s
.set OLDABI,1
.include "huge.s"

#--- huge-wrong-abi.s
.set FORCEABI5,1
.include "huge.s"


#--- huge-no-marker.s
.set NOMARKER,1
.include "huge.s"

#--- auto.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=small"

#--- required.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=required;model=small"

#--- auto-medium.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=auto;model=medium"

#--- required-large.s
.include "common.inc"
RT "IA16-RT:PMTEST1;provider=pmtest;machine=pcat286;fp=required;model=large"

#--- auto-real.s
.set REAL,1
.include "auto.s"

#--- auto-no-mode.s
.set NOMODE,1
.include "auto.s"

#--- auto-no-abi.s
.set NOABI,1
.include "auto.s"

#--- auto-huge-abi.s
.set HUGEABI,1
.include "auto.s"
