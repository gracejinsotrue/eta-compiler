#include "ssa_converter.hpp"
#include "graph/def_use_visitor.hpp"
#include "renamer.hpp"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <deque>
#include <stack>
#include <functional>

namespace eta::ssa {

using NodeSet = std::unordered_set<Node*>;

std::unordered_map<std::string, NodeSet> compute_defsites(graph::BlockFlowGraph& g){
    std::unordered_map<std::string, NodeSet> result;
    for(auto& node_ptr : g.nodes()){
        Node* n = node_ptr.get();

        for(const std::string& var : g.def(*n)){
            result[var].insert(n);
        }
    }

    return result;
}

//See Algorithm 19.6 in Appel.
//note: A_orig[n] in textbook is same as g.def(n) in my implemenetation.
static void insert_phi_functions(graph::BlockFlowGraph& graph, DominatorTree& dom){
    //A_phi[a] = set of nodes that must have phi-functions for variable a.
    std::unordered_map<std::string, NodeSet> A_phi;
    std::unordered_map<std::string, NodeSet> defsites = compute_defsites(graph);

    for(auto& [var, site] : defsites){
        std::deque<Node*> worklist(site.begin(), site.end());
        while(!worklist.empty()){
            Node* n = worklist.front();
            worklist.pop_front();
            for(auto y : dom.get_frontiers()[n]){
                if(!A_phi[var].contains(y)){
                    //insert a <- phi(a,a,...,a,a) at the top of block Y.
                    //where there are as many a as Y's predecessors.
                    auto block = graph.get_block(*y);
                    std::vector<std::string> vars{y->pred().size(), var};
                    block->phi_nodes.emplace_back(canon::PhiNode(var, std::move(vars)));

                    A_phi[var].insert(y);

                    if(!graph.def(*y).contains(var)){
                        worklist.push_back(y);
                    }
                }
            }
        }
    }
}

//See Algorithm 19.7 in Appel.
static void rename_variables(graph::BlockFlowGraph& graph, DominatorTree& dom){
    std::unordered_map<std::string, NodeSet> defsites = compute_defsites(graph); //contains all variables
    std::unordered_map<std::string, int> count;
    std::unordered_map<std::string, std::stack<int>> stack;

    for(auto& [var, _] : defsites){
        stack[var].push(0);
    }

    //need std::function so we can recurse. 
    std::function<void(Node*)> rename = [&](Node* n) -> void{
        //save a copy of defs in this block for the last for loop.
        std::vector<std::string> local_defs;

        //additional for loop because we keep phi nodes in a separate vector in basic block.
        for(auto& phi : graph.get_block(*n)->phi_nodes){
            std::string a = phi.dest;
            local_defs.push_back(a);
            count[a]++;
            int i = count[a];
            stack[a].push(i);
            phi.dest = a + "_" + std::to_string(i);
        }

        //for each statement that is not phi function in node n:
        for(auto& stmt : graph.get_block(*n)->stmts){
            ir::Stmt* stmt_ptr = stmt.get();
            graph::DefUseVisitor collector;
            ssa::RenameVisitor renamer;
            auto [def, use] = collector.get_def_use(*stmt_ptr);

            for(std::string x : use){
                if(stack.count(x) > 0 && !stack[x].empty()){
                    int i = stack[x].top();
                    renamer.rename(x, x + "_" + std::to_string(i), *stmt_ptr);
                }
            }

            for(std::string a : def){
                local_defs.push_back(a);

                count[a]++;
                int i = count[a];
                stack[a].push(i);
                renamer.rename(a, a + "_" + std::to_string(i), *stmt_ptr);
            }
        }

        for (Node* Y : n->succ()) {
            //"Suppose n is the jth predecessor of Y": perhaps improve this.
            // Might be a source of bug later??
            size_t j = 0;
            const auto& preds = Y->pred();
            for (; j < preds.size(); ++j) {
                if (preds[j] == n) {
                    break;
                }
            }

            assert(j < preds.size() && "CFG structural error: n is not a predecessor of Y");

            auto block_Y = graph.get_block(*Y);
            for(auto& phi : block_Y->phi_nodes){
                std::string a = phi.variables[j];
                if (stack.count(a) > 0 && !stack[a].empty()) {
                    int i = stack[a].top();
                    phi.variables.at(j) = a + "_" + std::to_string(i);
                }
            }
        }

        for(auto child : dom.succ(*n)){
            rename(child);
        }

        for(const std::string& a : local_defs){
            stack[a].pop();
        }
    };

    rename(dom.get_start());
}

void convert_to_ssa(graph::BlockFlowGraph& graph, DominatorTree& dom){
    insert_phi_functions(graph, dom);
    rename_variables(graph, dom);
    graph.update_def_use();
};


}