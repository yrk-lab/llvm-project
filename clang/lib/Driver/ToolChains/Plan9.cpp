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

void Plan9::AddClangSystemIncludeArgs(const ArgList &DriverArgs,
                                      ArgStringList &CC1Args) const {
  const Driver &D = getDriver();

  if (DriverArgs.hasArg(options::OPT_nostdinc))
    return;
  bool StdLib = !DriverArgs.hasArg(options::OPT_nostdlibinc);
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
  addSystemInclude(
      DriverArgs, CC1Args,
      sysrootPath(D, (Twine(getObjtype(getTriple())) + "/include/clang/c++/v1")
                         .str()));
  addSystemInclude(DriverArgs, CC1Args,
                   sysrootPath(D, "sys/include/clang/c++/v1"));
}

void Plan9::AddCXXStdlibLibArgs(const ArgList &Args,
                                ArgStringList &CmdArgs) const {
  CmdArgs.push_back("-lc++");
  CmdArgs.push_back("-lc++abi");
}

void tools::plan9::Linker::ConstructJob(Compilation &C, const JobAction &JA,
                                        const InputInfo &Output,
                                        const InputInfoList &Inputs,
                                        const ArgList &Args,
                                        const char *LinkingOutput) const {
  const auto &TC = static_cast<const toolchains::Plan9 &>(getToolChain());
  const Driver &D = TC.getDriver();
  ArgStringList CmdArgs;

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
