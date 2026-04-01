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

/* Calculates the immediate dominators of all nodes in `g`. */
std::unordered_map<Node*, Node*> idom(graph::BlockFlowGraph& g);


/* a reverse post ordering of nodes in a graph. */
struct Ordering {
    std::vector<Node*> rpo_nodes;                      // For the "for all nodes in reverse postorder" loop
    std::unordered_map<Node*, int> postorder_id;       // For the "finger1 < finger2" comparisons
};

Ordering compute_ordering(graph::BlockFlowGraph& g);


void export_dominator_tree(const std::unordered_map<Node*, Node*>& doms, const std::string& filename);

}

#endif