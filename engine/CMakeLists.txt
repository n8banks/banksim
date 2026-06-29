add_library(CortexEngine INTERFACE)
target_include_directories(CortexEngine INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(CortexEngine INTERFACE cxx_std_20)
add_library(CortexDSP::engine ALIAS CortexEngine)