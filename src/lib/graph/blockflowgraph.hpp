#ifndef __G_BFG__
#define __G_BFG__

#include "graph/graph.hpp"
#include "graph/node.hpp"
#include "graph/flowgraph.hpp"
#include "canon/basicblock.hpp"
#include "ir/ir.hpp"
#include <exception>
#include <unordered_map>
#include <unordered_set>
#include <list>

namespace eta::graph{
using eta::graph::Node;
using eta::canon::BasicBlock;
using BlockList = std::list<std::unique_ptr<BasicBlock>>;
using StmList = std::list<ir::Stmt*>;

/**
 * `BlockFlowGraph` is a control flow graph where each node is a Basic Block.
 * The relationship between a node and a basic block is kept as a
 * hashtable.
 */
class BlockFlowGraph: public graph::FlowGraph {
private:
    BlockList blocks_;
    std::unordered_map<Node*, BasicBlock*> node_to_block_;
    std::unordered_map<BasicBlock*, Node*> block_to_node_;
    std::unordered_map<std::string, Node*> label_to_node_;
    std::unordered_map<Node*, std::unordered_set<std::string>> defs_;
    std::unordered_map<Node*, std::unordered_set<std::string>> uses_;
    std::unordered_map<std::string, StmList> usesite_;
    std::unordered_map<std::string, StmList> defsite_;
    Node* start_;

public:
    BlockFlowGraph(BlockList blocks); //takes ownership
    std::unordered_set<std::string>& def(Node& n) override;
    std::unordered_set<std::string>& use(Node& n) override;
    StmList& defsite(std::string v);
    StmList& usesite(std::string v);

    /* `is_move` is not implemented because each node is a block. */
    bool is_move(Node& n) override { throw std::runtime_error("Unimplemented"); };

    /* Registers a new node to this graph and returns its address. */
    Node* new_node(std::unique_ptr<BasicBlock> block);

    /* Returns the address of the node that represents the entry of this control flow graph. */
    Node* get_start() const { return start_; }

    /* Returns the address of the block representing a node. */
    BasicBlock* get_block(Node& n) { return node_to_block_[&n]; }

    BlockList& blocks() { return blocks_; }

    /* Transfers the ownership of the blocks to the caller. */
    BlockList return_blocks() { return std::move(blocks_); }

    /* Updates the def and use sets for each block. O(n)*/
    void update_def_use();
    
    void print(std::ostream& out);
};

}

#endif