#include "CLI11.hpp"
#include "adapter.hpp"
#include <FlexLexer.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>


void test(Adapter &lexer, std::ostream &output = std::cout) {
    TokenType token = lexer.next();

    std::string token_type = "";
    while (token != END) {
        switch (token) {
        case IDENT:
            token_type = "id ";
            break;
        case CHAR:
            token_type = "character ";
            break;
        case STRING:
            token_type = "string ";
            break;
        case INTEGER:
            token_type = "integer ";
            break;
        case SYMBOL:
            token_type = "";
            break;
        case KEYWORD:
            token_type = "";
            break;
        default:
            token_type = "";
            break;
        }

        output << lexer.value.get_row() << ":" << lexer.value.get_col() << " "
               << token_type << lexer.value.get_display() << std::endl;
        if (token == ERROR) break;
        token = lexer.next();
    }
}




/**
 * 
 * Possible combinations
 * 
 * Expected:
 * ./etac --lex -D <output_directory> <source_files>
 * 
 * Illegal: (should print help message)
 * ./etac
 * ./etac --lex
 * ./etac --lex <blah> -D <blah>
 * ./etac --lex -D <not_directory>
 * etc.
 */
int main(int argc, char **argv) {


    CLI::App app{"etac"};

    argv = app.ensure_utf8(argv);
    app.positionals_at_end(true);

    // --lex: Generate output from lexical analysis.
    bool lex = false;
    auto* lex_flag = app.add_flag("--lex", lex, "Generate output from lexical analysis"); //no need to delete this pointer ourselves as CLI::App app deletes it.

    // -D <path>: Specify where to place generated diagnostic files.
    std::string dir_path = ".";
    app.add_option("-D", dir_path, "Specify where to place generated diagnostic files")
        ->check(CLI::ExistingDirectory);

    // Source files, required to be at the end of the command. Available only if --lex flag is on.
    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta)")
        ->needs(lex_flag)
        ->expected(-1)
        ->check(CLI::ExistingFile)
        ->each([](const std::string& path){ //anonymous function
            if (std::filesystem::path(path).extension() != ".eta") {
                throw CLI::ValidationError{"Source file must end with .eta"};
            } else {
                return path;
            }
        });

    CLI11_PARSE(app, argc, argv);

    if (lex == true) {
        for (std::string source_file : src_files) {
            if (!source_file.ends_with(".eta"))
                continue;

            std::filesystem::path src_path(source_file);
            
            // TODO:
            // - create filesystem path to the specified location by -D
            // - create a file handle for the source_file
            // - lex the file handle at the target path

            // we lex the file here
            // -> lexer output
            // write to dir_path/{source_file.name}.lexed
        }
    }

    // Invoking etac without any source files should also print a synopsis.
    if (argc == 1) {
        std::cout << app.help() << std::endl;
        return 0;
    }

    // Reinforce: --lex flag must have source files
    if (lex && src_files.empty()) {
        std::cerr << "Error: --lex flag requires source files" << std::endl;
        std::cout << app.help() << std::endl;
        return 1;
    }


    // Now process the files
    for (const auto& src_file : src_files) {
        std::ifstream file(src_file);
        
        if (!file.is_open()) {
            std::cerr << "Could not open file: " << src_file << std::endl;
            continue;
        }
        
        // Create output filename
        std::filesystem::path p(src_file);
        std::string filename_stem = p.stem().string();
        std::string output_filename = (std::filesystem::path(dir_path) / (filename_stem + ".lexed")).string();
        
        std::ofstream output_file(output_filename);
        if (!output_file.is_open()) {
            std::cerr << "Could not create output file: " << output_filename << std::endl;
            file.close();
            continue;
        }
        
        Adapter lexer{file, output_file};
        test(lexer, output_file);
        
        file.close();
        output_file.close();
    }
}
