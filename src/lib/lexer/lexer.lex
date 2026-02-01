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
ASC           [\x00-\x21\x23-\x26\x28-\x7E]
U             [\x80-\xbf]
U2            [\xc2-\xdf]
U3            [\xe0-\xef]
U4            [\xf0-\xf4]
UANY          {ASC}|{U2}{U}|{U3}{U}{U}|{U4}{U}{U}{U}
Char          {UANY}|\\x\{[0-9a-fA-F]{1,6}\}|\\\\|\\n|\\'
/* Char          ({Letter}|{Digit}|\\x\{[0-9a-fA-F]{1,6}\}|\\\\|\\n|\\') */
CharLiteral   '{Char}'
StringLiteral \"({Char}|\\\"|{Whitespace}|')*\"
Comment       \/\/.*$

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

{Comment}     { /* discard */ }

.             { std::cerr << "Unknown: " << YYText() << std::endl; }

%%

/* No main here, it's in your main.cpp */
