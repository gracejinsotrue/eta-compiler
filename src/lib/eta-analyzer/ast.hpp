#include <cstdint>
#include <string>

struct Expr {
    virtual ~Expr() = default;
};

struct IntExpr : Expr {
    uint64_t value;
    explicit IntExpr(uint64_t v) : value(v) {}
};

struct IdentExpr : Expr {
    std::string name;
    explicit IdentExpr(std::string n) : name(std::move(n)) {}
};
