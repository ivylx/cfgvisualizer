#include "ProfileInstrument.h"

using namespace llvm;

namespace instrument {

const auto PASS_NAME = "ProfileInstrument";
const auto PASS_DESC = "Instrumentation for Profiling";
static const char *PROF_CALL_TIME_FUNCTION_NAME = "__prof_call_time__";
static const char *PROF_BB_TIME_FUNCTION_NAME = "__prof_bb_time__";

// TODO:
// - basic block total time
// - function call count (can be inferred from timestamps right?)
// - memory usage: measure allocation overhead from calls to malloc
// - i/o time: special treatment of read, write, etc.?
// - instruction-level count?

void instrumentBBProfTime(Module *M, BasicBlock *BB) {
  // setup
  auto &Context = M->getContext();
  auto BoolType = Type::getInt1Ty(Context);

  // set insertion point before making a string pointer
  IRBuilder<> Builder(&*BB->getFirstInsertionPt());

  // initialize args to use
  Value *Begin = ConstantInt::get(BoolType, true);
  Value *End = ConstantInt::get(BoolType, false);

  // get parent function name and basic block name
  Function *F = BB->getParent();
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon");

  auto *ProfTime = M->getFunction(PROF_BB_TIME_FUNCTION_NAME);

  // insert call at beginning of BB
  Builder.CreateCall(ProfTime, {FcnName, BBName, Begin});

  // insert call at end of BB
  Builder.SetInsertPoint(BB->getTerminator());
  Builder.CreateCall(ProfTime, {FcnName, BBName, End});
}

void instrumentCallProfTime(Module *M, CallInst *Call, int Line, int Col) {
  auto &Context = M->getContext();
  auto Int32Type = Type::getInt32Ty(Context);
  auto BoolType = Type::getInt1Ty(Context);

  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);
  Value *Begin = ConstantInt::get(BoolType, true);
  Value *End = ConstantInt::get(BoolType, false);

  auto *ProfTime = M->getFunction(PROF_CALL_TIME_FUNCTION_NAME);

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
  // setup
  auto FunctionName = F.getName().str();
  outs() << "Running " << PASS_DESC << " on function " << FunctionName << "\n";

  LLVMContext &Context = F.getContext();
  Module *M = F.getParent();

  Type *VoidType = Type::getVoidTy(Context);
  Type *Int32Type = Type::getInt32Ty(Context);
  Type *CharPtrType = Type::getInt8PtrTy(Context);
  Type *BoolType = Type::getInt1Ty(Context);

  M->getOrInsertFunction(PROF_CALL_TIME_FUNCTION_NAME, VoidType, Int32Type, Int32Type, BoolType);
  M->getOrInsertFunction(PROF_BB_TIME_FUNCTION_NAME, VoidType, CharPtrType, CharPtrType, BoolType);
  
  // iterate over all basic blocks and instructions
  for (BasicBlock &BB : F) {
    instrumentBBProfTime(M, &BB);

    // iterate over instruction in BB
    for (Instruction &Inst : BB) {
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
          instrumentCallProfTime(M, CI, Line, Col);
        }
      }
    }
  }
  
  return true;
}


char ProfileInstrument::ID = 1;
static RegisterPass<ProfileInstrument> X(PASS_NAME, PASS_DESC, false, false);

} // namespace instrument
