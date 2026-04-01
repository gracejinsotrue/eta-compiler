#include "graph/graph.hpp"
#include "graph/node.hpp"
#include "graph/flowgraph.hpp"
#include "canon/basicblock.hpp"
#include "ir/ir.hpp"
#include <exception>

namespace eta::ssa{
using eta::graph::Node;
using eta::canon::BasicBlock;
using BlockList = std::vector<std::unique_ptr<BasicBlock>>;

class BlockFlowGraph: public graph::FlowGraph {
private:
    std::unordered_map<Node*, BasicBlock*> node_to_block;
    std::unordered_map<BasicBlock*, Node*> block_to_node;
    std::unordered_map<std::string, Node*> label_to_node;
    Node* start;

public:
    BlockFlowGraph(BlockList& blocks);
    std::vector<ir::Temp*> def(Node& n) override { throw std::runtime_error("Unimplemented"); };
    std::vector<ir::Temp*> use(Node& n) override { throw std::runtime_error("Unimplemented"); };
    bool is_move(Node& n) override { throw std::runtime_error("Unimplemented"); };
    void print(std::ostream& out);
};

}