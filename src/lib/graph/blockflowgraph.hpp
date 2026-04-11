#ifndef __G_BFG__
#define __G_BFG__

#include "backend-utils/fresh_gen.hpp"
#include "canon/basicblock.hpp"
#include "graph/flowgraph.hpp"
#include "graph/graph.hpp"
#include "graph/node.hpp"
#include "ir/ir.hpp"
#include <exception>
#include <list>
#include <unordered_map>
#include <unordered_set>

namespace eta::graph {
using eta::canon::BasicBlock;
using eta::graph::Node;
using StmList = std::list<ir::Stmt *>;
using BlockList = std::list<std::unique_ptr<canon::BasicBlock>>;

/**
 * `BlockFlowGraph` is a control flow graph where each node is a Basic Block.
 * The relationship between a node and a basic block is kept as a
 * hashtable.
 */
class BlockFlowGraph : public graph::FlowGraph {
private:
  std::unordered_map<Node *, BasicBlock *> node_to_block_;
  std::unordered_map<BasicBlock *, Node *> block_to_node_;
  std::unordered_map<temp::Label, Node *> label_to_node_;
  std::unordered_map<Node *, std::unordered_set<temp::Temp>> defs_;
  std::unordered_map<Node *, std::unordered_set<temp::Temp>> uses_;
  Node *start_;

public:
  BlockFlowGraph(BlockList &blocks);
  std::unordered_set<temp::Temp> &def(Node &n) override;
  std::unordered_set<temp::Temp> &use(Node &n) override;

  /* `is_move` is not implemented because each node is a block. */
  bool is_move(Node &n) override { throw std::runtime_error("Unimplemented"); };

  /* Registers a new node to this graph and returns its address. */
  Node *new_node(BasicBlock &block);

  /* Returns the address of the node that represents the entry of this control
   * flow graph. */
  Node *get_start() const { return start_; }

  /* Returns the address of the block representing a node. */
  BasicBlock *get_block(Node &n) { return node_to_block_.at(&n); }
  Node *get_node(BasicBlock &b) { return block_to_node_.at(&b); }
  Node *get_node(temp::Label label) { return label_to_node_.at(label); }

  /* Updates the def and use sets for each block. O(n)*/
  void update_def_use();

  void print(std::ostream &out);
};

} // namespace eta::graph

#endif