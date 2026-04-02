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

namespace eta::graph{
using eta::graph::Node;
using eta::canon::BasicBlock;
using BlockList = std::vector<std::unique_ptr<BasicBlock>>;

class BlockFlowGraph: public graph::FlowGraph {
private:
    BlockList blocks_;
    std::unordered_map<Node*, BasicBlock*> node_to_block_;
    std::unordered_map<BasicBlock*, Node*> block_to_node_;
    std::unordered_map<std::string, Node*> label_to_node_;
    std::unordered_map<Node*, std::unordered_set<std::string>> defs_;
    std::unordered_map<Node*, std::unordered_set<std::string>> uses_;
    Node* start_;

public:
    BlockFlowGraph(BlockList blocks); //takes ownership
    std::unordered_set<std::string>& def(Node& n) override;
    std::unordered_set<std::string>& use(Node& n) override;
    bool is_move(Node& n) override { throw std::runtime_error("Unimplemented"); };

    Node* new_node(std::unique_ptr<BasicBlock> block);
    Node* get_start() const { return start_; }
    BasicBlock* get_block(Node& n) { return node_to_block_[&n]; }
    BlockList return_blocks() { return std::move(blocks_); }
    void update_def_use();
    void print(std::ostream& out);
};

}

#endif