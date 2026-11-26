cmake_minimum_required(VERSION 3.24)
project(gpu_spice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_ARCHITECTURES 86)   # RTX 3070 = Ampere, sm_86
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# CUDA is switched on only if a toolkit is found, so the CPU stages still
# build on a machine without one.
include(CheckLanguage)
check_language(CUDA)
if(CMAKE_CUDA_COMPILER)
  enable_language(CUDA)
endif()

add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Wall>
                    $<$<COMPILE_LANGUAGE:CXX>:-Wextra>)

# Parser and units live in a library so the app and the tests share them.
add_library(spice_core STATIC src/units.cpp src/parser.cpp)
target_include_directories(spice_core PUBLIC src)

add_executable(spice src/main.cpp)
target_link_libraries(spice PRIVATE spice_core)

enable_testing()
add_executable(test_parser tests/test_parser.cpp)
target_link_libraries(test_parser PRIVATE spice_core)
add_test(NAME parser COMMAND test_parser)

# Later stages add their sources here, e.g.
#   src/mna.cpp   -> add to spice_core
#   cuda/solver.cu -> add to a new library once the toolkit is required
