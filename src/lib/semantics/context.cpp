#include "context.hpp"
#include <memory>

namespace eta {

Context::Context(Context *parent)
    : table(std::unordered_map<std::string, IType *>()),
      parent_(std::move(parent)) {};

Context *Context::make_child() {
    auto child = std::make_unique<Context>(this);
    children.push_back(std::move(child));
    return children.at(children.size() - 1).get();
}

IType *Context::lookup(const std::string &symbol) {
    auto iter = table.find(symbol);
    if (iter != table.end()) {
        return iter->second;
    }
    if (parent_ == nullptr) {
        return nullptr;
    }
    return parent_->lookup(symbol);
}

bool Context::contains_local(const std::string &symbol) const {
    return table.find(symbol) != table.end();
}

bool Context::contains(const std::string &symbol) const {
    if (table.find(symbol) != table.end()) {
        return true;
    }
    if (parent_ == nullptr) {
        return false;
    }
    return parent_->contains(symbol);
}

void Context::insert(const std::string &symbol, IType *type) {
    table.insert_or_assign(symbol, type);
}

void Context::merge(std::unique_ptr<Context> other) {
    for (auto &pair : other->table) {
        insert(pair.first, pair.second);
    }
}

} // namespace eta
