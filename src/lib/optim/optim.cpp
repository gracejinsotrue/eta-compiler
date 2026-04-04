#include "optim.hpp"
#include "graph/def_use_visitor.hpp"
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
            graph::DefUseVisitor collector;
            auto [def, use] = collector.get_def_use(*stm);
            all_vars.merge(std::move(def));
            //all_vars.merge(std::move(use));
        }
    }
    return all_vars;
}

static std::pair<std::unordered_map<std::string, StmList>,
    std::unordered_map<std::string, StmList>> get_sites(BlockList& blocks){

    std::unordered_map<std::string, StmList> usesite;
    std::unordered_map<std::string, StmList> defsite;
    for(auto& bb : blocks){
        for(auto& stm : bb->stmts()){
            graph::DefUseVisitor collector;
            auto [defs , uses] = collector.get_def_use(*stm);
            for(auto& u : uses) usesite[u].push_back(stm.get());
            for(auto& d : defs) defsite[d].push_back(stm.get());
        }
    }
    return {defsite, usesite};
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
void dead_code_elimination(graph::BlockFlowGraph& graph){
    SSA_CHECK(graph);
    BlockList& blocks = graph.blocks();

    auto all = get_all_variables(blocks);
    std::deque<std::string> W( //avoid copy
        std::make_move_iterator(all.begin()),
        std::make_move_iterator(all.end())
    );


    auto [def, use] = get_sites(blocks);
    //it took so many hours to just realize that get_sites returns [use, def]
    //instead of [def, use] sigh..

    graph::DefUseVisitor collector;

    while(!W.empty()){
        std::string v = W.front();
        W.pop_front();
        if(use[v].empty()){
            // std::cout << "use " << v << " emtpy" << std::endl;
            if (def[v].empty()) continue;
            ir::Stmt* def_stmt = def[v].front();
            if (def[v].size() != 1) {
                throw std::runtime_error( "Multiple def sites for " + v);
            }
            if(is_pure(*def_stmt)){
                auto [_, uses] = collector.get_def_use(*def_stmt); //save used variables
                //TODO: this remove is O(n)
                // for(auto& block : blocks){
                //     block->stmts.remove_if([&](std::unique_ptr<ir::Stmt>& s){ return s.get() == def_stmt;});
                // }
                def_stmt->detach();
                def[v].pop_front();
                for(std::string x : uses){
                    //TODO: this remove is O(n)
                    use[x].remove_if([&](ir::Stmt* s){ return s == def_stmt;});
                    W.push_back(x);
                }
            }
        }
    }

    graph.update_def_use();
}


void simple_const_propagation(graph::BlockFlowGraph& graph){
    BlockList& blocks = graph.blocks(); //make sure this is reference
    Substitutor subtor;

    auto[def, use] = get_sites(blocks);

    std::deque<ir::Stmt*> worklist; //initially all statements
    for(auto& bb : blocks){
        for(auto& stm : bb->stmts()){
            worklist.push_back(stm.get());
        }
    }

    while(!worklist.empty()){
        ir::Stmt* stm = worklist.front();
        worklist.pop_front();

        if(auto* phi = stm->get_phi()){
            //S is v ← φ(c,c,...,c) for some constant c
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
                    //replace S by v ← c
                }
            }
        } else if (stm->is_move()){
            ir::Move* m = stm->get_move();
            if(!m->source().is_const()) continue;
            if(ir::Temp* v = m->dest().get_temp()){ //skips mem dest.
                // delete stm from the program.
                uint64_t c = m->source().get_const()->value();
                for(auto* T : use[v->name()]){
                    subtor.substitute(*T, v->name(), c);
                    worklist.push_back(T);
                }
            }
        }
    }
    graph.update_def_use();
}

}