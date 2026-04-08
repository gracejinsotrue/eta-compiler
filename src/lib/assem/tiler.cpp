#include "tiler.hpp"

namespace eta::codegen {

void Tiler::visit(Const &node) {};
void Tiler::visit(Temp &node) {};
void Tiler::visit(Mem &node) {};
void Tiler::visit(Name &node) {};
void Tiler::visit(BinOp &node) {};
void Tiler::visit(ESeq &node) {};
void Tiler::visit(ECall &node) {};
void Tiler::visit(ExpStmt &node) {};
void Tiler::visit(Move &node) {};
void Tiler::visit(CJump &node) {};
void Tiler::visit(Jump &node) {};
void Tiler::visit(Label &node) {};
void Tiler::visit(Return &node) {};
void Tiler::visit(Return2 &node) {};
void Tiler::visit(SSeq &node) {};
void Tiler::visit(SCall &node) {};
void Tiler::visit(Phi &node) {};
void Tiler::visit(FuncDecl &node) {};
void Tiler::visit(Data &node) {};
void Tiler::visit(CompUnit &node) {};
}