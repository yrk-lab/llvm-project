//===--- Plan9.h - Plan 9 ToolChain Implementation --------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Plan 9 (9front): objects are ELF with the processor's usual calling
// convention; ld.lld links them statically with a linker script that puts
// text and data where the Plan 9 kernel loads them, and elf2aout writes the
// a.out(6). The C library is APE, built by this compiler; see plan9/README.md
// at the top of the source tree.
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_CLANG_LIB_DRIVER_TOOLCHAINS_PLAN9_H
#define LLVM_CLANG_LIB_DRIVER_TOOLCHAINS_PLAN9_H

#include "Clang.h"
#include "Gnu.h"
#include "clang/Driver/Tool.h"
#include "clang/Driver/ToolChain.h"

namespace clang {
namespace driver {
namespace tools {
namespace plan9 {

/// clang for the kencc environment: its ELF object goes through elf2obj,
/// which makes the object file of Plan 9's own compilers.
class LLVM_LIBRARY_VISIBILITY KenCC final : public Clang {
public:
  KenCC(const ToolChain &TC) : Clang(TC) {}

  void ConstructJob(Compilation &C, const JobAction &JA,
                    const InputInfo &Output, const InputInfoList &Inputs,
                    const llvm::opt::ArgList &TCArgs,
                    const char *LinkingOutput) const override;
};

class LLVM_LIBRARY_VISIBILITY Linker final : public Tool {
public:
  Linker(const ToolChain &TC) : Tool("plan9::Linker", "linker", TC) {}

  bool hasIntegratedCPP() const override { return false; }
  bool isLinkJob() const override { return true; }

  void ConstructJob(Compilation &C, const JobAction &JA,
                    const InputInfo &Output, const InputInfoList &Inputs,
                    const llvm::opt::ArgList &TCArgs,
                    const char *LinkingOutput) const override;
};

} // end namespace plan9
} // end namespace tools

namespace toolchains {

class LLVM_LIBRARY_VISIBILITY Plan9 final : public Generic_ELF {
public:
  Plan9(const Driver &D, const llvm::Triple &Triple,
        const llvm::opt::ArgList &Args);

  /// Plan 9's name for the architecture: amd64, arm64, 386, arm.
  static llvm::StringRef getObjtype(const llvm::Triple &T);

  /// <sysroot>/<objtype>/lib/clang: libap.a, libc++, the linker script.
  std::string getLibDir() const;

  Tool *SelectTool(const JobAction &JA) const override;
  void addClangTargetOptions(const llvm::opt::ArgList &DriverArgs,
                             llvm::opt::ArgStringList &CC1Args, BoundArch BA,
                             Action::OffloadKind Kind) const override;
  llvm::ExceptionHandling
  GetExceptionModel(const llvm::opt::ArgList &Args) const override;
  UnwindTableLevel
  getDefaultUnwindTableLevel(const llvm::opt::ArgList &Args) const override;

  void
  AddClangSystemIncludeArgs(const llvm::opt::ArgList &DriverArgs,
                            llvm::opt::ArgStringList &CC1Args) const override;
  void AddClangCXXStdlibIncludeArgs(
      const llvm::opt::ArgList &DriverArgs,
      llvm::opt::ArgStringList &CC1Args) const override;
  void AddCXXStdlibLibArgs(const llvm::opt::ArgList &Args,
                           llvm::opt::ArgStringList &CmdArgs) const override;

  RuntimeLibType GetDefaultRuntimeLibType() const override {
    return ToolChain::RLT_CompilerRT;
  }
  CXXStdlibType GetDefaultCXXStdlibType() const override {
    return ToolChain::CST_Libcxx;
  }
  const char *getDefaultLinker() const override { return "ld.lld"; }

  bool HasNativeLLVMSupport() const override { return true; }
  bool isPICDefault() const override { return false; }
  bool isPIEDefault(const llvm::opt::ArgList &) const override {
    return false;
  }
  bool isPICDefaultForced() const override { return false; }
  bool IsMathErrnoDefault() const override { return false; }

protected:
  Tool *buildLinker() const override;

private:
  mutable std::unique_ptr<Tool> KenCC;
};

} // end namespace toolchains
} // end namespace driver
} // end namespace clang

#endif // LLVM_CLANG_LIB_DRIVER_TOOLCHAINS_PLAN9_H
