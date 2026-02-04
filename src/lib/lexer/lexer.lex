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
        value.set_position(lineno(), start_column_ + 1); \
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
    value.reset();
    value.set_position(lineno(), start_column_ + 1);
    BEGIN(CHAR_START);
}

<INITIAL>\" {
    value.reset();
    // Capture the column of the opening quote immediately
    value.set_position(lineno(), start_column_ + 1);
    BEGIN(STRING);
}

<CHAR_START>{

    /* Rule to catch the empty character literal error */
    ' {
        BEGIN(INITIAL);
        value.set("error:empty character literal"); 
        return ERROR;
    }

    /* If we hit a literal newline byte, the literal is malformed. */
    \n {
        BEGIN(INITIAL);
        current_column_ = 0; 
        value.set("error:Invalid character constant");
        return ERROR;
    }

    \\\\ {
        value.set("\\");
        BEGIN(CHAR_END);
    }

    \\n {
        value.set("\n", "\\n");
        BEGIN(CHAR_END);
    }

    \\' {
        value.set("'");
        BEGIN(CHAR_END);
    }

    \\0 {
        value.set("\0", "\\0");
        BEGIN(CHAR_END);
    }

    \\t {
        value.set("\t", "\\t");
        BEGIN(CHAR_END);
    }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(YYText());
        if (!is_valid_scalar(codepoint)) {
            value.set("error:invalid unicode codepoint");
            return ERROR;
        }


        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            value.append(char_val, std::format("\\x{{{:02X}}}", codepoint));
        } else {
            value.append(encode_utf8(codepoint));
        }
        BEGIN(CHAR_END);
    }

    {Char} {
        value.set(YYText());
        BEGIN(CHAR_END);
    }

    /*  Add a fallback for illegal characters inside the character literal */
    . {
        BEGIN(INITIAL);
        value.set("error:Invalid character constant");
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
        value.set("error:invalid character literal");
        return ERROR;
    }

    . {
        BEGIN(INITIAL);
        value.set("error:invalid character literal");
        return ERROR;
    }
}


<CHAR_START><<EOF>> {
    BEGIN(INITIAL);
    value.set("error:unclosed character literal");
    return ERROR;
}

<CHAR_END><<EOF>> {
    BEGIN(INITIAL);
    value.set("error:unclosed character literal");
    return ERROR;
}

<STRING><<EOF>> {
    BEGIN(INITIAL);
    value.set("error:unclosed string literal");
    return ERROR;
}


<STRING>{

    /* Rule to fail if string spans multiple lines */
    \n {
        BEGIN(INITIAL);
        current_column_ = 0;
        value.set("error:string literal spans multiple lines");
        return ERROR;
    }
    
    \\\\ {
        value.append("\\");
    }

    \\n {
        value.append("\n", "\\n");
    }

    \\\" {
        value.append("\"");
    }

    \\0 {
        value.append("\\0", "\\0");
    }

    \\t {
        value.append("\t", "\\t");
    }

    {UnicodeLiteral} {
        auto codepoint = parse_codepoint(YYText());
        if (!is_valid_scalar(codepoint)) {
            value.set("error:invalid unicode codepoint");
            return ERROR;
        }

        auto char_val = encode_utf8(codepoint);
        if (codepoint > std::numeric_limits<uint8_t>::max() ||
            !std::isprint(codepoint)) {
            value.append(char_val, std::format("\\x{{{:02X}}}", codepoint));
        } else {
            value.append(encode_utf8(codepoint));
        }

    }

    {StringLiteral} {
        value.append(YYText());
    }

    \" {
        BEGIN(INITIAL);
        return STRING;
    }
}

<INITIAL>{Keyword} {
    value.set(YYText());
    return KEYWORD;
}

<INITIAL>{Symbol} {
    value.set(YYText());
    return SYMBOL;
}

<INITIAL>{Identifier} { 
    value.set(YYText());
    return IDENT; 
}

<INITIAL>{Integer} { 
    value.set(YYText());
    return INTEGER; 
}

<INITIAL>{Comment} { /* discard */ }

. {
    value.set(std::format("error:unknown token: {}", YYText()));
    return ERROR;
}

%%
