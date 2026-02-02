#include "token.hpp"

#ifndef CPPLEXER_H
#define CPPLEXER_H

#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif

class Adapter : public yyFlexLexer {
  public:
    Adapter(); // Call if reading from stdin/terminal

    Adapter(std::istream& stream, std::ostream& output = std::cout); // Call if reading from an existing stream/file
    
    
    /**
     * Returns the line number of the current lexeme
     */
    int lineNumber() const { return current_line_; }
    /**
     * Returns the column number of the current lexeme
     */
    int column() const { return current_column_; }




    TokenValue value;

    /**
     * Gets the next lexed token
     */
    TokenType next();

  private:
    // This is the raw scanner function Flex generates
    int yylex() override;
    int start_column_; // See if making this private breaks anything

    int current_line_;
    int current_column_;
};

#endif
