// #include "optim.hpp"
// #include "backend-utils/def_use_visitor.hpp"
// #include "subsitutor.hpp"
// #include "ssa/ssa_transformer.hpp"
// #include <deque>
// #include <unordered_set>
// #include <unordered_map>
// #include <algorithm>
// #include <cassert>

// #ifndef NDEBUG
//     #define BLOCK_CHECK(b) (b)->check();
//     #define SSA_CHECK(g) ssa::SSATransformer::validate_ssa(g);
// #else
//   #define BLOCK_CHECK(b) ((void)0)
//   #define SSA_CHECK(g) ((void)0)
// #endif

// namespace eta::optim {

// using StmList = std::list<ir::Stmt*>;

// static std::unordered_set<std::string> get_all_variables(BlockList& blocks){
//     std::unordered_set<std::string> all_vars;
//     for(auto& bb : blocks){
//         for(auto& stm : bb->stmts()){
//             util::DefUseVisitor collector;
//             auto [def, use] = collector.get_def_use(*stm);
//             all_vars.merge(std::move(def));
//             //all_vars.merge(std::move(use));
//         }
//     }
//     return all_vars;
// }

// using UseSite = std::unordered_map<std::string,
// std::unordered_set<ir::Stmt*>>; using DefSite =
// std::unordered_map<std::string, ir::Stmt*>;
// /* Returns [defsites, usesites].*/
// //Todo: temporary O(n)
// static std::pair<DefSite, UseSite> get_sites(BlockList& blocks){
//     DefSite defsite;
//     UseSite usesites;
//         for(auto& bb : blocks){
//         for(auto& stm : bb->stmts()){
//             util::DefUseVisitor collector;
//             auto [def, use] = collector.get_def_use(*stm);
//             if(def.size() > 1) throw std::runtime_error("not in ssa form");
//             for(auto& d : def) defsite[d] = stm.get();
//             for(auto& u : use) usesites[u].insert(stm.get());
//         }
//     }

//     return {defsite, usesites};
// }

// /* This is a simple heuristic. */
// static bool is_pure(ir::Stmt& stm){
//     if(stm.is_phi()) return true;
//     if(!stm.is_move()) return false;
//     if(auto* m = stm.get_move()){
//         ir::Expr& dst = m->dest();
//         ir::Expr& src = m->source();
//         if(dst.is_mem()) return false;
//         if(dst.get_temp()->is_special()) return false;
//         if(src.is_temp() && src.get_temp()->is_special()) return false;
//     }
//     return true;
// }

// /* Idea:
//  * Delete statement if:
//  *  1. It defines some variable v.
//  *  2. The variable has no other uses.
//  *  3. The statement itself has no side effect.
//  *
//  * While some v has no uses and its def statement has no side effects:
//  *  delete that def statement.
// */
// void dead_code_elimination(graph::BlockFlowGraph& graph, BlockList& blocks){
//     SSA_CHECK(blocks);

//     auto all = get_all_variables(blocks);
//     std::deque<std::string> W( //avoid copy
//         std::make_move_iterator(all.begin()),
//         std::make_move_iterator(all.end())
//     );

//     std::unordered_set<ir::Stmt *> dead_set;
//     auto [defsite, usesite] = get_sites(blocks);

//     while(!W.empty()){
//         std::string v = W.front();
//         W.pop_front();
//         if(usesite[v].empty()){
//             if(!defsite.contains(v)) continue;
//             ir::Stmt* def_stmt = defsite[v];
//             if (dead_set.count(def_stmt)) continue;
//             if(is_pure(*def_stmt)){
//                 util::DefUseVisitor collector;
//                 auto [_, uses] = collector.get_def_use(*def_stmt); //save
//                 used variables dead_set.insert(def_stmt); defsite.erase(v);
//                 for(std::string x : uses){
//                     usesite[x].erase(def_stmt);
//                     W.push_back(x);
//                 }
//             }
//         }
//     }

//     //remove dead statements
//     for (auto& bb : blocks) {
//         auto& stmts = bb->give_stmt();
//         for (auto it = stmts.begin(); it != stmts.end(); ) {
//             if (dead_set.count(it->get())) {
//                 it = stmts.erase(it);
//             } else {
//                 ++it;
//             }
//         }
//     }

//     graph.update_def_use();
// }

// static std::unique_ptr<ir::Expr> fold_binop(ir::OpType op, size_t l, size_t
// r) {
//     size_t result;
//     switch (op) {
//         //straightforward
//     case ir::OpType::ADD:
//         result = l + r;
//         break;
//     case ir::OpType::SUB:
//         result = l - r;
//         break;
//     case ir::OpType::MUL:
//         result = l * r;
//         break;
//     case ir::OpType::HMUL: {
//         __int128 sl = static_cast<__int128>(static_cast<int64_t>(l));
//         __int128 sr = static_cast<__int128>(static_cast<int64_t>(r));
//         result = static_cast<uint64_t>(static_cast<__uint128_t>(sl * sr) >>
//         64); break;
//     }
//     case ir::OpType::DIV:
//         if (r == 0) {
//             return ir::BinOp::make(ir::OpType::DIV,
//             ir::Temp::make("_cf_divzero"), ir::Const::make(0));
//         }
//         if (static_cast<int64_t>(l) == INT64_MIN && static_cast<int64_t>(r)
//         == -1) { result = l; } else { result =
//         static_cast<uint64_t>(static_cast<int64_t>(l) /
//         static_cast<int64_t>(r));
//         }
//         break;
//     case ir::OpType::MOD:
//         if (r == 0) {
//             return ir::BinOp::make(ir::OpType::MOD,
//             ir::Temp::make("_cf_divzero"), ir::Const::make(0));
//         }
//         if (static_cast<int64_t>(l) == INT64_MIN && static_cast<int64_t>(r)
//         == -1) { result = 0; } else { result =
//         static_cast<uint64_t>(static_cast<int64_t>(l) %
//         static_cast<int64_t>(r));
//         }
//         break;
//     case ir::OpType::AND:
//         result = l & r;
//         break;
//     case ir::OpType::OR:
//         result = l | r;
//         break;
//     case ir::OpType::XOR:
//         result = l ^ r;
//         break;
//     case ir::OpType::LSHIFT:
//         if (r < 64) result = l << r;
//         break;
//     case ir::OpType::RSHIFT:
//         if (r < 64) result = l >> r;
//         break;
//     case ir::OpType::ARSHIFT:
//         if (r < 64) result = static_cast<uint64_t>(static_cast<int64_t>(l) >>
//         r); break;
//     case ir::OpType::EQ:
//         result = (l == r) ? 1 : 0;
//         break;
//     case ir::OpType::NEQ:
//         result = (l != r) ? 1 : 0;
//         break;
//     case ir::OpType::LT:
//         result = (static_cast<int64_t>(l) < static_cast<int64_t>(r)) ? 1 : 0;
//         break;
//     case ir::OpType::ULT:
//         result = (l < r) ? 1 : 0;
//         break;
//     case ir::OpType::GT:
//         result = (static_cast<int64_t>(l) > static_cast<int64_t>(r)) ? 1 : 0;
//         break;
//     case ir::OpType::LEQ:
//         result = (static_cast<int64_t>(l) <= static_cast<int64_t>(r)) ? 1 :
//         0; break;
//     case ir::OpType::GEQ:
//         result = (static_cast<int64_t>(l) >= static_cast<int64_t>(r)) ? 1 :
//         0; break;
//     default:
//         throw std::runtime_error("Unsupported OpType");
//     }
//     return ir::Const::make(result);
// }

// // void copy_const_propagation(graph::BlockFlowGraph& graph, BlockList&
// blocks){
// //     std::unordered_set<ir::Stmt *> dead_set;

// //     auto [defsite, usesite] = get_sites(blocks);

// //     std::deque<ir::Stmt*> worklist; //initially all statements
// //     for(auto& bb : blocks){
// //         for(auto& stm : bb->stmts()){
// //             worklist.push_back(stm.get());
// //         }
// //     }

// //     while(!worklist.empty()){
// //         ir::Stmt* stm = worklist.front();
// //         worklist.pop_front();
// //         if (!stm || dead_set.count(stm)) continue;
// //         if(ir::Phi* phi = stm->get_phi()){ //const propagation
// //             //S is v ← φ(c,c,...,c) for some constant c
// //             //maybe able to save computation by saving progress in phi
// node itself.
// //             auto& operands = phi->vars_;
// //             if (!phi->vars_.empty() && operands.front()->is_const()) {
// //                 uint64_t expected =
// phi->vars_.front()->get_const()->value();
// //                 bool all_same_const = std::all_of(
// //                     phi->vars_.begin() + 1,
// //                     phi->vars_.end(),
// //                     [expected](const auto& v) {
// //                         return v->is_const() && v->get_const()->value() ==
// expected;
// //                     }
// //                 );

// //                 if (all_same_const) {
// //                     // replace S by v ← c
// //                     // simulate by marking phi as dead and insert new move
// before it.
// //                     auto new_stmt = ir::Move::make(
// //                         ir::Temp::make(phi->dest_),
// //                         ir::Const::make(expected)
// //                     );
// //                     //keep the old one alive in memory.
// //                     auto inserted = stm->parent().insert(stm->get_pos(),
// std::move(new_stmt));
// //                     worklist.push_back(inserted->get());
// //                     dead_set.insert(phi);

// //                     // std::cout << stm->to_string() << " phi const "<<
// std::endl;
// //                 }
// //             }
// //             else if(operands.size() == 1 && operands.front()->is_temp()){
// // x ← φ(y)
// //                 //copy propagation for phi with single operand.

// //                 std::string dst = phi->dest_;
// //                 std::string src = operands.front()->get_temp()->name();
// //                 dead_set.insert(stm);
// //                 // std::cout << stm->to_string() << " phi prop "<<
// std::endl;
// //                 for(auto* user : usesite[dst]){
// //                     if(!user || dead_set.count(user)) continue;
// //                     util::RenameVisitor renamer; //reset internal fields.
// //                     renamer.rename(dst, src, *user, false);
// //                     usesite[src].insert(user);
// //                     worklist.push_back(user);
// //                 }

// //                 if (dst != src){
// //                     usesite[dst].clear();
// //                 }

// //             }
// //         } else if (ir::Move* m = stm->get_move()){
// //             ir::Expr& src = m->source();
// //             ir::Expr& dst = m->dest();
// //             if(!dst.is_temp()) continue; //skip mem
// //             if(dst.get_temp()->is_special()) continue;
// //             if(src.is_const()){ //const propagation
// //                 ir::Temp* tmp = dst.get_temp();
// //                 uint64_t con = src.get_const()->value();
// //                 dead_set.insert(stm);

// //                 // std::cout << stm->to_string() << " Const prop "<<
// std::endl;

// //                 for(auto* user : usesite[tmp->name()]){
// //                     if(!user || dead_set.count(user)) continue;
// //                     util::Substitutor subtor;
// //                     subtor.substitute(*user, tmp->name(), con);
// //                     worklist.push_back(user);
// //                 }
// //             }
// //             else if (src.is_temp()){
// //                 if(src.get_temp()->is_special()) continue;
// //                 //copy propagation. ignore RV and ARG?
// //                 ir::Temp* tmp = dst.get_temp();
// //                 std::string src_name = src.get_temp()->name();
// //                 dead_set.insert(stm);

// //                 // std::cout << stm->to_string() << " Copy prop "<<
// std::endl;
// //                 // std::cout <<
// std::to_string(src.get_temp()->is_special()) << "source special" <<
// std::endl;
// //                 // std::cout <<
// std::to_string(dst.get_temp()->is_special()) << "dest special" << std::endl;

// //                 for(auto* user : usesite[tmp->name()]){
// //                     if(!user || dead_set.count(user)) continue;
// //                     util::RenameVisitor renamer; //reset internal fields.
// //                     renamer.rename(tmp->name(), src_name, *user, false);
// //                     usesite[src_name].insert(user);
// //                     worklist.push_back(user);
// //                 }
// //                 if (tmp->name() != src_name){
// //                     usesite[tmp->name()].clear();
// //                 }
// //             }
// //             else if(dst.is_temp() && src.is_binop()){ //constant folding
// //                 ir::BinOp* binop = src.get_binop();
// //                 auto op = binop->op_type();
// //                 auto& left = binop->left();
// //                 auto& right = binop->right();

// //                 if(left.is_const() && right.is_const()){
// //                     std::string dst_name = dst.get_temp()->name();
// //                     auto folded = fold_binop(op,
// left.get_const()->value(), right.get_const()->value());

// //                     auto new_stmt =
// ir::Move::make(ir::Temp::make(dst_name), std::move(folded));
// //                     auto inserted = stm->parent().insert(stm->get_pos(),
// std::move(new_stmt));
// //                     worklist.push_back(inserted->get());
// //                     dead_set.insert(stm);

// //                     // std::cout << stm->to_string() << " const fold "<<
// std::endl;

// //                 }
// //             }
// //         }
// //         else if(ir::CJump* cjump = stm->get_cjump()){ //constant
// conditions
// //             auto& guard = cjump->test();
// //             if(!guard.is_binop()) continue;

// //             ir::BinOp* binop = guard.get_binop();
// //             auto op = binop->op_type();
// //             auto& left = binop->left();
// //             auto& right = binop->right();

// //             if(left.is_const() && right.is_const()){
// //                 auto folded = fold_binop(op, left.get_const()->value(),
// right.get_const()->value());

// //                 if(ir::Const* cons = folded->get_const()){
// //                     size_t parity = cons->value();
// //                     auto tlabel = cjump->label_t();
// //                     auto flabel = cjump->label_f().value();
// //                     auto& this_block = cjump->parent();
// //                     if(parity == 1){ //keep the true branch and remove
// false
// //                         //remove edge and adjust phi function
// //                         graph::Node* this_node =
// graph.get_node(this_block);
// //                         graph::Node* successor = graph.get_node(flabel);
// //                         auto& preds = successor->pred();

// //                         std::optional<size_t> arg_idx;
// //                         auto it = std::find(preds.begin(), preds.end(),
// this_node);
// //                         if (it != preds.end()) {
// //                             arg_idx = std::distance(preds.begin(), it);
// //                         }

// //                         if(!arg_idx.has_value()) { throw
// std::runtime_error("This node's is somehow not in successor's predecssor
// list"); }

// //                         for(auto* phi :
// graph.get_block(*successor)->phi_functions()){
// //                             phi->drop(arg_idx.value()); //this resizes
// vector, but remove_edge also resizes, so we are fine.
// //                         }
// //                         graph.remove_edge(*this_node, *successor);

// //                         auto new_stmt =
// ir::Jump::make(ir::Name::make(tlabel));
// //                         auto inserted =
// stm->parent().insert(stm->get_pos(), std::move(new_stmt));
// //                         worklist.push_back(inserted->get());
// //                         dead_set.insert(stm);

// //                     } else if(parity == 0){ //keep the false branch and
// remove true
// //                         graph::Node* this_node =
// graph.get_node(this_block);
// //                         graph::Node* successor = graph.get_node(tlabel);
// //                         auto& preds = successor->pred();

// //                         std::optional<size_t> arg_idx;
// //                         auto it = std::find(preds.begin(), preds.end(),
// this_node);
// //                         if (it != preds.end()) {
// //                             arg_idx = std::distance(preds.begin(), it);
// //                         }

// //                         if(!arg_idx.has_value()) { throw
// std::runtime_error("This node's is somehow not in successor's predecssor
// list"); }

// //                         for(auto* phi :
// graph.get_block(*successor)->phi_functions()){
// //                             phi->drop(arg_idx.value()); //this resizes
// vector, but remove_edge also resizes, so we are fine.
// //                         }
// //                         graph.remove_edge(*this_node, *successor);

// //                         auto new_stmt =
// ir::Jump::make(ir::Name::make(flabel));
// //                         auto inserted =
// stm->parent().insert(stm->get_pos(), std::move(new_stmt));
// //                         worklist.push_back(inserted->get());
// //                         dead_set.insert(stm);
// //                     } else {
// //                         std::runtime_error("CJump elimination failed as
// parity is number other than 0 or 1: " + parity);
// //                     }
// //                 }
// //             }
// //         }
// //     }

// //     //remove dead sets
// //     for (auto& bb : blocks) {
// //         auto& stmts = bb->give_stmt();
// //         for (auto it = stmts.begin(); it != stmts.end(); ) {
// //             if (dead_set.count(it->get())) {
// //                 it = stmts.erase(it);
// //             } else {
// //                 ++it;
// //             }
// //         }
// //     }
// //     graph.update_def_use();
// // }

// }