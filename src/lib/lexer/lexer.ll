/* Lines between %{...%} at the top are copied and pasted directly 
into the generated lexer.*/

/* TODO: Define actions.
Format goes like this:

regex { side_effect(); return Token::<token_type> }
where <token_type> needs to be replaced by the actual token type
defined in MyBisonParser::token.
*/

%{
    #include "my_lexer.hpp"
    #include "my_parser.tab.hpp"
    
    using namespace eta;
    
    #undef  YY_DECL
    #define YY_DECL int MyLexer::yylex(std::string *const lval, location_t *const lloc)
    
    #define YY_USER_INIT yylval = lval; yylloc = lloc;
    
    #define YY_USER_ACTION copy_location();
%}

%option c++ noyywrap debug

%option yyclass="MyLexer"
%option prefix="yy_analysis_"

%%

%{
    using Token = MyBisonParser::token;
%}

\n { ++current_line; }
[[:space:]] ;
Hello { return Token::HELLO; }
[[:alpha:]]+ { copy_value(); return Token::WORLD; }
. { return yytext[0]; }
