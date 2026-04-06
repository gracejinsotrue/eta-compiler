#pragma once
#include "ir/ir.hpp"

namespace eta::util {
/* RenameVisitor visits a statement and renames its use of variables. */
class RenameVisitor : public ir::Visitor {
private:
    std::string original_;
    std::string replacement_;
    bool in_def_;
    bool rename_defs_;

public:
    void rename(std::string original, std::string replacement, ir::Stmt& stmt, bool rename_def){
        if(original.starts_with("_RV")) return;
        if(original.starts_with("_ARG")) return;
        if(replacement.starts_with("_RV")) return;
        if(replacement.starts_with("_ARG")) return;

        original_ = original;
        replacement_ = replacement;
        rename_defs_ = rename_def;
        in_def_ = false;
        stmt.accept(*this);
    }

    void visit(ir::Temp &node) override;
    void visit(ir::Mem &node) override;
    void visit(ir::BinOp &node) override;

    void visit(ir::SCall &node) override;
    void visit(ir::Move &node) override;
    void visit(ir::CJump &node) override;
    void visit(ir::Return2 &node) override;
    void visit(ir::Phi &node) override;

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