#pragma once

#include <optional>
#include <string>

namespace eta::codegen {
struct TempMap {
  virtual std::optional<std::string> to_string(const std::string &tmp) = 0;
};
} // namespace eta::codegen