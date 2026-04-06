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

class DeadCodeEliminator : public ir::Visitor {
private:
    std::unordered_set<ir::Stmt*> dead_set_;
    std::deque<std::string> worklist_;
    graph::BlockFlowGraph& graph_;
    BlockList& blocks_;
    DefSite defsite_;
    UseSite usesite_;

    std::string current_var_;

public:
    DeadCodeEliminator(graph::BlockFlowGraph& g, BlockList& blocks) : graph_(g), blocks_(blocks) {}

    void eliminate_dead_code(){
        dead_set_.clear();
        worklist_.clear();
        defsite_.clear();
        usesite_.clear();

        auto all = get_all_variables(blocks_);
        worklist_.assign(
            std::make_move_iterator(all.begin()),
            std::make_move_iterator(all.end())
        );

        auto [d, u] = get_sites(blocks_);
        defsite_ = std::move(d);
        usesite_ = std::move(u);

        while(!worklist_.empty()){
            current_var_ = worklist_.front();
            worklist_.pop_front();
            if(usesite_[current_var_].empty()){
                if(!defsite_.count(current_var_)) continue;
                ir::Stmt* def_stmt = defsite_[current_var_];
                if(dead_set_.count(def_stmt)) continue;
                def_stmt->accept(*this);
            }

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

    std::unordered_set<std::string> get_all_variables(BlockList& b);

    void mark_dead(ir::Stmt& node);

    void visit(Const &node) override {};
    void visit(Temp &node) override {};
    void visit(Mem &node) override {};
    void visit(Name &node) override {};
    void visit(BinOp &node) override {};
    void visit(ESeq &node) override {};
    void visit(ECall &node) override {};
    void visit(ExpStmt &node) override {};
    void visit(Move &node) override; //
    void visit(CJump &node) override {};
    void visit(Jump &node) override {};
    void visit(Label &node) override {};
    void visit(Return &node) override {};
    void visit(Return2 &node) override {};
    void visit(SSeq &node) override {};
    void visit(SCall &node) override {};
    void visit(Phi &node) override; //
    void visit(FuncDecl &node) override {};
    void visit(Data &node) override {};
    void visit(CompUnit &node) override {};
};

}