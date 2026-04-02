#ifndef __SSA_CONVERTER_
#define __SSA_CONVERTER_

#include "graph/blockflowgraph.hpp"
#include "graph/graph.hpp"
#include "graph/node.hpp"
#include "dom_tree.hpp"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <iostream>

namespace eta::ssa {
using namespace eta::graph;
using NodeSet = std::unordered_set<Node*>;

/* Returns a set of nodes where each variable is defined. I.e., var -> nodes */
std::unordered_map<std::string, NodeSet> compute_defsites(graph::BlockFlowGraph& g);

void convert_to_ssa(graph::BlockFlowGraph& graph, DominatorTree& dom);


}

#endif