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
            << loc.filename << " : "<< loc.start.line << ":" << loc.end.column
            << " - " << msg;
        return oss.str();
    }
};