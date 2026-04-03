#ifndef __G_DUVISIT_
#define __G_DUVISIT_

#include "ir/ir.hpp"
#include <unordered_set>

namespace eta::graph {

class DefUseVisitor : public ir::Visitor {
private:
    /* defs and uses are set of variables referenced in a statement node*/
    std::unordered_set<std::string> defs_;
    std::unordered_set<std::string> uses_;
    bool in_def = false;

public:
    std::pair<std::unordered_set<std::string>, std::unordered_set<std::string>> get_def_use(ir::Stmt& node);

    void visit(ir::Temp &node) override;
    void visit(ir::Mem &node) override;
    void visit(ir::BinOp &node) override;

    void visit(ir::SCall &node) override;
    void visit(ir::Move &node) override;
    void visit(ir::CJump &node) override;
    void visit(ir::Return2 &node) override;
    void visit(ir::Phi &node) override {}; //TODO

    //shouldn't be used
    void visit(ir::Const &node) override {};
    void visit(ir::Name &node) override {};
    void visit(ir::ESeq &node) override {};
    void visit(ir::ECall &node) override {};
    void visit(ir::Jump &node) override {};
    void visit(ir::Label &node) override {};
    void visit(ir::Return &node) override {};
    void visit(ir::SSeq &node) override {};

    void visit(ir::ExpStmt &node) override {};
    void visit(ir::FuncDecl &node) override {}
    void visit(ir::Data &node) override {}
    void visit(ir::CompUnit &node) override {}
};

}
#endif