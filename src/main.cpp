#include "CLI11.hpp"
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <list>
#include <memory>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

#include "assem/emitter.hpp"
#include "assem/tiler.hpp"
#include "ast/ast.hpp"
#include "ast/printer.hpp"
#include "canon/basicblock.hpp"
#include "canon/linearizer.hpp"
#include "canon/trace.hpp"
#include "exceptions.hpp"
#include "graph/blockflowgraph.hpp"
#include "ir/constant_folder.hpp"
#include "ir/ir.hpp"
#include "ir/quadruple.hpp"
#include "ir/translator2.hpp"
#include "lexer.hpp"
#include "libcache.hpp"
#include "optim/copy_prop_visitor.hpp"
#include "optim/dead_code_eliminator.hpp"
#include "parser.tab.hpp"
#include "ssa/ssa_transformer.hpp"
#include "typechecker.hpp"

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
    free(arg_ir);
    _exit(EXIT_FAILURE);
  } else if (int status; waitpid(pid, &status, 0) == -1) {
    perror("waitpid failed");
  }
}

/**
 * Executes complete compilation steps.
 */
void run(uint16_t file_id, std::istream &input, std::ostream &lexer_out,
         std::ostream &parse_out, std::ostream &type_out, std::ostream &ir_out,
         std::ostream &asm_out, const bool is_eta, const bool disable_opt) {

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
  eta::Lexer lexer{file_id, input, lexer_out, false, is_eta, false};
  std::unique_ptr<eta::ast::Program> ast_root;
  std::unique_ptr<eta::ast::Interface> interface_root;
  eta::BisonParser parser{lexer, ast_root, interface_root, false};
  eta::ast::Printer ast_printer;
  eta::TypeChecker checker;

  try {
    int res = parser.parse();

    if (res != 0) {
      std::cerr << "Parser returned nonzero" << std::endl;
      return;
    }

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
      std::unique_ptr<eta::ir::CompUnit> hir
          = ir_translator.translate(*ast_root);

      // eta::ir::QuadrupleVisitor quad;
      // quad.quadruple(*hir);

      eta::canon::Linearizer canon;
      auto lir = canon.linearize(*hir);

      /*
      ------------------------------------------------
      | Temporary Code: demonstrates graph printing. |
      ------------------------------------------------
      */
      // Note: we generally don't want main() to loop over the CompUnit's
      // subtrees. This is just an example.
      // for (auto &[name, decl] : lir->functions()) {
      //   // std::ofstream start_out;
      //   // std::ofstream dom_out;
      //   // std::ofstream frontier_out;
      //   // std::ofstream phi_out{"./ssa-test/" + name + "phi.dot"};
      //   // std::ofstream unphi_out;
      //   // std::ofstream dead_out;
      //   // std::ofstream unphi{"./ssa-test/" + name + "-unphi.dot"};

      //   auto body = std::move(decl->body_ptr());
      //   auto seq = dynamic_cast<eta::ir::SSeq *>(body.get());
      //   std::vector<std::unique_ptr<eta::ir::Stmt>> linear_stmts
      //       = std::move(seq->stmts());
      //   std::list<std::unique_ptr<eta::ir::Stmt>> lst(
      //       std::make_move_iterator(linear_stmts.begin()),
      //       std::make_move_iterator(linear_stmts.end()));
      //   auto blocks = eta::canon::build_blocks(std::move(lst));

      //   eta::graph::BlockFlowGraph graph(blocks);
      //   eta::ssa::SSATransformer ssa;
      //   ssa.transform(graph, blocks);
      //   eta::optim::DeadCodeEliminator dce(graph, blocks);
      //   dce.eliminate_dead_code();

      //   eta::optim::Propagator pp(graph, blocks);
      //   pp.copy_const_propagation();

      //   // graph.print(phi_out);

      //   ssa.un_phi(graph);
        
      //   // graph.print(unphi);
      //   decl->body_ptr() = std::make_unique<eta::ir::SSeq>(
      //   eta::canon::block_to_stmt(std::move(blocks)));
      // }

      eta::canon::TraceScheduler scheduler;
      scheduler.trace_schedule(*lir);

      if (!disable_opt) {
        eta::ir::ConstantFolder folder;
        folder.fold(*lir);
      }

      ir_out << lir->to_string() << std::endl;

      // eta::codegen::Tiler tiler;
      // auto asm_unit = tiler.tile(*lir);

      // eta::codegen::Emitter emitter(file_id, std::move(asm_unit));
      // emitter.write(asm_out);
    }

  } catch (const FileNotFoundError &e) {
    std::cerr << e.what() << std::endl;
  } catch (const LexicalError &e) {
    eta::location_t loc = e.get_loc();
    parse_out << loc.start.line << ":" << loc.start.column
              << " error: " << e.get_msg() << std::endl;
    type_out << loc.start.line << ":" << loc.start.column
             << " error: " << e.get_msg() << std::endl;
    std::cerr << e.what() << std::endl;
  } catch (const SyntaxError &e) {
    eta::location_t loc = e.get_loc();
    parse_out << loc.start.line << ":" << loc.start.column
              << " error: " << e.get_msg() << std::endl;
    type_out << loc.start.line << ":" << loc.start.column
             << " error: " << e.get_msg() << std::endl;
    std::cerr << e.what() << std::endl;
  } catch (const SemanticError &e) {
    eta::location_t loc = e.get_loc();
    type_out << loc.start.line << ":" << loc.start.column
             << " error: " << e.get_msg() << std::endl;
    std::cerr << e.what() << std::endl;
  }
}

std::ifstream open_ifstream(const std::filesystem::path &base,
                            const std::filesystem::path &file) {
  std::filesystem::path full = base / file;
  if (!std::filesystem::exists(full)
      || !std::filesystem::is_regular_file(full)) {
    throw std::runtime_error("Error: Source file does not exist: "
                             + full.string());
  }

  std::ifstream stream{full};
  if (!stream.is_open()) {
    throw std::runtime_error("Error: Could not open file: " + full.string());
  }

  return stream;
}

std::ofstream create_ofstream(const std::filesystem::path &base,
                              const std::filesystem::path &file,
                              const std::string ext) {
  std::filesystem::path full = base / file;
  full.replace_extension(ext);

  std::filesystem::create_directories(full.parent_path());

  std::ofstream stream{full};
  if (!stream.is_open()) {
    throw std::runtime_error("Error: Could not open file: " + full.string());
  }

  return stream;
}

/**
 * Initialize all the file streams and run appropriate functions.
 * Note that main owns all the streams!!
 */
int main(int argc, char **argv) {
  // run_java_interpreter(ETA_JAVA_INTERPRETER, "./temp/out/gcd.ir");
  // return 0;

  // CLI11 requires long options to use --; rewrite -sourcepath to
  // --sourcepath so spec's single-dash form works
  for (int i = 1; i < argc; ++i) {
    std::string arg(argv[i]);
    if (arg == "-sourcepath") {
      argv[i] = const_cast<char *>("--sourcepath");
    } else if (arg == "-libpath") {
      argv[i] = const_cast<char *>("--libpath");
    } else if (arg == "-taget") {
      argv[i] = const_cast<char *>("--target");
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
                 "Specify where to place generated diagnostic files. Default: "
                 "current directory");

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

  std::filesystem::path asm_path{"."};
  app.add_option(
      "-d", asm_path,
      "Path to store assembly files. Default: path where compiler is run.");

  std::string target_os = "linux"; // not used anywhere yet.
  app.add_option("--target", target_os,
                 "Specify the operating system for which to generate code "
                 "(linux, windows, macos)")
      ->check(CLI::IsMember({"linux", "windows", "macos"}));

  CLI11_PARSE(app, argc, argv);

  if (lib_path.empty()) {
    lib_path = source_path / src_files[0].parent_path();
  }

  eta::LibCache::get_instance().set_libpath(lib_path);
  eta::LibCache::get_instance().set_stdlibpath(ETA_STDLIB_DIR);

  // Process source files next.
  for (const auto &src_file : src_files) {
    std::filesystem::path filename = src_file.filename();
    const bool is_eta = src_file.extension().string() == ".eta";
    uint16_t id = eta::location_t::register_file(filename.string());

    std::ofstream lexer_ofs, parser_ofs, type_ofs, ir_ofs, asm_ofs, devnull;
    std::filesystem::path irgen_file;

    std::ifstream ifs = open_ifstream(source_path, src_file);

    if (lex_flag)
      lexer_ofs = create_ofstream(out_path, src_file, ".lexed");
    if (parse_flag)
      parser_ofs = create_ofstream(out_path, src_file, ".parsed");
    if (typecheck_flag)
      type_ofs = create_ofstream(out_path, src_file, ".typed");
    if (irgen || irrun) {
      ir_ofs = create_ofstream(out_path, src_file, ".ir");
      irgen_file = out_path / src_file;
      irgen_file.replace_extension(".ir");
    }

    if (is_eta) {
      asm_ofs = create_ofstream(asm_path, src_file, ".s");
    }

    std::ostream &lex_out = lex_flag ? lexer_ofs : devnull;
    std::ostream &parse_out = parse_flag ? parser_ofs : devnull;
    std::ostream &type_out = typecheck_flag ? type_ofs : devnull;
    std::ostream &ir_out = (irgen || irrun) ? ir_ofs : devnull;
    std::ostream &asm_out = (is_eta) ? asm_ofs : devnull;

    run(id, ifs, lex_out, parse_out, type_out, ir_out, asm_out, is_eta,
        disable_opt);

    if (irrun) {
      ir_out.flush();
      ir_ofs.close();
      run_java_interpreter(ETA_JAVA_INTERPRETER, irgen_file.string());
    }

    ifs.close();
  }

  return ExitCode::Success;
}
