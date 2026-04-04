#include "ir.hpp"
#include "canon/basicblock.hpp"
#include <concepts>
#include <format>
#include <ranges>
#include <sstream>

template <typename T>
concept JoinableElement = std::constructible_from<std::string, T>
                          || std::integral<T> || requires(T t) {
                               { *t } -> std::convertible_to<std::string>;
                             } || requires(T t) {
                               {
                                 t->to_string(0)
                               } -> std::convertible_to<std::string>;
                             };
template <typename R>
concept Joinable
    = std::ranges::random_access_range<R> && std::ranges::sized_range<R>
      && JoinableElement<std::ranges::range_value_t<R>>;

/** Join a vector-like object whose elements can be directly
 * converted to a string, or can be converted to a string
 * when dereferenced. */
template <Joinable R>
std::string join(R &&iterable, std::string delim = ",", size_t depth = 0) {
  std::ostringstream os;
  for (size_t i = 0; i < iterable.size(); i++) {
    if (i > 0)
      os << delim;
    if constexpr (std::constructible_from<std::string, decltype(iterable[i])>) {
      os << std::string(iterable[i]);
    } else if constexpr (std::integral<
                             std::remove_cvref_t<decltype(iterable[i])>>) {
      os << std::to_string(iterable[i]);
    } else if constexpr (requires { iterable[i]->to_string(0); }) {
      os << iterable[i]->to_string(depth);
    } else if constexpr (requires { *iterable[i]; }) {
      if (iterable[i])
        os << std::string(*iterable[i]);
    }
  }
  return os.str();
};

namespace eta::ir {

#define ADD_DEPTH(e) std::string(depth * 2, ' ') + e

std::string Node::to_string(size_t depth) { return ADD_DEPTH("NODE"); }

std::string Const::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(CONST {})", value_));
}

std::string Mem::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(MEM {})", expr_->to_string()));
}

std::string BinOp::to_string(size_t depth) {
  return ADD_DEPTH(std::format("({} {} {})", optype_tostring(op_type_),
                               left_->to_string(), right_->to_string()));
}

std::string Temp::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(TEMP {})", name_));
}

std::string Name::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(NAME {})", name_));
}

std::string Move::to_string(size_t depth) {
  return ADD_DEPTH(
      std::format("(MOVE {} {})", dest_->to_string(), source_->to_string()));
}

std::string FuncDecl::to_string(size_t depth) {
  return ADD_DEPTH(
      std::format("(FUNC {} \n{})", name_, body_->to_string(depth + 1)));
}

std::string Return::to_string(size_t depth) { return ADD_DEPTH("(RETURN)"); }

std::string Return2::to_string(size_t depth) { return ADD_DEPTH(
  std::format( "(RETURN {})", join(exprs(), " "))); 
}

std::string SSeq::to_string(size_t depth) {
  return ADD_DEPTH(std::format(
      "(SEQ {})", stmts_.empty() ? "" : "\n" + join(stmts_, "\n", depth + 1)));
}

std::string SCall::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(CALL_STMT {} {}{})", n_rets_,
                               target_->to_string(),
                               args_.empty() ? "" : " " + join(args_, " ")));
}

std::string Label::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(LABEL {})", name_));
}

std::string Jump::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(JUMP {})", label_dest_->to_string()));
}

std::string CJump::to_string(size_t depth) {
  return ADD_DEPTH(
      std::format("(CJUMP {} {}{})", test_->to_string(), label_t_,
                  label_f_.transform([](std::string val) { return " " + val; })
                      .value_or("")));
}

std::string Data::to_string(size_t depth) {
  return ADD_DEPTH(std::format("(DATA {} ({}))", name_, join(data_, " ")));
}

std::string CompUnit::to_string(size_t depth) {
  std::vector<Data *> data;
  std::vector<FuncDecl *> funcs;
  std::vector<Data *> consts;

  for (auto &[_, d] : data_) {
    data.push_back(&d);
  }
  for (auto &[_, c] : constants_) {
    consts.push_back(&c);
  }
  for (auto &[_, f] : functions_) {
    funcs.push_back(f.get());
  }
  return ADD_DEPTH(
      std::format("(COMPUNIT {}{}{}{})", name_,
                  data.empty() ? "" : "\n" + join(data, "\n", depth + 1),
                  consts.empty() ? "" : "\n" + join(consts, "\n", depth + 1),
                  funcs.empty() ? "" : "\n" + join(funcs, "\n", depth + 1)));
}


std::string ESeq::to_string(size_t depth) {
  // ESeq represents (stmt, expr). We print them on new lines for readability.
  return ADD_DEPTH(std::format("(ESEQ\n{}\n{})", 
                               stmt_->to_string(depth + 1), 
                               expr_->to_string(depth + 1)));
}

std::string ECall::to_string(size_t depth) {
  // ECall is printed as (CALL target arg1 arg2 ...)
  return ADD_DEPTH(std::format("(CALL {}{})", 
                               target_->to_string(), 
                               args_.empty() ? "" : " " + join(args_, " ")));
}

std::string ExpStmt::to_string(size_t depth) {
    return std::string(depth * 2, ' ') + "(EXP\n" + 
           expr_->to_string(depth + 1) + "\n" + 
           std::string(depth * 2, ' ') + ")";
}

std::string Phi::to_string(size_t depth){
  return ADD_DEPTH(std::format("({} ← 𝜙({}))", dest_, join(vars_, ", ")));
}


void Stmt::detach() {
  // if (!parent_block_) return;
  // auto* parent = parent_block_;
  // auto it = block_pos_;
  // parent_block_ = nullptr;
  // parent->erase(it);
}

void Stmt::replace(std::unique_ptr<Stmt> new_stmt){
  // if(!parent_block_) { 
  //   throw std::runtime_error("Attempting to replace a statement that has no parent.
  //     Are you calling this function on a dangling pointer? "); 
  //   }

  // *block_pos_ = std::move(new_stmt);
  // (*block_pos_)->set_parent(*parent_block_);
  // (*block_pos_)->set_pos(block_pos_);
}
} // namespace eta::ir
