#include "graph/graph.hpp"
#include "node.hpp"
#include "graph/flowgraph.hpp"
#include "canon/basicblock.hpp"
#include "ir/ir.hpp"

namespace eta::ssa{
using eta::graph::Node;
using eta::canon::BasicBlock;

class BlockFlowGraph: public graph::FlowGraph {
private:
    std::unordered_map<Node*, BasicBlock*> node_to_block;
    std::unordered_map<BasicBlock*, Node*> block_to_node;
    std::unordered_map<std::string, Node*> label_to_node;

public:
    BlockFlowGraph(std::list<BasicBlock>& blocks);
    std::list<ir::Temp*> def(Node& n) override;
    std::list<ir::Temp*> use(Node& n) override;
    bool is_move(Node& n) override;
    void print(std::ostream& out);
};

}