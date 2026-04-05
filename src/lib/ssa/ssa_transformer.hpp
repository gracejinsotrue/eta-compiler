#pragma once

#include "graph/blockflowgraph.hpp"
#include "dom_tree.hpp"
#include "renamer.hpp"
#include <fstream>

namespace eta::ssa{
using BlockList = std::list<std::unique_ptr<BasicBlock>>;

class SSATransformer {
private:
    DominatorTree dom_;
    
public:
    SSATransformer();
    /* Transforms IR to SSA */
    void transform(graph::BlockFlowGraph& graph, BlockList& blocks);

    /* "Implement" phi functions as IR statements. 
    * This function modifies statements in basic blocks.
    */
    void un_phi(graph::BlockFlowGraph& graph);

    void print_graph(std::ofstream& out);
    void print_dom(std::ofstream& out);
    void print_frontier(std::ofstream& out);
    
    static void validate_ssa(BlockList& blocks);


//helpers
private:
    /* Returns a set of nodes where each variable is defined. I.e., var -> nodes */
    std::unordered_map<std::string, NodeSet> compute_defsites(graph::BlockFlowGraph& g);

    /* Inserts phi functions to basic blocks.*/
    void insert_phi_functions(graph::BlockFlowGraph& graph, DominatorTree& dom);

    /* This function directly changes names of temporaries */
    void rename_variables(graph::BlockFlowGraph& graph, DominatorTree& dom);

    /* Edge splitting. (Appel C 442). This function directly changes jump targets*/
    void split_edges(graph::BlockFlowGraph& graph, BlockList& blocks);
};
}