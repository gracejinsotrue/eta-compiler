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

// call bisonparser.set ouput string
//
using namespace eta;

// Updated run function to handle both Lexing and Parsing modes
int run(std::istream &input, std::ostream &output, const bool lex_only,
        eta::FileKind file_kind) {
    // Configure Lexer (first token will be ETA_START or ETI_START per file_kind)
    bool lex_dump = lex_only;
    eta::Lexer lexer(input, output, lex_dump, false, file_kind);


    // Prepare AST storage (program for .eta, interface for .eti)
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;

    // Configure Parser
    eta::BisonParser parser(lexer, std::cout, false, ast_root, interface_root);

    int result = parser.parse();

    if (lex_only) {
        return result;
    }
    if (result == 0) {
        if (ast_root) {
            ASTPrinter printer;
            ast_root->accept(printer);
            output << printer.result() << std::endl;
        } else if (interface_root) {
            ASTPrinter printer;
            interface_root->accept(printer);
            output << printer.result() << std::endl;
        }
    }
    return result;
}
// void generate_lexer_output(std::istream &is, std::ostream &os) {
//     // lexer(...)
//     /// parser (lexer, os....)
//     return 0;
// }

int main(int argc, char **argv) {
    CLI::App app{"etac"};
    app.positionals_at_end(true);

    bool lex_only = false;
    bool parse_only = false;
    app.add_flag("--lex", lex_only, "Generate output from lexical analysis");
    app.add_flag("--parse", parse_only,
                 "Generate output from syntactic analysis");

    std::string dir_path = ".";
    app.add_option("-D", dir_path,
                   "Specify where to place generated diagnostic files")
        ->check(CLI::ExistingDirectory);

    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta or .eti)")
        ->check(CLI::ExistingFile)
        ->each([](const std::string &path) {
            auto ext = std::filesystem::path(path).extension().string();
            if (ext != ".eta" && ext != ".eti") {
                throw CLI::ValidationError(
                    "Source file must end with .eta or .eti");
            }
        });

    CLI11_PARSE(app, argc, argv);

    // Handle Stdin (No source files) — treat as .eta
    if (src_files.empty()) {
        return run(std::cin, std::cout, lex_only, eta::FileKind::ETA_FILE);
    }

    // Handle File Inputs
    for (const auto &src_file : src_files) {
        std::ifstream ifs{src_file};
        if (!ifs.is_open()) {
            std::cerr << "Error: Could not open file " << src_file << std::endl;
            return 1;
        }

        std::filesystem::path p{src_file};
        bool is_eti = (p.extension() == ".eti");
        eta::FileKind file_kind =
            is_eti ? eta::FileKind::ETI_FILE : eta::FileKind::ETA_FILE;

        std::string ext = lex_only ? ".lexed" : ".parsed";
        std::string out_path = (std::filesystem::path(dir_path) / p.stem())
                                   .replace_extension(ext)
                                   .string();

        std::ofstream ofs{out_path};
        if (!ofs.is_open()) {
            std::cerr << "Error: Could not open file " << out_path << std::endl;
            return 1;
        }

        int result = run(ifs, ofs, lex_only, file_kind);

        // Cleanup
        ifs.close();
        ofs.close();

        if (result != 0) {
            return result;
        }
    }

    return 0;
}