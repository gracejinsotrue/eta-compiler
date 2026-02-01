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
Integer       0|[1-9]{Digit}*
Keyword       use|if|while|else|length|int|bool|true|false|_
Symbol        \+|\-|\*|\*>>|\/|\%|&|\||\!|=|==|!=|<|<=|>|>=|\(|\)|\[|\]|\{|\}|\:|\;|\,
Char          ({Letter}|{Digit}|\\x\{[0-9a-fA-F]{1,6}\}|\\\\|\\n|\\')
CharLiteral   '{Char}'
StringLiteral \"({Char}|\\\"|{Whitespace})*\"

%%

{Whitespace}  { /* ignore */ }

{CharLiteral} {
                std::string text = YYText();
                value.text = text.substr(1, text.size() - 2);
                return CHAR;
              }

{StringLiteral} {
                std::string text = YYText();
                value.text = text.substr(1, text.size() - 2);
                return STRING;
              }

{Keyword}     {
                value.text = YYText();
                return KEYWORD;
              }

{Symbol}      {
                value.text = YYText();
                return SYMBOL;
              }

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
