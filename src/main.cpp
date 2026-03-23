#include "CLI11.hpp"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

#include "ast/ast.hpp"
#include "ast/printer.hpp"
#include "exceptions.hpp"
#include "ir/constant_folder.hpp"
#include "ir/ir.hpp"
#include "ir/ir_reorder.hpp"
#include "ir/translator2.hpp"
#include "lexer.hpp"
#include "libcache.hpp"
#include "nullstream.hpp"
#include "parser.tab.hpp"
#include "typechecker.hpp"
#include "ir/canonicalizer.hpp"

namespace ExitCode {
constexpr int Success = 0;
constexpr int LexicalError = 1;
constexpr int SyntaxError = 2;
constexpr int FileError = 3;
constexpr int GeneralError = 4;
} // namespace ExitCode

/**
 * Forks current process and runs java interpreter on the child process.
 * [bin_path] is the path to
 */
void run_java_interpreter(std::string script_path, std::string ir_file) {

  std::filesystem::path ir_path = std::filesystem::canonical(ir_file);
  std::string abs_ir_string = ir_path.string();

  pid_t pid = fork();

  if (pid < 0) {
    std::cerr << "-irrun: Fork failed\n";
  } else if (pid == 0) {
    // Check environment variables.
    const char *java_home = getenv("JAVA_HOME");
    if (java_home) {
      std::string new_path = std::string(java_home) + "/bin:" + getenv("PATH");
      setenv("PATH", new_path.c_str(), 1);
    }

    char *arg0 = strdup(script_path.c_str());
    char *arg_ir = strdup(abs_ir_string.c_str());
    char *args[] = {arg0, arg_ir, nullptr};

    execvp(args[0], args);

    perror("execvp failed");
    std::cerr << "Tried to execute: " << args[0] << std::endl;
    free(arg0); // strdup mallocs, so free it. but this won't be called if
                // child process succeeds.
    free(arg_ir);
    _exit(EXIT_FAILURE);
  } else {
    // Parent process
    std::cout << "[Parent] Waiting for child " << pid << " to finish...\n";

    int status;
    if (waitpid(pid, &status, 0) == -1) {
      perror("waitpid failed");
    } else if (WIFEXITED(status)) {
      std::cout << "[Parent] Child exited with code " << WEXITSTATUS(status)
                << std::endl;
    } else if (WIFSIGNALED(status)) {
      std::cout << "[Parent] Child killed by signal " << WTERMSIG(status)
                << std::endl;
    }

    std::cout << "[Parent] Resume main program.\n";
  }
}


/* TODO: move this somewhere else? */
std::unique_ptr<eta::ir::CompUnit> lower_ir_tree(std::unique_ptr<eta::ir::CompUnit> hir_root) {
    // 1. Create a new, empty CompUnit for the Lowered IR
  auto lir_root = std::make_unique<eta::ir::CompUnit>(hir_root->name());

  // 2. Iterate through all the functions in the high-level CompUnit
  for (auto& [func_name, func_decl] : hir_root->functions()) {
      
    // Create a fresh canonicalizer for each function 
    // to ensure clean internal state
    eta::ir::Canonicalizer canonicalizer;

    // 3. Extract the function body (assuming it's a Stmt) and canonicalize it
    std::vector<std::unique_ptr<eta::ir::Stmt>> lowered_stmts = 
    canonicalizer.canonicalize(func_decl->body());

    auto wrap = std::make_unique<eta::ir::SSeq>(std::move(lowered_stmts));

    auto lowered_func = std::make_unique<eta::ir::FuncDecl>(
      func_decl->name(), 
      std::move(wrap)
    );

    // 5. Add it to your new LIR CompUnit
    lir_root->functions().emplace(func_decl->name(), std::move(lowered_func));
  }

  // 6. Return the fully lowered program!
  return lir_root;
}

/**
 * Executes complete compilation steps.
 */
// void run(uint16_t file_id, std::istream &input, std::ostream &lexer_out,
//          std::ostream &parse_out, std::ostream &type_out, std::ostream
//          &ir_out, const bool is_eta, const bool debug) {
int run(uint16_t file_id, std::istream &input, std::ostream &lexer_out,
         std::ostream &parse_out, std::ostream &type_out, std::ostream &ir_out,
         const bool is_eta, const bool debug, const bool disable_opt) {

  /* This is stupid, but we need this lexer-only block so that test-harness
   * passes */
  eta::Lexer lexer0{file_id, input, lexer_out, true, is_eta, false};
  eta::BisonParser::semantic_type dummy;
  eta::location_t dummy2;
  try {
    while (true) {
      auto token = lexer0.yylex(&dummy, &dummy2);
      if (token == 0)
        break;
    }
  } catch (const LexicalError &e) {
    eta::location_t loc = e.get_loc();
    lexer_out << loc.start.line << ":" << loc.start.column
              << " error: " << e.get_msg() << std::endl;
  }

  input.clear();
  input.seekg(0, std::ios::beg);

  // Real run:
  eta::Lexer lexer{file_id, input, lexer_out, false, is_eta, debug};
  std::unique_ptr<eta::ast::Program> ast_root;
  std::unique_ptr<eta::ast::Interface> interface_root;
  eta::BisonParser parser{lexer, ast_root, interface_root, debug};
  eta::ast::Printer ast_printer;
  eta::TypeChecker checker;

  try {
    int res = parser.parse();
    if (res != 0)
      throw res;
    if (ast_root) {
      ast_printer.print_to(parse_out, *ast_root);
      checker.check(*ast_root);
    } else if (interface_root) {
      ast_printer.print_to(parse_out, *interface_root);
      checker.check(*interface_root);
    }

    type_out << "Valid Eta Program";

    if (ast_root) {
      eta::ir::IRTranslator ir_translator(checker.context());
      std::unique_ptr<eta::ir::CompUnit> unit
          = ir_translator.translate(*ast_root);

      // Canonicalize control-flow layout before any optional optimization so
      // emitted IR is in canonical block order expected by the PA4 checker.
      
      // TODO
      // eta::ir::IRReorderer reorderer;
      // reorderer.reorder(*unit);
      std::unique_ptr<eta::ir::CompUnit> lowered = lower_ir_tree(std::move(unit));

      // If optimizations are enabled, fold constants after reordering so newly
      // introduced expressions (e.g. condition negations) are also folded.
      if (!disable_opt) {
        eta::ir::ConstantFolder folder;
        folder.fold(*lowered);
      }
      ir_out << lowered->to_string() << std::endl;
    }

    return 0;
  } catch (const FileNotFoundError &e) {
    std::cerr << e.what() << std::endl;
    return 1;
  } catch (const LexicalError &e) {
    eta::location_t loc = e.get_loc();
    parse_out << loc.start.line << ":" << loc.start.column
              << " error: " << e.get_msg() << std::endl;
    type_out << loc.start.line << ":" << loc.start.column
             << " error: " << e.get_msg() << std::endl;
    std::cerr << e.what() << std::endl;
    return 1;
  } catch (const SyntaxError &e) {
    eta::location_t loc = e.get_loc();
    parse_out << loc.start.line << ":" << loc.start.column
              << " error: " << e.get_msg() << std::endl;
    type_out << loc.start.line << ":" << loc.start.column
             << " error: " << e.get_msg() << std::endl;
    std::cerr << e.what() << std::endl;
    return 1;
  } catch (const SemanticError &e) {
    eta::location_t loc = e.get_loc();
    type_out << loc.start.line << ":" << loc.start.column
             << " error: " << e.get_msg() << std::endl;
    std::cerr << e.what() << std::endl;
    return 1;
  }

  return 0;
}

/**
 * Initialize all the file streams and run appropriate functions.
 * Note that main owns all the streams!!
 */
int main(int argc, char **argv) {

  // CLI11 requires long options to use --; rewrite -sourcepath to
  // --sourcepath so spec's single-dash form works
  for (int i = 1; i < argc; ++i) {
    std::string arg(argv[i]);
    if (arg == "-sourcepath") {
      argv[i] = const_cast<char *>("--sourcepath");
    } else if (arg == "-libpath") {
      argv[i] = const_cast<char *>("--libpath");
    }
  }

  CLI::App app{"etac"};
  app.positionals_at_end(true);

  bool lex_flag = false;
  bool parse_flag = false;
  bool typecheck_flag = false;
  app.add_flag("--lex", lex_flag, "Generate output from lexical analysis");
  app.add_flag("--parse", parse_flag,
               "Generate output from syntactic analysis");
  app.add_flag("--typecheck", typecheck_flag,
               "Generate output from semantic analysis");

  std::filesystem::path out_path{"."};
  app.add_option("-D", out_path,
                 "Specify where to place generated diagnostic files");

  std::vector<std::filesystem::path> src_files;
  app.add_option("src_files", src_files, "Source files (.eta or .eti)")
      ->each([](const std::filesystem::path &path) {
        auto ext = path.extension().string();
        if (!(ext == ".eta" || ext == ".eti")) {
          throw CLI::ValidationError("Source file must end with .eta or .eti");
        }
      })
      ->required();

  std::filesystem::path source_path{"."};
  app.add_option(
         "--sourcepath", source_path,
         "-sourcepath <path>: Specify where to find input source files.")
      ->check(CLI::ExistingDirectory);

  std::filesystem::path lib_path;
  app.add_option("--libpath", lib_path,
                 "Specify where to find library interface files.")
      ->check(CLI::ExistingDirectory);

  bool irrun = false;
  app.add_flag("--irrun", irrun, "Executes Java interpreter over IR.");

  bool irgen = false;
  app.add_flag("--irgen", irgen,
               "Generates an intermediate representation of the source file.");
  bool disable_opt = false;
  app.add_flag("-O", disable_opt, "Disable optimizations.");
  bool debug = false;
  app.add_flag("--debug", debug, "Set lexer and parser debug mode to true");

  std::filesystem::path existing_ir;
  app.add_option("--irtest", existing_ir,
                 "Run IR interpreter on a pre-existing IR code")
      ->check(CLI::ExistingFile);

  CLI11_PARSE(app, argc, argv);

  /* ------- Temporary block for IR testing -------------- */

  if (!existing_ir.empty()) {
    run_java_interpreter("./vendor/java-interpreter/pa4_student_build",
                         existing_ir);
    return 0;
  }

  /* ------------------------------------------------------ */

  if (lib_path.empty()) {
    lib_path = source_path / src_files[0].parent_path();
  }

  eta::LibCache::get_instance().set_libpath(lib_path);
  eta::LibCache::get_instance().set_stdlibpath(ETA_STDLIB_DIR);

  // Process source files next.
  for (const auto &src_file : src_files) {
    std::filesystem::path filename = src_file.filename();
    std::filesystem::path src_parent_dir = src_file.parent_path();
    std::filesystem::path full_out_dir = out_path / src_parent_dir;
    std::filesystem::path full_src_path = source_path / src_file;
    const bool is_eta = src_file.extension().string() == ".eta";
    uint16_t id = eta::location_t::register_file(filename.string());

    if (!std::filesystem::exists(full_src_path)
        || !std::filesystem::is_regular_file(full_src_path)) {
      std::cerr << "Error: Source file does not exist: " << full_src_path
                << std::endl;
      return ExitCode::FileError;
    }

    std::ifstream ifs{full_src_path};
    if (!ifs.is_open()) {
      std::cerr << "Error: Could not open file " << src_file << std::endl;
      return ExitCode::FileError;
    }

    std::ofstream lexer_ofs, parser_ofs, type_ofs, ir_ofs, devnull;
    std::filesystem::path irgen_file;

    auto open_out_file = [&](std::ofstream &stream, const std::string &ext) {
      std::filesystem::create_directories(full_out_dir);
      auto file_path = full_out_dir / filename;
      file_path.replace_extension(ext);
      stream.open(file_path);
      if (!stream.is_open()) {
        std::cerr << "Error: Could not open output file: " << file_path
                  << std::endl;
        exit(ExitCode::FileError);
      }
      return file_path;
    };

    if (lex_flag)
      open_out_file(lexer_ofs, ".lexed");
    if (parse_flag)
      open_out_file(parser_ofs, ".parsed");
    if (typecheck_flag)
      open_out_file(type_ofs, ".typed");
    if (irgen || irrun) {
      irgen_file = open_out_file(ir_ofs, ".ir");
    }

    std::ostream &lex_out = lex_flag ? lexer_ofs : devnull;
    std::ostream &parse_out = parse_flag ? parser_ofs : devnull;
    std::ostream &type_out = typecheck_flag ? type_ofs : devnull;
    std::ostream &ir_out = (irgen || irrun) ? ir_ofs : devnull;

    if (run(id, ifs, lex_out, parse_out, type_out, ir_out, is_eta, disable_opt, debug) == 0) {
      if (irrun) {
        ir_out.flush();
        ir_ofs.close();
        run_java_interpreter(ETA_JAVA_INTERPRETER, irgen_file.string());
      }
    }

    ifs.close();
  }

  return ExitCode::Success;
}
