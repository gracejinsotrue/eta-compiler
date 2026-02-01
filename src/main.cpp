#include <iostream>

#include <FlexLexer.h>
#include "CLI11.hpp"
#include "adapter.hpp"

int main(int argc, char** argv) {  
    Adapter lexer = Adapter();
    TokenType token = lexer.next();
    std::string token_type = "";
    while (true) {
      if (token == END) break;

      switch (token) {
        case IDENT:
          token_type = "identifier";
          break;
        case CHAR:
          token_type = "character";
          break;
        case STRING:
          token_type = "string";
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
        default:
          token_type = "";
          break;
      }
      std::cout << token_type << " \'" << lexer.value.text << "'" << std::endl;
      token = lexer.next();
    }
    return 0;

    CLI::App app{"App description"};
    argv = app.ensure_utf8(argv);

    std::string filename = "default";
    app.add_option("-f,--file", filename, "A help string");

    CLI11_PARSE(app, argc, argv);
    return 0;
}
