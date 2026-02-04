#include "token.hpp"

#ifndef CPPLEXER_H
#define CPPLEXER_H

#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif

class Adapter : public yyFlexLexer {
private:
    int yylex() override;
    int start_column_;
    int current_line_;
    int current_column_;

public:
    /**
     * Attributes of a token currently being lexed.
     * Modified by Adapter::next().
     * Side effect is defined in lexer.lex under #define YY_USER_ACTION and each action.
     */
    TokenValue value;

    /**
     * Default constructor whose input output streams are std::cin std::cout.
     */
    Adapter();

    /**
     * Constructs a lexer that reads from [stream] and writes to [output].
     * The default [output] is std::cout.
     */
    Adapter(std::istream& stream, std::ostream& output = std::cout);
    
    /**
     * Advances the lexer by one step and returns a token type.
     * Modifies this->value.
     */
    TokenType next();

    /**
     * Returns the current line number in the source text.
     */
    int get_current_line() const { return current_line_; }

    /**
     * Returns the current column position (character offset) on the current line.
     */
    int get_current_column() const { return current_column_; }

};

#endif
