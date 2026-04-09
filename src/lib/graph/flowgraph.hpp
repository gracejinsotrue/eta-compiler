#ifndef __G_FLOW_
#define __G_FLOW_

#include "graph.hpp"
#include "ir/ir.hpp"
#include <iostream>
#include <unordered_set>

namespace eta::graph {

/**
 * An abstract class of control flow graph.
 *
 * Each instruction (or basic block) is represented by
 * a node in the flow graph. If instruction `m` can be
 * followed by instruction `n` (either by jump or fall-through),
 * then there will be an edge `(m,n)` in the graph.
 *
 */
class FlowGraph : public Graph {
  virtual std::unordered_set<std::string> &def(Node &n) = 0;
  virtual std::unordered_set<std::string> &use(Node &n) = 0;
  virtual bool is_move(Node &n) = 0;
  void print(std::ostream &out);
};

} // namespace eta::graph

#endif