#pragma once

#include <string>
#include <optional>

namespace eta::codegen {
struct TempMap {
    virtual std::optional<std::string> to_string(const std::string& tmp) = 0;
};
}