#include "CLI11.hpp"
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include "my_lexer.hpp"
#include "my_parser.tab.hpp"


// int run(analysis::MyLexer &lexer, std::ostream &output = std::cout) {
//     // Token token = lexer.next();
//     // while (token.get_type() != END) {
//     //     output << token.to_string() << std::endl;
//     //     if (token.get_type() == ERROR) break;
//     //     token = lexer.next();
//     // }
//     analysis::MyLexer lexer(std::cin, false);
//     analysis::MyBisonParser parser(lexer, false);
//     return parser();
// }

int run(){
    analysis::MyLexer lexer(std::cin, false);
    analysis::MyBisonParser parser(lexer, false);
    return parser();
}


int main(int argc, char **argv) {

    run();

//     CLI::App app{"etac"};

//     argv = app.ensure_utf8(argv);
//     app.positionals_at_end(true);

//     // --lex: Generate output from lexical analysis.
//     bool lex = false;
//     // No need to delete this pointer ourselves as CLI::App app deletes it.
//     auto* lex_flag = app.add_flag("--lex", lex, "Generate output from lexical analysis"); 

//     // -D <path>: Specify where to place generated diagnostic files.
//     std::string dir_path = ".";
//     app.add_option("-D", dir_path, "Specify where to place generated diagnostic files")
//         ->check(CLI::ExistingDirectory);

//     // Source files, required to be at the end of the command. Available only if --lex flag is on.
//     std::vector<std::string> src_files;
//     app.add_option("src_files", src_files, "Source files (.eta)")
//         ->needs(lex_flag)
//         ->expected(-1)
//         ->check(CLI::ExistingFile)
//         ->each([](const std::string& path) { //anonymous function
//             if (std::filesystem::path(path).extension() != ".eta") {
//                 throw CLI::ValidationError{"Source file must end with .eta"};
//             } else {
//                 return path;
//             }
//         });

//     CLI11_PARSE(app, argc, argv);

//     if (argc == 1) {
//         std::cout << app.help() << std::endl;
//         return 0;
//     }

//     // Now process the files
//     for (const auto& src_file : src_files) {
//         std::ifstream file{src_file};
        
//         if (!file.is_open()) {
//             std::cerr << "Could not open file: " << src_file << std::endl;
//             continue;
//         }
        
//         // Create output filename
//         std::filesystem::path p{src_file};
//         std::string filename_stem = p.stem().string();
//         std::string output_filename = (std::filesystem::path(dir_path) / (filename_stem + ".lexed")).string();
        
//         std::ofstream output_file(output_filename);
//         if (!output_file.is_open()) {
//             std::cerr << "Could not create output file: " << output_filename << std::endl;
//             file.close();
//             continue;
//         }
        
//         // Adapter lexer{file, output_file};
//         // run_lexer(lexer, output_file);
        
//         file.close();
//         output_file.close();
//     }
// }
}