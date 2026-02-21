#ifndef __SEMA_TYPE_HPP__
#define __SEMA_TYPE_HPP__
#include <memory>
#include <optional>
#include <span>
#include <vector>

namespace eta {
enum class TypeKind { Int, Bool, Array, Tuple, Function, Unit, Void };
//        control flow behavioral descriptors, not real types ^

class Type {
  private:
    // INTERNAL SEMANTICS FOR CHILDREN:
    //
    // Primitives -> children.size() == 0
    // Array -> children.size() == 1 -> children[0] is array element type
    // Tuple -> children -> element types
    // Function -> [param0, param1, ..., paramn, return_type]
    std::vector<Type> children;

    explicit Type(TypeKind kind, std::vector<Type> children);

    inline bool is_primitive() const;

  public:
    TypeKind kind;

    // Creates a new Type representing unit
    static Type make_unit();
    // Creates a new Type representing void
    static Type make_void();
    // Creates a new Type representing a primitive int
    static Type make_int();
    // Creates a new Type representing a primitive bool
    static Type make_bool();
    // Creates a new Type representing a homogenous array
    static Type make_array(Type element_type);
    // Creates a new Type representing a tuple of types
    static Type make_tuple(std::vector<Type> elements);
    /// Creates a new Type representing a function. return_type MUST have
    /// this->kind == TypeKind::Tuple
    static Type make_function(std::vector<Type> params, Type return_type);

    // Get the element type for a Array type.
    //
    // Requires kind == TypeKind::Array
    const std::optional<Type> element_type() const;
    // Get all Type elements for a Tuple type.
    //
    // Requires kind == TypeKind::Tuple
    const std::optional<std::span<const Type>> elements() const;
    // Get the param Types for a Function type.
    //
    // Requires kind == TypeKind::Function
    const std::optional<std::span<const Type>> params() const;
    // Get the return Type for a Function type.
    //
    // Requires kind == TypeKind::Function
    const std::optional<Type> return_type() const;

    const bool equals(Type other) const;

    static Type resolve_statement_type(Type t1, Type t2);
};
} // namespace eta
#endif
