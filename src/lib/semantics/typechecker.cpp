#include "typechecker.hpp"
#include "ast.hpp"

namespace eta {
void TypeChecker::visit(NumNode &node) {}

void TypeChecker::visit(BoolNode &node) {}

void TypeChecker::visit(CharNode &node) {}

void TypeChecker::visit(StrNode &node) {}

void TypeChecker::visit(IdNode &node) {}

void TypeChecker::visit(BinaryExprNode &node) {}

void TypeChecker::visit(UnaryExprNode &node) {}

void TypeChecker::visit(FunctionCallNode &node) {}

void TypeChecker::visit(ArrayNode &node) {}

void TypeChecker::visit(BlockNode &node) {}

void TypeChecker::visit(IfNode &node) {}

void TypeChecker::visit(WhileNode &node) {}

void TypeChecker::visit(SubscriptExprNode &node) {}

void TypeChecker::visit(IntAnnotationNode &node) {}

void TypeChecker::visit(BoolAnnotationNode &node) {}

void TypeChecker::visit(ArrayAnnotationNode &node) {}

void TypeChecker::visit(IdLvalNode &node) {}

void TypeChecker::visit(SubscriptLvalNode &node) {}

void TypeChecker::visit(ReturnNode &node) {}

void TypeChecker::visit(AssignmentNode &node) {}

void TypeChecker::visit(CallStmtNode &node) {}

void TypeChecker::visit(GlobalDeclNode &node) {}

void TypeChecker::visit(UseNode &node) {}

void TypeChecker::visit(DeclNode &node) {}

void TypeChecker::visit(FunctionDefNode &node) {}

void TypeChecker::visit(MethodDeclNode &node) {}

void TypeChecker::visit(InterfaceNode &node) {}

void TypeChecker::visit(ProgramNode &node) {}
} // namespace eta
