#include "ssa_converter.hpp"
#include <fstream>

namespace eta::ssa {

using NodeSet = std::unordered_set<Node*>;



DominatorTree::Ordering DominatorTree::compute_ordering(graph::BlockFlowGraph& g) {
    Ordering result;
    std::unordered_set<Node*> visited;
    
    // We will build the postorder list first
    std::vector<Node*> postorder;
    
    // Recursive DFS helper
    auto dfs = [&](auto& self, Node* n) -> void {
        visited.insert(n);
        
        // 1. Visit all successors first
        // (Assuming your graph has a way to get successors, like g.succs(n))
        for (Node* succ : n->succ()) { 
            if (visited.find(succ) == visited.end()) {
                self(self, succ);
            }
        }
        
        // 2. Add to list AFTER visiting all successors (This makes it Postorder)
        postorder.push_back(n);
    };

    // Start the DFS from the entry point of your graph
    dfs(dfs, g.start());

    // 3. Assign Postorder IDs 
    // The first node added has ID 0, the next has ID 1, etc.
    for (size_t i = 0; i < postorder.size(); ++i) {
        result.postorder_id[postorder[i]] = i;
    }

    // 4. Reverse the list to get Reverse Postorder (RPO)
    result.rpo_nodes = postorder;
    std::reverse(result.rpo_nodes.begin(), result.rpo_nodes.end());

    return result;
}


//Cooper-harvey-kennedy "The Engineered Algorithm"
//https://www.cs.tufts.edu/~nr/cs257/archive/keith-cooper/dom14.pdf
std::unordered_map<Node*, Node*> DominatorTree::idom(graph::BlockFlowGraph& g){
    Ordering rpo = compute_ordering(g);
    std::unordered_map<Node*, Node*> doms;

    auto intersect = [&](Node* b1, Node* b2) -> Node* {
        auto finger1 = b1;
        auto finger2 = b2;

        while(finger1 != finger2){
            while(rpo.postorder_id[finger1] < rpo.postorder_id[finger2]){
                finger1 = doms[finger1];
            };
            while(rpo.postorder_id[finger2] < rpo.postorder_id[finger1]){
                finger2 = doms[finger2];
            }
        }

        return finger1;
    };



    doms[g.start()] = g.start();
    bool changed = true;
    while(changed){
        changed = false;
        for(auto& curr : rpo.rpo_nodes){
            if(curr == g.start()) continue; //skip start node
            Node* new_idom = nullptr;
            Node* first_processed_pred = nullptr;
            //new_idom = first processed predecessor of curr.
            for(auto& p : curr->pred()){
                if(doms.count(p) > 0){
                    first_processed_pred = p;
                    new_idom = first_processed_pred;
                    break;
                }
            }

            //for all other predecessors that have been calculated
            for(auto& p : curr->pred()){
                if(p == first_processed_pred) continue;
                if(doms.count(p) > 0){
                    new_idom = intersect(p, new_idom);
                }
            }

            if(doms[curr] != new_idom){
                doms[curr] = new_idom;
                changed = true;
            }
        }
    }

    return doms;
};


DominatorTree::DominatorTree(graph::BlockFlowGraph& g) : graph_(&g) {
    start_ = g.start();
    doms_ = std::move(idom(g));
};


void DominatorTree::print(std::ofstream& out) {
    if (!out.is_open()) return;

    out << "digraph DominatorTree {\n";
    out << "    node [shape=box]; // Optional: makes blocks look more like blocks\n";

    // 1. Explicitly style the start node so it's labeled "START"
    if (start_ != nullptr) {
        out << "    \"" << start_->to_string() << "\" [label=\"START\", shape=circle, color=blue, style=bold];\n";
    }

    // 2. Print the edges
    for (const auto& [node, idom] : doms_) {
        // Skip self-loops at the root
        if (node != idom && idom != nullptr) {
            out << "    \"" << idom->to_string() << "\" -> \"" << node->to_string() << "\";\n";
        }
    }

    out << "}\n";
    out.close();
}
}