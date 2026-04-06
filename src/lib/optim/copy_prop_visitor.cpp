#include "copy_prop_visitor.hpp"
#include "backend-utils/def_use_visitor.hpp"
#include "backend-utils/renamer.hpp"
#include "backend-utils/subsitutor.hpp"


namespace eta::optim{
using namespace eta::ir::node_factory;
using namespace eta::ir;

void Propagator::visit(Phi &phi) {
    auto& operands = phi.vars_;
    if (!phi.vars_.empty() && operands.front()->is_const()) {
        uint64_t expected = phi.vars_.front()->get_const()->value();
        bool all_same_const = std::all_of(
            phi.vars_.begin() + 1, 
            phi.vars_.end(), 
            [expected](const auto& v) {
                return v->is_const() && v->get_const()->value() == expected;
            }
        );

        if (all_same_const) {
            // replace S by v ← c
            // simulate by marking phi as dead and insert new move before it.
            auto new_stmt = ir::Move::make(
                ir::Temp::make(phi.dest_), 
                ir::Const::make(expected)
            );
            //keep the old one alive in memory.
            auto inserted = phi.parent().insert(phi.get_pos(), std::move(new_stmt));
            worklist_.push_back(inserted->get());
            dead_set_.insert(&phi);

            // std::cout << stnode.to_string() << " phi const "<< std::endl;
        }
    }
    else if(operands.size() == 1 && operands.front()->is_temp()){ // x ← φ(y)
        //copy propagation for phi with single operand.

        std::string dst = phi.dest_;
        std::string src = operands.front()->get_temp()->name();
        dead_set_.insert(&phi);
        // std::cout << stnode.to_string() << " phi prop "<< std::endl;
        for(auto* user : usesite_[dst]){
            if(!user || dead_set_.count(user)) continue;
            util::RenameVisitor renamer; //reset internal fields.
            renamer.rename(dst, src, *user, false);
            usesite_[src].insert(user);
            worklist_.push_back(user);
        }

        if (dst != src){
            usesite_[dst].clear();
        }
    }
};


void Propagator::visit(Move &node) {
    ir::Expr& src = node.source();
    ir::Expr& dst = node.dest();
    if(!dst.is_temp()) return; //skip mem
    if(dst.get_temp()->is_special()) return;
    if(src.is_const()){ //const propagation
        ir::Temp* tmp = dst.get_temp();
        uint64_t con = src.get_const()->value();
        dead_set_.insert(&node);

        // std::cout << stnode.to_string() << " Const prop "<< std::endl;

        for(auto* user : usesite_[tmp->name()]){
            if(!user || dead_set_.count(user)) continue;
            util::Substitutor subtor;
            subtor.substitute(*user, tmp->name(), con);
            worklist_.push_back(user);
        }
    }
    else if (src.is_temp()){
        if(src.get_temp()->is_special()) return;
        //copy propagation. ignore RV and ARG?
        ir::Temp* tmp = dst.get_temp();
        std::string src_name = src.get_temp()->name();
        dead_set_.insert(&node);

        // std::cout << stnode.to_string() << " Copy prop "<< std::endl;
        // std::cout << std::to_string(src.get_temp()->is_special()) << "source special" << std::endl;
        // std::cout << std::to_string(dst.get_temp()->is_special()) << "dest special" << std::endl;

        for(auto* user : usesite_[tmp->name()]){
            if(!user || dead_set_.count(user)) continue;
            util::RenameVisitor renamer; //reset internal fields.
            renamer.rename(tmp->name(), src_name, *user, false);
            usesite_[src_name].insert(user);
            worklist_.push_back(user);
        }
        if (tmp->name() != src_name){
            usesite_[tmp->name()].clear();
        }
    } 
    else if(dst.is_temp() && src.is_binop()){ //constant folding
        ir::BinOp* binop = src.get_binop();
        auto op = binop->op_type();
        auto& left = binop->left();
        auto& right = binop->right();

        if(left.is_const() && right.is_const()){
            std::string dst_name = dst.get_temp()->name();
            auto folded = fold_binop(op, left.get_const()->value(), right.get_const()->value());

            auto new_stmt = ir::Move::make(ir::Temp::make(dst_name), std::move(folded));
            auto inserted = node.parent().insert(node.get_pos(), std::move(new_stmt));
            worklist_.push_back(inserted->get());
            dead_set_.insert(&node);

            // std::cout << stnode.to_string() << " const fold "<< std::endl;

        }
    }
};


void Propagator::visit(CJump &cjump) {
    auto& guard = cjump.test();
    if(!guard.is_binop()) return;

    ir::BinOp* binop = guard.get_binop();
    auto op = binop->op_type();
    auto& left = binop->left();
    auto& right = binop->right();

    if(left.is_const() && right.is_const()){
        auto folded = fold_binop(op, left.get_const()->value(), right.get_const()->value());

        if(ir::Const* cons = folded->get_const()){
            size_t parity = cons->value();
            auto tlabel = cjump.label_t();
            auto flabel = cjump.label_f().value();
            auto& this_block = cjump.parent();
            if(parity == 1){ //keep the true branch and remove false
                //remove edge and adjust phi function
                graph::Node* this_node = graph_.get_node(this_block);
                graph::Node* successor = graph_.get_node(flabel);
                auto& preds = successor->pred();

                std::optional<size_t> arg_idx;
                auto it = std::find(preds.begin(), preds.end(), this_node);
                if (it != preds.end()) {
                    arg_idx = std::distance(preds.begin(), it);
                }


                if(!arg_idx.has_value()) { throw std::runtime_error("This node's is somehow not in successor's predecssor list"); }

                for(auto* phi : graph_.get_block(*successor)->phi_functions()){
                    phi->drop(arg_idx.value()); //this resizes vector, but remove_edge also resizes, so we are fine.
                }
                graph_.remove_edge(*this_node, *successor);

                auto new_stmt = ir::Jump::make(ir::Name::make(tlabel));
                auto inserted = cjump.parent().insert(cjump.get_pos(), std::move(new_stmt));
                worklist_.push_back(inserted->get());
                dead_set_.insert(&cjump);
                
            } else if(parity == 0){ //keep the false branch and remove true
                graph::Node* this_node = graph_.get_node(this_block);
                graph::Node* successor = graph_.get_node(tlabel);
                auto& preds = successor->pred();

                std::optional<size_t> arg_idx;
                auto it = std::find(preds.begin(), preds.end(), this_node);
                if (it != preds.end()) {
                    arg_idx = std::distance(preds.begin(), it);
                }

                if(!arg_idx.has_value()) { throw std::runtime_error("This node's is somehow not in successor's predecssor list"); }

                for(auto* phi : graph_.get_block(*successor)->phi_functions()){
                    phi->drop(arg_idx.value()); //this resizes vector, but remove_edge also resizes, so we are fine.
                }
                graph_.remove_edge(*this_node, *successor);

                auto new_stmt = ir::Jump::make(ir::Name::make(flabel));
                auto inserted = cjump.parent().insert(cjump.get_pos(), std::move(new_stmt));
                worklist_.push_back(inserted->get());  
                dead_set_.insert(&cjump);
            } else {
                std::runtime_error("CJump elimination failed as parity is number other than 0 or 1: " + parity);
            }
        }
    }
};


std::pair<DefSite, UseSite> Propagator::get_sites(BlockList& blocks){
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

std::unique_ptr<ir::Expr> Propagator::fold_binop(ir::OpType op, size_t l, size_t r) {
    size_t result;
    switch (op) {
        //straightforward 
    case ir::OpType::ADD:
        result = l + r;
        break;
    case ir::OpType::SUB:
        result = l - r;
        break;
    case ir::OpType::MUL:
        result = l * r;
        break;
    case ir::OpType::HMUL: {
        __int128 sl = static_cast<__int128>(static_cast<int64_t>(l));
        __int128 sr = static_cast<__int128>(static_cast<int64_t>(r));
        result = static_cast<uint64_t>(static_cast<__uint128_t>(sl * sr) >> 64);
        break;
    }
    case ir::OpType::DIV:
        if (r == 0) {
            return ir::BinOp::make(ir::OpType::DIV, ir::Temp::make("_cf_divzero"), ir::Const::make(0));
        }
        if (static_cast<int64_t>(l) == INT64_MIN && static_cast<int64_t>(r) == -1) {
        result = l;
        } else {
        result = static_cast<uint64_t>(static_cast<int64_t>(l) / static_cast<int64_t>(r));
        }
        break;
    case ir::OpType::MOD:
        if (r == 0) {
            return ir::BinOp::make(ir::OpType::MOD, ir::Temp::make("_cf_divzero"), ir::Const::make(0));
        }
        if (static_cast<int64_t>(l) == INT64_MIN && static_cast<int64_t>(r) == -1) {
        result = 0;
        } else {
        result = static_cast<uint64_t>(static_cast<int64_t>(l) % static_cast<int64_t>(r));
        }
        break;
    case ir::OpType::AND:
        result = l & r;
        break;
    case ir::OpType::OR:
        result = l | r;
        break;
    case ir::OpType::XOR:
        result = l ^ r;
        break;
    case ir::OpType::LSHIFT:
        if (r >= 64) return ir::BinOp::make(ir::OpType::LSHIFT, ir::Const::make(l), ir::Const::make(r));
        result = l << r;
        break;
    case ir::OpType::RSHIFT:
        if (r < 64) result = l >> r;
        break;
    case ir::OpType::ARSHIFT:
        if (r >= 64) return ir::BinOp::make(ir::OpType::RSHIFT, ir::Const::make(l), ir::Const::make(r));
        result = l >> r;
        break;
    case ir::OpType::EQ:
        result = (l == r) ? 1 : 0;
        break;
    case ir::OpType::NEQ:
        result = (l != r) ? 1 : 0;
        break;
    case ir::OpType::LT:
        result = (static_cast<int64_t>(l) < static_cast<int64_t>(r)) ? 1 : 0;
        break;
    case ir::OpType::ULT:
        result = (l < r) ? 1 : 0;
        break;
    case ir::OpType::GT:
        result = (static_cast<int64_t>(l) > static_cast<int64_t>(r)) ? 1 : 0;
        break;
    case ir::OpType::LEQ:
        result = (static_cast<int64_t>(l) <= static_cast<int64_t>(r)) ? 1 : 0;
        break;
    case ir::OpType::GEQ:
        result = (static_cast<int64_t>(l) >= static_cast<int64_t>(r)) ? 1 : 0;
        break;
    default:
        throw std::runtime_error("Unsupported OpType");
    }
    return ir::Const::make(result);
}


// void Propagator::visit(Const &node) {};
// void Propagator::visit(Temp &node) {};
// void Propagator::visit(Mem &node) {};
// void Propagator::visit(Name &node) {};
// void Propagator::visit(BinOp &node) {};
// void Propagator::visit(ESeq &node) {};
// void Propagator::visit(ECall &node) {};
// void Propagator::visit(ExpStmt &node) {};
// void Propagator::visit(Jump &node) {};
// void Propagator::visit(Label &node) {};
// void Propagator::visit(Return &node) {};
// void Propagator::visit(Return2 &node) {};
// void Propagator::visit(SSeq &node) {};
// void Propagator::visit(SCall &node) {};

}