#include "ir.hpp"
#include <concepts>
#include <format>
#include <ranges>
#include <sstream>

template <typename R>
concept Joinable =
    std::ranges::range<R> && std::ranges::sized_range<R> &&
    requires(R r, std::size_t i) {
      { r[i] };
      { r.size() };
    } &&
    (std::constructible_from<std::string, std::ranges::range_value_t<R>> ||
     requires(std::ranges::range_value_t<R> t) {
       { *t } -> std::convertible_to<std::string>;
     } || std::integral<std::ranges::range_value_t<R>>);

/** Join a vector-like object whose elements can be directly converted to a
 * string, or can be converted to a string when dereferenced. */
template <Joinable R> std::string join(R &&iterable, std::string delim = ",") {
  std::ostringstream os;
  for (size_t i = 0; i < iterable.size(); i++) {
    if (i > 0)
      os << delim;
    if constexpr (std::constructible_from<std::string, decltype(iterable[i])>) {
      os << std::string(iterable[i]);
    } else if constexpr (std::integral<
                             std::remove_cvref_t<decltype(iterable[i])>>) {
      os << std::to_string(iterable[i]);
    } else if constexpr (requires { *iterable[i]; }) {
      if (iterable[i])
        os << std::string(*iterable[i]);
    }
  }
  return os.str();
};

namespace eta::ir {
Node::operator std::string() { return "NODE"; }

Const::operator std::string() { return std::format("(CONST {})", value_); }

FuncDecl::operator std::string() {
  return std::format("(FUNC {} {})", name_, std::string(*body_));
}

Return::operator std::string() { return "(RETURN something idk)"; }

SSeq::operator std::string() {
  return std::format("(SEQ {})", join(stmts_, "\n"));
}

Data::operator std::string() {
  return std::format("(DATA {} ({}))", name_, join(data_, " "));
}

CompUnit::operator std::string() {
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
  return std::format("(COMPUNIT {}{}{}{})", name_,
                     data.empty() ? "" : "\n" + join(data, "\n"),
                     consts.empty() ? "" : "\n" + join(consts, "\n"),
                     funcs.empty() ? "" : "\n" + join(funcs, "\n"));
}
} // namespace eta::ir
