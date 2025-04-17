#include "ProfileInstrument.h"

using namespace llvm;

namespace instrument {

const auto PASS_NAME = "ProfileInstrument";
const auto PASS_DESC = "Instrumentation for Profiling";
static const char *PROFILE_TIME_FUNCTION_NAME = "__prof_time__";

void instrumentProfTime(Module *M, CallInst *Call, int Line, int Col) {
  auto &Context = M->getContext();
  auto Int32Type = Type::getInt32Ty(Context);
  auto BoolType = Type::getInt1Ty(Context);

  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);
  Value *Begin = ConstantInt::get(BoolType, true);
  Value *End = ConstantInt::get(BoolType, false);

  auto *ProfTime = M->getFunction(PROFILE_TIME_FUNCTION_NAME);

  std::vector<Value *> Args = {LineVal, ColVal, Begin};

  // record time before function call
  CallInst::Create(ProfTime, Args, "", Call);

  // record time after function call
  Args = {LineVal, ColVal, End};
  Instruction *NextInst = Call->getNextNode();
  if (NextInst) {
    CallInst::Create(ProfTime, Args, "", NextInst);
  } else {
    // last instruction must insert before the block's terminator
    CallInst::Create(ProfTime, Args, "", Call->getParent()->getTerminator());
  }
}

bool ProfileInstrument::runOnFunction(Function &F) {
  auto FunctionName = F.getName().str();
  outs() << "Running " << PASS_DESC << " on function " << FunctionName << "\n";

  LLVMContext &Context = F.getContext();
  Module *M = F.getParent();

  Type *VoidType = Type::getVoidTy(Context);
  Type *Int32Type = Type::getInt32Ty(Context);
  Type *BoolType = Type::getInt1Ty(Context);

  M->getOrInsertFunction(PROFILE_TIME_FUNCTION_NAME, VoidType, Int32Type,
                         Int32Type, BoolType);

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

    // instrument function calls
    if (auto *CI = dyn_cast<CallInst>(&Inst)) {
      if (CI->getType()->isIntegerTy(32)) {
        // for debugging
        // outs() << "calling return...\n";
        instrumentProfTime(M, CI, Line, Col);
      }
    }
  }
  return true;
}


char ProfileInstrument::ID = 1;
static RegisterPass<ProfileInstrument> X(PASS_NAME, PASS_DESC, false, false);

} // namespace instrument
