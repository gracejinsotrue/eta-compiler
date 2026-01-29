#include <iostream>
using namespace std;

#include <FlexLexer.h>
#include "CLI11.hpp"

// int main() {
//     FlexLexer* lexer = new yyFlexLexer;
//     while(lexer->yylex() != 0);
//     return 0;
// }

int main(int argc, char** argv) {  
    FlexLexer* lexer = new yyFlexLexer;
    while (lexer->yylex() != 0);
    return 0;

    CLI::App app{"App description"};
    argv = app.ensure_utf8(argv);

    std::string filename = "default";
    app.add_option("-f,--file", filename, "A help string");

    CLI11_PARSE(app, argc, argv);
    return 0;
}
