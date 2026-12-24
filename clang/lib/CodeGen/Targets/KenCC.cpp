//===- KenCC.cpp ----------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "ABIInfoImpl.h"
#include "TargetInfo.h"

using namespace clang;
using namespace clang::CodeGen;

//===----------------------------------------------------------------------===//
// Plan 9's C compilers
//===----------------------------------------------------------------------===//

namespace {
/// What 6c and 7c do: structs are copied into the argument area and returned
/// through a pointer that is the first argument; scalars are passed and
/// returned as they are, with nothing said about the bits above a narrow one.
/// The backend picks the registers and slots.  They have no C++, whose classes
/// with a copy constructor or destructor stay where they are and are passed
/// by address.
class KenCCABIInfo : public ABIInfo {
public:
  KenCCABIInfo(CodeGen::CodeGenTypes &CGT) : ABIInfo(CGT) {}

  void computeInfo(CGFunctionInfo &FI) const override {
    if (!getCXXABI().classifyReturnType(FI))
      FI.getReturnInfo() = classifyReturn(FI.getReturnType());
    for (auto &I : FI.arguments())
      I.info = classifyArgument(I.type);
  }

  RValue EmitVAArg(CodeGenFunction &CGF, Address VAListAddr, QualType Ty,
                   AggValueSlot Slot) const override {
    return emitVoidPtrVAArg(CGF, VAListAddr, Ty, /*IsIndirect=*/false,
                            getContext().getTypeInfoInChars(Ty),
                            CharUnits::fromQuantity(8),
                            /*AllowHigherAlign=*/false, Slot);
  }

private:
  bool inMemory(QualType Ty) const {
    return isAggregateTypeForABI(Ty) || Ty->isAnyComplexType();
  }

  ABIArgInfo classifyReturn(QualType Ty) const {
    if (Ty->isVoidType())
      return ABIArgInfo::getIgnore();
    if (inMemory(Ty))
      return getNaturalAlignIndirect(Ty, getDataLayout().getAllocaAddrSpace(),
                                     /*ByVal=*/false);
    return ABIArgInfo::getDirect();
  }

  ABIArgInfo classifyArgument(QualType Ty) const {
    Ty = useFirstFieldIfTransparentUnion(Ty);
    if (getRecordArgABI(Ty, getCXXABI()) == CGCXXABI::RAA_Indirect)
      return getNaturalAlignIndirect(Ty, getDataLayout().getAllocaAddrSpace(),
                                     /*ByVal=*/false);
    if (inMemory(Ty))
      return ABIArgInfo::getIndirect(CharUnits::fromQuantity(8),
                                     getDataLayout().getAllocaAddrSpace(),
                                     /*ByVal=*/true);
    return ABIArgInfo::getDirect();
  }
};

class KenCCTargetCodeGenInfo : public TargetCodeGenInfo {
public:
  KenCCTargetCodeGenInfo(CodeGen::CodeGenTypes &CGT)
      : TargetCodeGenInfo(std::make_unique<KenCCABIInfo>(CGT)) {}
};
} // namespace

std::unique_ptr<TargetCodeGenInfo>
CodeGen::createKenCCTargetCodeGenInfo(CodeGenModule &CGM) {
  return std::make_unique<KenCCTargetCodeGenInfo>(CGM.getTypes());
}
