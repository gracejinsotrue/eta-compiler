#include "adapter.hpp"

TokenType Adapter::next() { return static_cast<TokenType>(yylex()); }


Adapter::Adapter() : yyFlexLexer(), current_line_(1), current_column_(1) {

}


Adapter::Adapter(std::istream& stream, std::ostream& output) 
    : yyFlexLexer(stream, output), current_line_(1), current_column_(1) {

    }