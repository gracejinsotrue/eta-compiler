#include "translator2.hpp"

constexpr uint64_t _BYTE_ = 8;
const std::string _ETA_OUT_OF_BOUNDS = "_eta_out_of_bounds";

namespace eta::ir {

IRTranslator::IRTranslator(Context *context): ctx_(context) {};

std::unique_ptr<eta::ir::CompUnit> IRTranslator::translate(eta::ast::Program& node){
  node.accept(*this);
  return std::move(root_);
};

std::unique_ptr<Stmt> IRTranslator::C_trans(ast::Expr& e, Label& t, Label& f){ //TODO, is this signature right?
    //base case
    if (auto* bool_node = dynamic_cast<ast::Bool*>(&e)) {
        std::string target = bool_node->value() ? t.name() : f.name();
        return std::make_unique<Jump>(std::make_unique<Name>(target));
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
            auto label = label_generator_.make_label();
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(C_trans(b->left(), *label, f));
            stmts.push_back(std::move(label));
            stmts.push_back(C_trans(b->right(), t, f));
            return std::make_unique<SSeq>(std::move(stmts));
        }

        if (b->op() == ast::BinOp::OR) {
            auto l_next = label_generator_.make_label();
            std::vector<std::unique_ptr<Stmt>> stmts;
            stmts.push_back(C_trans(b->left(), t, *l_next));
            stmts.push_back(std::move(l_next));
            stmts.push_back(C_trans(b->right(), t, f));
            
            return std::make_unique<SSeq>(std::move(stmts));
        }
    }

    // below is a fallback.
    e.accept(*this);
    auto cond_expr = Node::take_as<Expr>(result_);
    
    return std::make_unique<CJump>(std::move(cond_expr), t.name(), f.name());
}


  void IRTranslator::visit(ast::Str &node) {};
  void IRTranslator::visit(ast::UnaryExpr &node) {};
  void IRTranslator::visit(ast::Array &node) {};
  void IRTranslator::visit(ast::SubscriptExpr &node) {};
  void IRTranslator::visit(ast::IntAnnotation &node) {};
  void IRTranslator::visit(ast::BoolAnnotation &node) {};
  void IRTranslator::visit(ast::ArrayAnnotation &node) {};
  void IRTranslator::visit(ast::IdLval &node){}; 
  void IRTranslator::visit(ast::SubscriptLval &node) {};
  void IRTranslator::visit(ast::CallStmt &node) {};
  void IRTranslator::visit(ast::GlobalDecl &node) {};
  void IRTranslator::visit(ast::Use &node) {};
  void IRTranslator::visit(ast::MethodDecl &node) {};
  void IRTranslator::visit(ast::Interface &node) {};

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
  result_ = std::make_unique<Const>(node.value());
};


void IRTranslator::visit(ast::Bool &node) {
  result_ = std::make_unique<Const>(node.value() ? 1 : 0);
};


void IRTranslator::visit(ast::Char &node) {
  result_ = std::make_unique<Const>(node.value());
};


/* TODO: no short-circuit yet for (AND and OR) */
void IRTranslator::visit(ast::BinaryExpr &node) {
    OpType op = convert_op(node.op());

    switch (op){
        // case OpType::AND:
        // case OpType::OR:
            // auto x = temp_generator_.make_temp();
            // auto l1 = label_generator_.make_label();
            // auto l2 = label_generator_.make_label();
            // auto lf = label_generator_.make_label();
            // std::vector<std::unique_ptr<Stmt>> stmts;

            // stmts.push_back(std::make_unique<Move>(std::make_unique<Temp>(x->name()), std::make_unique<Const>(0)));
            // stmts.push_back(std::move(C_trans(node.left(), *l1, *lf)));
            // stmts.push_back(std::move(l1));
            // stmts.push_back(std::move(C_trans(node.right(), *l2, *lf)));
            // stmts.push_back(std::move(l2));
            // stmts.push_back(std::make_unique<Move>(std::make_unique<Temp>(x->name()), std::make_unique<Const>(1)));
            // stmts.push_back(std::move(lf));

            // std::unique_ptr<SSeq> sseq = std::make_unique<SSeq>(std::move(stmts));
            // std::unique_ptr<ESeq> eseq = std::make_unique<ESeq>(std::move(sseq), std::make_unique<Temp>(x->name()));
            // result_ = std::move(eseq);
            break;

        default:
            node.left().accept(*this);
            std::unique_ptr<Expr> left = Node::take_as<Expr>(result_);
            node.right().accept(*this);
            std::unique_ptr<Expr> right = Node::take_as<Expr>(result_);
            result_ = std::make_unique<BinOp>(op, std::move(left), std::move(right));
            break;
    }
}


/* Represents a usage of the variable. Ex) x = 1 + 2,  y = f(), etc.
 * Therefore, we do not generate new temporaries here.
 */
void IRTranslator::visit(ast::Id& node){
    if (temp_map_.contains(node.name())){
        result_ = std::make_unique<Temp>(temp_map_[node.name()]->name());
    } else {
        // TODO: globals and errors
    }
}


void IRTranslator::visit(ast::FunctionCall& node){
    std::string manname = mangler_.mangle_function(node.id().name(), *ctx_);

    std::vector<std::unique_ptr<Expr>> args;
    for(auto& arg : node.args()){
        arg->accept(*this);
        args.emplace_back(Node::take_as<Expr>(result_));
    }
    result_ = std::make_unique<ECall>(std::make_unique<Name>(manname), std::move(args));
}


void IRTranslator::visit(ast::Assignment& node){
    if(node.lhs().size() != 1 || node.init_vals().size() != 1){
        //TODO:
        throw std::runtime_error("Multassign not implemented");
    } else {
        node.lhs()[0]->accept(*this); // this visits either ID or Subscript.
        auto lhs = Node::take_as<Expr>(result_);

        node.init_vals()[0]->accept(*this);
        auto rhs = Node::take_as<Expr>(result_);

        result_ = std::make_unique<Move>(std::move(lhs), std::move(rhs));
    }
}


void IRTranslator::visit(ast::Block& node){
    std::vector<std::unique_ptr<Stmt>> stmts;
    for (auto &stmt : node.body()) {
        stmt->accept(*this);
        if (result_) { // Declarations might return nullptr
            stmts.push_back(Node::take_as<Stmt>(result_));
        }
    }
    result_ = std::make_unique<SSeq>(std::move(stmts));
}


void IRTranslator::visit(ast::Return& node){
    auto& v = node.values();
    if(v.empty()){
        result_ = std::make_unique<Return2>();
    } else {
        std::vector<std::unique_ptr<Expr>> exprs;
        for(size_t i = 0; i < v.size(); i++){
            v[i]->accept(*this);
            exprs.emplace_back(Node::take_as<Expr>(result_));
        }
        result_ = std::make_unique<Return2>(std::move(exprs));
    }
}


void IRTranslator::visit(ast::Decl &node){
    ast::Annotation *ann = &node.annotation();
    if (auto *arr_ann = dynamic_cast<ast::ArrayAnnotation *>(ann)) {
        //TODO: arrays and nested arrays
    } else {
        temp_map_[node.id().name()] = temp_generator_.make_temp(); //TODO: Critical: temp_map_ needs scoping.
        result_ = nullptr; 
        // Declaration is a command to generate temporaries. Therefore, no returns.
    }
}

/*
* E[[ f(x1:t1, ... , xn:tn) : t' = s ]].
*/
void IRTranslator::visit(ast::FunctionDef& node){
    std::string manname = mangler_.mangle_function(node.id().name(), *ctx_);

    std::vector<std::unique_ptr<Stmt>> stmts;
    stmts.emplace_back(std::make_unique<Label>(manname));
    auto& params = node.params();
    for(size_t i = 0; i < params.size(); i++){
        stmts.emplace_back(
            std::make_unique<Move>(
                std::make_unique<Temp>(mangler_.mangle_idname((node.params()[i]->id().name()))),
                std::make_unique<Temp>(mangler_.mangle_arg(i + 1))
            )
        );
    }

    node.body().accept(*this);
    if (result_) {
        stmts.emplace_back(Node::take_as<SSeq>(result_));
    }

    result_ = std::make_unique<SSeq>(std::move(stmts));
}


void IRTranslator::visit(ast::If& node){
    auto l1 = label_generator_.make_label();
    auto l2 = label_generator_.make_label();

    std::vector<std::unique_ptr<Stmt>> stmts;
    stmts.push_back(C_trans(node.test(), *l1, *l2));
    stmts.push_back(std::move(l1));
    node.then().accept(*this);
    stmts.push_back(Node::take_as<Stmt>(result_));
    stmts.push_back(std::move(l2));

    auto seq = std::make_unique<SSeq>(std::move(stmts));
    result_ = std::move(seq);
}


void IRTranslator::visit(ast::While& node){
    auto lh = label_generator_.make_label();
    auto l1 = label_generator_.make_label();
    auto le = label_generator_.make_label();

    std::vector<std::unique_ptr<Stmt>> stmts;
    stmts.push_back(std::move(lh));
    stmts.push_back(C_trans(node.test(), *l1, *le));
    stmts.push_back(std::move(l1));
    node.body().accept(*this);
    stmts.push_back(Node::take_as<Stmt>(result_));
    stmts.push_back(std::make_unique<Jump>(std::make_unique<Name>(lh->name())));
    stmts.push_back(std::move(le));
    
    auto seq = std::make_unique<SSeq>(std::move(stmts));
    result_ = std::move(seq);
};


void IRTranslator::visit(ast::SubscriptExpr& node){
    auto ta_ptr = temp_generator_.make_temp();
    auto ti_ptr = temp_generator_.make_temp();
    auto tn_ptr = temp_generator_.make_temp();
    auto l_ok_ptr = label_generator_.make_label();

    std::string ta = ta_ptr->name();
    std::string ti = ti_ptr->name();
    std::string tn = tn_ptr->name();
    std::string l_ok = l_ok_ptr->name();
    std::string l_err = _ETA_OUT_OF_BOUNDS;

    std::vector<std::unique_ptr<Stmt>> stmts;
    node.arr().accept(*this);
    stmts.push_back(std::make_unique<Move>(std::make_unique<Temp>(ta), Node::take_as<Expr>(result_)));
    node.index().accept(*this);
    stmts.push_back(std::make_unique<Move>(std::make_unique<Temp>(ti), Node::take_as<Expr>(result_)));
    stmts.push_back(
        std::make_unique<Move>(
            std::make_unique<Temp>(tn), 
            std::make_unique<Mem>(
                std::make_unique<BinOp>(
                    OpType::SUB, 
                    std::make_unique<Temp>(ta), 
                    std::make_unique<Const>(_BYTE_)
                )
            )
        )
    );
    stmts.push_back(
        std::make_unique<CJump>(
            std::make_unique<BinOp>(
                OpType::ULT,
                std::make_unique<Temp>(ti),
                std::make_unique<Temp>(tn)
            ),
            l_ok,
            l_err
        )
    );
    stmts.push_back(std::move(l_ok_ptr));
    auto final_mem_access = std::make_unique<Mem>(
        std::make_unique<BinOp>(
            ir::OpType::ADD,
            std::make_unique<Temp>(ta),
            std::make_unique<BinOp>(
                ir::OpType::MUL,
                std::make_unique<Temp>(ti),
                std::make_unique<Const>(_BYTE_)
            )
        )
    );

    auto seq = std::make_unique<SSeq>(std::move(stmts));
    result_ = std::make_unique<ESeq>(std::move(seq), std::move(final_mem_access));
    //eseq
}


// Returns an ESeq where Seq checks bound and E is a mem.
// the translation of mem to move is delegated to assignment node.
void IRTranslator::visit(ast::SubscriptLval& node){
    auto ta_ptr = temp_generator_.make_temp();
    auto ti_ptr = temp_generator_.make_temp();
    auto l_ok_ptr = label_generator_.make_label();

    std::string ta = ta_ptr->name();
    std::string ti = ti_ptr->name();
    std::string l_ok = l_ok_ptr->name();

    std::vector<std::unique_ptr<Stmt>> stmts;
    node.arr().accept(*this);
    stmts.push_back(std::make_unique<Move>(
        std::make_unique<Temp>(ta),
        Node::take_as<Expr>(result_)
    ));

    node.index().accept(*this);
    stmts.push_back(std::make_unique<Move>(
        std::make_unique<Temp>(ti),
        Node::take_as<Expr>(result_)
    ));

    stmts.push_back(std::make_unique<CJump>(
        std::make_unique<BinOp>(
            OpType::ULT,
            std::make_unique<Temp>(ti),
            std::make_unique<Mem>(
                std::make_unique<BinOp>(
                    OpType::SUB,
                    std::make_unique<Temp>(ta),
                    std::make_unique<Const>(_BYTE_)
                )
            )
        ),
        l_ok,
        _ETA_OUT_OF_BOUNDS
    ));
    stmts.push_back(std::move(l_ok_ptr));

    
    auto dest_mem = std::make_unique<Mem>(
        std::make_unique<BinOp>(
            OpType::ADD,
            std::make_unique<Temp>(ta),
            std::make_unique<BinOp>(
                OpType::MUL,
                std::make_unique<Temp>(ti),
                std::make_unique<Const>(_BYTE_)
            )
        )
    );

    auto seq = std::make_unique<SSeq>(std::move(stmts));
    auto eseq = std::make_unique<ESeq>(std::move(seq), std::move(dest_mem));
}

// Array literal.
void IRTranslator::visit(ast::Array& node){

}
}

