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

    // Adapter lexer;

    // std::ifstream file;
    // if (argc > 1) {
    //     file.open(argv[1]);

    //     if (!file.is_open()) {
    //         std::cerr << "Could not open file: " << argv[1] << std::endl;
    //         return 1;
    //     }
    // } else {
    //     Adapter lexer;
    //     test(lexer);
    //     return 0;
    // }

    // // I need to make an output file
    // // Ignoring -D flag for now
    // // std::ofstream output_file;

    // // // Get filename using #include <filesystem> in C++17
    // std::filesystem::path p(argv[1]);
    // std::string filename_stem(p.stem().string());
    // std::string output_filename = filename_stem + ".lexed";
    // std::ofstream output_file(output_filename);
    // Adapter lexer{file, output_file};
    // test(lexer, output_file);
    // file.close();

    CLI::App app{"etac"};

    // Grace's Stuff
    argv = app.ensure_utf8(argv);

    // --lex: Generate output from lexical analysis.
    bool lex = false;
    app.add_flag("--lex", lex, "Generate output from lexical analysis");

    // -D <path>: Specify where to place generated diagnostic files.
    std::string dir_path = ".";
    app.add_option("-D", dir_path,
                   "Specify where to place generated diagnostic files");

    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta)")->expected(-1);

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
}
