#pragma once

#include <cstddef>
#include <ostream>
#include <utility>

namespace analysis {
    /**
     * Line and column
     */
    struct position_t {
        std::size_t line;
        std::size_t column;
    };

    /**
     * Define location of a token by start and end.
     * For example,
     *  Hello
     *  World!
     * will have a token HELLO at ((1,1),(1,5)).
     * Notice that the row and column starts at 1.
     */
    struct location_t {
        position_t start;
        position_t end;
    };
}

inline std::ostream& operator<<(std::ostream& os, const analysis::location_t& loc)
{
    return os << "[" 
              << loc.start.line << ":" << loc.start.column
              << " - " 
              << loc.end.line << ":" << loc.end.column
              << "]";
}