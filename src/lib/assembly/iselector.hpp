#include "ir/visitor.hpp"

namespace eta::assembly{

/**
 * Instruction selector. High IR nodes are no-op'd.
 */
class ISelector : public eta::ir::Visitor{

    void visit(eta::ir::Const &node) override;
    void visit(eta::ir::Temp &node) override;
    void visit(eta::ir::Mem &node) override;
    void visit(eta::ir::Name &node) override;
    void visit(eta::ir::BinOp &node) override;
    void visit(eta::ir::ESeq &node) { };
    void visit(eta::ir::ECall &node) { };
    void visit(eta::ir::ExpStmt &node) { };
    void visit(eta::ir::Move &node) override;
    void visit(eta::ir::CJump &node) override;
    void visit(eta::ir::Jump &node) override;
    void visit(eta::ir::Label &node) override;
    void visit(eta::ir::Return &node) override;
    void visit(eta::ir::Return2 &node) override;
    void visit(eta::ir::SSeq &node) override;
    void visit(eta::ir::SCall &node) override;
    void visit(eta::ir::FuncDecl &node) override;
    void visit(eta::ir::Data &node) override;
    void visit(eta::ir::CompUnit &node) override;
};
}