#include <iostream>

#include <FlexLexer.h>
#include "CLI11.hpp"
#include "adapter.hpp"

int main(int argc, char** argv) {  
    Adapter* lexer = new Adapter;
    while (lexer->next() != 0) {
      std::cout << lexer->value.text << std::endl;
    }
    return 0;

    CLI::App app{"App description"};
    argv = app.ensure_utf8(argv);

    std::string filename = "default";
    app.add_option("-f,--file", filename, "A help string");

    CLI11_PARSE(app, argc, argv);
    return 0;
}
