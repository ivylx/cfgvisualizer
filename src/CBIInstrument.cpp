#include "CBIInstrument.h"

using namespace llvm;

namespace instrument {

const auto PASS_NAME = "CBIInstrument";
const auto PASS_DESC = "Instrumentation for CBI";
const auto CBI_BRANCH_FUNCTION_NAME = "__cbi_branch__";
const auto CBI_RETURN_FUNCTION_NAME = "__cbi_return__";

/**
 * @brief Instrument a BranchInst with calls to __cbi_branch__
 *
 * @param M Module containing Branch
 * @param Branch A conditional Branch Instruction
 * @param Line Line number of Branch
 * @param Col Coulmn number of Branch
 */
void instrumentBranch(Module *M, BranchInst *Branch, int Line, int Col);

/**
 * @brief Instrument the return value of CallInst using calls to __cbi_return__
 *
 * @param M Module containing Call
 * @param Call A Call instruction that returns an Int32.
 * @param Line Line number of the Call
 * @param Col Column number of the Call
 */
void instrumentReturn(Module *M, CallInst *Call, int Line, int Col);

bool CBIInstrument::runOnFunction(Function &F) {
  auto FunctionName = F.getName().str();
  outs() << "Running " << PASS_DESC << " on function " << FunctionName << "\n";

  LLVMContext &Context = F.getContext();
  Module *M = F.getParent();

  Type *VoidType = Type::getVoidTy(Context);
  Type *Int32Type = Type::getInt32Ty(Context);
  Type *BoolType = Type::getInt1Ty(Context);

  M->getOrInsertFunction(CBI_BRANCH_FUNCTION_NAME, VoidType, Int32Type,
                         Int32Type, BoolType);

  M->getOrInsertFunction(CBI_RETURN_FUNCTION_NAME, VoidType, Int32Type,
                         Int32Type, Int32Type);

  for (inst_iterator Iter = inst_begin(F), E = inst_end(F); Iter != E; ++Iter) {
    Instruction &Inst = (*Iter);
    llvm::DebugLoc DebugLoc = Inst.getDebugLoc();
    if (!DebugLoc) {
      // Skip Instruction if it doesn't have debug information.
      continue;
    }

    int Line = DebugLoc.getLine();
    int Col = DebugLoc.getCol();
    // outs() << "Line: " << Line << ", Col: " << Col << "\n";

    if (auto *BI = dyn_cast<BranchInst>(&Inst)) {
      // for debugging
      // outs() << "calling branch...\n";
      instrumentBranch(M, BI, Line, Col);
    }
    else if (auto *CI = dyn_cast<CallInst>(&Inst)) {
      if (CI->getType()->isIntegerTy(32)) {
        // for debugging
        // outs() << "calling return...\n";
        instrumentReturn(M, CI, Line, Col);
      }
    }
  }
  return true;
}

/**
 * Implement instrumentation for the branch scheme of CBI.
 */
void instrumentBranch(Module *M, BranchInst *Branch, int Line, int Col) {
  auto &Context = M->getContext();
  auto Int32Type = Type::getInt32Ty(Context);

  if (Branch->isConditional()) {
    Value *Cond = Branch->getCondition();

    Value *LineVal = ConstantInt::get(Int32Type, Line);
    Value *ColVal = ConstantInt::get(Int32Type, Col);

    auto *CBIBranch = M->getFunction(CBI_BRANCH_FUNCTION_NAME);

    std::vector<Value *> Args = {LineVal, ColVal, Cond};
    CallInst *Call = CallInst::Create(CBIBranch, Args, "", Branch);
  }
}

/**
 * Implement instrumentation for the return scheme of CBI.
 */
void instrumentReturn(Module *M, CallInst *Call, int Line, int Col) {
  auto &Context = M->getContext();
  auto Int32Type = Type::getInt32Ty(Context);

  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);

  auto *CBIReturn = M->getFunction(CBI_RETURN_FUNCTION_NAME);

  std::vector<Value *> Args = {LineVal, ColVal, Call};

  // insert instrumentation call after the call instruction
  // Note: CallInst::Create(.) follows Insert Before semantics.
  Instruction *NextInst = Call->getNextNode();
  if (NextInst) {
    CallInst::Create(CBIReturn, Args, "", NextInst);
  } else {
    // last instruction must insert before the block's terminator
    CallInst::Create(CBIReturn, Args, "", Call->getParent()->getTerminator());
  }
}

char CBIInstrument::ID = 1;
static RegisterPass<CBIInstrument> X(PASS_NAME, PASS_DESC, false, false);

} // namespace instrument
