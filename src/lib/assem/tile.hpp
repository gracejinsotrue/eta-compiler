#pragma once

#include "ir/ir.hpp"
#include <concepts>

namespace eta::codegen {
template<typename T>
    requires(std::derived_from<T, ir::Node>)
T* as(ir::Node* n){ return dynamic_cast<T*>(n); }as


}