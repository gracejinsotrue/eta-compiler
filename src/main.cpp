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
#include "exceptions.hpp"

using namespace eta;

/**
 * Executes complete compilation steps.
 */
int run(std::istream &input, const bool is_eta, const bool debug) {
    try {
        eta::Lexer lexer{input, std::cout, false, is_eta, debug}; 
        std::unique_ptr<eta::ProgramNode> ast_root;
        std::unique_ptr<eta::InterfaceNode> interface_root;
        eta::BisonParser parser{lexer, std::cout, ast_root, interface_root, false, false};
        int result = parser.parse();
        return result;
    } catch (const LexicalError& e) {
        //TODO
        return 1;
    } catch (const SyntaxError& e){
        //TODO
        return 1;
    }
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
        } catch (const LexicalError& e) {
            //TODO
            std::cerr << e.what() << std::endl;
            return 1; 
        }
    }
    return 0;
}

int generate_parser_output(std::istream& is, std::ostream& os, const bool is_eta){
    eta::Lexer lexer{is, std::cout, false, is_eta, false};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, os, ast_root, interface_root, true, false); //dump true, debug false.
    try{
        int result = parser.parse();
        if (result != 0) return 1;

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

    } catch (const LexicalError& e){
        //TODO
        std::cerr << e.what() << std::endl;
        return 1;
    } catch (const SyntaxError& e){
        //TODO
        std::cerr << e.what() << std::endl;
        return 1;
    }

    return 0;
}

int main(int argc, char **argv) {
    // CLI11 requires long options to use --; rewrite -sourcepath to --sourcepath so spec's single-dash form works
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "-sourcepath") {
            argv[i] = const_cast<char*>("--sourcepath");
        }
    }

    CLI::App app{"etac"};
    app.positionals_at_end(true);

    bool lex_flag = false;
    bool parse_flag = false;
    app.add_flag("--lex", lex_flag, "Generate output from lexical analysis");
    app.add_flag("--parse", parse_flag,
                 "Generate output from syntactic analysis");

    std::string dir_path = ".";
    app.add_option("-D", dir_path,
                   "Specify where to place generated diagnostic files");
        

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
    app.add_option("--sourcepath", source_path, "-sourcepath <path>: Specify where to find input source files.")
        ->check(CLI::ExistingDirectory);

    bool debug = false;
    app.add_option("--debug", debug, "Set lexer and parser debug mode to true");

    CLI11_PARSE(app, argc, argv);

    // // Handle Stdin (No source files) — treat as .eta
    // if (src_files.empty()) {
    //     return run(std::cin, true, debug);
    // }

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

        std::filesystem::path p{src_file}; // Example tmp/hello.eta
        std::string filename = p.filename();
        std::filesystem::path src_parent_dir = p.parent_path(); // Example  tmp
        std::filesystem::path output_dir = dir_path / src_parent_dir; // Example out/tmp

        const bool is_eta = p.extension().string().compare(".eta") == 0;

        std::ofstream lexer_ofs;
        std::ofstream parser_ofs;

        if(lex_flag){
            std::filesystem::create_directories(output_dir);
            std::filesystem::path lexer_output_file = output_dir / p.stem().replace_extension(".lexed"); //out/tmp/hello.lexed

            lexer_ofs.open(lexer_output_file);
            
            if (!lexer_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << lexer_output_file << std::endl;
                return 1; 
            }
            
            generate_lexer_output(ifs, lexer_ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }


        if(parse_flag){
            std::filesystem::create_directories(output_dir);
            std::filesystem::path parser_output_file = output_dir / p.stem().replace_extension(".parsed"); //out/tmp/hello.parsed

            parser_ofs.open(parser_output_file);
            
            if (!parser_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << parser_output_file << std::endl;
                return 1; 
            }
            generate_parser_output(ifs, parser_ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }



        // if(parse_flag){
        //     parser_ofs.open(parser_out_path);
        //     if (!parser_ofs.is_open()) {
        //         std::cerr << "Error: Could not open file " << parser_out_path << std::endl;
        //         return 1; 
        //     }
        //     generate_parser_output(ifs, parser_ofs, is_eta);
        //     ifs.clear();
        //     ifs.seekg(0, std::ios::beg);
        // }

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