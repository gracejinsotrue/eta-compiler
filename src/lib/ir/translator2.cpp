#include "translator2.hpp"
#include "node_factory.hpp"

using namespace eta::ir::node_factory;

constexpr uint64_t _BYTE_ = 8;
const std::string _ETA_OUT_OF_BOUNDS = "_eta_out_of_bounds";
const std::string _MALLOC = "_eta_alloc";

namespace eta::ir {
using enum OpType;

IRTranslator::IRTranslator(Context *context): ctx_(context) {};

std::unique_ptr<eta::ir::CompUnit> IRTranslator::translate(eta::ast::Program& node){
  node.accept(*this);
  return std::move(root_);
};

std::unique_ptr<Stmt> IRTranslator::C_trans(ast::Expr& e, std::string t, std::string f){
    //base case
    if (auto* bool_node = dynamic_cast<ast::Bool*>(&e)) {
        std::string target = bool_node->value() ? t : f;
        return jump(name(target));
    }

    // C[[!e, t, f]] = C[[e, f, t]]
    if (auto* u = dynamic_cast<ast::UnaryExpr*>(&e)) {
        if (u->op() == ast::UnOp::NOT) {
            return C_trans(u->operand(), f, t);
        }
    }


    if(auto* b = dynamic_cast<ast::BinaryExpr*>(&e)) {
        // C[[e1 & e2, t, f]] = C[[e1, l, f]], l:, C[[e2, t, f]].
        if(b->op() == ast::BinOp::AND){
            auto l = VarGen::make_label();
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(C_trans(b->left(), l, f));
            stmts.push_back(label(l));
            stmts.push_back(C_trans(b->right(), t, f));
            return seq(std::move(stmts));
        }

        if (b->op() == ast::BinOp::OR) {
            auto l_next = VarGen::make_label();
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(C_trans(b->left(), t, l_next));
            stmts.push_back(label(l_next));
            stmts.push_back(C_trans(b->right(), t, f));
            
            return seq(std::move(stmts));
        }
    }

    // below is a fallback.
    auto cond_expr = trans_expr(e);
    
    return cjump(std::move(cond_expr), t, f);
}

void IRTranslator::visit(ast::UnaryExpr &node) { 
    auto operand = trans_expr(node.operand());
    switch(node.op()){
        case ast::UnOp::UMINUS: {
            result_ = sub(const_(0), std::move(operand));
            return;
        }
        case ast::UnOp::NOT: {
            result_ = binop(XOR, std::move(operand), const_(1));
            return;
        }
        case ast::UnOp::LENGTH: {
            result_ = mem(sub(std::move(operand), const_(8)));
            return;
        }
        default:
            throw std::runtime_error("Unrecognized unary expression");
    }
};


void IRTranslator::visit(ast::IntAnnotation &node) { throw std::runtime_error("IntAnnotation not implemented"); };
void IRTranslator::visit(ast::BoolAnnotation &node) { throw std::runtime_error("BoolAnnotation not implemented"); };
void IRTranslator::visit(ast::ArrayAnnotation &node) { throw std::runtime_error("ArrayAnnotation not implemented"); };
void IRTranslator::visit(ast::MethodDecl &node) { throw std::runtime_error("MethodDecl not implemented"); };
void IRTranslator::visit(ast::Interface &node) { throw std::runtime_error("Interface not implemented"); };

void IRTranslator::visit(ast::Use &node) { throw std::runtime_error("Use not implemented"); }; //skip

/** TODO: Make compatible with unary nodes /bool/num etc. in it. */
void IRTranslator::visit(ast::GlobalDecl &node) {
    std::string name = node.id().name();
    std::string mangled = mangler_.mangle_glob_var(name);
    globals_[name] = mangled;
  if (node.has_init_val()) {
    ast::Expr &init = node.init_val();
    uint64_t val = 0;
    if (auto *num = dynamic_cast<ast::Num *>(&init)) {
      val = num->value();
    } else if (auto *bl = dynamic_cast<ast::Bool *>(&init)) {
      val = bl->value() ? 1 : 0;
    } else if (auto *ch = dynamic_cast<ast::Char *>(&init)) {
      val = ch->value();
    } else if (auto *un = dynamic_cast<ast::UnaryExpr *>(&init);
               un && un->op() == ast::UnOp::UMINUS) {
      if (auto *inner = dynamic_cast<ast::Num *>(&un->operand())) {
        val = static_cast<uint64_t>(-static_cast<int64_t>(inner->value()));
      }
    }
    root_->data().emplace(mangled, Data(mangled, {val}));
  }
};


void IRTranslator::visit(ast::Program &node) {
  root_ = std::make_unique<eta::ir::CompUnit> (node.loc.get_filename());
  for (auto &decl : node.decls()) {
    decl->accept(*this);
    if (auto *fn = dynamic_cast<ast::FunctionDef *>(decl.get())) {
      root_->functions().emplace(fn->id().name(), Node::take_as<FuncDecl>(result_));
    }
  }
};

void IRTranslator::visit(ast::Num &node) {
  result_ = const_(node.value());
};


void IRTranslator::visit(ast::Bool &node) {
  result_ = const_(node.value() ? 1 : 0);
};


void IRTranslator::visit(ast::Char &node) {
  result_ = const_(node.value());
};

void IRTranslator::visit(ast::Str &node) { 
    std::vector<uint64_t> data = { node.value().size() };
    for (const uint64_t c : node.value()) {
        data.push_back(c);
    }
    std::string data_name = std::format("string_const{}", string_const_idx++);
    root_->constants().emplace(data_name, Data(data_name, data));

    result_ = add(name(data_name), const_(8));
};

/* TODO: no short-circuit yet for (AND and OR) */
void IRTranslator::visit(ast::BinaryExpr &node) {
    OpType op = convert_op(node.op());

    auto le = trans_expr(node.left());
    auto re = trans_expr(node.right());

    switch (op){
        case ADD:
            if (!dynamic_cast<Array *>(node.left().type.get())) {
                result_ = add(std::move(le), std::move(re));
                return;
            } else {
                std::string base1 = VarGen::make_temp();
                std::string base2 = VarGen::make_temp();
                std::string new_base = VarGen::make_temp();
                std::string len1 = VarGen::make_temp();
                std::string len2 = VarGen::make_temp();
                std::string new_len = VarGen::make_temp();

                std::vector<std::unique_ptr<Expr>> margs;
                margs.push_back(add(mul(temp(new_len),const_(8)),const_(8)));

                auto alloc = seq(
                    mov(temp(base1), std::move(le)),
                    mov(temp(base2), std::move(re)),
                    mov(temp(len1), mem(sub(temp(base1), const_(8)))),
                    mov(temp(len2), mem(sub(temp(base2), const_(8)))),
                    mov(temp(new_len), add(temp(len1), temp(len2))),
                    mov(temp(new_base), ecall(name(_MALLOC), std::move(margs), 1)),
                    mov(mem(temp(new_base)), temp(new_len))
                );

                //copy 1st array
                std::string cnt1 = VarGen::make_temp();
                std::string guard1 = VarGen::make_label();
                std::string loop1 = VarGen::make_label();
                std::string fall1 = VarGen::make_label();
                auto copy1 = seq(
                    mov(temp(cnt1), const_(0)),
                    label(guard1),
                    cjump(binop(LT, temp(cnt1), temp(len1)), loop1, fall1),
                    label(loop1),
                    //[(new_base + 8) + (counter * 8)] <- [left_base + counter * 8]
                    mov(mem(
                        add(
                            add(temp(new_base), const_(8)), 
                            mul(temp(cnt1), const_(8))
                        )
                    ), mem(add(temp(base1), mul(temp(cnt1), const_(8))))),
                    mov(temp(cnt1), add(temp(cnt1), const_(1))),
                    jump(name(guard1)),
                    label(fall1)
                );

                //copy 2nd array
                std::string cnt2 = VarGen::make_temp();
                std::string guard2 = VarGen::make_label();
                std::string loop2 = VarGen::make_label();
                std::string fall2 = VarGen::make_label();
                auto copy2 = seq(
                    mov(temp(cnt2), const_(0)),
                    label(guard2),
                    cjump(binop(LT, temp(cnt2), temp(len2)), loop2, fall2),
                    label(loop2),
                    mov(mem(
                        add(
                            add(temp(new_base), const_(8)), 
                            mul(add(temp(len1), temp(cnt2)), const_(8))
                        )
                    ), mem(add(temp(base2), mul(temp(cnt2), const_(8))))),
                    mov(temp(cnt2), add(temp(cnt2), const_(1))),
                    jump(name(guard2)),
                    label(fall2)
                );

                auto whole_stmt = seq(
                    std::move(alloc),
                    std::move(copy1),
                    std::move(copy2)
                );

                result_ = eseq(
                    std::move(whole_stmt), add(temp(new_base), const_(8))
                );
                return;
            }
            break;
        // case AND:
        // case OR:
            // auto x = temp_generator_.VarGen::make_temp();
            // auto l1 = label_generator_.VarGen::make_label();
            // auto l2 = label_generator_.VarGen::make_label();
            // auto lf = label_generator_.VarGen::make_label();
            // std::vector<std::unique_ptr<Stmt>> stmts;

            // stmts.push_back(mov(temp(x->name()), const_(0)));
            // stmts.push_back(std::move(C_trans(node.left(), *l1, *lf)));
            // stmts.push_back(std::move(l1));
            // stmts.push_back(std::move(C_trans(node.right(), *l2, *lf)));
            // stmts.push_back(std::move(l2));
            // stmts.push_back(mov(temp(x->name()), const_(1)));
            // stmts.push_back(std::move(lf));

            // std::unique_ptr<SSeq> sseq = seq(std::move(stmts));
            // std::unique_ptr<ESeq> eseq = eseq(std::move(sseq), temp(x->name()));
            // result_ = std::move(eseq);
            break;

        default:
            auto left = trans_expr(node.left());
            auto right = trans_expr(node.right());
            result_ = binop(op, std::move(left), std::move(right));
            break;
    }
}


/* Represents a usage of the variable. Ex) x = 1 + 2,  y = f(), etc.
 * Therefore, we do not generate new temporaries here.
 */
void IRTranslator::visit(ast::Id& node){
    std::string str = node.name();
    if (temp_map_.contains(str)){
        result_ = temp(temp_map_[str]);
    } else if(globals_.contains(str)) {
        result_ = mem(name(globals_[str]));
    } else {
        throw std::runtime_error("Could not find variable: " + str);
    }
}

void IRTranslator::visit(ast::IdLval &node){ 
    node.id().accept(*this); //what's the point of IdLval?
}; 


void IRTranslator::visit(ast::FunctionCall& node){
    std::string manname = mangler_.mangle_function(node.id().name(), *ctx_);

    std::vector<std::unique_ptr<Expr>> args;
    for(auto& arg : node.args()){
        args.push_back(trans_expr(*arg));
    }

    auto* ptr = ctx_->lookup(node.id().name());
    if(!ptr) throw std::runtime_error("Context does not have type info for: " + node.id().name());
    auto* type_info = dynamic_cast<Function*> (ptr);
    if(!type_info) throw std::runtime_error("Type of " + node.id().name() + " is not Function");

    result_ = ecall(name(manname), std::move(args), type_info->num_returns());
}

void IRTranslator::visit(ast::Assignment& node) {
    auto& lhs = node.lhs();
    auto& rhs = node.init_vals();
    std::vector<std::unique_ptr<Stmt>> stmts;

    auto move_to_target = [&](ast::Node* target, std::unique_ptr<ir::Expr> src_expr) {
        if (!target) return;
        // _ = ...
        if (auto* id_lval = dynamic_cast<ast::IdLval*>(target)) {
            if (id_lval->id().name() == "_") return;
        }
        // x:int = ...
        if (auto* decl = dynamic_cast<ast::Decl*>(target)) {
            stmts.push_back(trans_stmt(*decl));
            std::string dest_temp = temp_map_[decl->id().name()];
            stmts.push_back(mov(temp(dest_temp), std::move(src_expr)));
        }
        // x = ...
        else {
            target->accept(*this);
            auto dest = Node::take_as<ir::Expr>(result_);
            stmts.push_back(mov(std::move(dest), std::move(src_expr)));
        }
    };

    if (lhs.size() > 1 && rhs.size() == 1) {
        // --- Case A: Multi-return Function Call ---
        stmts.push_back(expstmt(trans_expr(*rhs[0]))); 

        for (size_t i = 0; i < lhs.size(); ++i) {
            move_to_target(lhs[i].get(), temp("_RV" + std::to_string(i + 1)));
        }

    } else if (lhs.size() == 1 && rhs.size() == 1) {
        // --- Case B: Single Assignment (Optimized) ---
        // Evaluate the RHS first, then pass it directly to the target.
        auto r_expr = trans_expr(*rhs[0]);
        move_to_target(lhs[0].get(), std::move(r_expr));

    } else if (lhs.size() == rhs.size()) {
        // --- Case B: Parallel Assignment ---
        std::vector<std::string> buffers;
        for (auto& r_node : rhs) {
            auto r_expr = trans_expr(*r_node);
            std::string tmp = VarGen::make_temp();
            buffers.push_back(tmp);
            stmts.push_back(mov(temp(tmp), std::move(r_expr)));
        }

        for (size_t i = 0; i < lhs.size(); ++i) {
            move_to_target(lhs[i].get(), temp(buffers[i]));
        }
    } else {
        throw std::runtime_error("Assignment size mismatch");
    }

    result_ = seq(std::move(stmts));
}

void IRTranslator::visit(ast::Block& node){
    std::vector<std::unique_ptr<Stmt>> stmts;
    for (auto &stmt : node.body()) { //note that Block always returns a statement.
        stmts.push_back(trans_stmt(*stmt));
    }
    result_ = seq(std::move(stmts));
}


void IRTranslator::visit(ast::Return& node){
    auto& v = node.values();
    if(v.empty()){
        result_ = return_({});
    } else {
        std::vector<std::unique_ptr<Expr>> exprs;
        for(size_t i = 0; i < v.size(); i++){
            exprs.emplace_back(trans_expr(*v[i]));
        }
        result_ = return_(std::move(exprs));
    }
}


/* Decl can be either standalone or lhs of an assignment. 
* For the standalone, we generate a temp.
* For the LHS, we generate TODO
*/
void IRTranslator::visit(ast::Decl &node){
    std::string var_name = node.id().name();
    std::string  xname = VarGen::make_temp();
    temp_map_[var_name] = xname;

    ast::Annotation *ann = &node.annotation();

    if (auto *arr_ann = dynamic_cast<ast::ArrayAnnotation *>(ann)) {
        // One+ Dimensional:
            // tn <- E[e]
            // tm <- CALL NAME(malloc)(tn*8 + 8)
            // [tm] <- tn
            // x <- tm + 8
        // (Then, we do the following if it is two+ dimensional)
        // ti <-  0 (Counter)
        // guard:
            // CJUMP(ti < tn, loop, fall)
        // loop:
            // tn' <- E[e2]
            // tm' <- CALL NAME(malloc)(tn'*8 + 8)
            // [tm'] < tn'
            // x' <- tm' + 8 (x' temporary)
            // [x + ti*8] <- x'
            // ti <- ti + 1
            // JUMP(NAME(guard))

        if(arr_ann->has_size()){
            std::string tn = VarGen::make_temp();
            std::string tm = VarGen::make_temp();

            auto size_expr = trans_expr(arr_ann->size());

            std::vector<std::unique_ptr<Expr>> malloc_args;
            malloc_args.push_back(add(mul(temp(tn), const_(_BYTE_)), const_(_BYTE_)));
            
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(mov(temp(tn), std::move(size_expr)));
            stmts.push_back(mov(temp(tm), ecall(name(_MALLOC), std::move(malloc_args), 1)));
            stmts.push_back(mov(mem(temp(tm)), temp(tn)));
            stmts.push_back(mov(temp(xname), add(temp(tm), const_(_BYTE_))));

            if (auto* inner = dynamic_cast<ast::ArrayAnnotation*>(&arr_ann->inner_annotation())) {
                if (inner->has_size()) {
                    stmts.push_back(array_alloc(tn, xname, *inner));
                }
            }

            result_ = seq(std::move(stmts));
            return;
        }
    }

    result_ = seq(); // return no-op (but the variables are registered).
}

std::unique_ptr<Stmt> IRTranslator::array_alloc(
    std::string outer_length,
    std::string outer_ptr,
    ast::ArrayAnnotation& ann
){
    std::string counter = VarGen::make_temp();
    std::string inner_length = VarGen::make_temp();
    std::string inner_ptr = VarGen::make_temp();
    std::string inner_base = VarGen::make_temp();

    std::string guard = VarGen::make_label();
    std::string loop = VarGen::make_label();
    std::string fall = VarGen::make_label();

    std::vector<std::unique_ptr<Stmt>> stmts;

    // counter ← 0
    stmts.push_back(mov(temp(counter), const_(0)));

    stmts.push_back(label(guard));
    stmts.push_back(
        cjump(binop(ULT, temp(counter), temp(outer_length)), loop, fall)
    );

    stmts.push_back(label(loop));

    // --- size expression (per iteration) ---
    auto size_expr = trans_expr(ann.size());
    stmts.push_back(mov(temp(inner_length), std::move(size_expr)));

    // --- malloc ---
    std::vector<std::unique_ptr<Expr>> malloc_args;
    malloc_args.push_back(add(mul(temp(inner_length), const_(_BYTE_)), const_(_BYTE_)));
    
    auto malloc_expr = ecall(name(_MALLOC), std::move(malloc_args), 1);

    stmts.push_back(mov(temp(inner_ptr), std::move(malloc_expr)));

    // [inner_ptr] ← inner_length
    stmts.push_back(mov(mem(temp(inner_ptr)), temp(inner_length)));

    // inner_base ← inner_ptr + 8
    stmts.push_back(
        mov(temp(inner_base), add(temp(inner_ptr), const_(_BYTE_)))
    );

    // outer[i] ← inner_base
    stmts.push_back(
        mov(
            mem(binop(ADD,
                temp(outer_ptr),
                mul(temp(counter), const_(_BYTE_))
            )),
            temp(inner_base)
        )
    );

    // --- recursive allocation ---
    if (auto* inner_ann = dynamic_cast<ast::ArrayAnnotation*>(&ann.inner_annotation())) {
        if (inner_ann->has_size()) {
            stmts.push_back(
                array_alloc(inner_length, inner_base, *inner_ann)
            );
        }
    }

    // counter++
    stmts.push_back(
        mov(temp(counter), add(temp(counter), const_(1)))
    );

    stmts.push_back(jump(name(guard)));
    stmts.push_back(label(fall));

    return seq(std::move(stmts));
}


/*
* E[[ f(x1:t1, ... , xn:tn) : t' = s ]] = seq.
*/
void IRTranslator::visit(ast::FunctionDef& node){
    temp_map_.clear();
    std::string _name = mangler_.mangle_function(node.id().name(), *ctx_);

    std::vector<std::unique_ptr<Stmt>> moves;
    auto& params = node.params();

    for(size_t i = 0; i < params.size(); i++){
        std::string param_name = node.params()[i]->id().name();
        std::string tmp_param = mangler_.mangle_idname(param_name);
        temp_map_[param_name] = tmp_param;

        moves.emplace_back(
            mov(
                temp(tmp_param),
                temp(mangler_.mangle_arg(i+1))
            )
        );
    }

    auto body = trans_stmt(node.body());

    result_ = std::make_unique<eta::ir::FuncDecl>(
        _name, 
        seq(
            seq(std::move(moves)),
            std::move(body)
        )
    );
}


void IRTranslator::visit(ast::If& node) {
    std::string l_then = VarGen::make_label();
    std::string l_else = VarGen::make_label();
  

    auto cond_stmt = C_trans(node.test(), l_then, l_else);
    auto then_stmt = trans_stmt(node.then());
    
    if (node.has_else()) {
        std::string l_end  = VarGen::make_label();
        auto else_stmt = trans_stmt(node.or_else());
        
        result_ = seq(
            std::move(cond_stmt),
            label(l_then),
            std::move(then_stmt),
            jump(name(l_end)),
            label(l_else),
            std::move(else_stmt),
            label(l_end)
        );

    } else {
        result_ = seq(
            std::move(cond_stmt),
            label(l_then),
            std::move(then_stmt),
            label(l_else)
        );
    }
}


void IRTranslator::visit(ast::While& node){
    auto lh = VarGen::make_label();
    auto l1 = VarGen::make_label();
    auto le = VarGen::make_label();

    auto body = trans_stmt(node.body());
    auto guard = C_trans(node.test(), l1, le);

    result_ = seq(
        label(lh),
        std::move(guard),
        label(l1),
        std::move(body),
        jump(name(lh)),
        label(le)
    );
};


void IRTranslator::visit(ast::SubscriptExpr& node){
    auto ta  = VarGen::make_temp();
    auto ti = VarGen::make_temp();
    auto tn = VarGen::make_temp();
    auto l_ok = VarGen::make_label();
    auto l_err = VarGen::make_label();

    auto arr_expr = trans_expr(node.arr());
    auto idx_expr = trans_expr(node.index());

    result_ = eseq(
        seq(
            mov(temp(ta), std::move(arr_expr)),
            mov(temp(ti), std::move(idx_expr)),
            mov(temp(tn), mem(sub(temp(ta), const_(_BYTE_)))),
            cjump(binop(ULT, temp(ti), temp(tn)), l_ok, l_err),
            label(l_err),
            expstmt(ecall(name(_ETA_OUT_OF_BOUNDS), {}, 0)),
            label(l_ok)
        ),
        mem(
            add(temp(ta), mul(temp(ti), const_(_BYTE_)))
        )
    );
}


void IRTranslator::visit(ast::SubscriptLval& node) {
    std::string ta = VarGen::make_temp();
    std::string ti = VarGen::make_temp();
    std::string l_ok = VarGen::make_label();
    std::string l_err = VarGen::make_label();

    auto arr_expr = trans_expr(node.arr());
    auto index_expr = trans_expr(node.index());

    auto dest_mem = mem(
        add(temp(ta), mul(temp(ti), const_(_BYTE_)))
    );

    result_ = eseq(
        seq(
            mov(temp(ta), std::move(arr_expr)),
            mov(temp(ti), std::move(index_expr)),
            cjump(
                binop(ULT, temp(ti), mem(sub(temp(ta), const_(_BYTE_)))), 
                l_ok, 
                l_err
            ),
            label(l_err),
            expstmt(ecall(name(_ETA_OUT_OF_BOUNDS), {}, 0)),
            label(l_ok)
        ),
        std::move(dest_mem)
    );
}

// Returns an ESeq where Seq checks bound and E is a mem.
// the translation of mem to mov is delegated to assignment node.
void IRTranslator::visit(ast::Array& node) {
    auto& elements = node.elements(); 
    size_t n = elements.size();
    std::string tm = VarGen::make_temp();

    // 1. DYNAMIC PART: Evaluate elements into a local vector
    std::vector<std::unique_ptr<Stmt>> init_stmts;
    for (size_t i = 0; i < n; ++i) {
        auto e_val = trans_expr(*elements[i]); 
        //this recursion automatically handles multi dimensional array
        // tm is a pointer to malloc-ed memory, look below
        init_stmts.push_back(mov(
            mem(add(temp(tm), const_((i + 1) * 8))),
            std::move(e_val)
        ));
    }

    // 2. Setup malloc args
    std::vector<std::unique_ptr<Expr>> malloc_args;
    malloc_args.push_back(const_(n * 8 + 8));

    // 3. STATIC PART: Pure declarative tree construction!
    result_ = eseq(
        seq(
            mov(temp(tm), ecall(name(_MALLOC), std::move(malloc_args), 1)),
            mov(mem(temp(tm)), const_(n)),
            seq(std::move(init_stmts)) 
        ),
        add(temp(tm), const_(_BYTE_))
    );
}


void IRTranslator::visit(ast::CallStmt &node) { 
    node.call().accept(*this);
    result_ = std::make_unique<eta::ir::ExpStmt>(Node::take_as<Expr>(result_));
};

}

