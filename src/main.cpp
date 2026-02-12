#include "CLI11.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "ast.hpp"
#include "astprinter.hpp"
#include "lexer.hpp"
#include "parser.tab.hpp"

using namespace eta;

static std::ostream *g_current_output =
    nullptr; // static global pointer to hold current output stream

// for the error implementation this is prolly prone to change:
void eta::BisonParser::error(const location_type &l, const std::string &m) {
    if (g_current_output) {
        // Extract the unexpected token from Bison's message
        // Bison detailed errors look like: "syntax error, unexpected TOKEN,
        // expecting ..."
        std::string token;
        auto pos = m.find("unexpected ");
        if (pos != std::string::npos) {
            auto start = pos + 11; // length of "unexpected "
            auto end = m.find(',', start);
            if (end == std::string::npos)
                end = m.length();
            token = m.substr(start, end - start);
        }

        // Map Bison token names to their symbols
        static const std::unordered_map<std::string, std::string> token_map = {
            {"EQ", "=="},
            {"NEQ", "!="},
            {"LEQ", "<="},
            {"GEQ", ">="},
            {"LT", "<"},
            {"GT", ">"},
            {"PLUS", "+"},
            {"MINUS", "-"},
            {"TIMES", "*"},
            {"HIGH_MULT", "*>>"},
            {"DIV", "/"},
            {"MOD", "%"},
            {"AND", "&"},
            {"OR", "|"},
            {"NOT", "!"},
            {"GETS", "="},
            {"LPAREN", "("},
            {"RPAREN", ")"},
            {"LBRACE", "{"},
            {"RBRACE", "}"},
            {"LBRACKET", "["},
            {"RBRACKET", "]"},
            {"COMMA", ","},
            {"COLON", ":"},
            {"SEMICOLON", ";"},
            {"UNDERSCORE", "_"},
            {"INT", "int"},
            {"BOOL", "bool"},
            {"TRUE", "true"},
            {"FALSE", "false"},
            {"IF", "if"},
            {"ELSE", "else"},
            {"WHILE", "while"},
            {"RETURN", "return"},
            {"USE", "use"},
            {"LENGTH", "length"},
            {"INTEGER", "integer"},
            {"IDENTIFIER", "identifier"},
            {"STRING", "string"},
            {"CHAR", "character"},
            {"end of file", "end of file"},
        };

        auto it = token_map.find(token);
        std::string display = (it != token_map.end()) ? it->second : token;

        *g_current_output << l.start.line << ":" << l.start.column << " error:"
                          << "Unexpected token " << display << std::endl;
    }
}

// Updated run function to handle both Lexing and Parsing modes
int run(std::istream &input, std::ostream &output, const bool lex_only) {
    // Configure Lexer
    // If lex_only is true, we want the lexer to 'dump' tokens to output.
    // If parsing, we want the lexer to be silent (dump=false).
    bool lex_dump = lex_only;
    eta::Lexer lexer(input, output, lex_dump, false);

    // Prepare AST Storage
    std::unique_ptr<eta::ProgramNode> ast_root;

    // Configure Parser
    // Note: We pass 'ast_root' to the constructor now because of the
    // %parse-param change
    eta::BisonParser parser(lexer, false, ast_root);

    // the global variable is pointed to current output file
    g_current_output = &output;

    // Run Parsing
    int result = parser.parse();

    // reset the pointer after parsing
    g_current_output = nullptr;

    // Handle Output
    if (lex_only) {
        // In lex mode, the Lexer::dump_token function (in your lexer.cpp)
        // has likely already written to 'output'. We just return the result.
        return result;
    } else {
        // In parse mode, if successful, we print the S-Expression
        if (result == 0 && ast_root) {
            ASTPrinter printer;
            ast_root->accept(printer);
            output << printer.result() << std::endl;
        }
        return result;
    }
}

int main(int argc, char **argv) {
    CLI::App app{"etac"};
    app.positionals_at_end(true);

    bool lex_only = false;
    app.add_flag("--lex", lex_only, "Generate output from lexical analysis");

    std::string dir_path = ".";
    app.add_option("-D", dir_path,
                   "Specify where to place generated diagnostic files")
        ->check(CLI::ExistingDirectory);

    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta)")
        ->check(CLI::ExistingFile)
        ->each([](const std::string &path) {
            if (std::filesystem::path(path).extension() != ".eta") {
                throw CLI::ValidationError("Source file must end with .eta");
            }
        });

    CLI11_PARSE(app, argc, argv);

    // Handle Stdin (No source files)
    if (src_files.empty()) {
        return run(std::cin, std::cout, lex_only);
    }

    // Handle File Inputs
    for (const auto &src_file : src_files) {
        std::ifstream ifs{src_file};
        if (!ifs.is_open()) {
            std::cerr << "Error: Could not open file " << src_file << std::endl;
            return 1;
        }

        // Determine output filename extension based on mode
        std::filesystem::path p{src_file};
        std::string ext = lex_only ? ".lexed" : ".parsed";
        std::string out_path = (std::filesystem::path(dir_path) / p.stem())
                                   .replace_extension(ext)
                                   .string();

        std::ofstream ofs{out_path};
        if (!ofs.is_open()) {
            std::cerr << "Error: Could not open file " << out_path << std::endl;
            return 1;
        }

        int result = run(ifs, ofs, lex_only);

        // Cleanup
        ifs.close();
        ofs.close();

        if (result != 0) {
            return result;
        }
    }

    return 0;
}