#include "type.hpp"
#include <cassert>
#include <format>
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

std::string Unit::to_string() const { return "unit"; }
bool Unit::equals(const IType *other) const {
    return dynamic_cast<const Unit *>(other) != nullptr;
}

std::string Void::to_string() const { return "void"; }
bool Void::equals(const IType *other) const {
    return dynamic_cast<const Void *>(other) != nullptr;
}

std::string Int::to_string() const { return "int"; }
bool Int::equals(const IType *other) const {
    return dynamic_cast<const Int *>(other) != nullptr;
}

std::string Bool::to_string() const { return "bool"; }
bool Bool::equals(const IType *other) const {
    return dynamic_cast<const Bool *>(other) != nullptr;
}

Array::Array(std::unique_ptr<IType> element_type)
    : element_type_(std::move(element_type)) {};
std::string Array::to_string() const {
    return std::format("{}[]", element_type_->to_string());
}
bool Array::equals(const IType *other) const {
    if (const Array *rhs = dynamic_cast<const Array *>(other)) {
        return element_type_->equals(rhs->element_type_.get());
    }
    return false;
};
const IType *Array::element_type() const { return element_type_.get(); }

Tuple::Tuple(std::vector<std::unique_ptr<IType>> element_types)
    : element_types_(std::move(element_types)) {};
std::string Tuple::to_string() const {
    return std::format("({})", ::join(element_types()));
}
bool Tuple::equals(const IType *other) const {
    if (const Tuple *rhs = dynamic_cast<const Tuple *>(other)) {
        if (element_types_.size() != rhs->element_types_.size())
            return false;
        for (size_t i = 0; i < element_types_.size(); i++) {
            if (!element_types_[i]->equals(rhs->element_types_.at(i).get()))
                return false;
        }
        return true;
    }
    return false;
}
const std::vector<std::unique_ptr<IType>> *Tuple::element_types() const {
    return &element_types_;
}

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
bool Function::equals(const IType *other) const {
    if (const Function *rhs = dynamic_cast<const Function *>(other)) {
        if (param_types_.size() != rhs->param_types_.size())
            return false;
        for (size_t i = 0; i < param_types_.size(); i++) {
            if (!param_types_[i]->equals(rhs->param_types_.at(i).get()))
                return false;
        }
        return return_type_->equals(rhs->return_type_.get());
    }
    return false;
}
const std::vector<std::unique_ptr<IType>> *Function::param_types() const {
    return &param_types_;
}
const IType *Function::return_type() const { return return_type_.get(); }

} // namespace eta
