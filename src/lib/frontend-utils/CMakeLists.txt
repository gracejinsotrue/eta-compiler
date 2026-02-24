add_library(frontend-utils location_t.cpp)

target_include_directories(frontend-utils
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}
)