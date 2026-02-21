add_executable(type_check_test type_check_test.cpp)

target_link_libraries(type_check_test PRIVATE analyzers ast semantics)
