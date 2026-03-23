#include "translator2.hpp"
#include "builder.hpp"

using namespace eta::ir::builder;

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


void IRTranslator::visit(ast::UnaryExpr &node) { throw std::runtime_error("UnaryExpr not implemented"); };
void IRTranslator::visit(ast::IntAnnotation &node) { throw std::runtime_error("IntAnnotation not implemented"); };
void IRTranslator::visit(ast::BoolAnnotation &node) { throw std::runtime_error("BoolAnnotation not implemented"); };
void IRTranslator::visit(ast::ArrayAnnotation &node) { throw std::runtime_error("ArrayAnnotation not implemented"); };
void IRTranslator::visit(ast::MethodDecl &node) { throw std::runtime_error("MethodDecl not implemented"); };
void IRTranslator::visit(ast::Interface &node) { throw std::runtime_error("Interface not implemented"); };

void IRTranslator::visit(ast::Use &node) { }; //skip

void IRTranslator::visit(ast::GlobalDecl &node) {
    std::string name = node.id().name();
    std::string mangled = mangler_.mangle_glob_var(name);
    globals_[name] = mangled;
    if (node.has_init_val()) {
        node.init_val().accept(*this);
        root_->data().emplace(
            mangled, Data(mangled, {Node::take_as<Const>(result_)->value()}));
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

    result_ = binop(
        OpType::ADD,
        name(data_name),
        const_(8)
    );
};

/* TODO: no short-circuit yet for (AND and OR) */
void IRTranslator::visit(ast::BinaryExpr &node) {
    OpType op = convert_op(node.op());

    switch (op){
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


void IRTranslator::visit(ast::Assignment& node){
    std::vector<std::unique_ptr<Stmt>> stmts;

    if(node.lhs().size() > 1){
        auto& lhs = node.lhs();
        auto& rhs = node.init_vals();

        if(lhs.size() == rhs.size()){
            size_t n = lhs.size();
            std::vector<std::string> buffers;

            for(auto& r_node : rhs){
                auto tmp = VarGen::make_temp();
                buffers.push_back(tmp);
                auto ir_rhs = trans_expr(*r_node);
                stmts.push_back(mov(temp(tmp), std::move(ir_rhs)));
            }

            for(size_t i = 0; i < lhs.size(); i++){
                if(!lhs[i]) continue;
                if(auto* decl = dynamic_cast<ast::Decl*>(lhs[i].get())){
                    stmts.push_back(trans_stmt(*decl));
                    std::string dest_temp = temp_map_[decl->id().name()]; //shouldn't fail
                    stmts.push_back(mov(temp(dest_temp), temp(buffers[i])));
                } else {
                    lhs[i]->accept(*this);
                    auto dest = Node::take_as<ir::Expr>(result_);
                    stmts.push_back(mov(std::move(dest), temp(buffers[i])));
                }
            }

            result_ = seq(std::move(stmts));
            return;
        } else if (node.init_vals().size() == 1){
            auto call = trans_expr(*rhs[0]); //function call is expr
            stmts.push_back(expstmt(std::move(call)));
            for (size_t i = 0; i < lhs.size(); ++i) {
                if (!lhs[i]) continue;

                if (auto* decl = dynamic_cast<ast::Decl*>(lhs[i].get())) {
                    stmts.push_back(trans_stmt(*decl));
                    std::string dest_temp = temp_map_[decl->id().name()];
                    stmts.push_back(mov(temp(dest_temp), temp("_RV" + std::to_string(i + 1))));
                } else {
                    lhs[i]->accept(*this);
                    auto dest = Node::take_as<ir::Expr>(result_);
                    stmts.push_back(mov(std::move(dest), temp("_RV" + std::to_string(i + 1))));
                }
            }

            result_ = seq(std::move(stmts));
            return;
        } else {
            throw std::runtime_error("Multiassign encountered illegal assignment");
        }
    }
    
    auto& lhs_node = *node.lhs()[0];
    auto& rhs_node = *node.init_vals()[0];

    // Case 1: The LHS is a fresh variable declaration (e.g., x:int = 2)
    if (auto* decl = dynamic_cast<ast::Decl*>(&lhs_node)) {
        auto decl_stmt = trans_stmt(lhs_node);
        std::string dest_temp = temp_map_[decl->id().name()];
        auto rhs_val = trans_expr(rhs_node);
        result_ = seq(
            std::move(decl_stmt),
            mov(temp(dest_temp), std::move(rhs_val))
        );
        return;
    } 
    // Case 2: The LHS is an existing LValue (e.g., x = 2, arr[0] = 5)
    else {
        auto lhs_val = trans_expr(lhs_node);
        auto rhs_val = trans_expr(rhs_node);
        result_ = mov(std::move(lhs_val), std::move(rhs_val));
        return;
    }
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
        if(arr_ann->has_size()){
            std::string tn = VarGen::make_temp();
            std::string tm = VarGen::make_temp();

            auto size_expr = trans_expr(arr_ann->size());

            std::vector<std::unique_ptr<Expr>> malloc_args;
            malloc_args.push_back(binop(ADD, binop(MUL, temp(tn), const_(_BYTE_)), const_(_BYTE_)));
            
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(mov(temp(tn), std::move(size_expr)));
            stmts.push_back(mov(temp(tm), ecall(name(_MALLOC), std::move(malloc_args), 1)));
            stmts.push_back(mov(mem(temp(tm)), temp(tn)));
            stmts.push_back(mov(temp(xname), binop(ADD, temp(tm), const_(_BYTE_))));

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
    malloc_args.push_back(binop(ADD, binop(MUL, temp(inner_length), const_(_BYTE_)), const_(_BYTE_)));
    
    auto malloc_expr = ecall(name(_MALLOC), std::move(malloc_args), 1);

    stmts.push_back(mov(temp(inner_ptr), std::move(malloc_expr)));

    // [inner_ptr] ← inner_length
    stmts.push_back(mov(mem(temp(inner_ptr)), temp(inner_length)));

    // inner_base ← inner_ptr + 8
    stmts.push_back(
        mov(temp(inner_base), binop(ADD, temp(inner_ptr), const_(_BYTE_)))
    );

    // outer[i] ← inner_base
    stmts.push_back(
        mov(
            mem(binop(ADD,
                temp(outer_ptr),
                binop(MUL, temp(counter), const_(_BYTE_))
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
        mov(temp(counter), binop(ADD, temp(counter), const_(1)))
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
    std::string l_end  = VarGen::make_label();

    auto cond_stmt = C_trans(node.test(), l_then, l_else);
    auto then_stmt = trans_stmt(node.then());
    
    if (node.has_else()) {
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
            mov(temp(tn), mem(binop(SUB, temp(ta), const_(_BYTE_)))),
            cjump(binop(ULT, temp(ti), temp(tn)), l_ok, l_err),
            label(l_err),
            expstmt(ecall(name(_ETA_OUT_OF_BOUNDS), {}, 0)),
            label(l_ok)
        ),
        mem(
            binop(ADD, temp(ta), binop(MUL, temp(ti), const_(_BYTE_)))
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
        binop(ADD, temp(ta), binop(MUL, temp(ti), const_(_BYTE_)))
    );

    result_ = eseq(
        seq(
            mov(temp(ta), std::move(arr_expr)),
            mov(temp(ti), std::move(index_expr)),
            cjump(
                binop(ULT, temp(ti), mem(binop(SUB, temp(ta), const_(_BYTE_)))), 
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
        init_stmts.push_back(mov(
            mem(binop(ADD, temp(tm), const_((i + 1) * 8))),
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
        binop(ADD, temp(tm), const_(_BYTE_))
    );
}


void IRTranslator::visit(ast::CallStmt &node) { 
    node.call().accept(*this);
    result_ = std::make_unique<eta::ir::ExpStmt>(Node::take_as<Expr>(result_));
};

}

