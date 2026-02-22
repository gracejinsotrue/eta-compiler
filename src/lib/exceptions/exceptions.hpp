#pragma once
#include <stdexcept>
#include <sstream>
#include "location_t.hpp"


class LexicalError : public std::runtime_error {
public:
    LexicalError(const eta::location_t& loc, const std::string& msg)
        : std::runtime_error(format(loc, msg))
    {}

private:
    static std::string format(const eta::location_t& loc, const std::string& msg) {
        std::ostringstream oss;
        oss << "Lexical error beginning at " 
            << "unimplemented.eta" << " : "<< loc.start.line << ":" << loc.start.column
            << " - " << msg;
        return oss.str();
    }
};


class SyntaxError : public std::runtime_error {
public:
    SyntaxError(const eta::location_t& loc, const std::string& msg)
        : std::runtime_error(format(loc, msg))
    {}

private:
    static std::string format(const eta::location_t& loc, const std::string& msg) {
        std::ostringstream oss;
        oss << "Syntax error beginning at " 
            << "unimplemented.eta" << " : "<< loc.start.line << ":" << loc.start.column
            << " - " << msg;
        return oss.str();
    }
};