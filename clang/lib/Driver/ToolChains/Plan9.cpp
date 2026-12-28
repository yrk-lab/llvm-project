//===--- Plan9.cpp - Plan 9 ToolChain Implementation ------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "Plan9.h"
#include "clang/Driver/CommonArgs.h"
#include "clang/Driver/Compilation.h"
#include "clang/Driver/Driver.h"
#include "clang/Options/Options.h"
#include "llvm/Option/ArgList.h"
#include "llvm/Support/Path.h"
#include "llvm/Support/VirtualFileSystem.h"

using namespace clang::driver;
using namespace clang::driver::toolchains;
using namespace clang;
using namespace llvm::opt;

// Files the toolchain uses, below the sysroot ("/" on Plan 9 itself):
//
//   sys/include/clang/ape            APE's headers, adjusted for clang
//   <objtype>/include/clang/ape      the machine-dependent ones
//   sys/include/clang/c++/v1         libc++'s headers
//   <objtype>/include/clang/c++/v1   libc++'s __config_site
//   <objtype>/lib/clang              plan9.ld, libap.a, libc++.a, ...
//
// The kencc environment is for mixing with the system's own compilers: C
// in Plan 9's dialect, with the system's headers and libraries.
//
//   sys/include/clang/kencc          headers clang needs changed
//   <objtype>/include, sys/include   the system's
//   <objtype>/bin/6l, 7l             the linker

StringRef Plan9::getObjtype(const llvm::Triple &T) {
  switch (T.getArch()) {
  case llvm::Triple::x86_64:
    return "amd64";
  case llvm::Triple::aarch64:
    return "arm64";
  case llvm::Triple::x86:
    return "386";
  case llvm::Triple::arm:
    return "arm";
  default:
    return T.getArchName();
  }
}

static std::string sysrootPath(const Driver &D, StringRef Rest) {
  SmallString<128> P(D.SysRoot.empty() ? "/" : D.SysRoot);
  llvm::sys::path::append(P, Rest);
  return std::string(P);
}

std::string Plan9::getLibDir() const {
  return sysrootPath(getDriver(),
                     (Twine(getObjtype(getTriple())) + "/lib/clang").str());
}

Plan9::Plan9(const Driver &D, const llvm::Triple &Triple, const ArgList &Args)
    : Generic_ELF(D, Triple, Args) {
  getFilePaths().push_back(getLibDir());
  // elf2aout and ld.lld sit next to clang.
  getProgramPaths().push_back(std::string(D.Dir));
}

Tool *Plan9::buildLinker() const { return new tools::plan9::Linker(*this); }

Tool *Plan9::SelectTool(const JobAction &JA) const {
  if (!getTriple().isPlan9KenCC() || !getDriver().ShouldUseClangCompiler(JA))
    return Generic_ELF::SelectTool(JA);
  if (!KenCC)
    KenCC.reset(new tools::plan9::KenCC(*this));
  return KenCC.get();
}

llvm::ExceptionHandling Plan9::GetExceptionModel(const ArgList &Args) const {
  // A .6 has no place for unwind tables, and 6c's functions have none.
  if (getTriple().isPlan9KenCC())
    return llvm::ExceptionHandling::SjLj;
  return Generic_ELF::GetExceptionModel(Args);
}

ToolChain::UnwindTableLevel
Plan9::getDefaultUnwindTableLevel(const ArgList &Args) const {
  // Nothing on Plan 9 reads them, and 6l has no place for them.
  if (getTriple().isPlan9KenCC())
    return UnwindTableLevel::None;
  return Generic_ELF::getDefaultUnwindTableLevel(Args);
}

void Plan9::addClangTargetOptions(const ArgList &DriverArgs,
                                  ArgStringList &CC1Args, BoundArch BA,
                                  Action::OffloadKind Kind) const {
  if (!getTriple().isPlan9KenCC()) {
    Generic_ELF::addClangTargetOptions(DriverArgs, CC1Args, BA, Kind);
    return;
  }

  // The language as 6c has it: unnamed structure members, tentative
  // definitions shared between files, wrapping integers, any pointer to
  // any object, bit-fields in units of an int, and library functions that
  // differ from ISO C's.
  for (const char *A :
       {"-fplan9-extensions", "-fcommon", "-fwrapv",
        "-fms-layout-compatibility=microsoft", "-relaxed-aliasing",
        "-fno-builtin", "-fno-delete-null-pointer-checks",
        "-Wno-unknown-pragmas", "-Wno-microsoft-anon-tag",
        "-Wno-incompatible-library-redeclaration", "-Wno-main-return-type",
        "-Wno-error=implicit-int", "-Wno-error=implicit-function-declaration",
        "-Wno-error=incompatible-pointer-types",
        "-Wno-error=incompatible-function-pointer-types"})
    CC1Args.push_back(A);
  // Records that keep 6c's layout only in these directories' files.
  for (const Arg *A : DriverArgs.filtered(options::OPT_fkencc_layout_dir_EQ)) {
    A->claim();
    CC1Args.push_back(DriverArgs.MakeArgString(
        Twine("-fkencc-layout-dir=") + A->getValue()));
  }
  // Line numbers always, as 6c, in the version of DWARF elf2obj reads.
  CC1Args.push_back("-debug-info-kind=line-tables-only");
  CC1Args.push_back("-dwarf-version=4");
  // elf2obj makes a TEXT or GLOBL of each section.
  CC1Args.push_back("-ffunction-sections");
  CC1Args.push_back("-fdata-sections");
  // Addresses that are right for programs and for the kernel.  On arm64 they
  // are 7l's to make, and the backend's default suits it.
  if (getTriple().isX86_64() && !DriverArgs.hasArg(options::OPT_mcmodel_EQ))
    CC1Args.push_back("-mcmodel=kernel");
  if (!DriverArgs.hasArg(options::OPT_fno_omit_frame_pointer))
    CC1Args.push_back("-mframe-pointer=none");
}

void Plan9::AddClangSystemIncludeArgs(const ArgList &DriverArgs,
                                      ArgStringList &CC1Args) const {
  const Driver &D = getDriver();

  if (DriverArgs.hasArg(options::OPT_nostdinc))
    return;
  bool StdLib = !DriverArgs.hasArg(options::OPT_nostdlibinc);
  if (getTriple().isPlan9KenCC()) {
    if (StdLib) {
      // The system's headers declare C functions, and don't say so to C++.
      addExternCSystemInclude(DriverArgs, CC1Args,
                              sysrootPath(D, "sys/include/clang/kencc"));
      addExternCSystemInclude(
          DriverArgs, CC1Args,
          sysrootPath(D, (Twine(getObjtype(getTriple())) + "/include").str()));
      addExternCSystemInclude(DriverArgs, CC1Args,
                              sysrootPath(D, "sys/include"));
    }
    if (!DriverArgs.hasArg(options::OPT_nobuiltininc))
      addSystemInclude(DriverArgs, CC1Args, concat(D.ResourceDir, "/include"));
    return;
  }
  // The machine's APE headers come first: its float.h adds to the
  // compiler's with #include_next.
  if (StdLib)
    addSystemInclude(
        DriverArgs, CC1Args,
        sysrootPath(D, (Twine(getObjtype(getTriple())) + "/include/clang/ape")
                           .str()));
  if (!DriverArgs.hasArg(options::OPT_nobuiltininc))
    addSystemInclude(DriverArgs, CC1Args, concat(D.ResourceDir, "/include"));
  if (StdLib)
    addSystemInclude(DriverArgs, CC1Args,
                     sysrootPath(D, "sys/include/clang/ape"));
}

void Plan9::AddClangCXXStdlibIncludeArgs(const ArgList &DriverArgs,
                                         ArgStringList &CC1Args) const {
  const Driver &D = getDriver();

  if (DriverArgs.hasArg(options::OPT_nostdinc, options::OPT_nostdincxx,
                        options::OPT_nostdlibinc))
    return;
  // In the kencc environment libc++ is on ISO C headers of its own, over the
  // system's libc.
  bool KenCC = getTriple().isPlan9KenCC();
  StringRef Dir =
      KenCC ? "/include/clang/kencc-c++/v1" : "/include/clang/c++/v1";
  addSystemInclude(
      DriverArgs, CC1Args,
      sysrootPath(D, (Twine(getObjtype(getTriple())) + Dir).str()));
  addSystemInclude(DriverArgs, CC1Args,
                   sysrootPath(D, (Twine("sys") + Dir).str()));
  if (KenCC)
    addSystemInclude(DriverArgs, CC1Args,
                     sysrootPath(D, "sys/include/clang/kencc-c++/c"));
}

void Plan9::AddCXXStdlibLibArgs(const ArgList &Args,
                                ArgStringList &CmdArgs) const {
  CmdArgs.push_back("-lc++");
  CmdArgs.push_back("-lc++abi");
}

void tools::plan9::KenCC::ConstructJob(Compilation &C, const JobAction &JA,
                                       const InputInfo &Output,
                                       const InputInfoList &Inputs,
                                       const ArgList &Args,
                                       const char *LinkingOutput) const {
  if (Output.getType() != types::TY_Object || !Output.isFilename()) {
    Clang::ConstructJob(C, JA, Output, Inputs, Args, LinkingOutput);
    return;
  }

  const char *Elf =
      C.addTempFile(Args.MakeArgString(Twine(Output.getFilename()) + ".elf"));
  InputInfo ElfOutput(types::TY_Object, Elf, Output.getBaseInput());
  Clang::ConstructJob(C, JA, ElfOutput, Inputs, Args, LinkingOutput);

  ArgStringList CmdArgs;
  if (!Inputs.empty() && Inputs[0].isFilename()) {
    CmdArgs.push_back("-n");
    CmdArgs.push_back(Inputs[0].getBaseInput());
  }
  CmdArgs.push_back(Elf);
  CmdArgs.push_back(Output.getFilename());
  C.addCommand(std::make_unique<Command>(
      JA, *this, ResponseFileSupport::None(),
      Args.MakeArgString(getToolChain().GetProgramPath("elf2obj")), CmdArgs,
      ElfOutput, Output));
}

// 6l or 7l: the objects name the libraries they want (#pragma lib).
static void constructKenCCLink(Compilation &C, const JobAction &JA,
                               const Tool &T, const toolchains::Plan9 &TC,
                               const InputInfo &Output,
                               const InputInfoList &Inputs,
                               const ArgList &Args) {
  ArgStringList CmdArgs;
  if (Args.hasArg(options::OPT_s))
    CmdArgs.push_back("-s");
  if (Output.isFilename()) {
    CmdArgs.push_back("-o");
    CmdArgs.push_back(Output.getFilename());
  }
  Args.AddAllArgValues(CmdArgs, options::OPT_Wl_COMMA, options::OPT_Xlinker);
  for (const InputInfo &II : Inputs)
    if (II.isFilename())
      CmdArgs.push_back(II.getFilename());

  // c++l (plan9/cxx) runs the linker, with the constructors and libc++.
  bool CXX = TC.getDriver().CCCIsCXX() &&
             !Args.hasArg(options::OPT_nostdlib, options::OPT_nostdlibxx);
  StringRef Ld = TC.getTriple().isAArch64() ? "7l" : "6l";
  std::string Path = sysrootPath(
      TC.getDriver(), CXX ? "rc/bin/c++l" : (Twine("bin/") + Ld).str());
  if (!TC.getVFS().exists(Path))
    Path = TC.GetProgramPath(CXX ? "c++l" : Ld.data());
  C.addCommand(std::make_unique<Command>(JA, T, ResponseFileSupport::None(),
                                         Args.MakeArgString(Path), CmdArgs,
                                         Inputs, Output));
}

void tools::plan9::Linker::ConstructJob(Compilation &C, const JobAction &JA,
                                        const InputInfo &Output,
                                        const InputInfoList &Inputs,
                                        const ArgList &Args,
                                        const char *LinkingOutput) const {
  const auto &TC = static_cast<const toolchains::Plan9 &>(getToolChain());
  const Driver &D = TC.getDriver();
  ArgStringList CmdArgs;

  if (TC.getTriple().isPlan9KenCC()) {
    constructKenCCLink(C, JA, *this, TC, Output, Inputs, Args);
    return;
  }

  // ld.lld writes an ELF next to the output; elf2aout turns it into the
  // a.out. With -r there is no a.out: ld.lld writes the output itself.
  bool Relocatable = Args.hasArg(options::OPT_r);
  const char *ElfOut = nullptr;
  if (Output.isFilename()) {
    if (Relocatable)
      ElfOut = Output.getFilename();
    else
      ElfOut = C.addTempFile(
          Args.MakeArgString(Twine(Output.getFilename()) + ".elf"));
    CmdArgs.push_back("-o");
    CmdArgs.push_back(ElfOut);
  }

  bool NoStdLib = Args.hasArg(options::OPT_nostdlib, options::OPT_r);
  bool NoDefaultLibs = NoStdLib || Args.hasArg(options::OPT_nodefaultlibs);
  bool NoLibC = NoDefaultLibs || Args.hasArg(options::OPT_nolibc);

  if (!Relocatable) {
    CmdArgs.push_back("-static");
    CmdArgs.push_back("--no-dynamic-linker");
    if (!Args.hasArg(options::OPT_T))
      CmdArgs.push_back(
          Args.MakeArgString("-T" + TC.getLibDir() + "/plan9.ld"));
    if (!Args.hasArg(options::OPT_nostartfiles) && !NoStdLib) {
      // _main (the process entry) is in libap.a.
      CmdArgs.push_back("-u");
      CmdArgs.push_back("_main");
    }
  }

  Args.addAllArgs(CmdArgs, {options::OPT_L, options::OPT_u});
  TC.AddFilePathLibArgs(Args, CmdArgs);
  Args.addAllArgs(CmdArgs, {options::OPT_s, options::OPT_t, options::OPT_r});
  AddLinkerInputs(TC, Inputs, Args, CmdArgs, JA);

  if (!NoDefaultLibs) {
    CmdArgs.push_back("--start-group");
    if (D.CCCIsCXX() && !Args.hasArg(options::OPT_nostdlibxx))
      TC.AddCXXStdlibLibArgs(Args, CmdArgs);
    if (!NoLibC)
      CmdArgs.push_back("-lap");
    std::string Builtins = TC.getLibDir() + "/libclang_rt.builtins.a";
    if (TC.getVFS().exists(Builtins))
      CmdArgs.push_back(Args.MakeArgString(Builtins));
    CmdArgs.push_back("--end-group");
  }
  Args.ClaimAllArgs(options::OPT_stdlib_EQ);

  C.addCommand(std::make_unique<Command>(
      JA, *this, ResponseFileSupport::AtFileCurCP(),
      Args.MakeArgString(TC.GetLinkerPath()), CmdArgs, Inputs, Output));

  if (Relocatable || !Output.isFilename())
    return;

  ArgStringList ConvArgs;
  if (Args.hasArg(options::OPT_s))
    ConvArgs.push_back("-s");
  ConvArgs.push_back(ElfOut);
  ConvArgs.push_back(Output.getFilename());
  C.addCommand(std::make_unique<Command>(
      JA, *this, ResponseFileSupport::None(),
      Args.MakeArgString(TC.GetProgramPath("elf2aout")), ConvArgs, Inputs,
      Output));
}
