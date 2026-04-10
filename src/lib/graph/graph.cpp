#include "graph.hpp"
#include "node.hpp"

#include <exception>

namespace eta::graph {

/* Helper function to check membership. Note O(n). */
static bool in_list(const Node &a, const std::vector<Node *> &list) {
  return std::find(list.begin(), list.end(), &a) != list.end();
}

Node *Graph::newNode() {
  auto uniq = std::make_unique<Node>(*this);
  Node *raw = uniq.get();
  nodes_.push_back(std::move(uniq));
  return raw;
};

void Graph::check(Node &n) {
  if (n.graph_ != this) {
    throw std::runtime_error("Graph using nodes from the wrong graph");
  }
};

void Graph::add_edge(Node &from, Node &to) {
  check(from);
  check(to);
  if (from.goes_to(to))
    return; // prevent duplicate edge
  to.preds_.push_back(&from);
  from.succs_.push_back(&to);
}

void Graph::remove_edge(Node &from, Node &to) {
  check(from);
  check(to);
  // TODO: in_list takes O(n), so perhaps there is a faster way to check
  // membership, or use different data structure.
  if (!in_list(from, to.preds_))
    throw std::runtime_error(
        "Graph.remove_edge tried removing nonexistent edge");
  if (!in_list(to, from.succs_))
    throw std::runtime_error(
        "Graph.remove_edge tried removing nonexistent edge");
  std::erase(to.preds_, &from);
  std::erase(from.succs_, &to);
}

} // namespace eta::graph