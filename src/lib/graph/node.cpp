#include "node.hpp"
#include "graph.hpp"

namespace eta::graph {

Node::Node(Graph& g) : graph_(&g) {
    key_ = g.nodecount++;
    std::list<Node*> p;
};



}