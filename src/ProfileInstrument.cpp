#include "ProfileInstrument.h"

using namespace llvm;

namespace instrument {

const auto PASS_NAME = "ProfileInstrument";
const auto PASS_DESC = "Instrumentation for Profiling";
static const char *PROF_CALL_TIME_FUNCTION_NAME = "__prof_call_time__";
static const char *PROF_BB_TIME_FUNCTION_NAME = "__prof_bb_time__";
static const char *PROF_MALLOC_FUNCTION_NAME = "__prof_malloc__";
static const char *PROF_CALLOC_FUNCTION_NAME = "__prof_calloc__";
static const char *PROF_REALLOC_FUNCTION_NAME = "__prof_realloc__";
static const char *PROF_FREE_FUNCTION_NAME = "__prof_free__";
static const char *PROF_STRDUP_FUNCTION_NAME = "__prof_strdup__";
static const char *PROF_STRNDUP_FUNCTION_NAME = "__prof_strndup__";
static const char *PROF_ASPRINTF_FUNCTION_NAME = "__prof_asprintf__";
static const char *PROF_GETLINE_FUNCTION_NAME = "__prof_getline__";

// ideas:
// - function call count (can be inferred from timestamps right?)
// - memory usage: measure allocation overhead from calls to malloc - how to handle free?
// - i/o time: special treatment of read, write, etc.?
// - instruction-level count?

void instrumentFree(Module *M, CallInst *Free, int Line, int Col) {
  // setup
  auto &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);
  if (Free->getNextNode()) { // insert call right after free
    Builder.SetInsertPoint(Free->getNextNode());
  } else {
    Builder.SetInsertPoint(Free->getParent()->getTerminator());
  }
  Function *ProfFree = M->getFunction(PROF_FREE_FUNCTION_NAME);
  
  // get types required for args to hook
  auto Int32Type = Type::getInt32Ty(Ctx);
  
  // convert line and col to llvm values
  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);

  // get caller name (both function and basic block)
  BasicBlock *BB = Free->getParent();
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon"); // TODO: sometimes leads to duplicate global vars
  Function *F = BB->getParent();
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");

  // get the address
  Value *AddrVal = Free->getArgOperand(0); // i8*

  // instrument
  Builder.CreateCall(ProfFree, {LineVal, ColVal, FcnName, BBName, AddrVal});

}

void instrumentMalloc(Module *M, CallInst *Malloc, int Line, int Col) {
  // setup
  auto &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);
  if (Malloc->getNextNode()) { // insert call right after malloc
    Builder.SetInsertPoint(Malloc->getNextNode());
  } else {
    Builder.SetInsertPoint(Malloc->getParent()->getTerminator());
  }
  Function *ProfMalloc = M->getFunction(PROF_MALLOC_FUNCTION_NAME);
  
  // get types required for args to hook
  auto Int32Type = Type::getInt32Ty(Ctx);
  
  // convert line and col to llvm values
  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);

  // get caller name (both function and basic block)
  BasicBlock *BB = Malloc->getParent();
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon"); // TODO: sometimes leads to duplicate global vars
  Function *F = BB->getParent();
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");

  // get the size and address
  Value *SizeVal = Malloc->getArgOperand(0); // i64
  Value *AddrVal = Malloc; // i8*

  // instrument
  Builder.CreateCall(ProfMalloc, {LineVal, ColVal, FcnName, BBName, SizeVal, AddrVal});

}

void instrumentCalloc(Module *M, CallInst *Calloc, int Line, int Col) {
  // setup
  auto &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);
  if (Calloc->getNextNode()) { // insert call right after calloc
    Builder.SetInsertPoint(Calloc->getNextNode());
  } else {
    Builder.SetInsertPoint(Calloc->getParent()->getTerminator());
  }

  Function *ProfCalloc = M->getFunction(PROF_CALLOC_FUNCTION_NAME);

  // get types required for args to hook
  auto Int32Type = Type::getInt32Ty(Ctx);
  auto Int64Type = Type::getInt64Ty(Ctx);

  // convert line and col to llvm values
  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);

  // get caller name (both function and basic block)
  BasicBlock *BB = Calloc->getParent();
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon");
  Function *F = BB->getParent();
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");

  // get nmemb and size, then compute total size
  Value *NmembVal = Calloc->getArgOperand(0); // i64
  Value *SizeVal  = Calloc->getArgOperand(1); // i64
  Value *TotalSize = Builder.CreateMul(NmembVal, SizeVal);

  Value *AddrVal = Calloc; // i8*

  // instrument
  Builder.CreateCall(ProfCalloc, {LineVal, ColVal, FcnName, BBName, NmembVal, SizeVal, AddrVal});
}

void instrumentRealloc(Module *M, CallInst *Realloc, int Line, int Col) {
  // setup
  auto &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);
  if (Realloc->getNextNode()) {
    Builder.SetInsertPoint(Realloc->getNextNode());
  } else {
    Builder.SetInsertPoint(Realloc->getParent()->getTerminator());
  }

  Function *ProfRealloc = M->getFunction(PROF_REALLOC_FUNCTION_NAME);

  auto Int32Type = Type::getInt32Ty(Ctx);

  // convert line and col
  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal  = ConstantInt::get(Int32Type, Col);

  // get names
  BasicBlock *BB = Realloc->getParent();
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon");
  Function *F = BB->getParent();
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");

  // get realloc args
  Value *OldAddrVal = Realloc->getArgOperand(0); // i8* or void*
  Value *NewSizeVal = Realloc->getArgOperand(1); // i64
  Value *NewAddrVal = Realloc;                   // result of realloc

  Builder.CreateCall(ProfRealloc, {
    LineVal, ColVal, FcnName, BBName, NewSizeVal, OldAddrVal, NewAddrVal
  });
}

void instrumentStrdup(Module *M, CallInst *StrdupCall, int Line, int Col) {
  auto &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);

  // Insert after the strdup call
  if (StrdupCall->getNextNode()) {
    Builder.SetInsertPoint(StrdupCall->getNextNode());
  } else {
    Builder.SetInsertPoint(StrdupCall->getParent()->getTerminator());
  }

  // Fetch the profiling hook
  Function *ProfStrdup = M->getFunction(PROF_STRDUP_FUNCTION_NAME);

  // Basic types
  auto Int32Type = Type::getInt32Ty(Ctx);

  // Constant ints for line and column
  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);

  // Get names
  BasicBlock *BB = StrdupCall->getParent();
  Function *F = BB->getParent();
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon");
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");

  // `strdup` argument is the original string (char*)
  Value *OldStr = StrdupCall->getArgOperand(0); // char*

  // `strdup` returns the new allocated pointer
  Value *NewStr = StrdupCall; // char*

  // Instrument
  Builder.CreateCall(ProfStrdup, {LineVal, ColVal, FcnName, BBName, OldStr, NewStr});
}

void instrumentStrndup(Module *M, CallInst *StrndupCall, int Line, int Col) {
  auto &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);

  // Insert after strndup
  if (StrndupCall->getNextNode()) {
    Builder.SetInsertPoint(StrndupCall->getNextNode());
  } else {
    Builder.SetInsertPoint(StrndupCall->getParent()->getTerminator());
  }

  Function *ProfStrndup = M->getFunction(PROF_STRNDUP_FUNCTION_NAME);

  auto Int32Type = Type::getInt32Ty(Ctx);

  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);

  BasicBlock *BB = StrndupCall->getParent();
  Function *F = BB->getParent();
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon");
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");

  // Extract arguments
  Value *OldStr = StrndupCall->getArgOperand(0); // const char*
  Value *NVal = StrndupCall->getArgOperand(1);   // size_t
  Value *NewStr = StrndupCall;                   // return value

  Builder.CreateCall(ProfStrndup, {LineVal, ColVal, FcnName, BBName, OldStr, NVal, NewStr});
}

void instrumentAsprintf(Module *M, CallInst *Asprintf, int Line, int Col) {
  auto &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);
  if (Asprintf->getNextNode()) {
    Builder.SetInsertPoint(Asprintf->getNextNode());
  } else {
    Builder.SetInsertPoint(Asprintf->getParent()->getTerminator());
  }

  Function *ProfAsprintf = M->getFunction(PROF_ASPRINTF_FUNCTION_NAME);
  auto Int32Type = Type::getInt32Ty(Ctx);

  Value *LineVal = ConstantInt::get(Int32Type, Line);
  Value *ColVal = ConstantInt::get(Int32Type, Col);

  BasicBlock *BB = Asprintf->getParent();
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon");
  Function *F = BB->getParent();
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");

  // Get format string (arg index 1 for `asprintf(char **out, const char *fmt, ...)`)
  Value *FmtStr = Asprintf->getArgOperand(1);

  // Load resulting string pointer from first argument (char **)
  Value *OutPtr = Asprintf->getArgOperand(0); // char**
  Value *ResultPtr = Builder.CreateLoad(Type::getInt8PtrTy(Ctx), OutPtr); // char*

  Builder.CreateCall(ProfAsprintf, {LineVal, ColVal, FcnName, BBName, ResultPtr});
}

void instrumentGetline(Module *M, CallInst *Call, int Line, int Col) {
  LLVMContext &Ctx = M->getContext();
  IRBuilder<> Builder(Ctx);
  BasicBlock *BB = Call->getParent();
  Function *F = BB->getParent();

  // Insert a Load Inst BEFORE getline to get the value of line ptr before call
  Builder.SetInsertPoint(Call);
  Value *LinePtrPtr = Call->getArgOperand(0); // i8**
  Value *OldLinePtr = Builder.CreateLoad(Type::getInt8PtrTy(Ctx), LinePtrPtr); // *lineptr

  // Now insert call after getline
  if (Call->getNextNode()) {
    Builder.SetInsertPoint(Call->getNextNode());
  } else {
    Builder.SetInsertPoint(Call->getParent()->getTerminator());
  }

  // types for function args
  Type *SizeTType = M->getDataLayout().getIntPtrType(Ctx); // size_t type (portable between 32 and 64 bit systems)

  Value *LineVal = ConstantInt::get(Type::getInt32Ty(Ctx), Line);
  Value *ColVal = ConstantInt::get(Type::getInt32Ty(Ctx), Col);
  Value *FcnName = Builder.CreateGlobalStringPtr(F->hasName() ? F->getName() : "anon");
  Value *BBName = Builder.CreateGlobalStringPtr(BB->hasName() ? BB->getName() : "anon");

  Function *ProfGetline = M->getFunction(PROF_GETLINE_FUNCTION_NAME);
  Value *NewLinePtr = Builder.CreateLoad(Type::getInt8PtrTy(Ctx), LinePtrPtr); // need to load line ptr again since it's been updated
  Value *NVal = Builder.CreateLoad(SizeTType, Call->getArgOperand(1)); // size_t n - this is how much space is allocated
  Builder.CreateCall(ProfGetline, {LineVal, ColVal, FcnName, BBName, OldLinePtr, NewLinePtr, NVal});
}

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

  Type *VoidType = Type::getVoidTy(Context); // return type
  Type *Int32Type = Type::getInt32Ty(Context); // line/col values
  Type *Int8PtrType = Type::getInt8PtrTy(Context); // chars and addresses
  Type *BoolType = Type::getInt1Ty(Context); // booleans
  Type *SizeTType = M->getDataLayout().getIntPtrType(Context); // size_t type (portable between 32 and 64 bit systems)

  M->getOrInsertFunction(PROF_CALL_TIME_FUNCTION_NAME, VoidType, Int32Type, Int32Type, BoolType);
  M->getOrInsertFunction(PROF_BB_TIME_FUNCTION_NAME, VoidType, Int8PtrType, Int8PtrType, BoolType);
  M->getOrInsertFunction(PROF_MALLOC_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, SizeTType, Int8PtrType);
  M->getOrInsertFunction(PROF_CALLOC_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, SizeTType, SizeTType, Int8PtrType);
  M->getOrInsertFunction(PROF_REALLOC_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, SizeTType, Int8PtrType, Int8PtrType);
  M->getOrInsertFunction(PROF_FREE_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, Int8PtrType);
  M->getOrInsertFunction(PROF_STRDUP_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, Int8PtrType, Int8PtrType);
  M->getOrInsertFunction(PROF_STRNDUP_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, Int8PtrType, SizeTType, Int8PtrType);
  M->getOrInsertFunction(PROF_ASPRINTF_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, Int8PtrType);
  M->getOrInsertFunction(PROF_GETLINE_FUNCTION_NAME, VoidType, Int32Type, Int32Type, Int8PtrType, Int8PtrType, Int8PtrType, Int8PtrType, SizeTType);
  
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
        Value *calledVal = CI->getCalledOperand();
        if (Function *calledFunc = dyn_cast<Function>(calledVal->stripPointerCasts())) {
          StringRef fnName = calledFunc->getName();
          if (fnName == "malloc") {
            instrumentMalloc(M, CI, Line, Col);
          } else if (fnName == "calloc") {
            instrumentCalloc(M, CI, Line, Col);
          } else if (fnName == "realloc") {
            instrumentRealloc(M, CI, Line, Col);
          } else if (fnName == "free") {
            instrumentFree(M, CI, Line, Col);
          } else if (fnName == "strdup") {
            instrumentStrdup(M, CI, Line, Col);
          } else if (fnName == "strndup") {
            instrumentStrndup(M, CI, Line, Col);
          } else if (fnName == "asprintf") {
            instrumentAsprintf(M, CI, Line, Col);
          } else if (fnName == "getline") {
            instrumentGetline(M, CI, Line, Col);
          }
        } else if (CI->getType()->isIntegerTy(32)) {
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
