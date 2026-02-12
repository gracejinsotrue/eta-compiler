#include "token.hpp"
#include <cstdint>

#ifndef CPPLEXER_H
#define CPPLEXER_H

#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif

class Adapter : public yyFlexLexer {
private:
    Token token;
    int start_column_;
    int current_line_;
    int current_column_;


public:
    /* Default constructor whose input output streams are std::cin std::cout.
        */
    Adapter();

    /**
     * Constructs a lexer that reads from [stream] and writes to [output].
     * The default [output] is std::cout.
     */
    Adapter(std::istream &stream, std::ostream &output = std::cout);

    /**
     * Advances the lexer by one step and returns a token type.
     * Modifies token.
     */
    Token next();

    /**
     * Returns the current line number in the source text.
     */
    int get_current_line() const { return current_line_; }

    /**
     * Returns the current column position (character offset) on the current
     * line.
     */
    int get_current_column() const { return current_column_; }

    
private:
    // Parses a Unicode codepoint from a Unicode literal lexeme of the form
    // \x{XXXXXX}
    const uint32_t parse_codepoint(std::string lexeme) const;

    // Checks if a Unicode codepoint is a valid scalar value
    const bool is_valid_scalar(uint32_t codepoint) const;

    // Encodes a Unicode codepoint into a UTF-8 string
    const std::string encode_utf8(uint32_t codepoint) const;

    int yylex() override; 
};

#endif
