#pragma once
#include "location_t.hpp"
#include <sstream>
#include <stdexcept>
#include <string>

class CompileError : public std::runtime_error {
  protected:
    eta::location_t location;
    std::string raw_message;

  public:
    // Takes the formatted string for runtime_error, plus the raw data for
    // getters
    CompileError(const std::string &formatted_msg, const eta::location_t &loc,
                 const std::string &msg)
        : std::runtime_error(formatted_msg), location(loc), raw_message(msg) {}

    eta::location_t get_loc() const { return location; }

    std::string get_msg() const { return raw_message; }
};

class LexicalError : public CompileError {
  public:
    LexicalError(const eta::location_t &loc, const std::string &msg)
        : CompileError(format(loc, msg), loc, msg) {}

  private:
    static std::string format(const eta::location_t &loc,
                              const std::string &msg) {
        std::ostringstream oss;
        oss << "Lexical error beginning at " << loc.get_filename() << ": "
            << loc.start.line << ":" << loc.start.column << " - " << msg;
        return oss.str();
    }
};

class SyntaxError : public CompileError {
  public:
    SyntaxError(const eta::location_t &loc, const std::string &msg)
        : CompileError(format(loc, msg), loc, msg) {}

  private:
    static std::string format(const eta::location_t &loc,
                              const std::string &msg) {
        std::ostringstream oss;
        oss << "Syntax error beginning at " << loc.get_filename() << ": "
            << loc.start.line << ":" << loc.start.column << " - " << msg;
        return oss.str();
    }
};

class SemanticError : public CompileError {
  public:
    SemanticError(const eta::location_t &loc, const std::string &msg)
        : CompileError(format(loc, msg), loc, msg) {}

  private:
    static std::string format(const eta::location_t &loc,
                              const std::string &msg) {
        std::ostringstream oss;
        oss << "Semantic error beginning at " << loc.get_filename() << ": "
            << loc.start.line << ":" << loc.start.column << " - " << msg;
        return oss.str();
    }
};

class FileNotFoundError : public std::runtime_error { // Todo: won't need other
                                                      // than for test harness
  public:
    FileNotFoundError(const std::string &msg) : std::runtime_error(msg) {}
};