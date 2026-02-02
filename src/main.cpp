#include <iostream>

#include "CLI11.hpp"
#include "adapter.hpp"
#include <FlexLexer.h>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    CLI::App app{"etac"};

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

    // Invoking etac without any source files should also print a synopsis.
    if (argc == 1) {
        std::cout << app.help() << std::endl;
        return 0;
    }

    // TODO:

    // Temporary: Access to lexer
    Adapter lexer;
    TokenType token = lexer.next();
    std::string token_type = "";
    while (true) {
        if (token == END)
            break;
        switch (token) {
        case CHAR:
            token_type = "character";
            break;
        case STRING:
            token_type = "string";
            break;
        case IDENT:
            token_type = "identifier";
            break;
        case INTEGER:
            token_type = "integer";
            break;
        case SYMBOL:
            token_type = "symbol";
            break;
        case KEYWORD:
            token_type = "keyword";
            break;
        case ERROR:
            token_type = "error";
            break;
        default:
            token_type = "";
            break;
        }

        return 0;
    }
}
