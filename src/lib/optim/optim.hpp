#pragma once

#include <list>
#include <memory>
#include "ir/ir.hpp"
#include "canon/basicblock.hpp"
#include "graph/blockflowgraph.hpp"

namespace eta::optim {
using BlockList = std::list<std::unique_ptr<canon::BasicBlock>>;
    void dead_code_elimination(graph::BlockFlowGraph& graph, BlockList& blocks);
    void simple_const_propagation(graph::BlockFlowGraph& graph, BlockList& blocks);
}