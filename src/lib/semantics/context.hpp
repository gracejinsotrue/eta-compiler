#ifndef __SEMA_CONTEXT_HPP__
#define __SEMA_CONTEXT_HPP__

#include "type.hpp"
#include <memory>
#include <string>
#include <unordered_map>

namespace eta {

class Context {
  private:
    std::unordered_map<std::string, Type> table;
    Context *parent;
    std::vector<std::unique_ptr<Context>> children;

  public:
    Context(Context *parent);

    Type *lookup(std::string symbol);
    void insert(std::string symbol, Type type);

    Context *make_child();
    std::unique_ptr<Context> pop_scope();
};

} // namespace eta
#endif
