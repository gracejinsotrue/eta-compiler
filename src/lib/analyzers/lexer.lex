%{
    #include "lexer.hpp"
    #include "parser.tab.hpp"
    #include "exceptions.hpp"
    #include <codecvt>
    #include <cstdint>
    #include <locale>
    #include <string>
    #include <limits>
    #include <format>
    
    using namespace eta;
    
    #undef  YY_DECL
    #define YY_DECL int Lexer::yylex(BisonParser::semantic_type* const lval, location_t *const lloc)
    
    #define YY_USER_INIT do { \
        yylval_ = lval; \
        yylloc_ = lloc; \
        if (first_token_) { \
            first_token_ = false; \
            BEGIN(FIRST_TOKEN); \
        } \
    } while (0)


    #define YY_USER_ACTION \
        if (YY_START == STRING_STATE || YY_START == CHAR_START || YY_START == CHAR_END) { \
            start_line_ = anchor_line_; \
            start_column_ = anchor_col_; \
        } else { \
            start_line_ = current_line_; \
            start_column_ = current_column_; \
        } \
        /* Standard position updating logic */ \
        for (int i = 0; i < yyleng; i++) { \
            if (yytext[i] == '\n') { \
                current_line_++; \
                current_column_ = 1; \
            } else { \
                /* Fixes two-byte character incrementing column twice */ \
                unsigned char c = static_cast<unsigned char>(yytext[i]); \
                if ((c & 0xC0) != 0x80) { \
                    current_column_++; \
                } \
            } \
        } \
        end_line_ = current_line_; \
        end_column_ = current_column_; \
        copy_location();                                                                                      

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

    struct StringBuffer {
        std::string display_text;
        std::string text;

        StringBuffer() : display_text(""), text("") {}

        void append(std::string s) {
            display_text.append(s);
            text.append(s);
        }

        void append(std::string s, std::string ds){
            display_text.append(ds);
            text.append(s);
        }


        void set(std::string s) {
            display_text = s;
            text = s;
        }

        void set(std::string s, std::string ds){
            display_text = ds;
            text = s;
        }

        void clear(){
            text.clear();
            display_text.clear();
        }
    };

    StringBuffer string_buf;
    int anchor_line_;
    int anchor_col_;
%}

%option c++ noyywrap debug yylineno

%option yyclass="Lexer"
%option prefix="yy_eta_"

Newline       \n
Whitespace    [ \t\f\r]
Letter        [a-zA-Z]
Digit         [0-9]
Identifier    {Letter}({Digit}|{Letter}|\_|')*
Integer       0|[1-9]{Digit}*
ASC    [\x00-\x21\x23-\x26\x28-\x5B\x5D-\x7E]
U             [\x80-\xbf]
U2            [\xc2-\xdf]
U3            [\xe0-\xef]
U4            [\xf0-\xf4]
UANY          {ASC}|{U2}{U}|{U3}{U}{U}|{U4}{U}{U}{U}
UnicodeLiteral \\x\{[0-9a-fA-F]{1,6}\}
Char          {UANY}|{UnicodeLiteral}
CharLiteral   '{Char}'
StringLiteral {Char}|{Whitespace}|'
Comment       "//"[^\n]*

%s CHAR_START
%s CHAR_END
%s STRING_STATE
%s FIRST_TOKEN
%%

%{
    using Token = BisonParser::token;
%}


<FIRST_TOKEN>. {
    yyless(0);
    BEGIN(INITIAL);
    reset_position();
    yylloc_->filename = filename_; // Assigned only once at the start.
    yylloc_->start.line = 1;
    yylloc_->start.column = 1;
    yylloc_->end.line = 1;
    yylloc_->end.column = 1;
    {
        const char *t = (file_kind_ == FileKind::ETA_FILE) ? "ETA_START"
                                                           : "ETI_START";
        set_display_text(t);
    }
    return (file_kind_ == FileKind::ETA_FILE)
        ? static_cast<int>(BisonParser::token::ETA_START)
        : static_cast<int>(BisonParser::token::ETI_START);
}

<INITIAL>{
    [[:space:]] ;
    ' { string_buf.clear(); 
        anchor_line_ = start_line_;
        anchor_col_ = start_column_;
        BEGIN(CHAR_START); 
    }

    \" { string_buf.clear(); 
        anchor_line_ = start_line_;
        anchor_col_ = start_column_;
        BEGIN(STRING_STATE); 
    }
}

<CHAR_START>{

    /* Rule to catch the empty character literal error */
    ' {
        BEGIN(INITIAL);
        dump_token(Token::YYerror, "empty character literal"); 
        throw "Lexical Error";
        //throw eta::BisonParser::syntax_error(*lloc, "error:empty character literal");
    }

    /* If we hit a literal newline byte, the literal is malformed. */
    \n {
        BEGIN(INITIAL);
        dump_token(Token::YYerror, "Invalid character constant");
        //throw eta::BisonParser::syntax_error(*lloc, "error:Invalid character constant");
    }

    \\\\ {
        string_buf.set("\\", "\\\\");
        BEGIN(CHAR_END);
    }

    \\n {
        string_buf.set("\n", "\\n");
        BEGIN(CHAR_END);
    }

    \\' {
        string_buf.set("'", "\\'");
        BEGIN(CHAR_END);
    }

    \\0 {
        string_buf.set("\0", "\\0");
        BEGIN(CHAR_END);
    }

    \\t {
        string_buf.set("\t", "\\t");
        BEGIN(CHAR_END);
    }

    \" {
        /* matches '"' and outputs character " */
        string_buf.set("\"");
        BEGIN(CHAR_END);
    }

    \\\" { 
        /* matches '\"' and outputs character \" */
            string_buf.set("\"", "\\\""); 
            BEGIN(CHAR_END); 
        }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(yytext);
        if (!is_valid_scalar(codepoint)) {
            dump_token(Token::YYerror, "invalid unicode codepoint");
            //throw eta::BisonParser::syntax_error(*lloc, "error:invalid unicode codepoint");
        }


        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            string_buf.append(char_val, std::format("\\x{{{:02X}}}", codepoint));
        } else {
            string_buf.append(encode_utf8(codepoint));
        }
        BEGIN(CHAR_END);
    }

    {Char} {
        /* Reference compiler displays two bytes character using octal representation, 
        but we choose to just display it as is written in source code.*/
        string_buf.set(yytext);
        BEGIN(CHAR_END);
    }

    \\. {
            /* catches invalid escape sequences */
            BEGIN(INITIAL);
            dump_token(Token::YYerror, "invalid escape sequence");
            //throw eta::BisonParser::syntax_error(*lloc, "error:invalid escape sequence");
        }

    /*  Add a fallback for illegal characters inside the character literal */
    . {
        BEGIN(INITIAL);
        dump_token(Token::YYerror, "Invalid character constant");
        //throw eta::BisonParser::syntax_error(*lloc, "error:Invalid character constant");
    }

}

<CHAR_END>{
    ' {
        BEGIN(INITIAL);
        dump_token(Token::CHAR, string_buf.display_text);
        /* yylval_->emplace<std::string>(string_buf.text);*/ 
        /* .text stores raw bytes therefore \n is the actual newline byte, but if we have a char literal, it breaks the output because newline splits that char and then char is unreadable */
       /* .display_text contains the actual espaced form \n as 2 characters (it does not break char into a split newline) */
        yylval_->emplace<std::string>(string_buf.display_text);
        return Token::CHAR;
    }

    \n {
        BEGIN(INITIAL);
        dump_token(Token::YYerror, "invalid character literal");
        //throw eta::BisonParser::syntax_error(*lloc, "error:Invalid character literal");
    }

    . {
        BEGIN(INITIAL);
        dump_token(Token::YYerror, "invalid character literal");
        //throw eta::BisonParser::syntax_error(*lloc, "error:Invalid character literal");
    }
}


<CHAR_START><<EOF>> {
    BEGIN(INITIAL);
    dump_token(Token::YYerror,"error:unclosed character literal");
    //throw eta::BisonParser::syntax_error(*lloc, "error:unclosed character literal");
}

<CHAR_END><<EOF>> {
    BEGIN(INITIAL);
    dump_token(Token::YYerror,"error:unclosed character literal");
    //throw eta::BisonParser::syntax_error(*lloc, "error:unclosed character literal");
}

<STRING_STATE><<EOF>> {
    BEGIN(INITIAL);
    dump_token(Token::YYerror,"error:unclosed string literal");
    //throw eta::BisonParser::syntax_error(*lloc, "error:unclosed string constant");
}

<STRING_STATE>{
    /* Rule to fail if string spans multiple lines */
    \n {
        BEGIN(INITIAL);
        dump_token(Token::YYerror,"error:string literal spans multiple lines");
        //throw eta::BisonParser::syntax_error(*lloc, "error:string literal spans multiple lines");
    }
    
    \\\\ {
        string_buf.append("\\", "\\\\");
    }

    \\n {
        string_buf.append("\n", "\\n");
    }

    \\\" {
        string_buf.append("\"" , "\\\"");
    }

    \\0 {
        string_buf.append("\0", "\\0");
    }

    \\t {
        string_buf.append("\t", "\\t");
    }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(yytext);
        if (!is_valid_scalar(codepoint)) {
            dump_token(Token::YYerror,"error:invalid unicode codepoint");
            //throw eta::BisonParser::syntax_error(*lloc, "error:invalid unicode codepoint");
        }

        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            // TODO: we need to add the diagnostic of the raw literal here:
            // std::format("\\x{{{:02X}}}", codepoint)
            string_buf.append(char_val, std::format("\\x{{{:02X}}}", codepoint));
        } else {
            string_buf.append(encode_utf8(codepoint));
        }
    }

    {StringLiteral} {
        string_buf.append(yytext);
    }

    \" {
        BEGIN(INITIAL);
        dump_token(Token::STRING, string_buf.display_text);
        /* yylval_->emplace<std::string>(string_buf.text); */
        /* printing with raw newline bytre (with .text) will break output oops*/
        yylval_->emplace<std::string>(string_buf.display_text);
        return Token::STRING;
    }

    \\. {
            /* catches invalid escape sequences */
            BEGIN(INITIAL);
            dump_token(Token::YYerror, "Invalid escape sequence");
            //throw eta::BisonParser::syntax_error(*lloc, "error:invalid escape sequence");
        }
}

<INITIAL>{
    {Comment} { /* discard */ }

    "int"     { return dump_token(Token::INT, yytext); }
    "bool"    { return dump_token(Token::BOOL, yytext); }
    "true"    { return dump_token(Token::TRUE, yytext); }
    "false"   { return dump_token(Token::FALSE, yytext); }
    "if"      { return dump_token(Token::IF, yytext); }
    "else"    { return dump_token(Token::ELSE, yytext); }
    "while"   { return dump_token(Token::WHILE, yytext); }
    "return"  { return dump_token(Token::RETURN, yytext); }
    "use"     { return dump_token(Token::USE, yytext); }
    "length"  { return dump_token(Token::LENGTH, yytext); }

    /* operators — longest first */
    "*>>"     { return dump_token(Token::HIGH_MULT, yytext); }
    "+"       { return dump_token(Token::PLUS, yytext); }
    "-"       { return dump_token(Token::MINUS, yytext); }
    "*"       { return dump_token(Token::TIMES, yytext); }
    "/"       { return dump_token(Token::DIV, yytext); }
    "%"       { return dump_token(Token::MOD, yytext); }

    "=="      { return dump_token(Token::EQ, yytext); }
    "!="      { return dump_token(Token::NEQ, yytext); }
    "<="      { return dump_token(Token::LEQ, yytext); }
    ">="      { return dump_token(Token::GEQ, yytext); }
    "<"       { return dump_token(Token::LT, yytext); }
    ">"       { return dump_token(Token::GT, yytext); }

    "&"       { return dump_token(Token::AND, yytext); }
    "|"       { return dump_token(Token::OR, yytext); }
    "!"       { return dump_token(Token::NOT, yytext); }
    "="       { return dump_token(Token::GETS, yytext); }

    /* punctuation */
    "("       { return dump_token(Token::LPAREN, yytext); }
    ")"       { return dump_token(Token::RPAREN, yytext); }
    "{"       { return dump_token(Token::LBRACE, yytext); }
    "}"       { return dump_token(Token::RBRACE, yytext); }
    "["       { return dump_token(Token::LBRACKET, yytext); }
    "]"       { return dump_token(Token::RBRACKET, yytext); }
    ","       { return dump_token(Token::COMMA, yytext); }
    ":"       { return dump_token(Token::COLON, yytext); }
    ";"       { return dump_token(Token::SEMICOLON, yytext); }
    "_"       { return dump_token(Token::UNDERSCORE, yytext); }


    {Integer} {
        try {
            yylval_->emplace<uint64_t>(std::stoull(yytext));
            dump_token(Token::INTEGER, yytext);
        } catch (const std::out_of_range& e) {
            dump_token(Token::YYerror, "Integer literal too large");
            //throw eta::BisonParser::syntax_error(*lloc, "error:integer literal too large");
        }
        return Token::INTEGER;
    }

    {Identifier} { 
        dump_token(Token::IDENTIFIER, yytext);
        yylval_->emplace<std::string>(yytext);
        return Token::IDENTIFIER;
    }
}
. {
    dump_token(Token::YYerror, "Lexer: No matching regex"); 
    //throw eta::BisonParser::syntax_error(*lloc, "error:no matching regex");
}

