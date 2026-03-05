#pragma once

#include <unordered_map>
#include <filesystem>
#include <memory>
#include <fstream>
#include <string>
#include <stdexcept>
#include "ast/ast.hpp"
#include "lexer.hpp"
#include "parser.tab.hpp"
#include "nullstream.hpp"

namespace eta {

/**
 * A singleton cache object that stores AST of interfaces files.
 */
class LibCache {
    private:
        std::unordered_map<std::string, std::unique_ptr<eta::ast::Interface>> cache_;
        std::filesystem::path libpath_;
        std::filesystem::path stdlibpath_;

        LibCache() = default;

    public:
        // Delete move/copy constructors cuz this is a singleton
        LibCache(const LibCache&) = delete;
        LibCache& operator=(const LibCache&) = delete;

        static LibCache& get_instance() {
            static LibCache instance;
            return instance;
        }

        void set_libpath(const std::filesystem::path& path) {
            libpath_ = path;
        }

        void set_stdlibpath(const std::filesystem::path& path) {
            stdlibpath_ = path;
        }

        /**
         * Returns a pointer to the root of AST of the [filename] interface.
         * As a side-effect, dynamically allocates an AST at the heap and
         * moves its ownership to this->cache_.
         * Throws FileNotFoundError when requested library file is not found.
         * Throws std::runtime_error when input stream cannot be opened.
         */
        eta::ast::Interface* load(const std::string& filename) {
            if (auto it = cache_.find(filename); it != cache_.end()) {
                return it->second.get();
            }

            std::filesystem::path full_path;
            std::filesystem::path user_path = libpath_ / filename;
            std::filesystem::path std_path = stdlibpath_ / filename;

            if (std::filesystem::exists(user_path) && std::filesystem::is_regular_file(user_path)) {
                full_path = user_path;
            } else if (!stdlibpath_.empty() && std::filesystem::exists(std_path) && std::filesystem::is_regular_file(std_path)) {
                full_path = std_path;
            } else {
                throw FileNotFoundError("Could not find file '" + filename + "' in libpath or stdlibpath.");
            }

            std::ifstream ifs{ full_path };
            if (!ifs.is_open()) {
                throw std::runtime_error("Could not open file: " + full_path.string()); 
            }

            uint16_t id = eta::location_t::register_file(filename);
            NullStream ns;
            eta::Lexer lexer{ id, ifs, ns, false, false, false };
            
            std::unique_ptr<eta::ast::Program> astroot;
            std::unique_ptr<eta::ast::Interface> intfroot;
            eta::BisonParser parser{ lexer, astroot, intfroot, false };
            
            parser.parse();

            cache_[filename] = std::move(intfroot);
            return cache_[filename].get();
        }
};

} // namespace eta
