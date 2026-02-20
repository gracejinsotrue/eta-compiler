#ifndef __SEMA_SYM_HPP__
#define __SEMA_SYM_HPP__
#include "type.hpp"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace eta {
struct Symbol {
    std::string name;
    std::unique_ptr<Type> type;

    // for dimension-initialised arrays
    std::vector<uint64_t> dimensions;

    // add more stuff here as necessary
};
} // namespace eta
#endif
