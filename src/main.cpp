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

/**
 * Executes complete compilation steps.
 */
int run(std::istream &input, const bool is_eta, const bool debug) {
    eta::Lexer lexer(input, std::cout, false, is_eta, debug); 
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, std::cout, ast_root, interface_root, false);
    int result = parser.parse();
    return result;
}

/**
 * Runs the lexer on the given input stream and writes to
 * the given output stream until it generates an error token
 */
int generate_lexer_output(std::istream& is, std::ostream& os, const bool is_eta) {
    eta::Lexer lexer{is, os, true, is_eta, false};
    eta::BisonParser::semantic_type dummy;
    eta::location_t dummy2;
    while (true) {
        try {
            auto token = lexer.yylex(&dummy, &dummy2);
            if (token == 0) return 0;
            if (token == eta::BisonParser::token::token_kind_type::YYerror) return 1; 
        } catch (const eta::BisonParser::syntax_error& e) {
            return 1; 
        }
    }
    return 0;
}

int generate_parser_output(std::istream& is, std::ostream& os, const bool is_eta){
    eta::Lexer lexer{is, std::cout, false, is_eta, false};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, os, ast_root, interface_root, false);
    int result = parser.parse();

    if (result != 0) return result; //forward the error code.

    if (result == 0 && ast_root) {
        ASTPrinter printer;
        ast_root->accept(printer);
        os << printer.result() << std::endl;
    }
    if (result == 0 && interface_root) {
        ASTPrinter printer;
        interface_root->accept(printer);
        os << printer.result() << std::endl;
    }

    return 0;
}

int main(int argc, char **argv) {
    CLI::App app{"etac"};
    app.positionals_at_end(true);

    bool lex_flag = false;
    bool parse_flag = false;
    app.add_flag("--lex", lex_flag, "Generate output from lexical analysis");
    app.add_flag("--parse", parse_flag,
                 "Generate output from syntactic analysis");

    std::string dir_path = ".";
    app.add_option("-D", dir_path,
                   "Specify where to place generated diagnostic files")
        ->check(CLI::ExistingDirectory);

    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta or .eti)")
        ->each([](const std::string &path) {
            auto ext = std::filesystem::path(path).extension().string();
            if (ext != ".eta" && ext != ".eti") {
                throw CLI::ValidationError(
                    "Source file must end with .eta or .eti");
            }
        });

    std::string source_path;
    app.add_option("--sourcepath", source_path, "The directory to the source file")
        ->check(CLI::ExistingDirectory);

    bool debug = false;
    app.add_option("--debug", debug, "Set lexer and parser debug mode to true");

    CLI11_PARSE(app, argc, argv);

    // Handle Stdin (No source files) — treat as .eta
    if (src_files.empty()) {
        return run(std::cin, true, debug);
    }

    // Reading from source files.
    for (const auto& src_file : src_files) {

        std::filesystem::path full_src_path = src_file;
        if (!source_path.empty()) {
            full_src_path = std::filesystem::path(source_path) / src_file;
        }

        if (!std::filesystem::exists(full_src_path) || !std::filesystem::is_regular_file(full_src_path)) {
            std::cerr << "Error: Source file does not exist: " << full_src_path << std::endl;
            return 1;
        }
        
        std::ifstream ifs{full_src_path};
        if (!ifs.is_open()) {
            std::cerr << "Error: Could not open file " << src_file << std::endl;
            return 1;
        }

        std::filesystem::path p{src_file};
        std::string lexer_out_path = (std::filesystem::path(dir_path) / p.stem()).replace_extension(".lexed").string();
        std::string parser_out_path = (std::filesystem::path(dir_path) / p.stem()).replace_extension(".parsed").string();
        const bool is_eta = p.extension().string().compare(".eta") == 0;

        std::ofstream lexer_ofs;
        std::ofstream parser_ofs;

        if(lex_flag){
            lexer_ofs.open(lexer_out_path);
            
            if (!lexer_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << lexer_out_path << std::endl;
                return 1; 
            }
            generate_lexer_output(ifs, lexer_ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }


        if(parse_flag){
            parser_ofs.open(parser_out_path);
            if (!parser_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << parser_out_path << std::endl;
                return 1; 
            }
            generate_parser_output(ifs, parser_ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }

        if(!lex_flag && !parse_flag){
            int result = run(ifs, is_eta, debug);
            if (result != 0) return result;
        }
        
        // Cleanup
        ifs.close();
        lexer_ofs.close();
        parser_ofs.close();
    }

    return 0;
}