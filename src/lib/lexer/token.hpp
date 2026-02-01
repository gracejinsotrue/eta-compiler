#pragma once
#include <string>
enum TokenType {
    END,
    IDENT,
    CHAR,
    STRING,
    INTEGER,
    SYMBOL,
    KEYWORD
};

struct TokenValue {
  std::string text;
};

