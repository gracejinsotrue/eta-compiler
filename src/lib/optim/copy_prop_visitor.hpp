#pragma once

#include "ir/ir.hpp"
#include "ir/node_factory.hpp"
#include "graph/blockflowgraph.hpp"
#include "canon/basicblock.hpp"
#include "backend-utils/def_use_visitor.hpp"
#include <unordered_set>
#include <unordered_map>
#include <deque>

namespace eta::optim{
using namespace eta::ir::node_factory;
using namespace eta::ir;
using BlockList = std::list<std::unique_ptr<canon::BasicBlock>>;
using UseSite = std::unordered_map<std::string, std::unordered_set<ir::Stmt*>>;
using DefSite = std::unordered_map<std::string, ir::Stmt*>;

class Propagator : public ir::Visitor {
private:
    std::unordered_set<ir::Stmt*> dead_set_;
    std::deque<ir::Stmt*> worklist_;
    graph::BlockFlowGraph& graph_;
    BlockList& blocks_;
    DefSite defsite_;
    UseSite usesite_;

public:

    Propagator(graph::BlockFlowGraph& g, BlockList& b) : graph_(g), blocks_(b) {}

    void copy_const_propagation(){
        dead_set_.clear();
        worklist_.clear();
        defsite_.clear();
        usesite_.clear();

        for(auto& bb : blocks_){
            for(auto& stm : bb->stmts()){
                worklist_.push_back(stm.get());
            }
        }

        auto [d, u] = get_sites(blocks_);
        defsite_ = std::move(d);
        usesite_ = std::move(u);

        while(!worklist_.empty()){
            ir::Stmt* stm = worklist_.front();
            worklist_.pop_front();
            if(!stm || dead_set_.count(stm)) continue;

            stm->accept(*this);
        }

        for (auto& bb : blocks_) {
            auto& stmts = bb->give_stmt();
            for (auto it = stmts.begin(); it != stmts.end(); ) {
                if (dead_set_.count(it->get())) {
                    it = stmts.erase(it);
                } else {
                    ++it;
                }
            }
        }
        graph_.update_def_use();
    }

private:

        /* Returns [defsites, usesites].*/
    //Todo: temporary O(n)
    std::pair<DefSite, UseSite> get_sites(BlockList& blocks);
    
    std::unique_ptr<ir::Expr> fold_binop(ir::OpType op, size_t l, size_t r);

    void visit(Const &node) override {};
    void visit(Temp &node) override {};
    void visit(Mem &node) override {};
    void visit(Name &node) override {};
    void visit(BinOp &node) override {};
    void visit(ESeq &node) override {};
    void visit(ECall &node) override {};
    void visit(ExpStmt &node) override {};
    void visit(Move &node) override;
    void visit(CJump &node) override;
    void visit(Jump &node) override {};
    void visit(Label &node) override {};
    void visit(Return &node) override {};
    void visit(Return2 &node) override {};
    void visit(SSeq &node) override {};
    void visit(SCall &node) override {};
    void visit(Phi &node) override;
    void visit(FuncDecl &node) override {};
    void visit(Data &node) override {};
    void visit(CompUnit &node) override {};
};

}