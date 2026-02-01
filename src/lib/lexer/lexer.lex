%option c++
%option noyywrap
%option yylineno
%option yyclass="Adapter"

%{
#include <iostream>
#include <string>
#include "adapter.hpp"
#include "token.hpp"
%}

Whitespace    [ \t\f\r\n]
Letter        [a-zA-Z]
Digit         [0-9]
Identifier    {Letter}({Digit}|{Letter}|_)*
Integer       0|-?[1-9]{Digit}*

%%

{Whitespace}  { /* ignore */ }

{Identifier}  { 
                value.text = YYText();
                return IDENT; 
              }



{Integer}     { 
                value.text = YYText();
                return INTEGER; 
              }

.             { std::cerr << "Unknown: " << YYText() << std::endl; }

%%

/* No main here, it's in your main.cpp */
