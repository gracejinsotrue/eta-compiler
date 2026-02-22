# tests/CMakeLists.txt

# --- 1. Lexer Test ---
add_executable(lexer_test lexer/lexer_test.cpp)
target_link_libraries(lexer_test PRIVATE CLI11 libeta)

# --- 3. Parser Python Test ---
# Copy the entire parser folder (including parser-test.py and test-files) 
# straight into the build directory so you can run it.
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/parser" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")