#include "token.hpp"

#ifndef CPPLEXER_H
#define CPPLEXER_H

#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif

class Adapter : public yyFlexLexer {
  public:
    TokenValue value;

    Adapter(); // Call if reading from stdin/terminal

    Adapter(std::istream& stream, std::ostream& output = std::cout); // Call if reading from an existing stream/file
    
    /**
     * Advances the lexer by one step and returns a token type.
     */
    TokenType next();

    int get_current_line() const { return current_line_; }
    int get_current_column() const { return current_column_; }


  private:
    // This is the raw scanner function Flex generates
    int yylex() override;
    int start_column_;
    int current_line_;
    int current_column_;
};

#endif
