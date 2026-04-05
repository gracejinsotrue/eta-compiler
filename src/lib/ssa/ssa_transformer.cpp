#include "ssa_transformer.hpp"
#include "backend-utils/def_use_visitor.hpp"
#include "backend-utils/fresh_gen.hpp"
#include <deque>
#include <stack>
#include <unordered_set>
#include <functional>

#ifndef NDEBUG
    #define BLOCK_CHECK(b) (b)->check();    
    #define SSA_CHECK(g) SSATransformer::validate_ssa(g);                                       
#else
  #define BLOCK_CHECK(b) ((void)0)
  #define SSA_CHECK(g) ((void)0)
#endif

namespace eta::ssa{
using StmList = std::list<std::unique_ptr<ir::Stmt>>;


void SSATransformer::validate_ssa(std::list<std::unique_ptr<canon::BasicBlock>>& blocks) {
    std::unordered_map<std::string, ir::Stmt*> def_map;
    util::DefUseVisitor collector;

    //for all statements:
    for (auto& block : blocks) {
        for (auto& stmt_ptr : block->stmts()) {
            ir::Stmt* stmt = stmt_ptr.get();
            auto [defs, uses] = collector.get_def_use(*stmt);

            for (const std::string& var : defs) {
                // The Core SSA Requirement:
                if (def_map.count(var) > 0) {
                    std::cerr << "SSA Violation: Variable '" << var << "' defined multiple times.\n";
                    std::cerr << "First def: " << def_map[var]->to_string() << "\n";
                    std::cerr << "Second def: " << stmt->to_string() << "\n";
                    assert(false && "SSA Multiple Definition Check Failed");
                }
                def_map[var] = stmt;
            }
        }
    }
}


SSATransformer::SSATransformer() {};

//TODO: maybe improve this somehow.
std::unordered_map<std::string, NodeSet> SSATransformer::compute_defsites(graph::BlockFlowGraph& g){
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
void SSATransformer::insert_phi_functions(graph::BlockFlowGraph& graph, DominatorTree& dom){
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
                    std::vector<std::unique_ptr<ir::Expr>> vars;
                    vars.reserve(y->pred().size());

                    for (size_t i = 0; i < y->pred().size(); ++i) {
                        vars.push_back(ir::Temp::make(var));
                    }

                    auto it = std::next(block->begin());
                    block->insert(it, std::make_unique<ir::Phi>(var, std::move(vars)));

                    BLOCK_CHECK(block);

                    A_phi[var].insert(y);

                    if(!graph.def(*y).contains(var)){
                        worklist.push_back(y);
                    }
                }
            }
        }
    }

    graph.update_def_use();
}

static std::unordered_set<std::string> get_all_variables(graph::BlockFlowGraph& graph){
    std::unordered_set<std::string> all_vars;
    for(auto& node : graph.nodes()){
        BasicBlock* block = graph.get_block(*node.get());
        for(auto& stm : block->stmts()){
            util::DefUseVisitor collector;
            auto [def, use] = collector.get_def_use(*stm);
            all_vars.merge(std::move(def));
            //all_vars.merge(std::move(use));
        }
    }
    return all_vars;
}


//See Algorithm 19.7 in Appel.
void SSATransformer::rename_variables(graph::BlockFlowGraph& graph, DominatorTree& dom){
    std::unordered_set<std::string> all_variables = get_all_variables(graph); //contains all variables
    std::unordered_map<std::string, int> count;
    std::unordered_map<std::string, std::stack<int>> stack;

    for(auto& var : all_variables){
        stack[var].push(0);
    }

    //need std::function so we can recurse.
    std::function<void(Node*)> rename = [&](Node* n) -> void{
        //save a copy of defs in this block for the last for loop.
        std::vector<std::string> local_defs;

        //for each statement that is not phi function in node n:
        for(auto& stmt : graph.get_block(*n)->stmts()){
            ir::Stmt* stmt_ptr = stmt.get();
            util::DefUseVisitor collector;
            util::RenameVisitor renamer;
            auto [def, use] = collector.get_def_use(*stmt_ptr);

            if(!stmt_ptr->is_phi()){
                for(std::string x : use){
                    if(stack.count(x) > 0 && !stack[x].empty()){
                        int i = stack[x].top();
                        renamer.rename(x, x + "_" + std::to_string(i), *stmt_ptr, false);
                    }
                }
            }

            for(std::string a : def){ //note that phi defines, but not uses, technically.
                local_defs.push_back(a);

                count[a]++;
                int i = count[a];
                stack[a].push(i);
                renamer.rename(a, a + "_" + std::to_string(i), *stmt_ptr, true);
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
            for(auto& stmt : block_Y->stmts()){
                if(stmt->is_label()) continue;
                if(!stmt->is_phi()) break;
                ir::Phi* phi = stmt->get_phi();
                auto& expr = phi->vars_[j];
                std::string a = expr->get_temp()->name(); 
                //nullptr exception possible, but not at this stage.
                if (stack.count(a) > 0 && !stack[a].empty()) {
                    int i = stack[a].top();
                    phi->vars_.at(j)->get_temp()->change_name(a + "_" + std::to_string(i));
                    //important: note that this implies phi.variables[j] associates with preds[j].
                    //important for unphi-ing after ssa.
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
    
    graph.update_def_use();
}

void SSATransformer::split_edges(graph::BlockFlowGraph& graph, BlockList& blocks){
    std::vector<std::pair<Node*, Node*>> critical_edges;

    // 1. Identify critical edges: u has >1 succ AND v has >1 pred
    for (auto& node_ptr : graph.nodes()) {
        Node* u = node_ptr.get();
        if (u->succ().size() > 1) {
            for (Node* v : u->succ()) {
                if (v->pred().size() > 1) {
                    critical_edges.push_back({u, v});
                }
            }
        }
    }

    // 2. Split them
    // u->v becomes u -> z -> v
    for (auto& [u, v] : critical_edges) {
        std::string v_label = graph.get_block(*v)->label();
        std::string z_label = VarGen::make_label();
        auto z_block = std::make_unique<BasicBlock>();
        z_block->set_label(z_label);
        
        // The new block just jumps to the original destination
        // "split: z->v"
        z_block->push_back(std::make_unique<ir::Label>(z_label));
        z_block->push_back(ir::Jump::make((ir::Name::make(v_label))));

        Node* z = graph.new_node(*z_block);
        blocks.push_back(std::move(z_block));

        graph.remove_edge(*u, *v);
        graph.add_edge(*u, *z);
        graph.add_edge(*z, *v);

        // Change cjump labels.
        // at u: cjump(e, t, f) becomes cjump(e, split, f) or cjump(e, t, split).
        if(auto* term = graph.get_block(*u)->get_terminator()){
            if(auto cjump = term->get_cjump()){
                if(cjump->label_t() == v_label){
                    cjump->change_label_t(z_label);
                } else {
                    cjump->change_label_f(z_label);
                }
            } else if (auto* jump = term->get_jump()){
                jump->set_dest(ir::Name::make(z_label));
            }
        } else {
            // probably not required for pre-block SSA.
            // The block had NO terminator at all (pure fall-through).
            // We must append an explicit JUMP to the split block.
            graph.get_block(*u)->push_back(
                ir::Jump::make(ir::Name::make(z_label))
            );
        }
    }

    for(auto& bb: blocks){
        BLOCK_CHECK(bb);
    }
    graph.update_def_use();
}

void SSATransformer::transform(graph::BlockFlowGraph& graph, BlockList& blocks){
    split_edges(graph, blocks);
    dom_ = DominatorTree(graph);
    insert_phi_functions(graph, dom_);
    rename_variables(graph, dom_);
}

void SSATransformer::un_phi(graph::BlockFlowGraph& graph){
    // for each node, and for each phi in it,
    // insert move instruction to its predecessor based on index.
    // Then, delete phi from block in the end.
    for(auto& node : graph.nodes()){
        BasicBlock* block = graph.get_block(*node);
        BLOCK_CHECK(block);
        for(auto& stm : block->stmts()){
            if(!stm->is_phi()) continue;
            ir::Phi* phi = stm->get_phi();
            auto& preds = node->pred();
            for(size_t i = 0; i < preds.size(); i++){
                //notice how preds[i] corresponds to phi's ith operand.
                BasicBlock* pred_block = graph.get_block(*preds[i]);
                std::unique_ptr<ir::Expr> operand;
                auto& var = phi->vars_[i];
                if (var->is_temp()) {
                    operand = ir::Temp::make(var->get_temp()->name());
                } else if (var->is_const()) {
                    operand = ir::Const::make(var->get_const()->value());
                } else {
                    throw std::runtime_error("Unexpected phi operand type during unphi");
                }
                auto ir_move = ir::Move::make(ir::Temp::make(phi->dest_), std::move(operand));
                if(pred_block->has_terminator()){
                    auto it = std::prev(pred_block->end());
                    pred_block->insert(it, std::move(ir_move));
                } else {
                    pred_block->push_back(std::move(ir_move));
                }
            }
        }
    }

    for(auto& node : graph.nodes()){
        BasicBlock* block = graph.get_block(*node);
        auto it = block->begin();
        while (it != block->end()) {
            if ((*it)->is_phi()) {
                it = block->erase(it); 
            } else {
                ++it;
            }
        }
    }

    graph.update_def_use();
}

void SSATransformer::print_dom(std::ofstream& out){
    dom_.print_tree(out);
}

void SSATransformer::print_frontier(std::ofstream& out){
    dom_.print_frontiers(out);
}
}