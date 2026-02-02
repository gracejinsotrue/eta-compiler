#include "token.hpp"

#ifndef CPPLEXER_H
#define CPPLEXER_H

#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif

class Adapter : public yyFlexLexer {
  public:
    Adapter() {}

    /**
     * Returns the line number of the current lexeme
     */
    int lineNumber() const { return currentLine; }
    /**
     * Returns the column number of the current lexeme
     */
    int column() const { return currentColumn; }

    int currentLine = 1;
    int currentColumn = 1;

    TokenValue value;

    /**
     * Gets the next lexed token
     */
    TokenType next();

  private:
    // This is the raw scanner function Flex generates
    int yylex() override;
};

#endif
