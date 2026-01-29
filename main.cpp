#include <iostream>
using namespace std;

#include "lex.yy.cc" 

int main() {
    FlexLexer* lexer = new yyFlexLexer;
    while(lexer->yylex() != 0);
    return 0;
}