#ifndef __SEMA_TYPE_HPP__
#define __SEMA_TYPE_HPP__
#include <memory>
#include <vector>

namespace eta {
enum class TypeKind {
    Int,
    Bool,
    Array,
    Sequence,
    Func,
};

struct Type {
    TypeKind kind;

    // for array types
    std::unique_ptr<Type> array_element_type;

    // for tuple types
    std::vector<std::unique_ptr<Type>> elements;

    // for function types
    std::vector<std::unique_ptr<Type>> params;
    std::unique_ptr<Type> return_type;
};
} // namespace eta
#endif
