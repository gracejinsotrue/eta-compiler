file(GLOB TEST_SOURCES CONFIGURE_DEPENDS *.cpp)

# generate a test executable for every *.cpp file in here
foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src})
    target_link_libraries(${test_name} PRIVATE libeta)
    # it'll be accessible via a binary named the same as the source file
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

