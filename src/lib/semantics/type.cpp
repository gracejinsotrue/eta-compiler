#include "type.hpp"
#include <cassert>
#include <optional>
#include <span>

namespace eta {

Type::Type(TypeKind kind, std::vector<Type> children)
    : children(children), kind(kind) {};

Type Type::make_unit() { return Type(TypeKind::Unit, {}); };
Type Type::make_void() { return Type(TypeKind::Void, {}); };
Type Type::make_int() { return Type(TypeKind::Int, {}); };
Type Type::make_bool() { return Type(TypeKind::Bool, {}); }
Type Type::make_array(Type element_type) {
    return Type(TypeKind::Array, {element_type});
}
Type Type::make_tuple(std::vector<Type> elements) {
    return Type(TypeKind::Tuple, elements);
}
Type Type::make_function(std::vector<Type> params, Type return_type) {
    assert(return_type.kind == TypeKind::Tuple);
    params.push_back(return_type);
    return Type(TypeKind::Function, params);
}

const std::optional<Type> Type::element_type() const {
    return kind == TypeKind::Array ? std::make_optional(children.at(0))
                                   : std::nullopt;
}

const std::optional<std::span<const Type>> Type::elements() const {
    return kind == TypeKind::Tuple ? std::make_optional(std::span{children})
                                   : std::nullopt;
}

const std::optional<std::span<const Type>> Type::params() const {
    return kind == TypeKind::Function
               ? std::make_optional(
                     std::span{children}.first(children.size() - 1))
               : std::nullopt;
}

const std::optional<Type> Type::return_type() const {
    return kind == TypeKind::Function
               ? std::make_optional(children.at(children.size() - 1))
               : std::nullopt;
}

} // namespace eta
