#include "translator.hpp"
#include "ast.hpp"
#include "ir.hpp"

namespace eta::ir {

void IRTranslator::visit(NumNode &node) {
};

void IRTranslator::visit(BoolNode &node) {};

void IRTranslator::visit(CharNode &node) {};

void IRTranslator::visit(StrNode &node) {};

void IRTranslator::visit(IdNode &node) {};

void IRTranslator::visit(BinaryExprNode &node) {};

void IRTranslator::visit(UnaryExprNode &node) {};

void IRTranslator::visit(FunctionCallNode &node) {};

void IRTranslator::visit(ArrayNode &node) {};

void IRTranslator::visit(BlockNode &node) {};

void IRTranslator::visit(IfNode &node) {};

void IRTranslator::visit(WhileNode &node) {};

void IRTranslator::visit(SubscriptExprNode &node) {};

void IRTranslator::visit(IntAnnotationNode &node) {};

void IRTranslator::visit(BoolAnnotationNode &node) {};

void IRTranslator::visit(ArrayAnnotationNode &node) {};

void IRTranslator::visit(IdLvalNode &node) {};

void IRTranslator::visit(SubscriptLvalNode &node) {};

void IRTranslator::visit(ReturnNode &node) {};

void IRTranslator::visit(AssignmentNode &node) {};

void IRTranslator::visit(CallStmtNode &node) {};

void IRTranslator::visit(GlobalDeclNode &node) {};

void IRTranslator::visit(UseNode &node) {};

void IRTranslator::visit(DeclNode &node) {};

void IRTranslator::visit(FunctionDefNode &node) {};

void IRTranslator::visit(MethodDeclNode &node) {};

void IRTranslator::visit(InterfaceNode &node) {};

void IRTranslator::visit(ProgramNode &node) {};

} // namespace eta::ir
