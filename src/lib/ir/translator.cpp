#include "translator.hpp"
#include "ast.hpp"
#include "ir.hpp"
#include "type.hpp"
#include <format>
#include <sstream>

namespace eta::ir {

void IRTranslator::visit(NumNode &node) {
    result = std::make_unique<Const>(node.value());
};

void IRTranslator::visit(BoolNode &node) {
    result = std::make_unique<Const>(node.value() ? 1 : 0);
};

void IRTranslator::visit(CharNode &node) {
    // TODO: the nodes?? arent storing??? the real value???? who made it so that
    // CharNode stores a display string that makes like no sense
    // result = std::make_unique<Const>(node.value());
};

void IRTranslator::visit(StrNode &node) {
    std::vector<uint64_t> data = {node.value().size()};
    for (const uint64_t c : node.value()) {
        data.push_back(c);
    }
    std::string data_name = std::format("string_const{}", string_const_idx);
    root->data().emplace(data_name, Data(data_name, data));
    string_const_idx += 1;
};

void IRTranslator::visit(IdNode &node) {
    if (glob_names.contains(node.name())) {
        result = std::make_unique<Mem>(
            std::make_unique<Name>(std::format("_{}", node.name())));
    } else {
        result = std::make_unique<Temp>(node.name());
    }
};

void IRTranslator::visit(BinaryExprNode &node) {};

void IRTranslator::visit(UnaryExprNode &node) {};

void IRTranslator::visit(FunctionCallNode &node) {};

void IRTranslator::visit(ArrayNode &node) {};

void IRTranslator::visit(BlockNode &node) {};

void IRTranslator::visit(IfNode &node) {};

void IRTranslator::visit(WhileNode &node) {};

void IRTranslator::visit(SubscriptExprNode &node) {};

void IRTranslator::visit(IntAnnotationNode &node) {};

void IRTranslator::visit(BoolAnnotationNode &node) {};

void IRTranslator::visit(ArrayAnnotationNode &node) {};

void IRTranslator::visit(IdLvalNode &node) {};

void IRTranslator::visit(SubscriptLvalNode &node) {};

void IRTranslator::visit(ReturnNode &node) {};

void IRTranslator::visit(AssignmentNode &node) {};

void IRTranslator::visit(CallStmtNode &node) {};

void IRTranslator::visit(GlobalDeclNode &node) {};

void IRTranslator::visit(UseNode &node) {};

void IRTranslator::visit(DeclNode &node) {};

// Encode a single type according to the Eta ABI spec
[[nodiscard]] std::string encode_type(const IType *type) {
    std::ostringstream t_str;
    if (const Int *_ = dynamic_cast<const Int *>(type)) {
        t_str << "i";
    } else if (const Bool *_ = dynamic_cast<const Bool *>(type)) {
        t_str << "b";
    } else if (const Array *a = dynamic_cast<const Array *>(type)) {
        t_str << "a";
        t_str << encode_type(a->element_type());
    } else if (const Tuple *t = dynamic_cast<const Tuple *>(type)) {
        t_str << "t";
        t_str << t->element_types()->size();
        for (auto &ele_t : *t->element_types()) {
            t_str << encode_type(ele_t.get());
        }
    }
    return t_str.str();
}

// Mangle a function's name according to the Eta ABI spec
[[nodiscard]] std::string mangle_fname(FunctionDefNode &node) {
    std::ostringstream name;
    name << "_I";
    for (const auto &c : node.id().name()) {
        if (c == '_') {
            name << "__";
        } else {
            name << c;
        }
    }
    name << "_";
    Function *ft = dynamic_cast<Function *>(node.type.get());
    // we assume that the IR translator will only ever run after the typechecker
    // has already been run
    [[assume(ft != nullptr)]];
    if (ft->return_type()->equals(*Tuple::make({}))) {
        name << "p";
    } else {
        name << encode_type(ft->return_type());
    }
    for (auto &param : *ft->param_types()) {
        name << encode_type(param.get());
    }
    return name.str();
}

void IRTranslator::visit(FunctionDefNode &node) {
    std::string fname = mangle_fname(node);

    node.body().accept(*this); // always a BlockNode
    // since we know what the type of the result is here, we release it from the
    // unique pointer, cast it to its proper type, then pass it into the func
    // decl
    result = std::make_unique<FuncDecl>(
        fname, std::unique_ptr<SSeq>(dynamic_cast<SSeq *>(result.release())));
};

// TODO: do we even give a gaf here?? i dont think we'll *ever* be translating
// an interface into IR
void IRTranslator::visit(MethodDeclNode &node) {};

void IRTranslator::visit(InterfaceNode &node) {};

void IRTranslator::visit(ProgramNode &node) {};

} // namespace eta::ir
