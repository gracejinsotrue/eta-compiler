#include "token.hpp"

#ifndef CPPLEXER_H
#define CPPLEXER_H

#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif

#include <string>



class Adapter : public yyFlexLexer {
public:
    Adapter() {}
    
    int lineNumber() const { return currentLine; }
    int column() const { return currentColumn; }
    
    int currentLine = 1;
    int currentColumn = 1;
    
    TokenValue value;

    TokenType next();
private:
    // This is the raw scanner function Flex generates
    int yylex() override;
};

#endif
