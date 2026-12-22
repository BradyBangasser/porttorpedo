cmake_minimum_required(VERSION 3.16)
project(porttorpedo LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_BUILD_TYPE Debug) # -g -Og equivalent

find_package(Boost CONFIG REQUIRED)

# Collect all C++ and C sources recursively
file(GLOB_RECURSE CXXSRCS CONFIGURE_DEPENDS src/*.cpp)
file(GLOB_RECURSE CSRCS   CONFIGURE_DEPENDS src/*.c)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(porttorpedo ${CXXSRCS} ${CSRCS})
target_include_directories(porttorpedo PRIVATE ${Boost_INCLUDE_DIRS})
