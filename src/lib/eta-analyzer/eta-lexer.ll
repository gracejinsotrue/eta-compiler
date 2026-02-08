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
    #include <codecvt>
    #include <cstdint>
    #include <locale>
    #include <string>
    
    using namespace eta;
    
    #undef  YY_DECL
    #define YY_DECL int EtaLexer::yylex(EtaBisonParser::semantic_type* const lval, location_t *const lloc)
    
    #define YY_USER_INIT yylval_ = lval; yylloc_ = lloc;
    
    #define YY_USER_ACTION copy_location();

#define LOG_RETURN(tokentype)
    update the diagnostic string here
    return tokentype;


    const uint32_t parse_codepoint(std::string lexeme) {
        auto hex = lexeme.substr(3, lexeme.size() - 4);
        return std::stoul("0x" + hex, nullptr, 16);
    }

    const bool is_valid_scalar(uint32_t codepoint) {
        return codepoint <= 0x10FFFF &&
               !(codepoint >= 0xD800 && codepoint <= 0xDFFF);
    }

    const std::string encode_utf8(uint32_t codepoint) {
        std::u32string ustring{codepoint};
        // we pretend to not see the deprecated code
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
        std::wstring_convert<std::codecvt_utf8<char32_t>, char32_t> converter;
        #pragma GCC diagnostic pop
        return converter.to_bytes(ustring);
    }

    std::string string_buf;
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

%s CHAR_START
%s CHAR_END
%s STRING_STATE
%%

%{
    using Token = EtaBisonParser::token;
%}

<INITIAL>' {
    string_buf.clear();
    // token.reset();
    // token.set_row(lineno());
    // token.set_col(start_column_ + 1);
    BEGIN(CHAR_START);
}

<INITIAL>\" {
    string_buf.clear();
    BEGIN(STRING_STATE);
}

<CHAR_START>{

    /* Rule to catch the empty character literal error */
    ' {
        BEGIN(INITIAL);
        // token.set_text("error:empty character literal"); 
        // return ERROR;
    }

    /* If we hit a literal newline byte, the literal is malformed. */
    \n {
        BEGIN(INITIAL);
        // current_column_ = 0; 
        // token.set_text("error:Invalid character constant");
        // return ERROR;
    }

    \\\\ {
        string_buf = "\\";
        BEGIN(CHAR_END);
    }

    \\n {
        string_buf = "\n";
        BEGIN(CHAR_END);
    }

    \\' {
        string_buf = "'";
        BEGIN(CHAR_END);
    }

    \\0 {
        string_buf = "\0";
        BEGIN(CHAR_END);
    }

    \\t {
        string_buf = "\t";
        BEGIN(CHAR_END);
    }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(yytext);
        if (!is_valid_scalar(codepoint)) {
            // string_buf = ("error:invalid unicode codepoint");
            // return ERROR;
        }


        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            // TODO: we need to add the diagnostic of the raw literal here:
            // std::format("\\x{{{:02X}}}", codepoint)
            string_buf.append(char_val);
        } else {
            string_buf.append(encode_utf8(codepoint));
        }
        BEGIN(CHAR_END);
    }

    {Char} {
        string_buf = yytext;
        BEGIN(CHAR_END);
    }

    /*  Add a fallback for illegal characters inside the character literal */
    . {
        BEGIN(INITIAL);
        // token.set_text("error:Invalid character constant");
        // return ERROR;
    }

}

<CHAR_END>{
    ' {
        BEGIN(INITIAL);
        yylval_->emplace<std::string>(string_buf);
        return Token::CHAR;
    }

    \n {
        BEGIN(INITIAL);
        // current_column_ = 0;
        // token.set_text("error:invalid character literal");
        // return ERROR;
    }

    . {
        BEGIN(INITIAL);
        // token.set_text("error:invalid character literal");
        // return ERROR;
    }
}


<CHAR_START><<EOF>> {
    BEGIN(INITIAL);
    // token.set_text("error:unclosed character literal");
    // return ERROR;
}

<CHAR_END><<EOF>> {
    BEGIN(INITIAL);
    // token.set_text("error:unclosed character literal");
    // return ERROR;
}

<STRING_STATE><<EOF>> {
    BEGIN(INITIAL);
    // token.set_text("error:unclosed string literal");
    // return ERROR;
}

<STRING_STATE>{
    /* Rule to fail if string spans multiple lines */
    \n {
        BEGIN(INITIAL);
        // current_column_ = 0;
        // token.set_text("error:string literal spans multiple lines");
        // return ERROR;
    }
    
    \\\\ {
        string_buf.append("\\");
    }

    \\n {
        string_buf.append("\n");
    }

    \\\" {
        string_buf.append("\"");
    }

    \\0 {
        string_buf.append("\0");
    }

    \\t {
        string_buf.append("\t");
    }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(yytext);
        if (!is_valid_scalar(codepoint)) {
            // token.set_text("error:invalid unicode codepoint");
            // return ERROR;
        }

        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            // TODO: we need to add the diagnostic of the raw literal here:
            // std::format("\\x{{{:02X}}}", codepoint)
            string_buf.append(char_val);
        } else {
            string_buf.append(encode_utf8(codepoint));
        }
    }

    {StringLiteral} {
        string_buf.append(yytext);
    }

    \" {
        yylval_->emplace<std::string>(string_buf);
        BEGIN(INITIAL);
        return Token::STRING;
    }
}

<INITIAL>{
    {Comment} { /* discard */ }

    "int" return Token::INT;
    "bool" return Token::BOOL;
    "true" return Token::TRUE;
    "false" return Token::FALSE;
    "if" return Token::IF;
    "else" return Token::ELSE;
    "while" return Token::WHILE;
    "return" return Token::RETURN;
    "use" return Token::USE;
    "length" return Token::LENGTH;

    "+" return Token::PLUS;
    "-" return Token::MINUS;
    "*" return Token::TIMES;
    "*>>" return Token::HIGH_MULT;
    "/" return Token::DIV;
    "%" return Token::MOD;
    "==" return Token::EQ;
    "!=" return Token::NEQ;
    "<" return Token::LT;
    "<=" return Token::LEQ;
    ">=" return Token::GEQ;
    ">" return Token::GT;
    "&" return Token::AND;
    "|" return Token::OR;
    "!" return Token::NOT;
    "=" return Token::GETS;

    "(" return Token::LPAREN;
    ")" return Token::RPAREN;
    "{" return Token::LBRACE;
    "}" return Token::RBRACE;
    "[" return Token::LBRACKET;
    "]" return Token::RBRACKET;
    "," return Token::COMMA;
    ":" return Token::COLON;
    ";" return Token::SEMICOLON;
    "_" return Token::UNDERSCORE;

    {Integer} {
        yylval_->emplace<uint64_t>(std::stoull(yytext));
        return Token::INTEGER;
    }

    {Identifier} { 
        yylval_->emplace<std::string>(yytext);
        return Token::IDENTIFIER;
    }

}

