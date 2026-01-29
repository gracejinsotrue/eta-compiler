%option c++
%option noyywrap
%option yylineno

%{
#include <iostream>
#include <string>

/* We use an enum for return values */
enum TokenType {
    TOK_EOF = 0,
    TOK_IF = 1,
    TOK_ID,
    TOK_INT,
    TOK_FLOAT,
    TOK_DOT
};
%}

Whitespace    [ \t\f\r\n]
Letter        [a-zA-Z]
Digit         [0-9]
Identifier    {Letter}({Digit}|{Letter}|_)*
Integer       0|-?[1-9]{Digit}*
Float         {Digit}+"."{Digit}+

%%

{Whitespace}  { /* ignore */ }

"if"          { 
                std::cout << "IF" << std::endl; 
                return TOK_IF; 
              }

{Identifier}  { 
                std::cout << "ID(" << YYText() << ")" << std::endl; 
                return TOK_ID; 
              }

{Integer}     { 
                std::cout << "INT(" << YYText() << ")" << std::endl; 
                return TOK_INT; 
              }

{Float}       { 
                std::cout << "FLOAT(" << YYText() << ")" << std::endl; 
                return TOK_FLOAT; 
              }

"."           { 
                std::cout << "DOT" << std::endl; 
                return TOK_DOT; 
              }

.             { std::cerr << "Unknown: " << YYText() << std::endl; }

%%

/* No main here, it's in your main.cpp */
