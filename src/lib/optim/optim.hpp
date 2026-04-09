#pragma once

#include "canon/basicblock.hpp"
#include "graph/blockflowgraph.hpp"
#include "ir/ir.hpp"
#include <list>
#include <memory>

namespace eta::optim {
using BlockList = std::list<std::unique_ptr<canon::BasicBlock>>;
void dead_code_elimination(graph::BlockFlowGraph &graph, BlockList &blocks);
void copy_const_propagation(graph::BlockFlowGraph &graph, BlockList &blocks);
} // namespace eta::optim