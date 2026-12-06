cmake_minimum_required(VERSION 3.20)
project(dsa_lab LANGUAGES CXX)

add_library(dsa_headers INTERFACE)
target_compile_features(dsa_headers INTERFACE cxx_std_20)
file(GLOB DSA_CHAPTER_INCLUDE_DIRS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/[0-9][0-9]-*/lib")
target_include_directories(dsa_headers INTERFACE
    ${DSA_CHAPTER_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/harness)

