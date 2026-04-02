#ifndef __G_GRAPH_
#define __G_GRAPH_

#include <iostream>
#include <list>
#include <algorithm>
#include <memory>
#include <unordered_map>
#include <concepts>
#include "node.hpp"

namespace eta::graph {

template <typename T>
concept Printable = requires(T t) {
    { t.to_string() } -> std::same_as<std::string>;
};


/**
 * Graph abstract data type.
 * Nodes do not carry the data themselves. The relationship
 * between a node and its representation must be kept
 * seperately.
 * 
 * It is basically an adjacency list that looks like this:
 *              bucket
 * [preds] <-- [node1] --> [succs]
 * [preds] <-- [node2] --> [succs]
 * [preds] <-- [node3] --> [succs]
 * 
 * where adjacent nodes (pred and succ) are stored in each node.
 */
class Graph{
friend class Node;
private:
    int nodecount = 0;
    std::vector<std::unique_ptr<Node>> nodes_;

public:
    Graph() = default;
    const std::vector<std::unique_ptr<Node>>& nodes() const { return nodes_; } //only for view
    
    /* Creates a new node and returns pointer for observation only. */
    Node* newNode();
    void add_edge(Node& from, Node& to);
    void remove_edge(Node& from, Node& to);

    /** 
     * Prints this graph to an output stream.
     */
    template <Printable T>
    void print(std::ostream& out, const std::unordered_map<Node*, T*>& map){
        out << "digraph G {\n";
        out << "    node [shape=box];\n\n";

        for(const auto& node_ptr : nodes_){
            Node* current = node_ptr.get();
            out << "    node" << current->key_;
            auto it = map.find(current);
            if(it != map.end() && it->second != nullptr) {
                out << " [label=\"Block " << current->key_ << "\\n"
                    << it->second->to_string() << "\"]";
            } else {
                out << " [label=\"Start" << "\\n\"]";
            }
            out << ";\n";
            
            for (Node* succ : current->succs_) { //edges
                out << "    node" << current->key_ << " -> node" << succ->key_ << ";\n";
            }
        }

        out << "}\n";
    }

private:
    /* Checks if a node belongs to this graph.*/
    void check(Node& n);

};

}

#endif