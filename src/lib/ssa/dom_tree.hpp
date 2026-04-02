#pragma once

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
    DominatorTree() = default;
    DominatorTree(graph::BlockFlowGraph& g);
    std::unordered_map<Node*, NodeSet>& get_frontiers(){ return df_; }
    NodeSet& succ(Node& n) { return inverse_idom_[&n]; }
    Node* get_start() { return start_; }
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
}