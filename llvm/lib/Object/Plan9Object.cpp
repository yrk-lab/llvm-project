//===- Plan9Object.cpp - Plan 9 object files ------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The format is the one of 6.out.h and libmach's 6obj.c: a stream of
// instructions, each a 2-byte opcode, a line number and two addresses, with
// ANAME records that bind a small number to a symbol's name.
//
//===----------------------------------------------------------------------===//

#include "llvm/Object/Plan9Object.h"
#include "llvm/ADT/StringSet.h"
#include "llvm/Object/Error.h"
#include "llvm/Support/DataExtractor.h"

using namespace llvm;
using namespace object;

namespace {
enum : unsigned {
  AGLOBL = 54,
  ANAME = 132,
  ATEXT = 226,
  ASIGNAME = 338,

  D_EXTERN = 113,
  D_FILE = 121,

  T_TYPE = 1 << 0,
  T_INDEX = 1 << 1,
  T_OFFSET = 1 << 2,
  T_FCONST = 1 << 3,
  T_SYM = 1 << 4,
  T_SCONST = 1 << 5,
  T_64 = 1 << 6,
};
} // namespace

bool object::isPlan9Object(StringRef Buf) {
  // The first record names the source file.
  const char Magic[] = {char(ANAME), 0, char(D_FILE), 1, '<'};
  return Buf.starts_with(StringRef(Magic, sizeof(Magic)));
}

/// Skip an address; return the number of its symbol, 0 if it has none.
static unsigned skipAddr(const DataExtractor &DE, DataExtractor::Cursor &C) {
  unsigned Sym = 0;
  unsigned Flags = DE.getU8(C);
  if (Flags & T_INDEX)
    DE.skip(C, 2);
  if (Flags & T_OFFSET)
    DE.skip(C, Flags & T_64 ? 8 : 4);
  if (Flags & T_SYM)
    Sym = DE.getU8(C);
  if (Flags & (T_FCONST | T_SCONST))
    DE.skip(C, 8);
  if (Flags & T_TYPE)
    DE.skip(C, 1);
  return Sym;
}

Expected<std::vector<Plan9Symbol>> object::getPlan9Symbols(StringRef Buf) {
  std::vector<Plan9Symbol> Syms;
  StringSet<> Seen;
  StringRef Names[256];
  DataExtractor DE(Buf, /*IsLittleEndian=*/true);
  DataExtractor::Cursor C(0);

  while (C && !DE.eof(C)) {
    unsigned Op = DE.getU16(C);
    if (Op == ANAME || Op == ASIGNAME) {
      if (Op == ASIGNAME)
        DE.skip(C, 4);
      unsigned Type = DE.getU8(C);
      unsigned Num = DE.getU8(C);
      StringRef Name = DE.getCStrRef(C);
      if (C)
        Names[Num] = Type == D_EXTERN ? Name : StringRef();
      continue;
    }
    DE.skip(C, 4); // line number
    unsigned Sym = skipAddr(DE, C);
    skipAddr(DE, C);
    if (C && (Op == ATEXT || Op == AGLOBL) && !Names[Sym].empty() &&
        Seen.insert(Names[Sym]).second)
      Syms.push_back({Op == ATEXT ? 'T' : 'D', Names[Sym]});
  }
  if (!C)
    return C.takeError();
  return Syms;
}
