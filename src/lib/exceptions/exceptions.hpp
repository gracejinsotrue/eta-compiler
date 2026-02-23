#pragma once
#include <stdexcept>
#include <sstream>
#include "location_t.hpp"


class LexicalError : public std::runtime_error {
public:
    LexicalError(const eta::location_t& loc, const std::string& msg)
        : std::runtime_error(format(loc,msg)), location(loc), message(msg)
    {}

    const eta::location_t get_loc() const { return location; }
    const std::string get_msg() const { return message; }

private:
    eta::location_t location;
    std::string message;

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
        : std::runtime_error(format(loc,msg)), location(loc), message(msg)
    {}

    const eta::location_t get_loc() const { return location; }
    const std::string get_msg() const { return message; }

private:
    eta::location_t location;
    std::string message;


    static std::string format(const eta::location_t& loc, const std::string& msg) {
        std::ostringstream oss;
        oss << "Syntax error beginning at " 
            << "unimplemented.eta" << " : "<< loc.start.line << ":" << loc.start.column
            << " - " << msg;
        return oss.str();
    }
};