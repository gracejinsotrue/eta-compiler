#include <iostream>

#include <FlexLexer.h>
#include <string>
#include <vector>

#include "CLI11.hpp"

int main(int argc, char** argv) {
    CLI::App app{"nane"};
    argv = app.ensure_utf8(argv);

    bool lex = false; //--lex: Generate output from lexical analysis.
    app.add_flag("--lex", lex, "Generate output from lexical analysis");

    std::string dir_path = "."; // -D <path>: Specify where to place generated diagnostic files.
    app.add_option("-D", dir_path, "Specify where to place generated diagnostic files");
    
    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta)")->expected(-1);
    
    CLI11_PARSE(app, argc, argv);
    //Invoking etac without any source files should also print a synopsis.
    if (argc == 1) {
        std::cout << app.help() << std::endl;
        return 0;
    }

    // TODO: 

    return 0;
}