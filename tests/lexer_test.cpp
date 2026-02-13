#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include "parser.tab.hpp"
#include "lexer.hpp"
#include "location_t.hpp"

using Token = eta::BisonParser::token::token_kind_type;

class LexerOutput {
private:
    Token token;
    std::string text;
    eta::location_t loc;

public:
    LexerOutput(Token t, std::string txt, int sl, int sc, int el, int ec) :
        token(t), text(txt), loc({{sl,sc},{el,ec}}) {}

    LexerOutput(Token t, std::string txt, eta::location_t loc) :
        token(t), text(txt), loc(loc) {}

    bool equals(const LexerOutput& other){
        return ( token == other.token ) && 
            ( text.compare(other.text) == 0 ) && 
            ( loc.equals(other.loc) );
    }

    std::string to_string() {
        std::string result = "LexerOutput { ";
        result += "token: " + std::to_string(static_cast<int>(token));
        result += ", text: \"" + text + "\"";
        result += ", loc: " + loc.to_string(); 
        
        result += " }";
        return result;
    }
};

class LexerTestCase {
private:
    std::string name;
    std::stringstream input;
    std::stringstream sink;

    std::vector<LexerOutput> expected_output;

public:
    LexerTestCase(std::string name, std::string input) : name(name), input(std::stringstream(input)) {}

    bool run() {
        eta::Lexer lexer{input, sink, false, false, false};
        eta::BisonParser::semantic_type t;
        eta::location_t loc;

        int actual_token_int;
        size_t index = 0;

        // Loop as long as yylex returns a token (non-zero/non-EOF)
        while ((actual_token_int = lexer.yylex(&t, &loc)) != 0) {
            Token actual_token = Token(actual_token_int);
            LexerOutput actual{actual_token, lexer.get_display_text(), loc};

            // FAIL 1: Lexer produced a token, but we ran out of expected outputs
            if (index >= expected_output.size()) {
                std::cout << "Lexer test case \"" << name << "\" failed.\n"
                          << "Reason: Lexer produced unexpected extra token.\n"
                          << "Extra Actual: " << actual.to_string() << std::endl;
                return false;
            }

            // FAIL 2: The tokens do not match
            auto& expected = expected_output[index];
            if (!actual.equals(expected)) {
                std::cout << "Lexer test case \"" << name << "\" failed at token #" << (index + 1) << ".\n"
                          << "Expected: " << expected.to_string() << "\n"
                          << "Actual:   " << actual.to_string() << std::endl;
                return false;
            }

            index++;
        }

        // FAIL 3: Lexer finished (EOF), but we still have expected tokens left
        if (index < expected_output.size()) {
            std::cout << "Lexer test case \"" << name << "\" failed.\n"
                      << "Reason: Lexer stopped early (Missing expected tokens).\n"
                      << "Next Expected: " << expected_output[index].to_string() << std::endl;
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

int main(){
    int passed = 0;

    std::vector<LexerTestCase> tests;
    // tests.emplace_back("test1", "+-") 
    //     << LexerOutput{Token::PLUS, "+", 1,1,1,2}
    //     << LexerOutput{Token::MINUS, "+", 1,2,1,3};

    tests.emplace_back("Keyword Priority", "return use if")
        << LexerOutput{Token::ETA_START, "ETA_START", 1, 1, 1, 1}
        << LexerOutput{Token::RETURN, "return", 1, 1, 1, 7}
        << LexerOutput{Token::USE, "use", 1, 8, 1, 11}
        << LexerOutput{Token::IF, "if", 1, 12, 1, 14};

    tests.emplace_back("Special Operators", "a *>> b")
        << LexerOutput{Token::ETA_START, "ETA_START", 1, 1, 1, 1}
        << LexerOutput{Token::IDENTIFIER, "a", 1,1,1,2}
        << LexerOutput{Token::HIGH_MULT, "*>>", 1,3,1,6}
        << LexerOutput{Token::IDENTIFIER, "b", 1,7,1,8};

    tests.emplace_back("Char Escapes", "'\\n' '\\x{64}'")
        << LexerOutput{Token::ETA_START, "ETA_START", 1, 1, 1, 1}
        << LexerOutput{Token::CHAR, "\\n", 1,1,1,5}
        << LexerOutput{Token::CHAR, "d", 1,6,1,14};

    for(auto& test : tests){
        bool b = test.run();
        if(b) passed++;
    }

    std::cout << "Passed " << passed << " test cases out of " << tests.size() << std::endl;

    return 0;
}