/* Lines between %{...%} at the top are copied and pasted directly 
into the generated lexer.*/

/* TODO 1: Define actions.
Format goes like this:

regex { side_effect(); return Token::<token_type> }
where <token_type> needs to be replaced by the actual token type
defined in EtaBisonParser::token.
*/

/*
TODO 2: Implement token column calculation
*/

%{
    #include "eta-lexer.hpp"
    #include "eta-parser.tab.hpp"
    
    using namespace eta;
    
    #undef  YY_DECL
    #define YY_DECL int EtaLexer::yylex(std::string *const lval, location_t *const lloc)
    
    #define YY_USER_INIT yylval_ = lval; yylloc_ = lloc;
    
    #define YY_USER_ACTION copy_location();
%}

%option c++ noyywrap debug

%option yyclass="EtaLexer"
%option prefix="yy_eta_"

Newline       \n
Whitespace    [ \t\f\r]
Letter        [a-zA-Z]
Digit         [0-9]
Identifier    {Letter}({Digit}|{Letter}|\_|')*
Integer       0|[1-9]{Digit}*
Keyword       use|if|while|else|length|int|bool|true|false|return
Symbol        \+|\-|\*|\*>>|\/|\%|&|\||\!|=|==|!=|<|<=|>|>=|\(|\)|\[|\]|\{|\}|\:|\;|\,|_
ASC           [\x00-\x21\x23-\x26\x28-\x7E]
U             [\x80-\xbf]
U2            [\xc2-\xdf]
U3            [\xe0-\xef]
U4            [\xf0-\xf4]
UANY          {ASC}|{U2}{U}|{U3}{U}{U}|{U4}{U}{U}{U}
UnicodeLiteral \\x\{[0-9a-fA-F]{1,6}\}
Char          {UANY}|{UnicodeLiteral}
CharLiteral   '{Char}'
StringLiteral {Char}|{Whitespace}|'
Comment       \/\/.*$

%%

%{
    using Token = EtaBisonParser::token;
%}

\n { ++current_line_; current_column_ = 1; }
[[:space:]] ;
Hello { return Token::HELLO; }
[[:alpha:]]+ { copy_value(); return Token::WORLD; }
. { return yytext[0]; }
