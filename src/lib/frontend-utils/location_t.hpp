#pragma once

#include <cstddef>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <unordered_map>
#include <cstdint>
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
    class location_t {
    private:
        inline static std::unordered_map<uint16_t, std::string> file_map;

    public: 
        uint16_t file_id;
        position_t start;
        position_t end;

        bool equals(const location_t& other) const {
            return 
                file_id == other.file_id &&
                start.line == other.start.line &&
                start.column == other.start.column &&
                end.line == other.end.line &&
                end.column == other.end.column;
        }

        std::string to_string() const {
            std::ostringstream oss;
            oss << get_filename() << "[" << start.line << "," << start.column 
                << "] - [" << end.line << "," << end.column << "]";
            return oss.str();
        }

        std::string get_filename() const {
            return file_map.at(file_id);
        }

        static void register_file(uint16_t id, std::string name){
            file_map.emplace(id, name);
        }
    };
}

/**
 * Pushes the location [loc] to the output stream [os].
 */
inline std::ostream& operator<<(std::ostream& os, const eta::location_t& loc)
{
    return os << loc.get_filename() << "[" 
              << loc.start.line << ":" << loc.start.column
              << " - " 
              << loc.end.line << ":" << loc.end.column
              << "]";
}
