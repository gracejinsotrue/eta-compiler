#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>
#include "adapter.hpp"
#include "token.hpp"

// Structure to define what we expect from the lexer
struct ExpectedToken {
    TokenType type;
    std::string display;
    int line;
    int col;
};

// Helper to convert TokenType to string for better error messages
std::string to_string(TokenType t) {
    switch (t) {
        case END:     return "END";
        case IDENT:   return "IDENT";
        case CHAR:    return "CHAR";
        case STRING:  return "STRING";
        case INTEGER: return "INTEGER";
        case SYMBOL:  return "SYMBOL";
        case KEYWORD: return "KEYWORD";
        case ERROR:   return "ERROR";
        default:      return "UNKNOWN";
    }
}

bool run_test(const std::string& name, const std::string& input, const std::vector<ExpectedToken>& expected) {
    std::stringstream in(input);
    std::stringstream dummy_out; // Lexer requires an ostream but we won't use it
    Adapter lexer(in, dummy_out);

    std::cout << "[TEST] " << std::left << std::setw(30) << name << " : ";

    for (size_t i = 0; i < expected.size(); ++i) {
        const auto& exp = expected[i];
        Token actual_token = lexer.next();
        TokenType actual_type = actual_token.get_type();

        // 1. Check Token Type
        if (actual_type != exp.type) {
            std::cout << "FAILED\n  Mismatch @ token " << i << ". Expected " << to_string(exp.type) 
                      << ", got " << to_string(actual_type) << std::endl;
            return false;
        }

        // 2. Check Display Value
        if (actual_token.get_display_text() != exp.display) {
            std::cout << "FAILED\n  Value mismatch @ token " << i << ". Expected '" << exp.display 
                      << "', got '" << actual_token.get_display_text() << "'" << std::endl;
            return false;
        }

        // 3. Check Position (Row:Col)
        if (actual_token.get_row() != exp.line || actual_token.get_col() != exp.col) {
            std::cout << "FAILED\n  Pos mismatch @ token " << i << ". Expected " << exp.line << ":" << exp.col 
                      << ", got " << actual_token.get_row() << ":" << actual_token.get_col() << std::endl;
            return false;
        }

        if (actual_type == ERROR && exp.type == ERROR) {
            // Stop further checks on error token
            std::cout << "PASSED" << std::endl;
            return true;
        }
    }




    // Ensure no trailing unexpected tokens
    Token final_token = lexer.next();
    TokenType final_token_type = final_token.get_type();
    if (final_token_type != END) {
        std::cout << "FAILED\n  Extra unexpected token after expected sequence." << std::endl;
        return false;
    }

    std::cout << "PASSED" << std::endl;
    return true;
}

int main() {
    int passed = 0;
    int total = 0;

    auto execute = [&](const std::string& name, const std::string& input, const std::vector<ExpectedToken>& expected) {
        total++;
        if (run_test(name, input, expected)) passed++;
    };

    std::cout << "--- Starting Eta Lexer In-Memory Suite ---\n" << std::endl;

    // Keyword vs Identifier Priority
    execute("Keyword Priority", "return use if", {
        {KEYWORD, "return", 1, 1},
        {KEYWORD, "use", 1, 8},
        {KEYWORD, "if", 1, 12}
    });

    // High Multiplication Operator
    execute("Special Operators", "a *>> b", {
        {IDENT, "a", 1, 1},
        {SYMBOL, "*>>", 1, 3},
        {IDENT, "b", 1, 7}
    });

    // String Column Start
    execute("String Start Column", "s = \"Hello\"", {
        {IDENT, "s", 1, 1},
        {SYMBOL, "=", 1, 3},
        {STRING, "Hello", 1, 5} 
    });

    // Character Literal with Escapes
    execute("Char Escapes", "'\\n' '\\x{64}'", {
        {CHAR, "\\n", 1, 1}, // \n
        {CHAR, "d", 1, 6} // \x{64} -> d
    });

    // Empty Char Literal
    execute("Empty Char Error", "'' this", {
        {ERROR, "error:empty character literal", 1, 1},
        {IDENT, "this", 1, 4}
    });

    execute("Empty String", "\"\"", {
        {STRING, "", 1, 1}
    });

    // Multi-line Coordinate Tracking
    execute("Multi-line Tracking", "int x\nwhile true", {
        {KEYWORD, "int", 1, 1},
        {IDENT, "x", 1, 5},
        {KEYWORD, "while", 2, 1},
        {KEYWORD, "true", 2, 7}
    });

    // Unicode Boundaries
    execute("Char: Unicode Max Valid", "'\\x{10FFFF}'", {
        {CHAR, "\\x{10FFFF}", 1, 1} 
    });
    execute("Char: Unicode Min Valid", "'\\x{0}'", {
        {CHAR, "\\x{00}", 1, 1} 
    });
    execute("Char: Unicode Smallest Invalid", "'\\x{110000}'", {
        {ERROR, "error:invalid unicode codepoint", 1, 1},
    });
    execute("Char: Unicode Invalid Surrogate", "'\\x{D800}'", {
        {ERROR, "error:invalid unicode codepoint", 1, 1}
    });


    execute("String: Unicode Max Valid", "\"\\x{10FFFF}\"", {
        {STRING, "\\x{10FFFF}", 1, 1} 
    });
    execute("String: Unicode Min Valid", "\"\\x{0}\"", {
        {STRING, "\\x{00}", 1, 1} 
    });
    execute("String: Unicode Smallest Invalid", "\"\\x{110000}\"", {
        {ERROR, "error:invalid unicode codepoint", 1, 1},
    });
    execute("String: Unicode Invalid Surrogate", "\"\\x{D800}\"", {
        {ERROR, "error:invalid unicode codepoint", 1, 1}
    });

    // Complex Case
    execute("Mixed Input", "x:bool = 4all", {
        {IDENT, "x", 1, 1},
        {SYMBOL, ":", 1, 2},
        {KEYWORD, "bool", 1, 3},
        {SYMBOL, "=", 1, 8},
        {INTEGER, "4", 1, 10},
        {IDENT, "all", 1, 11}
    });


    // --- Additional String & Char Escape Tests ---
    
    // Verifies the \t, \0, and \\ escapes missing from the harness
    execute("Uncommon Char Escapes", "'\\t' '\\0' '\\\\'", {
        {CHAR, "\\t", 1, 1},
        {CHAR, "\\0", 1, 6},
        {CHAR, "\\", 1, 11}
    });

    // Verifies escaped single quote inside a character literal
    execute("Escaped Quote Char", "'\\''", {
        {CHAR, "'", 1, 1}
    });

    //  "Tab\tNull\0Quote\"//"
    execute("Complex String Escapes", "\"Tab\\tNull\\0Quote\\\"//\"", {
        // 1. Enclosing quotes are removed.
        // 2. \t and \0 remain escaped in diagnostic output.
        // 3. \" becomes just " (the backslash is consumed as an escape).
        // 4. // is treated as literal text.
        {STRING, "Tab\\tNull\\0Quote\"//", 1, 1}
    });

    // Verifies that === is lexed as == and =
    execute("Greedy Equals Munch", "===", {
        {SYMBOL, "==", 1, 1},
        {SYMBOL, "=", 1, 3}
    });

    // Verifies that leading zeros split into individual '0' integers (No Octal)
    execute("Leading Zero Split", "007", {
        {INTEGER, "0", 1, 1},
        {INTEGER, "0", 1, 2},
        {INTEGER, "7", 1, 3}
    });

    // Verifies columns reset correctly after a comment and a newline
    execute("Comment and Newline Reset", "x // comment\ny", {
        {IDENT, "x", 1, 1},
        {IDENT, "y", 2, 1}
    });

    // The first two backslashes form a single escaped backslash; the quote terminates the string
    execute("String Escape: Backslash before Quote", "\"\\\\\"", {
        {STRING, "\\", 1, 1}
    });

    // Verifies that \" is treated as a literal quote and does not end the string
    execute("String Escape: Escaped Quote", "\"A\\\"B\"", {
        {STRING, "A\"B", 1, 1}
    });

    // Ensure \r (carriage return) or \f (form feed) do not break column counts
    execute("Layout: Non-standard Whitespace", "x\ry\fz", {
        {IDENT, "x", 1, 1},
        {IDENT, "y", 1, 3},
        {IDENT, "z", 1, 5}
    });


    // Verifies that strings are forbidden from spanning multiple lines
    execute("Multi-line String Error", "\"Hello\nWorld\"", {
        {ERROR, "error:string literal spans multiple lines", 1, 1}
    });

    execute("Multi-line Char Error", "\'\n\'", {
        {ERROR, "error:Invalid character constant", 1, 1}
    });

    // Verifies that unclosed strings at the end of the file are caught
    execute("Unexpected EOD: String", "\"Hello", {
        {ERROR, "error:unclosed string literal", 1, 1}
    });

    // Verifies that unclosed character literals at the end of the file are caught
    execute("Unexpected EOD: Char", "'a", {
        {ERROR, "error:unclosed character literal", 1, 1}
    });

    // Verifies that comments (//) are treated as literal text inside strings
    execute("Comment Inside String", "\"// No Han Solo\"", {
        {STRING, "// No Han Solo", 1, 1}
    });

    // Verifies the corrected diagnostic output for internal escaped quotes
    // The internal \" is displayed as just "
    execute("Complex String Escapes", "\"Tab\\tNull\\0Quote\\\"//\"", {
        {STRING, "Tab\\tNull\\0Quote\"//", 1, 1}
    });


    std::cout << "\n--- Summary: " << passed << " / " << total << " tests passed ---" << std::endl;
    
    return (passed == total) ? 0 : 1;
}