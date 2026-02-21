#include "CLI11.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "ast.hpp"
#include "astprinter.hpp"
#include "lexer.hpp"
#include "parser.tab.hpp"

int type_check(std::filesystem::path path){
    std::ifstream ifs{path};
    return 0;
}  

int main(int argc, char** argv){
    
    std::filesystem::path test_folder {"."};
    std::cout << test_folder << std::endl;

    for (const auto& entry : std::filesystem::directory_iterator(test_folder)) {
        if (entry.is_regular_file() &&
            entry.path().extension() == ".eta") {
            //run checker
            //get output
            int res = type_check(entry);

            //compare with the expected
        }
    }
}