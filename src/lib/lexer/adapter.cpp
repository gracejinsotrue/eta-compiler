#include "adapter.hpp"

TokenType Adapter::next() { return static_cast<TokenType>(yylex()); }
