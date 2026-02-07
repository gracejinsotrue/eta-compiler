%option c++
%option noyywrap
%option yylineno
%option yyclass="Adapter"

%{
#include <iostream>
#include <string>
#include "adapter.hpp"
#include "token.hpp"
#include <format>
#include <limits>

/* YY_USER_ACTION is called before every rule's action code.
   We save the 'current' column as the 'start' of the token,
   then advance the 'current' column by the length of the match.
*/
#define YY_USER_ACTION \
    start_column_ = current_column_; \
    current_column_ += yyleng; \
    /* Only update the TokenValue's position if we are starting a new token */ \
    if (YY_START == INITIAL) { \
        token.set_row(lineno()); \
        token.set_col(start_column_ + 1); \
    }
%}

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

%s CHAR_START
%s CHAR_END
%s STRING
%%

<INITIAL>{Whitespace}  { /* ignore */ }

<INITIAL>{Newline} { 
    current_column_ = 0;
}

<INITIAL>' {
    token.reset();
    token.set_row(lineno());
    token.set_col(start_column_ + 1);
    BEGIN(CHAR_START);
}

<INITIAL>\" {
    token.reset();
    // Capture the column of the opening quote immediately
    token.set_row(lineno());
    token.set_col(start_column_ + 1);
    BEGIN(STRING);
}

<CHAR_START>{

    /* Rule to catch the empty character literal error */
    ' {
        BEGIN(INITIAL);
        token.set_text("error:empty character literal"); 
        return ERROR;
    }

    /* If we hit a literal newline byte, the literal is malformed. */
    \n {
        BEGIN(INITIAL);
        current_column_ = 0; 
        token.set_text("error:Invalid character constant");
        return ERROR;
    }

    \\\\ {
        token.set_text("\\");
        BEGIN(CHAR_END);
    }

    \\n {
        token.set_text("\n", "\\n");
        BEGIN(CHAR_END);
    }

    \\' {
        token.set_text("'");
        BEGIN(CHAR_END);
    }

    \\0 {
        token.set_text("\0", "\\0");
        BEGIN(CHAR_END);
    }

    \\t {
        token.set_text("\t", "\\t");
        BEGIN(CHAR_END);
    }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(YYText());
        if (!is_valid_scalar(codepoint)) {
            token.set_text("error:invalid unicode codepoint");
            return ERROR;
        }


        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            token.append_text(char_val, std::format("\\x{{{:02X}}}", codepoint));
        } else {
            token.append_text(encode_utf8(codepoint));
        }
        BEGIN(CHAR_END);
    }

    {Char} {
        token.set_text(YYText());
        BEGIN(CHAR_END);
    }

    /*  Add a fallback for illegal characters inside the character literal */
    . {
        BEGIN(INITIAL);
        token.set_text("error:Invalid character constant");
        return ERROR;
    }

}

<CHAR_END>{
    ' {
        BEGIN(INITIAL);
        return CHAR;
    }

    \n {
        BEGIN(INITIAL);
        current_column_ = 0;
        token.set_text("error:invalid character literal");
        return ERROR;
    }

    . {
        BEGIN(INITIAL);
        token.set_text("error:invalid character literal");
        return ERROR;
    }
}


<CHAR_START><<EOF>> {
    BEGIN(INITIAL);
    token.set_text("error:unclosed character literal");
    return ERROR;
}

<CHAR_END><<EOF>> {
    BEGIN(INITIAL);
    token.set_text("error:unclosed character literal");
    return ERROR;
}

<STRING><<EOF>> {
    BEGIN(INITIAL);
    token.set_text("error:unclosed string literal");
    return ERROR;
}


<STRING>{

    /* Rule to fail if string spans multiple lines */
    \n {
        BEGIN(INITIAL);
        current_column_ = 0;
        token.set_text("error:string literal spans multiple lines");
        return ERROR;
    }
    
    \\\\ {
        token.append_text("\\");
    }

    \\n {
        token.append_text("\n", "\\n");
    }

    \\\" {
        token.append_text("\"");
    }

    \\0 {
        token.append_text("\\0", "\\0");
    }

    \\t {
        token.append_text("\t", "\\t");
    }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(YYText());
        if (!is_valid_scalar(codepoint)) {
            token.set_text("error:invalid unicode codepoint");
            return ERROR;
        }

        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            token.append_text(char_val, std::format("\\x{{{:02X}}}", codepoint));
        } else {
            token.append_text(encode_utf8(codepoint));
        }

    }

    {StringLiteral} {
        token.append_text(YYText());
    }

    \" {
        BEGIN(INITIAL);
        return STRING;
    }
}

<INITIAL>{Keyword} {
    token.set_text(YYText());
    return KEYWORD;
}

<INITIAL>{Symbol} {
    token.set_text(YYText());
    return SYMBOL;
}

<INITIAL>{Identifier} { 
    token.set_text(YYText());
    return IDENT; 
}

<INITIAL>{Integer} { 
    token.set_text(YYText());
    return INTEGER; 
}

<INITIAL>{Comment} { /* discard */ }

. {
    token.set_text(std::format("error:unknown token: {}", YYText()));
    return ERROR;
}

%%
