#include "CLI11.hpp"
#include "adapter.hpp"
#include <FlexLexer.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

// Standard input lexer
// This is for testing purposes only
void test(Adapter &lexer, std::ostream &output = std::cout) {
    // TODO:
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
        // output << token_type << " \'" << lexer.value.get_display() << "\' at
        // line " << lexer.value.get_row() << ", col " << lexer.value.get_col()
        // << std::endl;
        token = lexer.next();
    }
}

int main(int argc, char **argv) {

    // // Adapter lexer;

    // std::ifstream file;
    // int LIMIT = 2;
    // if (argc > LIMIT) {
    //     file.open(argv[LIMIT]);

    //     if (!file.is_open()) {
    //         std::cerr << "Could not open file: " << argv[1] << std::endl;
    //         return 1;
    //     }
    // } else {
    //     // Adapter lexer;
    //     // test(lexer);
    //     return 0;
    // }

    // // I need to make an output file
    // // Ignoring -D flag for now
    // // std::ofstream output_file;

    // // Get filename using #include <filesystem> in C++17
    // std::filesystem::path p(argv[LIMIT]);
    // std::string filename_stem(p.stem().string());
    // std::string output_filename = filename_stem + ".lexed";
    // std::ofstream output_file(output_filename);
    // Adapter lexer{file, output_file};
    // test(lexer, output_file);
    // file.close();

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

    // Invoking etac without any source files should also print a synopsis.
    if (argc == 1) {
        std::cout << app.help() << std::endl;
        return 0;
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
}
