//===- Plan9Object.h - Plan 9 object files ----------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// Just enough of Plan 9's amd64 object files (.6) to index an archive of
// them: what they define.
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_OBJECT_PLAN9OBJECT_H
#define LLVM_OBJECT_PLAN9OBJECT_H

#include "llvm/ADT/StringRef.h"
#include "llvm/Support/Error.h"
#include <vector>

namespace llvm {
namespace object {

/// A symbol as Plan 9's ar lists it in __.SYMDEF.
struct Plan9Symbol {
  char Type; ///< 'T' for text, 'D' for data.
  StringRef Name;
};

/// Whether this is an object file made by 6c, 6a or elf2obj.
bool isPlan9Object(StringRef Buf);

/// The global symbols that an object file defines.
Expected<std::vector<Plan9Symbol>> getPlan9Symbols(StringRef Buf);

} // namespace object
} // namespace llvm

#endif // LLVM_OBJECT_PLAN9OBJECT_H
