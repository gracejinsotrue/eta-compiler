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
        inline static std::unordered_map<uint16_t, std::string> source_files;
        inline static std::unordered_map<uint16_t, std::string> lib_files;
        inline static uint16_t next_file_id = 0;

    public:
        bool is_eta = true;
        uint16_t file_id = 0;
        position_t start;
        position_t end;

        location_t () = default;

        location_t(bool is_eta, uint16_t file_id, position_t start, position_t end):
            is_eta(is_eta), file_id(file_id), start(start), end(end) {}

        location_t(bool is_eta, uint16_t file_id, int a, int b, int c, int d):
            is_eta(is_eta), file_id(file_id), start({a,b}), end({c,d}) {}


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
            try {
                if(is_eta){
                    if(source_files.empty()) throw std::runtime_error{"File map is empty"};
                    return source_files.at(file_id);
                } else {
                    if(lib_files.empty()) throw std::runtime_error{"No library files found"};
                    return lib_files.at(file_id);
                }
            } catch (const std::out_of_range& e) {
                // This will print the exact ID that broke your code to the terminal
                std::cerr << "CRASH: Tried to look up missing file_id: " << file_id 
                          << " (is_eta: " << is_eta << ")\n";
                throw; // Rethrow to let it crash as it normally would
            }
        }

        static uint16_t register_file(std::string name, bool is_eta){
            uint16_t id = next_file_id;
            if(is_eta) { source_files.emplace(id, name); }
            else { lib_files.emplace(id, name); }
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
