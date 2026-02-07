#include "CLI11.hpp"
#include "adapter.hpp"
#include <FlexLexer.h>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

void run_lexer(Adapter &lexer, std::ostream &output = std::cout) {
    Token token = lexer.next();
    while (token.get_type() != END) {
        output << token.to_string() << std::endl;
        if (token.get_type() == ERROR)
            break;
        token = lexer.next();
    }
}

int main(int argc, char **argv) {

    // convert - sourcepath to --sourcepath for CLI11 b/c they want double dash
    std::vector<std::string> args_storage;
    std::vector<char *> new_argv;

    for (int i = 0; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-sourcepath") {
            args_storage.push_back("--sourcepath");
            new_argv.push_back(args_storage.back().data());
        } else {
            new_argv.push_back(argv[i]);
        }
    }
    argv = new_argv.data();

    CLI::App app{"etac"};

    argv = app.ensure_utf8(argv);
    app.positionals_at_end(true);

    // --parse
    bool parse = false;
    auto *parse_flag =
        app.add_flag("--parse", parse, "Generate output from parsing");
    //-sourcepath <path> specify where to find input source files.
    std::string source_path = ".";
    auto *sp = app.add_option("--sourcepath", source_path,
                              "Specify where to find input source files")
                   ->check(CLI::ExistingDirectory);
    // change disply name to single dash
    sp->option_text("-sourcepath");
    // sp->option_text("-sourcepath");

    // --lex: Generate output from lexical analysis.
    bool lex = false;
    // No need to delete this pointer ourselves as CLI::App app deletes it.
    auto *lex_flag =
        app.add_flag("--lex", lex, "Generate output from lexical analysis");

    // -D <path>: Specify where to place generated diagnostic files.
    std::string dir_path = ".";
    app.add_option("-D", dir_path,
                   "Specify where to place generated diagnostic files")
        ->check(CLI::ExistingDirectory);

    // Source files, required to be at the end of the command. Available only if
    // --lex flag is on.
    std::vector<std::string> src_files;
    app.add_option("src_files", src_files, "Source files (.eta or .eti)")
        // ->needs(lex_flag, parse_flag) // needs at least one of these two
        ->expected(-1)
        // ->check(CLI::ExistingFile)
        ->each([](const std::string &path) { // anonymous function
            auto ext = std::filesystem::path(path).extension();
            if (ext != ".eta" && ext != ".eti") {
                throw CLI::ValidationError{
                    "Source file must end with .eta or .eti"};
            }
            return path;
            // if (std::filesystem::path(path).extension() != ".eta") {
            //     throw CLI::ValidationError{"Source file must end with .eta"};
            // } else {
            //     return path;
            // }
        });

    CLI11_PARSE(app, argc, argv);

    if (argc == 1) {
        std::cout << app.help() << std::endl;
        return 0;
    }
    // check that at least one of --lex or --parse is provided
    if (!src_files.empty() && !lex && !parse) {
        std::cerr << "Error: At least one of --lex or --parse must be provided "
                     "when source files are specified."
                  << std::endl;
        return 1;
    }

    // Now process the files
    for (const auto &src_file : src_files) {
        // std::ifstream file{src_file};
        // For example, if this path is p and the given source file is
        // a/r/se.eta, the compiler should f ind this file at p/a/r/se.eta. W
        std::filesystem::path actual_file_path =
            std::filesystem::path(source_path) / src_file;
        std::ifstream file{actual_file_path}; // this actually uses -sourcepath,
                                              // which is correct

        if (!file.is_open()) {
            std::cerr << "Could not open file: " << src_file << std::endl;
            continue;
        }

        // Create output filename
        std::filesystem::path p{src_file};
        std::string filename_stem = p.stem().string();

        if (lex) {

            std::string output_filename =
                (std::filesystem::path(dir_path) / (filename_stem + ".lexed"))
                    .string();

            std::ofstream output_file(output_filename);
            if (!output_file.is_open()) {
                std::cerr << "Could not create output file: " << output_filename
                          << std::endl;
                file.close();
                continue;
            }

            Adapter lexer{file, output_file};
            run_lexer(lexer, output_file);
            output_file.close();
            // reset the straem if we might need to parse as well
            file.clear();
            file.seekg(0); // seekg(0) repositions the file get pointer to
                           // beginning of file!
        }
        // file.close();
        // output_file.close();
        if (parse) {
            std::string output_filename =
                (std::filesystem::path(dir_path) / (filename_stem + ".parsed"))
                    .string();
            std::ofstream output_file(output_filename);
            if (!output_file.is_open()) {
                std::cerr << "Could not create output file: " << output_filename
                          << std::endl;
                file.close();
                continue;
            }
            // here we stil have to call parser when implemented
            // this would be run_parser(lexer, output_file);
            output_file.close();
        }
        file.close();
    }
}
