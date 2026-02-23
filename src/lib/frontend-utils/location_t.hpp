#pragma once

#include <cstddef>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <string_view>

namespace eta {
    /**
     * Line and column
     */
    struct position_t {
        int line;
        int column;
    };

    /**
     * Define location of a token in a single file by start and end.
     * For example,
     *  Hello
     *  World!
     * will have a token HELLO at ((1,1),(1,5)).
     * Notice that the row and column starts at 1.
     * 
     */
    struct location_t {
        std::string_view filename;
        position_t start;
        position_t end;

        bool equals(const location_t& other) const {
            return 
                filename == other.filename &&
                start.line == other.start.line &&
                start.column == other.start.column &&
                end.line == other.end.line &&
                end.column == other.end.column;
        }

        std::string to_string() const {
            std::ostringstream oss;
            oss << filename << "[" << start.line << "," << start.column 
                << "] - [" << end.line << "," << end.column << "]";
            return oss.str();
        }
    };
}

/**
 * Pushes the location [loc] to the output stream [os].
 */
inline std::ostream& operator<<(std::ostream& os, const eta::location_t& loc)
{
    return os << loc.filename << "[" 
              << loc.start.line << ":" << loc.start.column
              << " - " 
              << loc.end.line << ":" << loc.end.column
              << "]";
}
