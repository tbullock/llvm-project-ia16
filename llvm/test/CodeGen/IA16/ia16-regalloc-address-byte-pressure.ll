; REQUIRES: ia16-registered-target
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i286 -code-model=large -O2 -verify-machineinstrs -filetype=obj %s -o %t.o
; RUN: llc -mtriple=ia16-pc-dos-elf -mcpu=i286 -code-model=large -O0 -verify-machineinstrs -filetype=obj %s -o %t.fast.o
; Byte-capable values and 8086 address bases must retain spillable classes.
source_filename = "far-pointer-pressure"
target datalayout = "e-m:e-P5-G1-p:16:16-p1:32:16:16:16-p2:32:16:16:32-p3:16:16-p4:16:16-p5:32:16:16:16-i32:16-i64:16-f32:16-f64:16-a:0:16-ni:2-n8:16-S16-A3"
target triple = "ia16-pc-dos-elf"

; Function Attrs: nofree norecurse nosync nounwind optsize memory(argmem: read)

; Function Attrs: mustprogress nocallback nofree nosync nounwind willreturn memory(argmem: readwrite)
declare void @llvm.lifetime.start.p3(ptr addrspace(3) captures(none)) #1

; Function Attrs: mustprogress nocallback nofree nosync nounwind willreturn memory(argmem: readwrite)
declare void @llvm.lifetime.end.p3(ptr addrspace(3) captures(none)) #1

; Function Attrs: nounwind optsize

; Function Attrs: optsize

; Function Attrs: nounwind optsize

; Function Attrs: optsize

; Function Attrs: noinline nounwind optsize
declare fastcc i16 @read_exact(i16 noundef %handle, ptr addrspace(1) noundef %buffer, i16 noundef range(i16 0, 4097) %bytes) unnamed_addr addrspace(5) #4

; Function Attrs: noinline nounwind optsize

; Function Attrs: nofree noinline norecurse nosync nounwind optsize memory(argmem: read)
declare fastcc ptr addrspace(1) @find(ptr addrspace(1) nofree noundef readonly captures(ret: address, provenance) %image, i16 noundef %token) unnamed_addr addrspace(5) #5

; Function Attrs: optsize

; Function Attrs: noinline nounwind optsize
define internal fastcc i16 @far_pointer_pressure(i16 noundef %handle, ptr addrspace(1) nofree noundef readonly captures(address) %image, i32 noundef range(i32 0, 65537) %fixups, i16 noundef range(i16 0, 2) %apply) unnamed_addr addrspace(5) #4 {
entry:
  %wire = alloca [6 x i8], align 1, addrspace(3)
  %wire.ascast = addrspacecast ptr addrspace(3) %wire to ptr addrspace(1)
  call void @llvm.lifetime.start.p3(ptr addrspace(3) nonnull %wire) #9
  %cmp91.not = icmp eq i32 %fixups, 0
  br i1 %cmp91.not, label %cleanup53, label %for.body.lr.ph

for.body.lr.ph:                                   ; preds = %entry
  %arrayidx1.i = getelementptr inbounds nuw i8, ptr addrspace(1) %wire.ascast, i16 1
  %add.ptr = getelementptr inbounds nuw i8, ptr addrspace(1) %wire.ascast, i16 2
  %arrayidx1.i78 = getelementptr inbounds nuw i8, ptr addrspace(1) %wire.ascast, i16 3
  %add.ptr6 = getelementptr inbounds nuw i8, ptr addrspace(1) %wire.ascast, i16 4
  %arrayidx1.i83 = getelementptr inbounds nuw i8, ptr addrspace(1) %wire.ascast, i16 5
  %tobool37.not = icmp eq i16 %apply, 0
  br label %for.body

for.body:                                         ; preds = %for.body.lr.ph, %for.inc
  %index.094 = phi i32 [ 0, %for.body.lr.ph ], [ %inc, %for.inc ]
  %previous_offset.093 = phi i16 [ 0, %for.body.lr.ph ], [ %or.i81, %for.inc ]
  %previous_token.092 = phi i16 [ 0, %for.body.lr.ph ], [ %or.i, %for.inc ]
  %call = call fastcc addrspace(5) i16 @read_exact(i16 noundef %handle, ptr addrspace(1) noundef %wire.ascast, i16 noundef 6) #10
  %tobool.not = icmp eq i16 %call, 0
  br i1 %tobool.not, label %if.end, label %cleanup53

if.end:                                           ; preds = %for.body
  %0 = load i8, ptr addrspace(1) %wire.ascast, align 1, !tbaa !24
  %conv.i = zext i8 %0 to i16
  %1 = load i8, ptr addrspace(1) %arrayidx1.i, align 1, !tbaa !24
  %conv2.i = zext i8 %1 to i16
  %shl.i = shl nuw i16 %conv2.i, 8
  %or.i = or disjoint i16 %shl.i, %conv.i
  %2 = load i8, ptr addrspace(1) %add.ptr, align 1, !tbaa !24
  %conv.i77 = zext i8 %2 to i16
  %3 = load i8, ptr addrspace(1) %arrayidx1.i78, align 1, !tbaa !24
  %conv2.i79 = zext i8 %3 to i16
  %shl.i80 = shl nuw i16 %conv2.i79, 8
  %or.i81 = or disjoint i16 %shl.i80, %conv.i77
  %4 = load i8, ptr addrspace(1) %add.ptr6, align 1, !tbaa !24
  %conv.i82 = zext i8 %4 to i16
  %5 = load i8, ptr addrspace(1) %arrayidx1.i83, align 1, !tbaa !24
  %conv2.i84 = zext i8 %5 to i16
  %shl.i85 = shl nuw i16 %conv2.i84, 8
  %or.i86 = or disjoint i16 %shl.i85, %conv.i82
  %call8 = call fastcc addrspace(5) ptr addrspace(1) @find(ptr addrspace(1) noundef %image, i16 noundef %or.i) #10
  %call9 = call fastcc addrspace(5) ptr addrspace(1) @find(ptr addrspace(1) noundef %image, i16 noundef %or.i86) #10
  %tobool10 = icmp ne ptr addrspace(1) %call8, null
  %tobool11 = icmp ne ptr addrspace(1) %call9, null
  %or.cond = select i1 %tobool10, i1 %tobool11, i1 false
  br i1 %or.cond, label %lor.lhs.false12, label %cleanup53

lor.lhs.false12:                                  ; preds = %if.end
  %conv = zext i16 %or.i81 to i32
  %add = add nuw nsw i32 %conv, 2
  %size = getelementptr inbounds nuw i8, ptr addrspace(1) %call8, i16 8
  %6 = load i32, ptr addrspace(1) %size, align 2, !tbaa !32
  %cmp14 = icmp ugt i32 %add, %6
  %cmp17 = icmp ult i16 %or.i, %previous_token.092
  %or.cond76 = or i1 %cmp17, %cmp14
  br i1 %or.cond76, label %cleanup53, label %lor.lhs.false19

lor.lhs.false19:                                  ; preds = %lor.lhs.false12
  %cmp20 = icmp eq i16 %or.i, %previous_token.092
  br i1 %cmp20, label %land.lhs.true, label %if.end28

land.lhs.true:                                    ; preds = %lor.lhs.false19
  %conv23 = zext i16 %previous_offset.093 to i32
  %add24 = add nuw nsw i32 %conv23, 2
  %cmp25 = icmp samesign ugt i32 %add24, %conv
  br i1 %cmp25, label %cleanup53, label %if.end28

if.end28:                                         ; preds = %land.lhs.true, %lor.lhs.false19
  %selector = getelementptr inbounds nuw i8, ptr addrspace(1) %call8, i16 12
  %7 = load i16, ptr addrspace(1) %selector, align 2, !tbaa !20
  %8 = zext i16 %7 to i32
  %9 = shl nuw i32 %8, 16
  %10 = or disjoint i32 %9, %conv
  %11 = inttoptr i32 %10 to ptr addrspace(1)
  %12 = load i8, ptr addrspace(1) %11, align 1, !tbaa !24
  %conv30 = zext i8 %12 to i16
  %arrayidx31 = getelementptr inbounds nuw i8, ptr addrspace(1) %11, i16 1
  %13 = load i8, ptr addrspace(1) %arrayidx31, align 1, !tbaa !24
  %conv32 = zext i8 %13 to i16
  %shl = shl nuw i16 %conv32, 8
  %or = or disjoint i16 %shl, %conv30
  %cmp33.not = icmp eq i16 %or, %or.i86
  br i1 %cmp33.not, label %if.end36, label %cleanup53

if.end36:                                         ; preds = %if.end28
  br i1 %tobool37.not, label %for.inc, label %if.then38

if.then38:                                        ; preds = %if.end36
  %selector40 = getelementptr inbounds nuw i8, ptr addrspace(1) %call9, i16 12
  %14 = load i16, ptr addrspace(1) %selector40, align 2, !tbaa !20
  %conv41 = trunc i16 %14 to i8
  store i8 %conv41, ptr addrspace(1) %11, align 1, !tbaa !24
  %15 = load i16, ptr addrspace(1) %selector40, align 2, !tbaa !20
  %shr = lshr i16 %15, 8
  %conv45 = trunc nuw i16 %shr to i8
  store i8 %conv45, ptr addrspace(1) %arrayidx31, align 1, !tbaa !24
  br label %for.inc

for.inc:                                          ; preds = %if.then38, %if.end36
  %inc = add nuw nsw i32 %index.094, 1
  %cmp = icmp samesign ult i32 %inc, %fixups
  br i1 %cmp, label %for.body, label %cleanup53, !llvm.loop !39

cleanup53:                                        ; preds = %for.inc, %if.end28, %for.body, %if.end, %land.lhs.true, %lor.lhs.false12, %entry
  %retval.2 = phi i16 [ 0, %entry ], [ 87, %if.end28 ], [ 87, %lor.lhs.false12 ], [ 87, %land.lhs.true ], [ 87, %if.end ], [ %call, %for.body ], [ 0, %for.inc ]
  call void @llvm.lifetime.end.p3(ptr addrspace(3) nonnull %wire) #9
  ret i16 %retval.2
}

; Function Attrs: optsize

; Function Attrs: optsize

; Function Attrs: optsize

; Function Attrs: optsize

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)

; Function Attrs: nocallback nofree nosync nounwind willreturn memory(argmem: write)

attributes #0 = { nofree norecurse nosync nounwind optsize memory(argmem: read) "frame-pointer"="all" "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="i286" "target-features"="+protected-mode" }
attributes #1 = { mustprogress nocallback nofree nosync nounwind willreturn memory(argmem: readwrite) }
attributes #2 = { nounwind optsize "frame-pointer"="all" "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="i286" "target-features"="+protected-mode" }
attributes #3 = { optsize "frame-pointer"="all" "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="i286" "target-features"="+protected-mode" }
attributes #4 = { noinline nounwind optsize "frame-pointer"="all" "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="i286" "target-features"="+protected-mode" }
attributes #5 = { nofree noinline norecurse nosync nounwind optsize memory(argmem: read) "frame-pointer"="all" "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="i286" "target-features"="+protected-mode" }
attributes #6 = { nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none) }
attributes #7 = { nocallback nofree nosync nounwind willreturn memory(argmem: write) }
attributes #8 = { nobuiltin nounwind optsize "no-builtins" }
attributes #9 = { nounwind }
attributes #10 = { nobuiltin optsize "no-builtins" }

!llvm.module.flags = !{!0, !1, !2, !3, !4, !5}
!llvm.errno.tbaa = !{!7}

!0 = !{i32 1, !"target-abi", !"large"}
!1 = !{i32 1, !"ia16-memory-model", !"large"}
!2 = !{i32 1, !"ia16-abi-version", i32 1280}
!3 = !{i32 1, !"ia16-protected-mode", i32 1}
!4 = !{i32 1, !"Code Model", i32 4}
!5 = !{i32 7, !"frame-pointer", i32 2}
!7 = !{!8, !9, i64 0}
!8 = !{!"__libc_errno", !9, i64 0}
!9 = !{!"int", !10, i64 0}
!10 = !{!"omnipotent char", !11, i64 0}
!11 = !{!"Simple C/C++ TBAA"}
!12 = !{!13, !9, i64 0}
!13 = !{!"pm_image", !9, i64 0, !9, i64 2, !9, i64 4, !9, i64 6, !9, i64 8, !9, i64 10, !10, i64 12}
!14 = distinct !{!14, !15}
!15 = !{!"llvm.loop.mustprogress"}
!16 = !{!17, !9, i64 16}
!17 = !{!"pm_bank", !18, i64 0, !9, i64 16, !9, i64 18}
!18 = !{!"pm_block", !19, i64 0, !19, i64 4, !19, i64 8, !9, i64 12, !9, i64 14}
!19 = !{!"long", !10, i64 0}
!20 = !{!17, !9, i64 12}
!21 = distinct !{!21, !15}
!22 = !{!19, !19, i64 0}
!23 = !{!9, !9, i64 0}
!24 = !{!10, !10, i64 0}
!25 = !{!13, !9, i64 2}
!26 = !{!13, !9, i64 4}
!27 = !{!13, !9, i64 6}
!28 = !{!13, !9, i64 8}
!29 = !{!13, !9, i64 10}
!30 = distinct !{!30, !15}
!31 = !{!17, !9, i64 18}
!32 = !{!17, !19, i64 8}
!33 = distinct !{!33, !15}
!34 = distinct !{!34, !15}
!35 = distinct !{!35, !15}
!36 = distinct !{!36, !15}
!37 = distinct !{!37, !15}
!38 = distinct !{!38, !15}
!39 = distinct !{!39, !15}
