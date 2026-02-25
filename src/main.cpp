#include "CLI11.hpp"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>
#include <streambuf>
#include <deque>

#include "ast.hpp"
#include "ast_printer.hpp"
#include "lexer.hpp"
#include "parser.tab.hpp"
#include "exceptions.hpp"
#include "typechecker.hpp"
#include "nullstream.hpp"


namespace ExitCode {
    constexpr int Success      = 0;
    constexpr int LexicalError = 1;
    constexpr int SyntaxError  = 2;
    constexpr int FileError    = 3;
    constexpr int GeneralError = 4;
}

/**
 * Executes complete compilation steps.
 */
void run(
    uint16_t file_id,
    std::istream &input,
    const bool is_eta,
    const bool debug ) {

    NullStream nullstream;
    eta::Lexer lexer{file_id, input, nullstream, false, is_eta, false};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    //TODO
}

/**
 * Runs the lexer on the given input stream and writes to
 * the given output stream until it generates an error token
 */
void generate_lexer_output(uint16_t file_id, std::istream& is, std::ostream& os, const bool is_eta) {
    eta::Lexer lexer{file_id, is, os, true, is_eta, false};
    eta::BisonParser::semantic_type dummy;
    eta::location_t dummy2{is_eta, file_id, 0,0,0,0};

    try {
        while (true) {
            auto token = lexer.yylex(&dummy, &dummy2);
            if(token == 0) return;
        }
    } catch (const LexicalError& e){
        eta::location_t loc = e.get_loc();
        os << loc.start.line << ":" <<loc.start.column << " error: " << e.get_msg() << std::endl;
        std::cerr << e.what() << std::endl;
    }
    
}

void generate_parser_output(uint16_t file_id, std::istream& is, std::ostream& os, const bool is_eta){
    NullStream nullstream;
    eta::Lexer lexer{file_id, is, nullstream, false, is_eta, false};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, ast_root, interface_root, false);
    try{
        int result = parser.parse();

        if (result == 0 && ast_root) {
            eta::ASTPrinter printer;
            ast_root->accept(printer);
            os << printer.result() << std::endl;
        }
        if (result == 0 && interface_root) {
            eta::ASTPrinter printer;
            interface_root->accept(printer);
            os << printer.result() << std::endl;
        }

    } catch (const CompileError& e){
        eta::location_t loc = e.get_loc();
        os << loc.start.line << ":" <<loc.start.column << " error: " << e.get_msg() << std::endl;
        std::cerr << e.what() << std::endl;
    }
}


void generate_typechecker_output(uint16_t file_id, std::istream& is, std::ostream& os, const bool is_eta){
    NullStream nullstream;
    eta::Lexer lexer{file_id, is, nullstream, false, is_eta, false};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, ast_root, interface_root, false);
    eta::TypeChecker checker;

    try{
        parser.parse();
        if(ast_root) {
            ast_root->accept(checker);
        } else if (interface_root) {
            interface_root->accept(checker);
        }
        os << "Valid Eta Program" << std::endl;
    } catch (const CompileError& e){
        eta::location_t loc = e.get_loc();
        os << loc.start.line << ":" <<loc.start.column << " error: " << e.get_msg() << std::endl;
        std::cerr << e.what() << std::endl;
    }
}



/**
 * Initialize all the file streams and run appropriate functions.
 * Note that main owns all the streams!!
 */
int main(int argc, char **argv) {

    // CLI11 requires long options to use --; rewrite -sourcepath to --sourcepath so spec's single-dash form works
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "-sourcepath") {
            argv[i] = const_cast<char *>("--sourcepath");
        } else if (arg == "-libpath") {
            argv[i] = const_cast<char *>("--libpath");
        }
    }

    CLI::App app{"etac"};
    app.positionals_at_end(true);

    bool lex_flag = false;
    bool parse_flag = false;
    bool typecheck_flag = false;
    app.add_flag("--lex", lex_flag, "Generate output from lexical analysis");
    app.add_flag("--parse", parse_flag,
                 "Generate output from syntactic analysis");
    app.add_flag("--typecheck", typecheck_flag,
                 "Generate output from semantic analysis");

    std::filesystem::path out_path{"."};
    app.add_option("-D", out_path,
                   "Specify where to place generated diagnostic files");

    std::vector<std::filesystem::path> src_files;
    app.add_option("src_files", src_files, "Source files (.eta or .eti)")
        ->each([](const std::filesystem::path &path) {
            auto ext = path.extension().string();
            if (!(ext == ".eta" || ext == ".eti")) {
                throw CLI::ValidationError(
                    "Source file must end with .eta or .eti");
            }
        });

    std::filesystem::path source_path;
    app.add_option("--sourcepath", source_path, "-sourcepath <path>: Specify where to find input source files.")
        ->check(CLI::ExistingDirectory);

    std::filesystem::path lib_path {"."};
    app.add_option("--libpath", lib_path,
                   "Specify where to find library interface files.")
                   ->check(CLI::ExistingDirectory);

    bool debug = false;
    app.add_option("--debug", debug, "Set lexer and parser debug mode to true");

    CLI11_PARSE(app, argc, argv);

    // Populate library files first.
    uint16_t file_id = 0;
    // try {
    //     if (std::filesystem::exists(lib_path) && std::filesystem::is_directory(lib_path)) {
    //         eta::LibCache::get_instance().set_libpath(lib_path); //important
    //         for (const auto& entry : std::filesystem::directory_iterator(lib_path)) {
    //             if(entry.path().filename().extension() == ".eti"){
    //                 eta::location_t::register_file(file_id, entry.path().filename().string(), false);
    //                 file_id++;
    //             }
    //         }
    //     }
    // } catch (const std::filesystem::filesystem_error& e) {
    //     std::cerr << "Error: " << e.what() << std::endl;
    //     return 1;
    // }

    // Process source files next.
    for (const auto& src_file : src_files) {

        std::filesystem::path full_src_path = src_file;
        if (!source_path.empty()) {
            full_src_path = source_path / src_file;
        }

        if (!std::filesystem::exists(full_src_path) || !std::filesystem::is_regular_file(full_src_path)) {
            std::cerr << "Error: Source file does not exist: " << full_src_path << std::endl;
            return ExitCode::FileError;
        }

        std::ifstream ifs{full_src_path};
        if (!ifs.is_open()) {
            std::cerr << "Error: Could not open file " << src_file << std::endl;
            return ExitCode::FileError;
        }

        /* Input file stream is fully initialized at this point */


        std::filesystem::path filename = src_file.filename();
        std::filesystem::path src_parent_dir = src_file.parent_path(); // Example tmp
        std::filesystem::path full_out_path = out_path / src_parent_dir; // Example out/tmp

        const bool is_eta = src_file.extension().string().compare(".eta") == 0;

        eta::location_t::register_file(file_id, filename.string(), is_eta); //important.

        if(lex_flag){
            std::ofstream lexer_ofs;
            std::filesystem::create_directories(full_out_path);
            std::filesystem::path lexer_output_file = full_out_path / filename.replace_extension(".lexed"); //out/tmp/hello.lexed

            lexer_ofs.open(lexer_output_file);
            
            if (!lexer_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << lexer_output_file << std::endl;
                return ExitCode::FileError; 
            }
            
            generate_lexer_output(file_id, ifs, lexer_ofs, is_eta);

            ifs.clear();
            ifs.seekg(0, std::ios::beg);
            lexer_ofs.close();
        }


        if(parse_flag){
            std::ofstream parser_ofs;
            std::filesystem::create_directories(full_out_path);
            std::filesystem::path parser_output_file = full_out_path / filename.replace_extension(".parsed"); //out/tmp/hello.parsed

            parser_ofs.open(parser_output_file);
            
            if (!parser_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << parser_output_file << std::endl;
                return ExitCode::FileError; 
            }

            generate_parser_output(file_id, ifs, parser_ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
            parser_ofs.close();
        }

        if(typecheck_flag){
            std::ofstream type_ofs;
            std::filesystem::create_directories(full_out_path);
            std::filesystem::path type_output_file = full_out_path / filename.replace_extension(".typed"); //out/tmp/hello.parsed
            type_ofs.open(type_output_file);

                        
            if (!type_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << type_output_file << std::endl;
                return ExitCode::FileError; 
            }

            generate_typechecker_output(file_id, ifs, type_ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
            type_ofs.close();
        }

        if(!lex_flag && !parse_flag && !typecheck_flag){
            run(file_id, ifs, is_eta, debug);
        }
        
        ifs.close();
        file_id++;
    }

    return ExitCode::Success;
}
