#ifndef __SEMA_CONTEXT_HPP__
#define __SEMA_CONTEXT_HPP__

#include "type.hpp"
#include <memory>
#include <string>
#include <unordered_map>

namespace eta {

class Context {
  private:
    std::unordered_map<std::string, IType *> table;
    Context *parent_;
    std::vector<std::unique_ptr<Context>> children;

  public:
    // Initialise a new Context with a pointer to its parent
    Context(Context *parent);

    // Recursively lookup the type corresponding to the symbol. Checks parent
    // scopes through the root
    IType *lookup(const std::string &symbol);
    // Checks whether the current Context contains a symbol
    bool contains_local(const std::string &symbol) const;
    // Checks whether the symbol exists in this scope or any ancestor scope
    bool contains(const std::string &symbol) const;
    // Add a new symbol->type mapping
    void insert(const std::string &symbol, IType *type);
    void merge(std::unique_ptr<Context> other);

    // Adds a child to this Context
    Context *make_child();
    // Gets a reference to this Context's parent
    Context *parent();
};

} // namespace eta
#endif
