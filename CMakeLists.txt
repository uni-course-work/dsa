cmake_minimum_required(VERSION 3.20)
project(dsa_lab LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(dsa_headers INTERFACE)
target_compile_features(dsa_headers INTERFACE cxx_std_20)
file(GLOB DSA_CHAPTER_INCLUDE_DIRS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/[0-9][0-9]-*/lib")
target_include_directories(dsa_headers INTERFACE
    ${DSA_CHAPTER_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/harness)

include(CTest)
file(GLOB_RECURSE DSA_TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/[0-9][0-9]-*/tests/*.cpp")

foreach(test_source IN LISTS DSA_TEST_SOURCES)
    get_filename_component(test_id "${test_source}" NAME_WE)
    set(test_target "dsa_test_${test_id}")

    add_executable(${test_target} "${test_source}")
    target_link_libraries(${test_target} PRIVATE dsa_headers)
    add_test(NAME ${test_target} COMMAND ${test_target})
endforeach()

