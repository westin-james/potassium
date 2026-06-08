cmake_minimum_required(VERSION 3.20)

project(Potassium VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(potassium_core
    src/analyzer.cpp
    src/include_parser.cpp
    src/report.cpp
)

target_include_directories(potassium_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(potassium_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(potassium_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(potassium src/main.cpp)
target_link_libraries(potassium PRIVATE potassium_core)

enable_testing()

add_test(
    NAME potassium_boost_text
    COMMAND $<TARGET_FILE:potassium> scan ${CMAKE_CURRENT_SOURCE_DIR}/tests/sample_projects/boost_string
)
set_tests_properties(potassium_boost_text PROPERTIES
    PASS_REGULAR_EXPRESSION "boost"
)

add_test(
    NAME potassium_boost_json
    COMMAND $<TARGET_FILE:potassium> scan ${CMAKE_CURRENT_SOURCE_DIR}/tests/sample_projects/boost_string --json
)
set_tests_properties(potassium_boost_json PROPERTIES
    PASS_REGULAR_EXPRESSION "\"name\": \"boost\""
)

add_test(
    NAME potassium_local_only
    COMMAND $<TARGET_FILE:potassium> scan ${CMAKE_CURRENT_SOURCE_DIR}/tests/sample_projects/local_only
)
set_tests_properties(potassium_local_only PROPERTIES
    PASS_REGULAR_EXPRESSION "No external-looking dependencies found."
)

add_test(
    NAME potassium_ignore_build
    COMMAND $<TARGET_FILE:potassium> scan ${CMAKE_CURRENT_SOURCE_DIR} --ignore build
)
set_tests_properties(potassium_ignore_build PROPERTIES
    PASS_REGULAR_EXPRESSION "Dependency Surface Report"
    FAIL_REGULAR_EXPRESSION "build/"
)
