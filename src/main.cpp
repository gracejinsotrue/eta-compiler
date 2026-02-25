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

#include "ast.hpp"
#include "ast_printer.hpp"
#include "lexer.hpp"
#include "parser.tab.hpp"
#include "typechecker.hpp"

using namespace eta;

int run(std::istream &input, const bool is_eta, const bool debug) {
    eta::Lexer lexer(input, std::cout, false, is_eta, debug);
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, std::cout, ast_root, interface_root, false);
    int result = parser.parse();
    return result;
}

int generate_lexer_output(std::istream &is, std::ostream &os,
                          const bool is_eta) {
    eta::Lexer lexer{is, os, true, is_eta, false};
    eta::BisonParser::semantic_type dummy;
    eta::location_t dummy2;
    while (true) {
        try {
            auto token = lexer.yylex(&dummy, &dummy2);
            if (token == 0)
                return 0;
            if (token == eta::BisonParser::token::token_kind_type::YYerror)
                return 1;
        } catch (const eta::BisonParser::syntax_error &e) {
            return 1;
        }
    }
    return 0;
}

int generate_parser_output(std::istream &is, std::ostream &os,
                           const bool is_eta) {
    eta::Lexer lexer{is, std::cout, false, is_eta, false};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, os, ast_root, interface_root, false);
    int result = parser.parse();

    if (result != 0)
        return result;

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

void update_ll_map_by_dir(eta::EtiLoaderMap &map,
                          std::filesystem::directory_iterator &dir) {
    for (const auto &dir_entry : dir) {
        if (dir_entry.path().extension().string() != ".eti")
            continue;
        EtiLazyLoader lazy_loader = [dir_entry]()
            -> std::variant<std::unique_ptr<eta::InterfaceNode>, std::string> {
            std::ifstream eti_if{dir_entry.path()};
            std::stringstream p;
            eta::Lexer ilexer{eti_if, p, false, false, false};
            std::unique_ptr<eta::InterfaceNode> iroot;
            std::unique_ptr<eta::ProgramNode> iastroot = nullptr;
            eta::BisonParser iparser{ilexer, p, iastroot, iroot, false};

            auto res = iparser.parse();
            if (res != 0) {
                return p.str();
            }
            return iroot;
        };
        map.insert({dir_entry.path().stem().string(), lazy_loader});
    }
}

int generate_typecheck_output(std::istream &is, std::ostream &os,
                              const std::string &filename, const bool is_eta,
                              const std::filesystem::path lib_path) {
    std::stringstream parse_errors;
    eta::Lexer lexer{is, parse_errors, false, is_eta, false};
    std::unique_ptr<eta::ProgramNode> ast_root;
    std::unique_ptr<eta::InterfaceNode> interface_root;
    eta::BisonParser parser(lexer, parse_errors, ast_root, interface_root,
                            false);
    int result = parser.parse();

    if (result != 0) {
        os << parse_errors.str();
        return 0;
    }

    if (!ast_root) {
        os << "Valid Eta Program" << std::endl;
        return 0;
    }

    eta::EtiLoaderMap eti_map;
    std::filesystem::directory_iterator stdlib_iter{
        std::filesystem::path{ETA_STDLIB_DIR}};
    std::filesystem::directory_iterator lib_iter{lib_path};
    update_ll_map_by_dir(eti_map, stdlib_iter);
    update_ll_map_by_dir(eti_map, lib_iter);
    try {
        TypeChecker checker(eti_map);
        checker.check(*ast_root);
        os << "Valid Eta Program" << std::endl;
    } catch (const SemanticError &e) {
        os << e.loc.start.line << ":" << e.loc.start.column
           << " error:" << e.what() << std::endl;
    }
    return 0;
}

int main(int argc, char **argv) {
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
    app.add_option("--sourcepath", source_path,
                   "Specify where to find input source files.")
        ->check(CLI::ExistingDirectory);

    std::string lib_path_s = ".";
    app.add_option("--libpath", lib_path_s,
                   "Specify where to find library interface files.");
    std::filesystem::path lib_path(lib_path_s);

    bool debug = false;
    app.add_option("--debug", debug, "Set lexer and parser debug mode to true");

    CLI11_PARSE(app, argc, argv);

    if (src_files.empty()) {
        return run(std::cin, true, debug);
    }

    for (const auto &src_file : src_files) {
        std::filesystem::path full_src_path = src_file;
        if (!source_path.empty()) {
            full_src_path = std::filesystem::path(source_path) / src_file;
        }

        if (!std::filesystem::exists(full_src_path) ||
            !std::filesystem::is_regular_file(full_src_path)) {
            std::cerr << "Error: Source file does not exist: " << full_src_path
                      << std::endl;
            return 1;
        }

        std::ifstream ifs{full_src_path};
        if (!ifs.is_open()) {
            std::cerr << "Error: Could not open file " << src_file << std::endl;
            return 1;
        }

        std::filesystem::path p{src_file};
        std::filesystem::path src_parent_dir = p.parent_path();
        std::filesystem::path output_dir = dir_path / src_parent_dir;

        const bool is_eta = p.extension().string() == ".eta";

        if (lex_flag) {
            std::filesystem::create_directories(output_dir);
            std::filesystem::path out_file =
                output_dir / p.stem().replace_extension(".lexed");
            std::ofstream ofs(out_file);
            if (!ofs.is_open()) {
                std::cerr << "Error: Could not open file " << out_file
                          << std::endl;
                return 1;
            }
            generate_lexer_output(ifs, ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }

        if (parse_flag) {
            std::filesystem::create_directories(output_dir);
            std::filesystem::path out_file =
                output_dir / p.stem().replace_extension(".parsed");
            std::ofstream ofs(out_file);
            if (!ofs.is_open()) {
                std::cerr << "Error: Could not open file " << out_file
                          << std::endl;
                return 1;
            }
            generate_parser_output(ifs, ofs, is_eta);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }

        if (typecheck_flag) {
            std::filesystem::create_directories(output_dir);
            std::filesystem::path out_file =
                output_dir / p.stem().replace_extension(".typed");
            std::ofstream ofs(out_file);
            if (!ofs.is_open()) {
                std::cerr << "Error: Could not open file " << out_file
                          << std::endl;
                return 1;
            }
            generate_typecheck_output(ifs, ofs, src_file, is_eta, lib_path);
            ifs.clear();
            ifs.seekg(0, std::ios::beg);
        }

        if (!lex_flag && !parse_flag && !typecheck_flag) {
            int result = run(ifs, is_eta, debug);
            if (result != 0)
                return result;
        }

        ifs.close();
    }

    return 0;
}
