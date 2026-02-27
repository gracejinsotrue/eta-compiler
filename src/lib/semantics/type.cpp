#include "type.hpp"
#include <cassert>
#include <format>
#include <iostream>
#include <memory>
#include <sstream>

std::string join(const std::vector<std::unique_ptr<eta::IType>> *types,
                 std::string delim = ", ") {
    std::ostringstream os;
    for (size_t i = 0; i < types->size(); i++) {
        eta::IType *t = types->at(i).get();
        if (i > 0)
            os << delim;
        os << t->to_string();
    }
    return os.str();
}
namespace eta {

#define ANY_OR(expr) dynamic_cast<const Any *>(&other) != nullptr || expr

// default IType implementations
std::unique_ptr<IType> IType::unify(const IType &other) const { return clone(); }

// Unit
std::string Unit::to_string() const { return "unit"; }
bool Unit::equals(const IType &other) const {
    return dynamic_cast<const Unit *>(&other) != nullptr;
}
std::unique_ptr<Unit> Unit::make() { return std::make_unique<Unit>(); }
std::unique_ptr<IType> Unit::clone() const { return Unit::make(); }

// Void
std::string Void::to_string() const { return "void"; }
bool Void::equals(const IType &other) const {
    return dynamic_cast<const Void *>(&other) != nullptr;
}
std::unique_ptr<Void> Void::make() { return std::make_unique<Void>(); }
std::unique_ptr<IType> Void::clone() const { return Void::make(); }

// Int
std::string Int::to_string() const { return "int"; }
bool Int::equals(const IType &other) const {
    return ANY_OR(dynamic_cast<const Int *>(&other) != nullptr);
}
std::unique_ptr<Int> Int::make() { return std::make_unique<Int>(); }
std::unique_ptr<IType> Int::clone() const { return Int::make(); }

// Bool
std::string Bool::to_string() const { return "bool"; }
bool Bool::equals(const IType &other) const {
    return ANY_OR(dynamic_cast<const Bool *>(&other) != nullptr);
}
std::unique_ptr<Bool> Bool::make() { return std::make_unique<Bool>(); }
std::unique_ptr<IType> Bool::clone() const { return Bool::make(); }

// Array
Array::Array(std::unique_ptr<IType> element_type)
    : element_type_(std::move(element_type)) {};
std::string Array::to_string() const {
    return std::format("{}[]", element_type_->to_string());
}
bool Array::equals(const IType &other) const {
    if (const Array *rhs = dynamic_cast<const Array *>(&other)) {
        return element_type_->equals(*rhs->element_type_);
    }
    return false;
};
const IType *Array::element_type() const { return element_type_.get(); }
std::unique_ptr<Array> Array::make(std::unique_ptr<IType> element_type) {
    return std::unique_ptr<Array>(new Array(std::move(element_type)));
}
std::unique_ptr<IType> Array::clone() const {
    return Array::make(element_type_->clone());
}
std::unique_ptr<IType> Array::unify(const IType &other) const {
    if (const Array *rhs = dynamic_cast<const Array *>(&other)) {
        return Array::make(element_type_->unify(*rhs->element_type_));
    }
    return clone();
}

// Any (special, not a "real" type)
std::string Any::to_string() const { return "any"; }
bool Any::equals(const IType &other) const {
    if (dynamic_cast<const Array *>(&other) == nullptr) {
        return true;
    }
    return false;
}
std::unique_ptr<Any> Any::make() { return std::make_unique<Any>(); }
std::unique_ptr<IType> Any::clone() const { return Any::make(); }
std::unique_ptr<IType> Any::unify(const IType &other) const { return other.clone(); }

// Tuple
Tuple::Tuple(std::vector<std::unique_ptr<IType>> element_types)
    : element_types_(std::move(element_types)) {};
std::string Tuple::to_string() const {
    return std::format("({})", ::join(element_types()));
}
bool Tuple::equals(const IType &other) const {
    if (const Tuple *rhs = dynamic_cast<const Tuple *>(&other)) {
        if (element_types_.size() != rhs->element_types_.size())
            return false;
        for (size_t i = 0; i < element_types_.size(); i++) {
            if (!element_types_[i]->equals(*rhs->element_types_[i]))
                return false;
        }
        return true;
    }
    return false;
}
const std::vector<std::unique_ptr<IType>> *Tuple::element_types() const {
    return &element_types_;
}
std::unique_ptr<Tuple>
Tuple::make(std::vector<std::unique_ptr<IType>> element_types) {
    return std::unique_ptr<Tuple>(new Tuple(std::move(element_types)));
}
std::unique_ptr<IType> Tuple::clone() const {
    std::vector<std::unique_ptr<IType>> cloned_elements;
    for (const auto &ele : element_types_) {
        cloned_elements.push_back(ele->clone());
    }
    return Tuple::make(std::move(cloned_elements));
}

// // This function is for Arrays/Anys
// bool Type::is_compatible(const Type &other) const {
//     if (equals(other))
//         return true;
//     if (kind == TypeKind::Array && other.kind == TypeKind::Array) {
//         return children[0].is_compatible(other.children[0]);
//     }
//     if ((kind == TypeKind::Any || other.kind == TypeKind::Any) &&
//         kind != TypeKind::Array && other.kind != TypeKind::Array) {
//         return true;
//     }
//     return false;
// }

// // Prioritize concrete type over Any, and resolve array element types
// recursively Type Type::resolve_compatible(const Type &t1, const Type &t2) {
//     if (t1.kind == TypeKind::Any)
//         return t2;
//     if (t2.kind == TypeKind::Any)
//         return t1;
//     if (t1.kind == TypeKind::Array && t2.kind == TypeKind::Array) {
//         Type resolved_elem = resolve_compatible(t1.children[0],
//         t2.children[0]); return Type::make_array(resolved_elem);
//     }
//     return t1;
// }

// Function
Function::Function(std::vector<std::unique_ptr<IType>> param_types,
                   std::unique_ptr<IType> return_type)
    : param_types_(std::move(param_types)),
      return_type_(std::move(return_type)) {
    assert(dynamic_cast<const Tuple *>(return_type_.get()) != nullptr);
};
std::string Function::to_string() const {
    return std::format("fn({}) -> {}", ::join(param_types()),
                       return_type_->to_string());
}
bool Function::equals(const IType &other) const {
    if (const Function *rhs = dynamic_cast<const Function *>(&other)) {
        if (param_types_.size() != rhs->param_types_.size())
            return false;
        for (size_t i = 0; i < param_types_.size(); i++) {
            if (!param_types_[i]->equals(*rhs->param_types_[i]))
                return false;
        }
        return return_type_->equals(*rhs->return_type_);
    }
    return false;
}
const std::vector<std::unique_ptr<IType>> *Function::param_types() const {
    return &param_types_;
}
const IType *Function::return_type() const {
    Tuple *raw_retval = reinterpret_cast<Tuple *>(return_type_.get());
    if (raw_retval->element_types()->size() == 1) {
        return raw_retval->element_types()->at(0).get();
    }
    return raw_retval;
}
std::unique_ptr<Function>
Function::make(std::vector<std::unique_ptr<IType>> param_types,
               std::unique_ptr<IType> return_type) {
    return std::unique_ptr<Function>(
        new Function(std::move(param_types), std::move(return_type)));
}
std::unique_ptr<IType> Function::clone() const {
    std::vector<std::unique_ptr<IType>> cloned_params;
    for (const auto &param : param_types_) {
        cloned_params.push_back(param->clone());
    }
    return Function::make(std::move(cloned_params), return_type_->clone());
}

} // namespace eta
