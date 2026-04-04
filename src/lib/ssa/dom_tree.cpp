#include "dom_tree.hpp"
#include <fstream>
#include <iomanip>


namespace eta::ssa {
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
    dfs(dfs, g.get_start());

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
            while(rpo.postorder_id.at(finger1) < rpo.postorder_id.at(finger2)){
                finger1 = doms.at(finger1);
            }
            while(rpo.postorder_id.at(finger2) < rpo.postorder_id.at(finger1)){
                finger2 = doms.at(finger2);
            }
        }

        return finger1;
    };



    doms[g.get_start()] = g.get_start();
    bool changed = true;
    while(changed){
        changed = false;
        for(auto& curr : rpo.rpo_nodes){
            if(curr == g.get_start()) continue; //skip start node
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
    start_ = g.get_start();
    idom_ = std::move(idom(g));
    std::unordered_map<Node*, NodeSet> inverse;
    for(auto& [child, parent] : idom_){
        if (child != parent && parent != nullptr) {
            inverse[parent].insert(child);
        }
    }
    inverse_idom_ = std::move(inverse);

    compute_df(*start_);
};

//See Appel page 440.
void DominatorTree::compute_df(Node& n){
    std::unordered_set<Node *> S;
    for(auto succ : n.succ()){
        if(idom_[succ] != &n){
            S.insert(succ);
        }
    }

    for(auto c : inverse_idom_[&n]){
        compute_df(*c);
        for(auto w : df_[c]){
            if(idom_[w] != &n){
                S.insert(w);
            }
        }
    }

    df_[&n] = std::move(S);
}

void DominatorTree::print_tree(std::ofstream& out) {
    if (!out.is_open()) return;

    out << "digraph DominatorTree {\n";
    out << "    node [shape=box]; // Optional: makes blocks look more like blocks\n";

    // 2. Print the edges
    for (const auto& [node, idom] : idom_) {
        // Skip self-loops at the root
        if (node != idom && idom != nullptr) {
            out << "    \"" << idom->to_string() << "\" -> \"" << node->to_string() << "\";\n";
        }
    }

    out << "}\n";
    out.close();
}

void DominatorTree::print_frontiers(std::ofstream& out){
    std::vector<Node*> sorted;
    for(auto const& [node, _] : df_){
        sorted.push_back(node);
    }

    std::sort(sorted.begin(), sorted.end(), 
        [](Node* a, Node* b) { return a->key() < b->key();});

    // Table Header
    out << std::left << std::setw(20) << "Node" 
        << "| Dominance Frontier (DF)" << std::endl;
    out << std::string(20, '-') << "|" << std::string(30, '-') << std::endl;

    for (const auto& node: sorted) {
        // Format the set: { n1 n2 n3 }
        std::stringstream ss;
        ss << "{ ";
        for (Node* f : df_[node]) {
            ss << f->to_string() << " ";
        }
        ss << "}";

        // Print the row
        out << std::left << std::setw(20) << node->to_string() 
            << "| " << ss.str() << std::endl;
    }

    out<<std::endl;
}
};