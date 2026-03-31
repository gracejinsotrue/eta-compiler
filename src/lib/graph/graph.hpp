#ifndef __G_GRAPH_
#define __G_GRAPH_

#include <iostream>
#include <list>
#include <algorithm>
#include <memory>

/**
 * Graph abstract data type.
 */
namespace eta::graph {
class Node;

class Graph{
friend class Node;
public:
    int nodecount = 0;
    std::list<std::unique_ptr<Node>> nodes_;

    Graph();
    const std::list<std::unique_ptr<Node>>& nodes() const { return nodes_; } //only for view
    
    /* Creates a new node and returns pointer for observation only. */
    Node* newNode();
    void add_edge(Node& from, Node& to);
    void remove_edge(Node& from, Node& to);
    void print(std::ostream& out);

private:
    void check(Node& n);
};

}

#endif