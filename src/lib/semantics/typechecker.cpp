#include "typechecker.hpp"

namespace eta {
void TypeChecker::visit(const NumNode &node) {}

void TypeChecker::visit(const BoolNode &node) {}

void TypeChecker::visit(const CharNode &node) {}

void TypeChecker::visit(const StrNode &node) {}

void TypeChecker::visit(const IdNode &node) {}

void TypeChecker::visit(const BinaryExprNode &node) {}

void TypeChecker::visit(const UnaryExprNode &node) {}

void TypeChecker::visit(const FunctionCallNode &node) {}

void TypeChecker::visit(const ArrayNode &node) {}

void TypeChecker::visit(const BlockNode &node) {}

void TypeChecker::visit(const IfNode &node) {}

void TypeChecker::visit(const WhileNode &node) {}

void TypeChecker::visit(const SubscriptExprNode &node) {}

void TypeChecker::visit(const IntAnnotationNode &node) {}

void TypeChecker::visit(const BoolAnnotationNode &node) {}

void TypeChecker::visit(const ArrayAnnotationNode &node) {}

void TypeChecker::visit(const IdLvalNode &node) {}

void TypeChecker::visit(const SubscriptLvalNode &node) {}

void TypeChecker::visit(const ReturnNode &node) {}

void TypeChecker::visit(const AssignmentNode &node) {}

void TypeChecker::visit(const CallStmtNode &node) {}

void TypeChecker::visit(const GlobalDeclNode &node) {}

void TypeChecker::visit(const UseNode &node) {}

void TypeChecker::visit(const DeclNode &node) {}

void TypeChecker::visit(const FunctionDefNode &node) {}

void TypeChecker::visit(const MethodDeclNode &node) {}

void TypeChecker::visit(const InterfaceNode &node) {}

void TypeChecker::visit(const ProgramNode &node) {}
} // namespace eta
