#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include "parser.tab.hpp"
#include "lexer.hpp"
#include "location_t.hpp"
#include "exceptions.hpp"

using Token = eta::BisonParser::token::token_kind_type;

// Short helper: T(tok, text, sl, sc, el, ec) instead of LexerOutput{Token::tok, ...}
#define T(tok, txt, sl, sc, el, ec) LexerOutput{Token::tok, txt, sl, sc, el, ec}

class LexerOutput {
private:
    Token token;
    std::string text;
    eta::location_t loc;

public:
    static uint16_t s_test_file_id;
    LexerOutput(Token t, std::string txt, int sl, int sc, int el, int ec) :
        token(t), text(txt), loc({s_test_file_id, {sl,sc},{el,ec}}) {}

    LexerOutput(Token t, std::string txt, eta::location_t loc) :
        token(t), text(txt), loc(loc) {}

    bool equals(const LexerOutput& other){
        return ( token == other.token ) && 
            ( text.compare(other.text) == 0 ) && 
            ( loc.equals(other.loc) );
    }

    Token get_token() const { return token; }
    const std::string& get_text() const { return text; }

    std::string to_string() {
        std::string result = "LexerOutput { ";
        result += "token: " + std::to_string(static_cast<int>(token));
        result += ", text: \"" + text + "\"";
        result += ", loc: " + loc.to_string(); 
        
        result += " }";
        return result;
    }
};

uint16_t LexerOutput::s_test_file_id = 1;

class LexerTestCase {
private:
    std::string name;
    std::stringstream input;
    std::stringstream sink;

    std::vector<LexerOutput> expected_output;

public:
    LexerTestCase(std::string name, std::string input) : name(name), input(std::stringstream(input)) {}

    const std::string& get_name() const { return name; }

    bool run() {
        const bool dump = false;
        const bool is_eta = true;
        const bool debug = false;

        // Expected tokens: ETA_START is always first, then user-provided expected_output
        std::vector<LexerOutput> full_expected;
        full_expected.reserve(1 + expected_output.size());
        full_expected.push_back(LexerOutput{Token::ETA_START, "ETA_START", 1, 1, 1, 1});
        for (const auto& e : expected_output)
            full_expected.push_back(e);

        eta::Lexer lexer{LexerOutput::s_test_file_id, input, sink, dump, is_eta, debug};
        eta::BisonParser::semantic_type t;
        eta::location_t loc;

        int actual_token_int;
        size_t index = 0;

        // Loop as long as yylex returns a token (non-zero/non-EOF)
        while (true) {
            try {
                actual_token_int = lexer.yylex(&t, &loc);
            } catch (const LexicalError& e) {
                // Lexer threw (e.g. invalid unicode): treat as expected if test expects YYerror with this message
                // If we haven't consumed ETA_START yet, the expected error might be at index 0 or 1.
                for (size_t i = index; i < full_expected.size(); i++) {
                    auto& exp = full_expected[i];
                    if (exp.get_token() == Token::YYerror && exp.get_text() == e.get_msg()) {
                        return true;  // expected this error; stop on first error
                    }
                }
                if (index >= full_expected.size()) {
                    std::cout << "Lexer test case \"" << name << "\" failed.\n"
                              << "Reason: Lexer threw unexpected exception.\n"
                              << "Message: " << e.get_msg() << std::endl;
                    return false;
                }
                auto& expected = full_expected[index];
                std::cout << "Lexer test case \"" << name << "\" failed.\n"
                          << "Reason: Lexer threw exception but expected different token or message.\n"
                          << "Expected token: " << static_cast<int>(expected.get_token()) << ", text: \"" << expected.get_text() << "\"\n"
                          << "Exception: " << e.get_msg() << std::endl;
                return false;
            }
            if (actual_token_int == 0) break;

            Token actual_token = Token(actual_token_int);
            LexerOutput actual{actual_token, lexer.get_display_text(), loc};

            // FAIL 1: Lexer produced a token, but we ran out of expected outputs
            if (index >= full_expected.size()) {
                std::cout << "Lexer test case \"" << name << "\" failed.\n"
                          << "Reason: Lexer produced unexpected extra token.\n"
                          << "Extra Actual: " << actual.to_string() << std::endl;
                return false;
            }

            // FAIL 2: The tokens do not match
            auto& expected = full_expected[index];
            if (!actual.equals(expected)) {
                std::cout << "Lexer test case \"" << name << "\" failed at token #" << (index + 1) << ".\n"
                          << "Expected: " << expected.to_string() << "\n"
                          << "Actual:   " << actual.to_string() << std::endl;
                return false;
            }

            index++;

            // Stop once we see an error token (expected or not—we already matched above)
            if (actual_token == Token::YYerror)
                return true;
        }

        // FAIL 3: Lexer finished (EOF), but we still have expected tokens left
        if (index < full_expected.size()) {
            std::cout << "Lexer test case \"" << name << "\" failed.\n"
                      << "Reason: Lexer stopped early (Missing expected tokens).\n"
                      << "Next Expected: " << full_expected[index].to_string() << std::endl;
            return false;
        }

        return true;
    }

    // Note: push_back creates copy of [output]. But probably negligible
    LexerTestCase& operator<<(const LexerOutput& output) {
        expected_output.push_back(output);
        return *this;
    }
};
int main() {
    LexerOutput::s_test_file_id = eta::location_t::register_file("(lexer-test)");

    std::cout<< "Running Lexer Tests..." << std::endl << std::endl;
    int passed = 0;
    std::vector<LexerTestCase> tests;

    // --- 1. Keyword & Operator Priority ---
    tests.emplace_back("Keyword Priority", "return use if")
        << T(RETURN, "return", 1, 1, 1, 7)
        << T(USE, "use", 1, 8, 1, 11)
        << T(IF, "if", 1, 12, 1, 14);

    tests.emplace_back("Special Operators", "a *>> b")
        << T(IDENTIFIER, "a", 1, 1, 1, 2)
        << T(HIGH_MULT, "*>>", 1, 3, 1, 6)
        << T(IDENTIFIER, "b", 1, 7, 1, 8);

    tests.emplace_back("Greedy Equals Munch", "===")
        << T(EQ, "==", 1, 1, 1, 3)
        << T(GETS, "=", 1, 3, 1, 4);

    // --- 2. String & Character Literals ---
    tests.emplace_back("String Start Column", "s = \"Hello\"")
        << T(IDENTIFIER, "s", 1, 1, 1, 2)
        << T(GETS, "=", 1, 3, 1, 4)
        << T(STRING, "Hello", 1, 5, 1, 12);

    tests.emplace_back("Char Escapes", "'\\n' '\\x{64}'")
        << T(CHAR, "\\n", 1, 1, 1, 5)
        << T(CHAR, "d", 1, 6, 1, 14);

    tests.emplace_back("Empty String", "\"\"")
        << T(STRING, "", 1, 1, 1, 3);

    // '\''  character \'  or character '

    tests.emplace_back("Escaped Quote Char", "'\\''")
        << T(CHAR, "\\\'", 1, 1, 1, 5);

    tests.emplace_back("String Escape: Backslash before Quote", "\"\\\\\"")
        << T(STRING, "\\\\", 1, 1, 1, 5);

    tests.emplace_back("String Escape: Escaped Quote", "\"A\\\"B\"")
        << T(STRING, "A\\\"B", 1, 1, 1, 7);

    tests.emplace_back("Complex String Escapes", "\"Tab\\tNull\\0Quote\\\"//\"")
        << T(STRING, "Tab\\tNull\\0Quote\\\"//", 1, 1, 1, 23);

    // --- 3. Unicode & Boundaries ---
    tests.emplace_back("Char: Unicode Max Valid", "'\\x{10FFFF}'")
        << T(CHAR, "\\x{10FFFF}", 1, 1, 1, 13);

    tests.emplace_back("Char: Unicode Min Valid", "'\\x{0}'")
        << T(CHAR, "\\x{00}", 1, 1, 1, 8);

    tests.emplace_back("String: Unicode Max Valid", "\"\\x{10FFFF}\"")
        << T(STRING, "\\x{10FFFF}", 1, 1, 1, 13);

    // --- 4. Coordinate Tracking & Layout ---
    tests.emplace_back("Multi-line Tracking", "int x\nwhile true")
        << T(INT, "int", 1, 1, 1, 4)
        << T(IDENTIFIER, "x", 1, 5, 1, 6)
        << T(WHILE, "while", 2, 1, 2, 6)
        << T(TRUE, "true", 2, 7, 2, 11);

    tests.emplace_back("Leading Zero Split", "007")
        << T(INTEGER, "0", 1, 1, 1, 2)
        << T(INTEGER, "0", 1, 2, 1, 3)
        << T(INTEGER, "7", 1, 3, 1, 4);

    tests.emplace_back("Comment and Newline Reset", "x // comment\ny")
        << T(IDENTIFIER, "x", 1, 1, 1, 2)
        << T(IDENTIFIER, "y", 2, 1, 2, 2);

    tests.emplace_back("Layout: Non-standard Whitespace", "x\ry\fz")
        << T(IDENTIFIER, "x", 1, 1, 1, 2)
        << T(IDENTIFIER, "y", 1, 3, 1, 4)
        << T(IDENTIFIER, "z", 1, 5, 1, 6);

    // // --- 5. Error Cases (Stops on first error) ---
    tests.emplace_back("Empty Char Error", "'' this")
        << T(YYerror, "empty character literal", 1, 1, 1, 3);

    tests.emplace_back("Char: Unicode Smallest Invalid", "'\\x{110000}'")
        << T(YYerror, "Invalid unicode codepoint", 1, 1, 1, 12);

    tests.emplace_back("Multi-line String Error", "\"Hello\nWorld\"")
        << T(YYerror, "String literal spans multiple lines", 1, 1, 2, 1);

    tests.emplace_back("Unexpected EOD: String", "\"Hello")
        << T(YYerror, "Unclosed string literal", 1, 1, 1, 7);

    tests.emplace_back("Char: Unicode Invalid Surrogate", "'\\x{D800}'")
        << T(YYerror, "Invalid unicode codepoint", 1, 1, 1, 10);

    tests.emplace_back("String: Unicode Invalid Surrogate", "\"\\x{D800}\"")
        << T(YYerror, "Invalid unicode codepoint", 1, 1, 1, 10);

    // --- 7. Mixed Input & Greedy Lexing ---
    tests.emplace_back("Mixed Input", "x:bool = 4all")
        << T(IDENTIFIER, "x", 1, 1, 1, 2)
        << T(COLON, ":", 1, 2, 1, 3)
        << T(BOOL, "bool", 1, 3, 1, 7)
        << T(GETS, "=", 1, 8, 1, 9)
        << T(INTEGER, "4", 1, 10, 1, 11)
        << T(IDENTIFIER, "all", 1, 11, 1, 14);

    // --- 8. Specific Escape & Comment Logic ---
    // '\t' '\0' '\\'
    tests.emplace_back("Uncommon Char Escapes", "'\\t' '\\0' '\\\\'")
        << T(CHAR, "\\t", 1, 1, 1, 5)
        << T(CHAR, "\\0", 1, 6, 1, 10)
        << T(CHAR, "\\\\", 1, 11, 1, 15);

    tests.emplace_back("Comment Inside String", "\"// No Han Solo\"")
        << T(STRING, "// No Han Solo", 1, 1, 1, 17);

    // --- 9. More Error States ---
    tests.emplace_back("Multi-line Char Error", "'\n'")
        << T(YYerror, "error:Invalid character constant", 1, 1, 2, 1);

    tests.emplace_back("Unexpected EOD: Char", "'a")
        << T(YYerror, "Unclosed character literal", 1, 1, 1, 3);

    // --- Run All Tests ---
    for (auto& test : tests) {
        bool ok = test.run();
        std::cout << (ok ? "PASS" : "FAIL") << "  " << test.get_name() << std::endl;
        if (ok) passed++;
    }

    std::cout << "\n--- Final Result: " << passed << " / " << tests.size() << " passed ---" << std::endl;
    return (passed == (int)tests.size()) ? 0 : 1;
}