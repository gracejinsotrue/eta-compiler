#include "context.hpp"
#include <memory>
#include <optional>

namespace eta {

Context::Context(Context *parent)
    : table(std::unordered_map<std::string, Type>()),
      parent(std::move(parent)) {};

Context *Context::make_child() {
    auto child = std::make_unique<Context>(this);
    children.push_back(std::move(child));
    return children.at(children.size() - 1).get();
}

const Type *Context::lookup(std::string symbol) {
    auto iter = table.find(symbol);
    if (iter != table.end()) {
        return &iter->second;
    }
    if (parent == nullptr) {
        return nullptr;
    }
    return parent->lookup(symbol);
}
void Context::insert(std::string symbol, Type type) {
    table.insert_or_assign(symbol, type);
}

} // namespace eta
