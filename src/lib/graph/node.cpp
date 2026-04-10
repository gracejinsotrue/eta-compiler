#include "node.hpp"
#include "graph.hpp"

namespace eta::graph {

/* Helper function to check membership. Note O(n). */
static bool in_list(const Node &a, const std::vector<Node *> &list) {
  return std::find(list.begin(), list.end(), &a) != list.end();
}

Node::Node(Graph &g) : graph_(&g) { key_ = ++g.nodecount; };

std::vector<Node *> Node::adj() {
  std::vector<Node *> result = succs_;
  result.insert(result.end(), preds_.begin(), preds_.end());
  return result;
}

int Node::in_degree() { return pred().size(); }
int Node::out_degree() { return succ().size(); }
int Node::degree() { return in_degree() + out_degree(); }

bool Node::goes_to(Node &n) { return in_list(n, succ()); }

bool Node::comes_from(Node &n) { return in_list(n, pred()); }

bool Node::adj_to(Node &n) { return goes_to(n) || comes_from(n); }

std::string Node::to_string() { return std::to_string(key_); }

} // namespace eta::graph