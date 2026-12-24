//===- Plan9Object.cpp - Plan 9 object files ------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
//
// The formats are those of 6.out.h and 7.out.h, and of libmach's 6obj.c and
// 7obj.c: a stream of instructions, each a 2-byte opcode, a line number and two
// addresses or three, with ANAME records that bind a small number to a symbol's
// name.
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

/// The same for arm64.
enum : unsigned {
  A7TEXT = 309,
  A7GLOBL = 311,
  A7NAME = 313,
  A7SIGNAME = 320,

  D7_EXTERN = 2,
  D7_BRANCH = 6,
  D7_OREG,
  D7_XPRE,
  D7_XPOST,
  D7_CONST,
  D7_DCONST,
  D7_FCONST,
  D7_SCONST,
  D7_SPR = 18,
  D7_FILE = 19,
  D7_SHIFT = 22,
  D7_EXTREG = 27,
  D7_ROFF = 28,

  FROM3 = 0x40, // in the byte after the opcode: there is a third address
};
} // namespace

static bool isArm64Object(StringRef Buf) {
  const char Magic[] = {char(A7NAME & 0xff), A7NAME >> 8, D7_FILE, 1, '<'};
  return Buf.starts_with(StringRef(Magic, sizeof(Magic)));
}

bool object::isPlan9Object(StringRef Buf) {
  // The first record names the source file.
  const char Magic[] = {char(ANAME), 0, char(D_FILE), 1, '<'};
  return Buf.starts_with(StringRef(Magic, sizeof(Magic))) || isArm64Object(Buf);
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

static unsigned skipArm64Addr(const DataExtractor &DE,
                              DataExtractor::Cursor &C) {
  unsigned Type = DE.getU8(C);
  DE.skip(C, 1); // register
  unsigned Sym = DE.getU8(C);
  DE.skip(C, 1); // the symbol's type
  switch (Type) {
  case D7_BRANCH:
  case D7_OREG:
  case D7_XPRE:
  case D7_XPOST:
  case D7_CONST:
  case D7_SPR:
  case D7_SHIFT:
  case D7_EXTREG:
  case D7_ROFF:
    DE.skip(C, 4);
    break;
  case D7_DCONST:
  case D7_FCONST:
  case D7_SCONST:
    DE.skip(C, 8);
    break;
  }
  return Sym;
}

Expected<std::vector<Plan9Symbol>> object::getPlan9Symbols(StringRef Buf) {
  const bool Arm64 = isArm64Object(Buf);
  const unsigned Text = Arm64 ? A7TEXT : ATEXT;
  const unsigned Globl = Arm64 ? A7GLOBL : AGLOBL;
  const unsigned SigName = Arm64 ? A7SIGNAME : ASIGNAME;
  std::vector<Plan9Symbol> Syms;
  StringSet<> Seen;
  StringRef Names[256];
  DataExtractor DE(Buf, /*IsLittleEndian=*/true);
  DataExtractor::Cursor C(0);

  while (C && !DE.eof(C)) {
    unsigned Op = DE.getU16(C);
    if (Op == (Arm64 ? A7NAME : ANAME) || Op == SigName) {
      if (Op == SigName)
        DE.skip(C, 4);
      unsigned Type = DE.getU8(C);
      unsigned Num = DE.getU8(C);
      StringRef Name = DE.getCStrRef(C);
      if (C)
        Names[Num] =
            Type == (Arm64 ? D7_EXTERN : D_EXTERN) ? Name : StringRef();
      continue;
    }
    unsigned Sym;
    if (Arm64) {
      unsigned Reg = DE.getU8(C);
      DE.skip(C, 4); // line number
      Sym = skipArm64Addr(DE, C);
      if (Reg & FROM3)
        skipArm64Addr(DE, C);
      skipArm64Addr(DE, C);
    } else {
      DE.skip(C, 4); // line number
      Sym = skipAddr(DE, C);
      skipAddr(DE, C);
    }
    if (C && (Op == Text || Op == Globl) && !Names[Sym].empty() &&
        Seen.insert(Names[Sym]).second)
      Syms.push_back({Op == Text ? 'T' : 'D', Names[Sym]});
  }
  if (!C)
    return C.takeError();
  return Syms;
}
