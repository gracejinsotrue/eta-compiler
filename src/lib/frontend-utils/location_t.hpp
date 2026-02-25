#pragma once

#include <cstddef>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <unordered_map>
#include <cstdint>
#include <string_view>
#include <iostream>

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
        inline static std::unordered_map<uint16_t, std::string> filemap;
        inline static uint16_t next_file_id = 1;

    public:
        uint16_t file_id = 0;
        position_t start;
        position_t end;

        location_t () = default;

        location_t(uint16_t file_id, position_t start, position_t end):
            file_id(file_id), start(start), end(end) {}

        location_t(uint16_t file_id, int a, int b, int c, int d):
            file_id(file_id), start({a,b}), end({c,d}) {}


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
            if(file_id == 0) throw std::runtime_error("A location object had file_id of 0");
            try {
                return filemap.at(file_id);
            } catch (const std::out_of_range& e) {
                std::cerr << "CRASH: Tried to look up missing file_id: " << file_id;
                throw;
            };
        }

        static uint16_t register_file(std::string name){
            uint16_t id = next_file_id;
            filemap.emplace(id, name);
            next_file_id++;
            return id;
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
