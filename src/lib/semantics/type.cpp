#include "type.hpp"
#include <cassert>
#include <optional>
#include <span>

namespace eta {

Type::Type(TypeKind kind, std::vector<Type> children)
    : children(children), kind(kind) {};

bool Type::is_primitive() const {
    return kind == TypeKind::Unit || kind == TypeKind::Void ||
           kind == TypeKind::Int || kind == TypeKind::Bool;
}

Type Type::make_unit() { return Type(TypeKind::Unit, {}); };
Type Type::make_void() { return Type(TypeKind::Void, {}); };
Type Type::make_int() { return Type(TypeKind::Int, {}); };
Type Type::make_bool() { return Type(TypeKind::Bool, {}); }
Type Type::make_any() { return Type(TypeKind::Any, {}); }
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

bool Type::equals(const Type &other) const {
    if (is_primitive() && other.is_primitive()) {
        return this->kind == other.kind;
    }
    if (kind != other.kind || children.size() != other.children.size()) {
        return false;
    }
    for (size_t i = 0; i < children.size(); i++) {
        if (!children[i].equals(other.children[i])) {
            return false;
        }
    }
    return true;
}

// This function is for Arrays/Anys
bool Type::is_compatible(const Type &other) const {
    if (equals(other))
        return true;
    if (kind == TypeKind::Array && other.kind == TypeKind::Array) {
        return children[0].is_compatible(other.children[0]);
    }
    if ((kind == TypeKind::Any || other.kind == TypeKind::Any) &&
        kind != TypeKind::Array && other.kind != TypeKind::Array) {
        return true;
    }
    return false;
}

// Prioritize concrete type over Any, and resolve array element types recursively
Type Type::resolve_compatible(const Type &t1, const Type &t2) {
    if (t1.kind == TypeKind::Any)
        return t2;
    if (t2.kind == TypeKind::Any)
        return t1;
    if (t1.kind == TypeKind::Array && t2.kind == TypeKind::Array) {
        Type resolved_elem = resolve_compatible(t1.children[0], t2.children[0]);
        return Type::make_array(resolved_elem);
    }
    return t1;
}

Type Type::resolve_statement_type(const Type &t1, const Type &t2) {
    if (t1.kind == TypeKind::Void && t2.kind == TypeKind::Void) {
        return Type::make_void();
    }
    return Type::make_unit();
}

std::string Type::to_string() const {
    switch (kind) {
    case TypeKind::Int:
        return "int";
    case TypeKind::Bool:
        return "bool";
    case TypeKind::Any:
        return "any";
    case TypeKind::Array:
        return children.at(0).to_string() + "[]";
    case TypeKind::Unit:
        return "unit";
    case TypeKind::Void:
        return "void";
    case TypeKind::Tuple: {
        std::string s = "(";
        for (size_t i = 0; i < children.size(); i++) {
            if (i > 0) s += ", ";
            s += children[i].to_string();
        }
        s += ")";
        return s;
    }
    case TypeKind::Function: {
        auto p = params();
        auto r = return_type();
        std::string s = "fn(";
        if (p) {
            bool first = true;
            for (const auto &t : *p) {
                if (!first) s += ", ";
                s += t.to_string();
                first = false;
            }
        }
        s += ") -> ";
        if (r) s += r->to_string();
        return s;
    }
    }
    return "?";
}

} // namespace eta
