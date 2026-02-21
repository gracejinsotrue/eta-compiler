# tests/CMakeLists.txt

# Create a helper function to reduce boilerplate
function(create_test_executable folder_name file_name)
    set(test_target "${folder_name}_test")
    
    add_executable(${test_target} "${folder_name}/${file_name}")
    target_link_libraries(${test_target} PRIVATE CLI11 libeta)
    
    # This puts the binary in a folder named after the category (e.g., build/lexer/lexer_test_bin)
    set_target_properties(${test_target} PROPERTIES 
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/${folder_name}"
    )
    
    add_test(NAME ${test_target} COMMAND ${test_target})
endfunction()

# Manually define your tests
create_test_executable("lexer" "lexer_test.cpp")
create_test_executable("typechecker" "type_check_test.cpp")