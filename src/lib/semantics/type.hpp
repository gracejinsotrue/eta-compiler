#ifndef __SEMA_TYPE_HPP__
#define __SEMA_TYPE_HPP__
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eta {
enum class TypeKind { Int, Bool, Array, Tuple, Function, Unit, Void, Any };

class Type {
  private:
    std::vector<Type> children;

    explicit Type(TypeKind kind, std::vector<Type> children);

    inline bool is_primitive() const;

  public:
    TypeKind kind;

    static Type make_unit();
    static Type make_void();
    static Type make_int();
    static Type make_bool();
    static Type make_any();
    static Type make_array(Type element_type);
    static Type make_tuple(std::vector<Type> elements);
    static Type make_function(std::vector<Type> params, Type return_type);

    const std::optional<Type> element_type() const;
    const std::optional<std::span<const Type>> elements() const;
    const std::optional<std::span<const Type>> params() const;
    const std::optional<Type> return_type() const;

    bool equals(const Type &other) const;
    bool is_compatible(const Type &other) const;
    static Type resolve_compatible(const Type &t1, const Type &t2);

    static Type resolve_statement_type(const Type &t1, const Type &t2);

    std::string to_string() const;
};

class Unit : Type {
    TypeKind kind = TypeKind::Unit;
};



} // namespace eta
#endif
