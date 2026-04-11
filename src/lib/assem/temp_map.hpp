#pragma once

#include <optional>
#include <string>
#include "backend-utils/fresh_gen.hpp"

namespace eta::codegen {
struct TempMap {
  virtual std::optional<std::string> to_string(temp::Temp tmp) = 0;
};
} // namespace eta::codegen