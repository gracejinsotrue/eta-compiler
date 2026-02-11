#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "CLI11.hpp"
#include "eta-lexer.hpp"
#include "eta-parser.tab.hpp"

int run(std::istream& input, 
        std::ostream& lexer_out, 
        const bool lexer_diagnostic, 
        const bool debug) {
    eta::EtaLexer lexer(input, lexer_out, lexer_diagnostic, debug);
    eta::EtaBisonParser parser(lexer, debug); 
    return parser();
}

int main(int argc, char **argv) {
    CLI::App app{"etac"};

    // Positionals at the end (the filenames)
    app.positionals_at_end(true);

    // --lex flag
    bool lex_only = false;
    auto* lex_flag = app.add_flag("--lex", lex_only, "Generate output from lexical analysis");

    // -D directory path
    std::string dir_path = ".";
    app.add_option("-D", dir_path, "Specify where to place generated diagnostic files")
        ->check(CLI::ExistingDirectory);

    // Source files (.eta)
    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta)")
        ->check(CLI::ExistingFile)
        ->each([](const std::string& path) {
            if (std::filesystem::path(path).extension() != ".eta") {
                throw CLI::ValidationError("Source file must end with .eta");
            }
        });

    bool debug = false;
    app.add_option("debug", debug, "Turn on debug mode for lexer and parser");

    CLI11_PARSE(app, argc, argv);

    // Interactive mode.
    if (src_files.empty()) {
        return run(std::cin, std::cout, lex_flag, debug);
    }

    
    // Reading from source files.
    for (const auto& src_file : src_files) {
        std::ifstream ifs{src_file};
        
        if (!ifs.is_open()) {
            std::cerr << "Error: Could not open file " << src_file << std::endl;
            return 1; 
        }

        std::filesystem::path p{src_file};
        std::string out_path = (std::filesystem::path(dir_path) / p.stem()).replace_extension(".lexed");
        std::ofstream ofs{out_path};

        if (!ofs.is_open()) {
            std::cerr << "Error: Could not open file " << out_path << std::endl;
            return 1; 
        }


        eta::EtaLexer lexer(ifs, ofs, lex_flag, debug); 
        eta::EtaBisonParser parser(lexer, debug);
        int result = run(ifs, ofs, lex_flag, debug);
        
        ifs.close();
        ofs.close();

        // If any file fails to parse, you might want to stop or return the error code
        if (result != 0) {
            return result;
        }
    }

    return 0;
}