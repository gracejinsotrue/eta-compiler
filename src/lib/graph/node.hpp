#ifndef __G_NODE_
#define __G_NODE_

#include <list>
#include <string>

namespace eta::graph {
class Graph;

/**
 * An abstract node in a graph.
 * Actual content of this node is stored and kept by a Hashtable from Node to T*.
 * 
 * The reason for using list instead of vector is that we might need
 * to modify the container while iterating through it.
 */
class Node {
friend class Graph;

private:
    int key_;

public:
    Graph* graph_;

    std::list<Node*> succs_;
    std::list<Node*> preds_;

    Node(Graph& g);

    const std::list<Node*>& succ() const { return succs_; }
    const std::list<Node*>& pred() const { return preds_; }
    
    /* Returns a list of nodes adjacent to `this`.*/
    std::list<Node*> adj();
    int in_degree();
    int out_degree();
    int degree();
    bool goes_to(Node& n);
    bool comes_from(Node& n);
    bool adj_to(Node& n);
    std::string to_string();
};

}

#endif

/**
 * Side note:
    Information associated with the nodes For a flow graph, we want to associate some use and def information with
each node in the graph. Then the liveness-analysis algorithm will also want to remember live-in and live-out
information at each node. We could make room in the Node class to store all of this information. This would work
well and would be quite efficient. However, it may not be very modular. Eventually we may want to do other
analyses on flow graphs, which remember other kinds of information about each node. We may not want to modify
the data structure (which is a widely used interface) for each new analysis.
Instead of storing the information in the nodes, a more modular approach is to say that a graph is a graph, and that a
flow graph is a graph along with separately packaged auxiliary information (tables, or functions mapping nodes to
whatever). Similarly, a dataflow algorithm on a graph does not need to modify dataflow information in the nodes, but
modifies its own privately held mappings.
There may be a trade-off here between efficiency and modularity, since it may be faster to keep the information in
the nodes, accessible by a simple pointer-traversal instead of a hash-table or search-tree lookup.
(Appel 10.10)
 */