//===--- IA16.cpp - IA-16 DOS toolchain ---------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "IA16.h"
#include "clang/Driver/CommonArgs.h"
#include "clang/Driver/Compilation.h"
#include "clang/Driver/Driver.h"
#include "clang/Driver/InputInfo.h"
#include "clang/Driver/Job.h"
#include "clang/Driver/MultilibBuilder.h"
#include "clang/Options/Options.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/VirtualFileSystem.h"

using namespace clang;
using namespace clang::driver;
using namespace clang::driver::tools;
using namespace llvm::opt;

// -B is an explicit tool override. Otherwise use the companion tools, never
// a host or foreign linker found on PATH when an installed tool is absent.
static std::string findIA16Program(const Driver &D, StringRef Name) {
  for (const auto &Prefix : D.PrefixDirs) {
    llvm::SmallString<128> Path(Prefix);
    llvm::sys::path::append(Path, Name);
    if (D.getVFS().exists(Path))
      return std::string(Path);
  }
  llvm::SmallString<128> Path(D.Dir);
  llvm::sys::path::append(Path, Name);
  if (D.getVFS().exists(Path))
    return std::string(Path);
  D.Diag(diag::err_drv_no_such_file) << Path;
  return {};
}

// The DOS runtime currently provides explicit counter collection only. Do not
// accept a request whose update or export semantics the runtime cannot honor.
static bool hasIA16ProfileCounters(const ArgList &Args) {
  const Arg *A = Args.getLastArg(options::OPT_fprofile_instr_generate,
                                 options::OPT_fprofile_instr_generate_EQ,
                                 options::OPT_fno_profile_instr_generate);
  return A && !A->getOption().matches(options::OPT_fno_profile_instr_generate);
}

static bool validateIA16Profiling(const Driver &D, const ArgList &Args) {
  auto Reject = [&](StringRef Reason) {
    D.Diag(diag::err_drv_unsupported_opt_for_target) << Reason << "ia16";
    return false;
  };
  const Arg *IR = Args.getLastArg(options::OPT_fprofile_generate,
                                  options::OPT_fprofile_generate_EQ,
                                  options::OPT_fno_profile_generate);
  if ((IR && !IR->getOption().matches(options::OPT_fno_profile_generate)) ||
      getLastCSProfileGenerateArg(Args) ||
      Args.hasArg(options::OPT_fprofile_generate_cold_function_coverage,
                  options::OPT_fprofile_generate_cold_function_coverage_EQ))
    return Reject("IA-16 profiling requires -fprofile-instr-generate");
  if (!hasIA16ProfileCounters(Args))
    return true;
  StringRef Model = Args.getLastArgValue(options::OPT_mcmodel_EQ, "small");
  const Arg *Mode =
      Args.getLastArg(options::OPT_mreal_mode, options::OPT_mprotected_mode);
  if ((Model != "small" && Model != "medium") ||
      (Mode && Mode->getOption().matches(options::OPT_mprotected_mode)) ||
      Args.getLastArgValue(options::OPT_mia16_fp_EQ, "soft") != "soft")
    return Reject(
        "IA-16 profiling requires real-mode small/medium and software FP");
  if (Args.hasArg(options::OPT_pthread))
    return Reject("IA-16 profile counters do not support threaded updates");
  if (Args.getLastArgValue(options::OPT_fprofile_update_EQ, "single") !=
      "single")
    return Reject("IA-16 profiling requires -fprofile-update=single");
  const Arg *FE = Args.getLastArg(options::OPT_fprofile_instr_generate,
                                  options::OPT_fprofile_instr_generate_EQ,
                                  options::OPT_fno_profile_instr_generate);
  if ((FE &&
       FE->getOption().matches(options::OPT_fprofile_instr_generate_EQ)) ||
      Args.hasArg(options::OPT_fprofile_continuous,
                  options::OPT_ftemporal_profile) ||
      Args.hasFlag(options::OPT_fcoverage_mapping,
                   options::OPT_fno_coverage_mapping, false) ||
      Args.hasFlag(options::OPT_fmcdc_coverage, options::OPT_fno_mcdc_coverage,
                   false))
    return Reject("IA-16 profiling supports explicit counters only; use "
                  "runtime buffer/file calls; automatic export and coverage "
                  "modes are unavailable");
  return true;
}

toolchains::IA16ToolChain::IA16ToolChain(const Driver &D,
                                         const llvm::Triple &Triple,
                                         const ArgList &Args)
    : Generic_ELF(D, Triple, Args),
      ExplicitSysRoot(Args.hasArg(options::OPT__sysroot_EQ)) {
  llvm::SmallString<128> Root(D.SysRoot);
  if (Root.empty() && !ExplicitSysRoot && Triple.isOSDOS()) {
    Root = D.Dir;
    llvm::sys::path::append(
        Root, "..", "sysroots", "ia16-pc-dos-elf",
        "dos33-pc-rt1-" +
            Args.getLastArgValue(options::OPT_mia16_fp_EQ, "soft"));
    if (!D.getVFS().exists(Root))
      Root.clear();
  }
  if (!Root.empty()) {
    if (!llvm::sys::path::is_absolute(Root)) {
      if (auto CWD = D.getVFS().getCurrentWorkingDirectory()) {
        llvm::SmallString<128> Absolute(*CWD);
        llvm::sys::path::append(Absolute, Root);
        Root = Absolute;
      }
    }
    llvm::sys::path::remove_dots(Root, true);
  }
  SysRoot = std::string(Root);
  // The same six ABI variants serve every compatible real-mode CPU. Keep
  // inspection and file lookup on Clang's ordinary multilib interface.
  StringRef Model = Args.getLastArgValue(options::OPT_mcmodel_EQ, "small");
  for (StringRef Variant :
       {"tiny", "small", "medium", "compact", "large", "huge"}) {
    Multilib M = MultilibBuilder(("/" + Variant).str(), "", "")
                     .flag(("-mcmodel=" + Variant).str())
                     .makeMultilib();
    Multilibs.push_back(M);
  }
  Multilibs.select(D, {("-mcmodel=" + Model).str()}, SelectedMultilibs);
  if (!SysRoot.empty() && !SelectedMultilibs.empty()) {
    llvm::SmallString<128> LibraryPath(SysRoot);
    llvm::sys::path::append(LibraryPath, "lib", Model);
    getFilePaths().push_back(std::string(LibraryPath));
  }
}

void ia16::Linker::ConstructJob(Compilation &C, const JobAction &JA,
                                const InputInfo &Output,
                                const InputInfoList &Inputs,
                                const ArgList &Args,
                                const char *LinkingOutput) const {
  const Driver &D = getToolChain().getDriver();
  if (!validateIA16Profiling(D, Args))
    return;
  std::string SysRoot = getToolChain().computeSysRoot();
  StringRef Model = Args.getLastArgValue(options::OPT_mcmodel_EQ, "small");
  bool IsCOM = Model == "tiny";
  bool CustomScript = Args.hasArg(options::OPT_T);
  for (const Arg *A :
       Args.filtered(options::OPT_Wl_COMMA, options::OPT_Xlinker))
    for (StringRef Value : A->getValues()) {
      // Section-address options are not script-file selections.
      if (Value == "-Ttext" || Value == "-Tdata" || Value == "-Tbss" ||
          Value == "-Ttext-segment" || Value.starts_with("-Ttext=") ||
          Value.starts_with("-Tdata=") || Value.starts_with("-Tbss=") ||
          Value.starts_with("-Ttext-segment="))
        continue;
      CustomScript |= Value == "-T" || Value == "--script" ||
                      Value.starts_with("--script=") ||
                      (Value.starts_with("-T") && Value.size() > 2);
    }
  StringRef ScriptName = "ia16-small.ld";
  if (IsCOM)
    ScriptName = "ia16-tiny.ld";
  else if (Model == "medium")
    ScriptName = "ia16-medium.ld";
  else if (Model == "compact")
    ScriptName = "ia16-compact.ld";
  else if (Model == "large")
    ScriptName = "ia16-large.ld";
  else if (Model == "huge")
    ScriptName = "ia16-huge.ld";
  std::string Script(ScriptName);
  if (!SysRoot.empty()) {
    llvm::SmallString<128> ModelScript(SysRoot);
    llvm::sys::path::append(ModelScript, "lib", Model, ScriptName);
    if (D.getVFS().exists(ModelScript))
      Script = std::string(ModelScript);
    else {
      // Explicitly shared scripts may live within this same root.
      llvm::SmallString<128> CommonScript(SysRoot);
      llvm::sys::path::append(CommonScript, "lib", "ldscripts", ScriptName);
      if (D.getVFS().exists(CommonScript))
        Script = std::string(CommonScript);
    }
  } else {
    Script = getToolChain().GetFilePath(ScriptName.data());
  }
  if (Script == ScriptName && SysRoot.empty()) {
    llvm::SmallString<128> InstalledScript(D.Dir);
    llvm::sys::path::append(InstalledScript, "..", "lib", "ldscripts",
                            ScriptName);
    if (D.getVFS().exists(InstalledScript))
      Script = std::string(InstalledScript);
  }
  if (Script == ScriptName && !CustomScript) {
    llvm::SmallString<128> MissingScript(SysRoot);
    if (!SysRoot.empty())
      llvm::sys::path::append(MissingScript, "lib", Model, ScriptName);
    else
      MissingScript = ScriptName;
    D.Diag(diag::err_drv_no_such_file) << MissingScript;
    return;
  }

  std::string LinkedPath;
  if (D.isSaveTempsEnabled()) {
    LinkedPath = llvm::sys::path::stem(Output.getFilename()).str();
    LinkedPath += ".ia16.elf";
  } else {
    LinkedPath = D.GetTemporaryPath("ia16-link", "elf");
  }
  const char *LinkedELF = Args.MakeArgString(LinkedPath);
  if (!D.isSaveTempsEnabled())
    C.addTempFile(LinkedELF);

  ArgStringList LinkArgs;
  LinkArgs.push_back("-m");
  LinkArgs.push_back("elf_i386");
  LinkArgs.push_back("--image-base=0");
  LinkArgs.push_back("--emit-relocs");
  LinkArgs.push_back("--gc-sections");
  LinkArgs.push_back("-N");
  if (!CustomScript) {
    LinkArgs.push_back("-T");
    LinkArgs.push_back(Args.MakeArgString(Script));
  }
  Args.addAllArgs(LinkArgs, {options::OPT_T});
  LinkArgs.push_back("-o");
  LinkArgs.push_back(LinkedELF);

  if (!SysRoot.empty())
    LinkArgs.push_back(Args.MakeArgString("--sysroot=" + SysRoot));
  if (getToolChain().getTriple().isOSDOS() &&
      !Args.hasArg(options::OPT_nostdlib))
    LinkArgs.push_back(Args.MakeArgString(
        "--ia16-runtime=IA16-RT:1;provider=dos33;machine=pc;fp=" +
        Args.getLastArgValue(options::OPT_mia16_fp_EQ, "soft") +
        ";model=" + Model));

  Args.addAllArgs(LinkArgs, {options::OPT_L});
  getToolChain().AddFilePathLibArgs(Args, LinkArgs);

  bool NeedStartFiles =
      !Args.hasArg(options::OPT_nostdlib, options::OPT_nostartfiles);
  if (NeedStartFiles) {
    std::string Start = "crt0.o";
    if (!SysRoot.empty()) {
      llvm::SmallString<128> SysrootStart(SysRoot);
      llvm::sys::path::append(SysrootStart, "lib", Model, "crt0.o");
      if (D.getVFS().exists(SysrootStart))
        Start = std::string(SysrootStart);
    } else
      Start = getToolChain().GetFilePath("crt0.o");
    if (Start == "crt0.o") {
      llvm::SmallString<128> MissingStart(SysRoot);
      if (!SysRoot.empty())
        llvm::sys::path::append(MissingStart, "lib", Model, "crt0.o");
      else
        MissingStart = "crt0.o";
      D.Diag(diag::err_drv_no_such_file) << MissingStart;
      return;
    }
    LinkArgs.push_back(Args.MakeArgString(Start));
  }

  AddLinkerInputs(getToolChain(), Inputs, Args, LinkArgs, JA);

  if (!Args.hasArg(options::OPT_nostdlib, options::OPT_nodefaultlibs)) {
    if (!SysRoot.empty()) {
      for (StringRef Library : {"libc.a", "libclang_rt.builtins-ia16.a"}) {
        llvm::SmallString<128> Path(SysRoot);
        llvm::sys::path::append(Path, "lib", Model, Library);
        if (!D.getVFS().exists(Path)) {
          D.Diag(diag::err_drv_no_such_file) << Path;
          return;
        }
      }
    }
    if (hasIA16ProfileCounters(Args)) {
      LinkArgs.push_back("-u__llvm_profile_runtime");
      LinkArgs.push_back("-lclang_rt.profile-ia16");
    }
    LinkArgs.push_back("-lc");
    LinkArgs.push_back("-lclang_rt.builtins-ia16");
  }

  for (const Arg *A :
       Args.filtered(options::OPT_Wl_COMMA, options::OPT_Xlinker)) {
    A->claim();
    for (StringRef Value : A->getValues())
      LinkArgs.push_back(Args.MakeArgString(Value));
  }

  std::string LinkerPath = findIA16Program(D, "ld.lld");
  std::string PackerPath = findIA16Program(D, "llvm-ia16-mz");
  if (LinkerPath.empty() || PackerPath.empty())
    return;
  const char *Linker = Args.MakeArgString(LinkerPath);
  InputInfo LinkedOutput(&JA, LinkedELF, LinkedELF);
  C.addCommand(
      std::make_unique<Command>(JA, *this, ResponseFileSupport::AtFileCurCP(),
                                Linker, LinkArgs, Inputs, LinkedOutput));

  ArgStringList PackArgs;
  PackArgs.push_back(IsCOM ? "--format=com" : "--format=mz");
  PackArgs.push_back("-o");
  PackArgs.push_back(Output.getFilename());
  PackArgs.push_back(LinkedELF);
  const char *Packer = Args.MakeArgString(PackerPath);
  InputInfoList PackInputs{LinkedOutput};
  C.addCommand(std::make_unique<Command>(JA, *this, ResponseFileSupport::None(),
                                         Packer, PackArgs, PackInputs, Output));
}

Tool *toolchains::IA16ToolChain::buildLinker() const {
  return new tools::ia16::Linker(*this);
}

void toolchains::IA16ToolChain::addClangTargetOptions(
    const ArgList &DriverArgs, ArgStringList &CC1Args, BoundArch BA,
    Action::OffloadKind DeviceOffloadKind) const {
  if (!validateIA16Profiling(getDriver(), DriverArgs))
    return;
  Generic_ELF::addClangTargetOptions(DriverArgs, CC1Args, BA,
                                     DeviceOffloadKind);
  if (!DriverArgs.hasArg(options::OPT_funwind_tables,
                         options::OPT_fasynchronous_unwind_tables))
    CC1Args.push_back("-funwind-tables=0");
  if (!SysRoot.empty() && getDriver().SysRoot.empty() &&
      !DriverArgs.hasArg(options::OPT_isysroot)) {
    CC1Args.push_back("-isysroot");
    CC1Args.push_back(DriverArgs.MakeArgString(SysRoot));
  }
  if (getTriple().isOSDOS() &&
      !DriverArgs.hasFlag(options::OPT_ffreestanding, options::OPT_fhosted,
                          false)) {
    if (SysRoot.empty()) {
      getDriver().Diag(diag::err_drv_ia16_missing_runtime_root);
      return;
    }
    llvm::SmallString<128> Identity(SysRoot);
    llvm::sys::path::append(Identity, "include", "ia16", "identity.h");
    if (!getDriver().getVFS().exists(Identity)) {
      getDriver().Diag(diag::err_drv_no_such_file) << Identity;
      return;
    }
  }
}

void toolchains::IA16ToolChain::addRuntimeIdentity(
    const ArgList &DriverArgs, ArgStringList &CC1Args) const {
  if (getTriple().isOSDOS() && !SysRoot.empty() &&
      !DriverArgs.hasFlag(options::OPT_ffreestanding, options::OPT_fhosted,
                          false)) {
    llvm::SmallString<128> Identity(SysRoot);
    llvm::sys::path::append(Identity, "include", "ia16", "identity.h");
    CC1Args.push_back("-include");
    CC1Args.push_back(DriverArgs.MakeArgString(Identity));
  }
}

void toolchains::IA16ToolChain::AddClangSystemIncludeArgs(
    const ArgList &DriverArgs, ArgStringList &CC1Args) const {
  if (DriverArgs.hasArg(options::OPT_nostdinc, options::OPT_nostdlibinc))
    return;
  if (!SysRoot.empty())
    addSystemInclude(DriverArgs, CC1Args, SysRoot + "/include");
}

void toolchains::IA16ToolChain::AddClangCXXStdlibIncludeArgs(
    const ArgList &, ArgStringList &) const {
  // C++ ABI support is intentionally deferred for the first IA-16 release.
}
