#ifndef __SEMA_SCOPE_HPP__
#define __SEMA_SCOPE_HPP__

#include "type.hpp"
#include <memory>
#include <string>
#include <unordered_map>
namespace eta {

class Scope {
  private:
    std::unordered_map<std::string, Type> table;

  public:
    std::unique_ptr<Scope> parent;

    inline const Type &get(std::string symbol) const;
    // inline void
};

} // namespace eta
#endif
