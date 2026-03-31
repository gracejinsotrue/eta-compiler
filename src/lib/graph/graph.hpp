#ifndef __G_GRAPH_
#define __G_GRAPH_

#include <iostream>
#include <list>
#include <algorithm>

/**
 * Graph abstract data type.
 */
namespace eta::graph {
class Node;

class Graph{
public:
    int nodecount = 0;
    std::list<Node *> nodes_, last_;

    Graph();
    const std::list<Node *>& nodes() const { return nodes_; }
    Node* newNode();
    void add_edge(Node& from, Node& to);
    void remove_edge(Node& from, Node& to);
    void print(std::ostream& out);

private:
    void check(Node& n);
};

}

#endif