#ifndef __TRANSLATOR_HPP__
#define __TRANSLATOR_HPP__


#include "ast/ast.hpp"
#include "ast/visitor.hpp"
#include "context.hpp"
#include "ir.hpp"
#include <format>


namespace eta::ir {

class TempGenerator {
private:
    int idx;

public:
    std::unique_ptr<eta::ir::Temp> make_temp(std::optional<size_t> at_idx = std::nullopt) {
    if (at_idx.has_value()) {
        return std::make_unique<eta::ir::Temp>(std::format("t{}", at_idx.value()));
    }
    return std::make_unique<eta::ir::Temp>(std::format("t{}", idx++));
    }
};

class LabelGenerator {
private:
	int idx;
public:
    std::unique_ptr<eta::ir::Label> make_label() {
    return std::make_unique<eta::ir::Label>(std::format("_l{}", idx++));
    }
};


/**
 * A class that mangles names and caches global names (glob var, functions).
 */
class Mangler {
  	std::unordered_map<std::string, std::string> mangled_names_;

public:
	Mangler() {}

	/* Mangles name of global variable (e.g., a_b  -->  _Va__b) and returns it*/
	std::string mangle_glob_var(std::string name){
		std::ostringstream s;
		s << "_V";
		for (const auto &c : name) {
			if (c == '_') {
			s << "__";
			} else {
			s << c;
			}
		}
		std::string r = s.str();
		mangled_names_[name] = r;
		return r;
	}

	/* Mangles id and returns it*/
	std::string mangle_idname(std::string name) { return std::format("_{}", name); }

	/* Mangles function name and returns it. */
	std::string mangle_function(std::string original, Context& ctx){
		if(mangled_names_.contains(original)) {
			return mangled_names_[original];
		} else {
			auto* ptr = ctx.lookup(original);
			if(!ptr) throw std::runtime_error("Context does not have type info for: " + original);
			const Function& type_info = *static_cast<Function*> (ptr);
			std::string mname = mangle_fname(original, type_info);
			mangled_names_[original] = mname;
			return mname;
		}
	}

	std::string mangle_arg(int n){
		return std::format("_ARG{}", n);
	}
private:
	std::string encode_id(const std::string& name) {
		std::ostringstream out;
		for (char c : name) {
			if (c == '_') {
				out << "__";
			} else if (c == '\'') {
				out << "$1";
			} else {
				out << c;
			}
		}
		return out.str();
	}

	void encode_type(const IType& type, std::ostringstream& out) {
		if (dynamic_cast<const Int*>(&type)) {
			out << "i";
		} else if (dynamic_cast<const Bool*>(&type)) {
			out << "b";
		} else if (const auto* arr = dynamic_cast<const Array*>(&type)) {
			out << "a";
			encode_type(*arr->element_type(), out);
		} else if (const auto *t = dynamic_cast<const Tuple *>(&type)){
			out << "t";
			out << t->element_types()->size();
			for (const auto &ele_t : *t->element_types()) {
				encode_type(*ele_t.get(), out);
			}
		}
	}

	std::string mangle_fname(const std::string& name, const Function& sig) {
		std::ostringstream out;
		out << "_I" << encode_id(name) << "_";
		
		const auto& rets = *sig.return_type();
		if (const auto* t = dynamic_cast<const Tuple*>(&rets)) { //returns
			if (t->element_types()->empty()) {
				out << "p";
			} else {
				encode_type(rets, out);
			}
		} else {
			encode_type(rets, out);
		}
		
		for (const auto& param : *sig.param_types()) { //params
			encode_type(*param, out);
		}

		return out.str();
	}
};


class IRTranslator : public ast::Visitor {
private:
    std::unique_ptr<Node> result_; //for simulating returns.
    std::unique_ptr<CompUnit> root_;
    std::unordered_map<std::string, std::unique_ptr<Temp>> temp_map_;
	Context* ctx_;

	Mangler mangler_;
	TempGenerator temp_generator_;
	LabelGenerator label_generator_;

public:
  IRTranslator(Context *context);

  std::unique_ptr<CompUnit> translate(eta::ast::Program& prog);

  void visit(ast::Num &node) override;
  void visit(ast::Bool &node) override;
  void visit(ast::Char &node) override;
  void visit(ast::Str &node) override;
  void visit(ast::Id &node) override;
  void visit(ast::BinaryExpr &node) override;
  void visit(ast::UnaryExpr &node) override;
  void visit(ast::FunctionCall &node) override;
  void visit(ast::Array &node) override;
  void visit(ast::Block &node) override;
  void visit(ast::If &node) override;
  void visit(ast::While &node) override;
  void visit(ast::SubscriptExpr &node) override;
  void visit(ast::IntAnnotation &node) override;
  void visit(ast::BoolAnnotation &node) override;
  void visit(ast::ArrayAnnotation &node) override;
  void visit(ast::IdLval &node) override;
  void visit(ast::SubscriptLval &node) override;
  void visit(ast::Return &node) override;
  void visit(ast::Assignment &node) override;
  void visit(ast::CallStmt &node) override;
  void visit(ast::GlobalDecl &node) override;
  void visit(ast::Use &node) override;
  void visit(ast::Decl &node) override;
  void visit(ast::FunctionDef &node) override;
  void visit(ast::MethodDecl &node) override;
  void visit(ast::Interface &node) override;
  void visit(ast::Program &node) override;

private:
	std::unique_ptr<Stmt> C_trans(ast::Expr& e, Label& t, Label& f);
};

} 
#endif