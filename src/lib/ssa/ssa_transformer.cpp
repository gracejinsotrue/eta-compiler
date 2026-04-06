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

            if(!dynamic_cast<ir::Phi*>(stmt.get())){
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
                if(dynamic_cast<ir::Label*>(stmt.get())) continue;
                if(!dynamic_cast<ir::Phi*>(stmt.get())) break;
                if(ir::Phi* phi = dynamic_cast<ir::Phi*>(stmt.get())){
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
            if(auto cjump = dynamic_cast<ir::CJump*>(term)){
                if(cjump->label_t() == v_label){
                    cjump->change_label_t(z_label);
                } else {
                    cjump->change_label_f(z_label);
                }
            } else if (auto* jump = dynamic_cast<ir::Jump*>(term)){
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

/**
 * This function removes phi functions and appends move statements in the block's predecessors.
 * There are some tricky edge cases, which breaks unphi with copy propagation (i think).
 * In particular, when there are more than one phi functions, we cannot naively insert
 * moves to predecessors because they might create dependencies.
 * 
 * For example, suppose we have a ← 𝜙(b) and b ← 𝜙(c). These can be translated into two:
 * a ← b then b ← c, or b ← c then a ← b.
 * The values held by the temporaries are different in the two scenarios.
 * This is called the "Swap Problem".
 * 
 * To fix this, we need to order the moves so that read comes before any writes.
 * So, in the above example, the first scenario is correct because a reads b before
 * c overwrites b.
 * 
 * We can use topological sort on dependency graph of moves, and break cycle when
 * necessary by introducing new temporaries.
 * 
 * G(V,E): V = move nodes, E = (m1, m2) if m2.dst = m1.src. i.e., "m1 uses m2's dst"
 * By topologically sorting, we are ordering moves from one with no incoming edges.
 * No incoming edge means no moves use its dst, which means safe to emit.
 * 
 * When there is cycle, we have to break using temporary.
*/
void SSATransformer::un_phi(graph::BlockFlowGraph& graph){
    // for each node, and for each phi in it,
    // insert move instruction to its predecessor based on index.
    // Then, delete phi from block in the end.
    for(auto& node : graph.nodes()){
        BasicBlock* block = graph.get_block(*node);
        BLOCK_CHECK(block);

        std::vector<ir::Phi*> phis;
        for (auto& stm : block->give_stmt()) {
            if(dynamic_cast<ir::Label*>(stm.get())) continue;
            if (!dynamic_cast<ir::Phi*>(stm.get())) break; //assume block invariant.
            phis.push_back(dynamic_cast<ir::Phi*>(stm.get()));
        }

        auto& preds = node->pred();

        for(size_t i = 0; i < preds.size(); i++){ //for each predecessor of this block:
            //notice how preds[i] corresponds to phi's ith operand.
            BasicBlock* pred_block = graph.get_block(*preds[i]);

            std::vector<std::pair<std::string, std::unique_ptr<ir::Expr>>> pending_moves;

            for (auto* phi : phis) { //translate phi to move stmts.
                std::unique_ptr<ir::Expr> dst = ir::Temp::make(phi->dest_);
                std::unique_ptr<ir::Expr> src; //construct src in move(dst, src).
                auto& var = phi->vars_[i];

                if (var->is_temp()) {
                    src = ir::Temp::make(var->get_temp()->name());
                } else if (var->is_const()) {
                    src = ir::Const::make(var->get_const()->value());
                } else {
                    throw std::runtime_error("Unexpected phi operand type during unphi");
                }

                pending_moves.push_back({phi->dest_, std::move(src)});
            }

            std::vector<std::unique_ptr<ir::Stmt>> move_stmts;

            // Process moves until the pending list is empty
            while (!pending_moves.empty()) {
                bool made_progress = false;

                // Step 1: Find a move that is safe to emit
                for (auto it = pending_moves.begin(); it != pending_moves.end(); ++it) {
                    bool dest_is_read_by_others = false;

                    for (auto other = pending_moves.begin(); other != pending_moves.end(); ++other) {
                        if (it == other) continue;
                        // Check if 'other' reads 'it's destination
                        if (other->second->is_temp() && 
                            other->second->get_temp()->name() == it->first) {
                            dest_is_read_by_others = true;
                            break;
                        }
                    }

                    if (!dest_is_read_by_others) {
                        // Safe! Nobody else needs the old value of this destination.
                        move_stmts.push_back(ir::Move::make(
                            ir::Temp::make(it->first), 
                            std::move(it->second)
                        ));
                        pending_moves.erase(it);
                        made_progress = true;
                        break; // Restart the while loop with the smaller set
                    }
                }

                // Step 2: Handle Cycles (The true Swap Problem)
                if (!made_progress && !pending_moves.empty()) {
                    // We are stuck in a cycle (e.g., a <- b, b <- a). 
                    // Pop the last move and break the cycle with a temp.
                    auto cycle_move = std::move(pending_moves.back());
                    pending_moves.pop_back();

                    auto tmp = VarGen::make_temp();

                    // Safely store the source value into a temp
                    move_stmts.push_back(ir::Move::make(
                        ir::Temp::make(tmp), 
                        std::move(cycle_move.second)
                    ));

                    // Put the move back, but now it reads from the safe temp
                    pending_moves.push_back({
                        cycle_move.first, 
                        ir::Temp::make(tmp)
                    });
                }
            }

            // Insert into the block...
            auto it = pred_block->has_terminator() && !pred_block->give_stmt().empty()
                ? std::prev(pred_block->end())
                : pred_block->end();

            pred_block->give_stmt().insert(it, std::make_move_iterator(move_stmts.begin()), std::make_move_iterator(move_stmts.end()));
        }
    }

    for(auto& node : graph.nodes()){
        BasicBlock* block = graph.get_block(*node);
        auto it = block->begin();
        while (it != block->end()) {
            if(dynamic_cast<ir::Phi*>((*it).get())){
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