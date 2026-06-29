cmake_minimum_required(VERSION 3.25)
project(CortexDSP VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(cmake/CPM.cmake)
CPMAddPackage("gh:doctest/doctest@2.4.11")

enable_testing()
add_subdirectory(engine)
add_subdirectory(tests)
