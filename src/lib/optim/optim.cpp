#include "optim.hpp"
#include "backend-utils/def_use_visitor.hpp"
#include "subsitutor.hpp"
#include "ssa/ssa_transformer.hpp"
#include <deque>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>
#include <cassert>

#ifndef NDEBUG
    #define BLOCK_CHECK(b) (b)->check();    
    #define SSA_CHECK(g) ssa::SSATransformer::validate_ssa(g);                                       
#else
  #define BLOCK_CHECK(b) ((void)0)
  #define SSA_CHECK(g) ((void)0)
#endif

namespace eta::optim {

using StmList = std::list<ir::Stmt*>;

static std::unordered_set<std::string> get_all_variables(BlockList& blocks){
    std::unordered_set<std::string> all_vars;
    for(auto& bb : blocks){
        for(auto& stm : bb->stmts()){
            util::DefUseVisitor collector;
            auto [def, use] = collector.get_def_use(*stm);
            all_vars.merge(std::move(def));
            //all_vars.merge(std::move(use));
        }
    }
    return all_vars;
}

using Sites = std::unordered_map<std::string, std::unordered_set<ir::Stmt*>>;
/* Returns [defsites, usesites].*/
//Todo: temporary O(n)
static std::pair<Sites, Sites> get_sites(BlockList& blocks, std::unordered_set<ir::Stmt*> dead_set){
    std::unordered_map<std::string, std::unordered_set<ir::Stmt*>> defsites;
    std::unordered_map<std::string, std::unordered_set<ir::Stmt*>> usesites;
        for(auto& bb : blocks){
        for(auto& stm : bb->stmts()){
            if(dead_set.contains(stm.get())) continue;
            util::DefUseVisitor collector;
            auto [def, use] = collector.get_def_use(*stm);
            for(auto& d : def) defsites[d].insert(stm.get());
            for(auto& u : use) usesites[u].insert(stm.get());
        }
    }

    return {defsites, usesites};
}


/* This is a simple heuristic. */
//TODO: perhaps mem in source is not pure, but we need visitor for that.
static bool is_pure(ir::Stmt& stm){
    if(stm.is_phi()) return true;
    if(!stm.is_move()) return false;
    if(!(stm.get_move()->dest().is_temp())) return false;
    return true;
}

/* Idea:
 * Delete statement if:
 *  1. It defines some variable v.
 *  2. The variable has no other uses.
 *  3. The statement itself has no side effect.
 * 
 * While some v has no uses and its def statement has no side effects:
 *  delete that def statement.
*/
void dead_code_elimination(graph::BlockFlowGraph& graph, BlockList& blocks){
    SSA_CHECK(blocks);

    auto all = get_all_variables(blocks);
    std::deque<std::string> W( //avoid copy
        std::make_move_iterator(all.begin()),
        std::make_move_iterator(all.end())
    );

    util::DefUseVisitor collector;
    std::unordered_set<ir::Stmt *> dead_set;
    auto [defsite, usesite] = get_sites(blocks, dead_set);

    while(!W.empty()){
        std::string v = W.front();
        W.pop_front();
        if(usesite[v].empty()){
            if(defsite[v].empty()) continue;
            ir::Stmt* def_stmt = *defsite[v].begin();
            if (dead_set.count(def_stmt)) continue;
            if(is_pure(*def_stmt)){
                auto [_, uses] = collector.get_def_use(*def_stmt); //save used variables
                dead_set.insert(def_stmt);
                defsite[v].erase(def_stmt);
                for(std::string x : uses){
                    usesite[x].erase(def_stmt);
                    //(def_stmt->use_map_[x]);
                    W.push_back(x);
                }
            }
        }
    }

    //remove dead statements
    for (auto& bb : blocks) {
        auto& stmts = bb->give_stmt();
        for (auto it = stmts.begin(); it != stmts.end(); ) {
            if (dead_set.count(it->get())) {
                it = stmts.erase(it);
            } else {
                ++it;
            }
        }
    }

    graph.update_def_use();
}



/* TODO:: BROKEN when I add copy propagation. */
void simple_const_propagation(graph::BlockFlowGraph& graph, BlockList& blocks){
    util::Substitutor subtor;
    util::RenameVisitor renamer;
    std::unordered_set<ir::Stmt *> dead_set;

    auto [defsite, usesite] = get_sites(blocks, dead_set);

    std::deque<ir::Stmt*> worklist; //initially all statements
    for(auto& bb : blocks){
        for(auto& stm : bb->stmts()){
            worklist.push_back(stm.get());
        }
    }

    while(!worklist.empty()){
        ir::Stmt* stm = worklist.front();
        worklist.pop_front();
        if (!stm || dead_set.count(stm)) continue;
        if(ir::Phi* phi = stm->get_phi()){
            //S is v ← φ(c,c,...,c) for some constant c
            //maybe able to save computation by saving progress in phi node itself.
            auto& operands = phi->vars_;
            if (!phi->vars_.empty() && operands.front()->is_const()) {
                uint64_t expected = phi->vars_.front()->get_const()->value();
                bool all_same_const = std::all_of(
                    phi->vars_.begin() + 1, 
                    phi->vars_.end(), 
                    [expected](const auto& v) {
                        return v->is_const() && v->get_const()->value() == expected;
                    }
                );

                if (all_same_const) {
                    // replace S by v ← c
                    // simulate by marking phi as dead and insert new move before it.
                    auto new_stmt = ir::Move::make(
                        ir::Temp::make(phi->dest_), 
                        ir::Const::make(expected)
                    );
                    auto& stmts = phi->parent().give_stmt();
                    auto it = phi->get_pos();
                    auto inserted = stmts.insert(it, std::move(new_stmt));
                    worklist.push_back(inserted->get());
                    dead_set.insert(phi);
                }
            }
        } else if (ir::Move* m = stm->get_move()){
            if(m->dest().is_mem()) continue; //skip mem
            if(m->source().is_const()){ //const propagation
                if(ir::Temp* tmp = m->dest().get_temp()){ //probably safe to just cast, but why not.
                    uint64_t con = m->source().get_const()->value();
                    dead_set.insert(stm);
                    for(auto* user : usesite[tmp->name()]){
                        if(!user || dead_set.count(user)) continue;
                        subtor.substitute(*user, tmp->name(), con);
                        worklist.push_back(user);
                    }
                }
                //TODO: FIX THIS *******************
            } else if (m->source().is_temp()){ //copy propagation
                if(ir::Temp* tmp = m->dest().get_temp()){
                    std::string con = m->source().get_temp()->name();
                    dead_set.insert(stm);
                    for(auto* user : usesite[tmp->name()]){
                        if(!user || dead_set.count(user)) continue;
                        renamer.rename(tmp->name(), con, *user, false);
                        worklist.push_back(user);
                    }
                }
            }
        }
    }


    //remove dead sets
    for (auto& bb : blocks) {
        auto& stmts = bb->give_stmt();
        for (auto it = stmts.begin(); it != stmts.end(); ) {
            if (dead_set.count(it->get())) {
                it = stmts.erase(it);
            } else {
                ++it;
            }
        }
    }
    graph.update_def_use();
}

}