#include "dead_code_eliminator.hpp"
#include "backend-utils/def_use_visitor.hpp"
#include "backend-utils/renamer.hpp"
#include "backend-utils/subsitutor.hpp"

namespace eta::optim{

void DeadCodeEliminator::visit(Move &node) {
    ir::Expr& dst = node.dest();
    ir::Expr& src = node.source();

    if(dst.is_mem()) return;
    if(dst.get_temp()->is_special()) return;
    if(src.is_temp() && src.get_temp()->is_special()) return;

    util::DefUseVisitor collector;
    auto [_, uses] = collector.get_def_use(node); //save used variables
    dead_set_.insert(&node);
    defsite_.erase(current_var_);
    for(std::string x : uses){
        usesite_[x].erase(&node);
        worklist_.push_back(x);
    }
};

void DeadCodeEliminator::visit(Phi &node) {
    util::DefUseVisitor collector;
    auto [_, uses] = collector.get_def_use(node); //save used variables
    dead_set_.insert(&node);
    defsite_.erase(current_var_);
    for(std::string x : uses){
        usesite_[x].erase(&node);
        worklist_.push_back(x);
    }
};



std::unordered_set<std::string> DeadCodeEliminator::get_all_variables(BlockList& blocks){
    std::unordered_set<std::string> all_vars;
    for(auto& bb : blocks){
        for(auto& stm : bb->stmts()){
            util::DefUseVisitor collector;
            auto [def, use] = collector.get_def_use(*stm);
            all_vars.merge(std::move(def));
        }
    }
    return all_vars;
}


std::pair<DefSite, UseSite> DeadCodeEliminator::get_sites(BlockList& blocks){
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


}