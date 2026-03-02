#include "CLI11.hpp"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "ast.hpp"
#include "ast_printer.hpp"
#include "exceptions.hpp"
#include "lexer.hpp"
#include "libcache.hpp"
#include "nullstream.hpp"
#include "parser.tab.hpp"
#include "typechecker.hpp"

namespace ExitCode {
constexpr int Success = 0;
constexpr int LexicalError = 1;
constexpr int SyntaxError = 2;
constexpr int FileError = 3;
constexpr int GeneralError = 4;
} // namespace ExitCode

/**
 * Executes complete compilation steps.
 */
void run(uint16_t file_id, std::istream &input, std::ostream &lexer_out,
         std::ostream &parse_out, std::ostream &type_out, const bool irrun, const bool is_eta,
         const bool debug) {

    /* This is stupid, but we need this lexer-only block so that test-harness
     * passes */
    eta::Lexer lexer0{file_id, input, lexer_out, true, is_eta, false};
    eta::BisonParser::semantic_type dummy;
    eta::location_t dummy2;
    try {
        while (true) {
            auto token = lexer0.yylex(&dummy, &dummy2);
            if (token == 0)
                break;
        }
    } catch (const LexicalError &e) {
        eta::location_t loc = e.get_loc();
        lexer_out << loc.start.line << ":" << loc.start.column
                  << " error: " << e.get_msg() << std::endl;
    }

    input.clear();
    input.seekg(0, std::ios::beg);

    // Real run:
    eta::Lexer lexer{file_id, input, lexer_out, false, is_eta, debug};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser{lexer, ast_root, interface_root, debug};
    eta::ASTPrinter printer;
    eta::TypeChecker checker;

    try {
        int res = parser.parse();
        if (res != 0)
            throw res;
        if (ast_root) {
            ast_root->accept(printer);
            parse_out << printer.result() << std::endl;
            ast_root->accept(checker);
        } else if (interface_root) {
            interface_root->accept(printer);
            parse_out << printer.result() << std::endl;
            interface_root->accept(checker);
        }
        type_out << "Valid Eta Program";
        
        if(irrun){
            //TODO
            pid_t pid = fork();
            if ( pid == 0 ) {
                printf( "This is being printed from the child process\n" );
            } else {
                printf( "This is being printed in the parent process:\n"
                    " - the process identifier (pid) of the child is %d\n", pid );
            }
        }

        return;
    } catch (const FileNotFoundError &e) {
        std::cerr << e.what() << std::endl;
    } catch (const LexicalError &e) {
        eta::location_t loc = e.get_loc();
        parse_out << loc.start.line << ":" << loc.start.column
                  << " error: " << e.get_msg() << std::endl;
        type_out << loc.start.line << ":" << loc.start.column
                 << " error: " << e.get_msg() << std::endl;
        std::cerr << e.what() << std::endl;
    } catch (const SyntaxError &e) {
        eta::location_t loc = e.get_loc();
        parse_out << loc.start.line << ":" << loc.start.column
                  << " error: " << e.get_msg() << std::endl;
        type_out << loc.start.line << ":" << loc.start.column
                 << " error: " << e.get_msg() << std::endl;
        std::cerr << e.what() << std::endl;
    } catch (const SemanticError &e) {
        eta::location_t loc = e.get_loc();
        type_out << loc.start.line << ":" << loc.start.column
                 << " error: " << e.get_msg() << std::endl;
        std::cerr << e.what() << std::endl;
    }
}

/**
 * Initialize all the file streams and run appropriate functions.
 * Note that main owns all the streams!!
 */
int main(int argc, char **argv) {

    // CLI11 requires long options to use --; rewrite -sourcepath to
    // --sourcepath so spec's single-dash form works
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

    std::filesystem::path source_path{"."};
    app.add_option(
           "--sourcepath", source_path,
           "-sourcepath <path>: Specify where to find input source files.")
        ->check(CLI::ExistingDirectory);

    std::filesystem::path lib_path;
    app.add_option("--libpath", lib_path,
                   "Specify where to find library interface files.")
        ->check(CLI::ExistingDirectory);

    bool irrun = false;
    app.add_flag("--irrun", irrun, "Executes Java interpreter over IR.");

    bool debug = false;
    app.add_option("--debug", debug, "Set lexer and parser debug mode to true");

    CLI11_PARSE(app, argc, argv);

    if(src_files.empty()){
        std::cerr << "No source files provided" << std::endl;
        return ExitCode::GeneralError;
    }

    if (lib_path.empty()) {
        lib_path = source_path / src_files[0].parent_path();
    }

    eta::LibCache::get_instance().set_libpath(lib_path);
    eta::LibCache::get_instance().set_stdlibpath(ETA_STDLIB_DIR);

    // Process source files next.
    for (const auto &src_file : src_files) {

        std::filesystem::path full_src_path = src_file;
        if (!source_path.empty()) {
            full_src_path = source_path / src_file;
        }

        if (!std::filesystem::exists(full_src_path) ||
            !std::filesystem::is_regular_file(full_src_path)) {
            std::cerr << "Error: Source file does not exist: " << full_src_path
                      << std::endl;
            return ExitCode::FileError;
        }

        std::ifstream ifs{full_src_path};
        if (!ifs.is_open()) {
            std::cerr << "Error: Could not open file " << src_file << std::endl;
            return ExitCode::FileError;
        }

        /* Input file stream is fully initialized at this point */

        std::filesystem::path filename = src_file.filename();
        std::filesystem::path src_parent_dir =
            src_file.parent_path(); // Example tmp
        std::filesystem::path full_out_path =
            out_path / src_parent_dir; // Example out/tmp

        const bool is_eta = src_file.extension().string().compare(".eta") == 0;

        uint16_t id =
            eta::location_t::register_file(filename.string()); // important.

        NullStream nullstream;
        std::ofstream lexer_ofs;
        std::ofstream parser_ofs;
        std::ofstream type_ofs;

        if (lex_flag) {
            std::filesystem::create_directories(full_out_path);
            auto lexer_output_file = full_out_path / filename;
            lexer_output_file.replace_extension(".lexed");
            lexer_ofs.open(lexer_output_file);

            if (!lexer_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << lexer_output_file
                          << std::endl;
                return ExitCode::FileError;
            }
        }

        if (parse_flag) {
            std::filesystem::create_directories(full_out_path);
            auto parser_output_file = full_out_path / filename;
            parser_output_file.replace_extension(".parsed");
            parser_ofs.open(parser_output_file);

            if (!parser_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << parser_output_file
                          << std::endl;
                return ExitCode::FileError;
            }
        }

        if (typecheck_flag) {
            std::filesystem::create_directories(full_out_path);
            auto type_output_file = full_out_path / filename;
            type_output_file.replace_extension("typed");
            type_ofs.open(type_output_file);

            if (!type_ofs.is_open()) {
                std::cerr << "Error: Could not open file " << type_output_file
                          << std::endl;
                return ExitCode::FileError;
            }
        }

        std::ostream &lex_out = lex_flag
                                    ? static_cast<std::ostream &>(lexer_ofs)
                                    : static_cast<std::ostream &>(nullstream);
        std::ostream &parse_out = parse_flag
                                      ? static_cast<std::ostream &>(parser_ofs)
                                      : static_cast<std::ostream &>(nullstream);
        std::ostream &type_out = typecheck_flag
                                     ? static_cast<std::ostream &>(type_ofs)
                                     : static_cast<std::ostream &>(nullstream);

        run(id, ifs, lex_out, parse_out, type_out, is_eta, irrun, debug);

        ifs.close();
    }

    return ExitCode::Success;
}
