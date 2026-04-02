#ifndef __SSA_CONVERTER_
#define __SSA_CONVERTER_

#include "graph/blockflowgraph.hpp"
#include "graph/graph.hpp"
#include "graph/node.hpp"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <iostream>

namespace eta::ssa {
using namespace eta::graph;
using NodeSet = std::unordered_set<Node*>;

class DominatorTree {
private:
    /* a reverse post ordering of nodes in a graph. */
    struct Ordering {
        std::vector<Node*> rpo_nodes;                      // For the "for all nodes in reverse postorder" loop
        std::unordered_map<Node*, int> postorder_id;       // For the "finger1 < finger2" comparisons
    };

    graph::BlockFlowGraph* graph_;
    std::unordered_map<Node*, Node*> idom_;
    std::unordered_map<Node*, NodeSet> inverse_idom_;
    std::unordered_map<Node*, NodeSet> df_;
    Node* start_;


public:
    DominatorTree(graph::BlockFlowGraph& g);
    std::unordered_map<Node*, NodeSet>& get_frontiers(){ return df_; }
    NodeSet& succ(Node& n) { return inverse_idom_[&n]; }
    Node* get_entry() { return start_; }
    void print_tree(std::ofstream& out);
    void print_frontiers(std::ofstream& out);

private:
    /* Computes revers post ordering of nodes in a graph */
    Ordering compute_ordering(graph::BlockFlowGraph& g);

    /* Calculates the immediate dominators of all nodes in `g` */
    std::unordered_map<Node*, Node*> idom(graph::BlockFlowGraph& g);

    /* Iterated dominance frontier */
    void compute_df(Node& n);

};

/* Returns a set of nodes where each variable is defined. I.e., var -> nodes */
std::unordered_map<std::string, NodeSet> compute_defsites(graph::BlockFlowGraph& g);

void insert_phi_functions(graph::BlockFlowGraph& graph, DominatorTree& dom);

void rename_variables(graph::BlockFlowGraph& graph, DominatorTree& dom);


/* RenameVisitor visits a statement and renames its use of variables. */
class RenameVisitor : public ir::Visitor {
private:
    std::string original_;
    std::string replacement_;
    bool in_def_;

public:
    void rename(std::string original, std::string replacement, ir::Stmt& stmt){
        original_ = original;
        replacement_ = replacement;
        stmt.accept(*this);
    }

    void visit(ir::Temp &node) override;
    void visit(ir::Mem &node) override;
    void visit(ir::BinOp &node) override;

    void visit(ir::SCall &node) override;
    void visit(ir::Move &node) override;
    void visit(ir::CJump &node) override;
    void visit(ir::Return2 &node) override;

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