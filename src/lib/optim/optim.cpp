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

using UseSite = std::unordered_map<std::string, std::unordered_set<ir::Stmt*>>;
using DefSite = std::unordered_map<std::string, ir::Stmt*>;
/* Returns [defsites, usesites].*/
//Todo: temporary O(n)
static std::pair<DefSite, UseSite> get_sites(BlockList& blocks){
    DefSite defsite;
    UseSite usesites;
        for(auto& bb : blocks){
        for(auto& stm : bb->stmts()){
            util::DefUseVisitor collector;
            auto [def, use] = collector.get_def_use(*stm);
            if(def.size() > 1) throw std::runtime_error("not in ssa form");
            for(auto& d : def) defsite[d] = stm.get();
            for(auto& u : use) usesites[u].insert(stm.get());
        }
    }

    return {defsite, usesites};
}


/* This is a simple heuristic. */
static bool is_pure(ir::Stmt& stm){
    if(stm.is_phi()) return true;
    if(!stm.is_move()) return false;
    if(auto* m = stm.get_move()){
        ir::Expr& dst = m->dest();
        ir::Expr& src = m->source();
        if(dst.is_mem()) return false;
        if(dst.get_temp()->is_special()) return false;
        if(src.is_temp() && src.get_temp()->is_special()) return false;
    }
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

    std::unordered_set<ir::Stmt *> dead_set;
    auto [defsite, usesite] = get_sites(blocks);

    while(!W.empty()){
        std::string v = W.front();
        W.pop_front();
        if(usesite[v].empty()){
            if(!defsite.contains(v)) continue;
            ir::Stmt* def_stmt = defsite[v];
            if (dead_set.count(def_stmt)) continue;
            if(is_pure(*def_stmt)){
                util::DefUseVisitor collector;
                auto [_, uses] = collector.get_def_use(*def_stmt); //save used variables
                dead_set.insert(def_stmt);
                defsite.erase(v);
                for(std::string x : uses){
                    usesite[x].erase(def_stmt);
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
    std::unordered_set<ir::Stmt *> dead_set;

    auto [defsite, usesite] = get_sites(blocks);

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
                    //keep the old one alive in memory.
                    auto inserted = stmts.insert(it, std::move(new_stmt));
                    worklist.push_back(inserted->get());
                    dead_set.insert(phi);
                }
            }
        } else if (ir::Move* m = stm->get_move()){
            ir::Expr& src = m->source();
            ir::Expr& dst = m->dest();
            if(!dst.is_temp()) continue; //skip mem
            if(dst.get_temp()->is_special()) continue;
            if(src.is_const()){ //const propagation
                ir::Temp* tmp = dst.get_temp();
                uint64_t con = src.get_const()->value();
                dead_set.insert(stm);
                for(auto* user : usesite[tmp->name()]){
                    if(!user || dead_set.count(user)) continue;
                    util::Substitutor subtor;
                    subtor.substitute(*user, tmp->name(), con);
                    //usesite[tmp->name()].erase(user);
                    worklist.push_back(user);
                }
                //copy propagation
            } else if (src.is_temp() && !src.get_temp()->is_special()){ //ignore RV and ARG
                ir::Temp* tmp = dst.get_temp();
                std::string src_name = src.get_temp()->name();
                dead_set.insert(stm);
                for(auto* user : usesite[tmp->name()]){
                    if(!user || dead_set.count(user)) continue;
                    util::RenameVisitor renamer; //reset internal fields.
                    renamer.rename(tmp->name(), src_name, *user, false);
                    usesite[src_name].insert(user);
                    worklist.push_back(user);
                }
                if (tmp->name() != src_name){
                    usesite[tmp->name()].clear();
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