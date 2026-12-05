cmake_minimum_required(VERSION 3.25)
project(conduit LANGUAGES CXX)

set(CONDUIT_CACHELINE 64 CACHE STRING "Cache line size in bytes")
option(CONDUIT_BUILD_TESTS "Build unit and property tests" ON)

add_library(conduit INTERFACE)
add_library(conduit::conduit ALIAS conduit)

target_include_directories(conduit INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(conduit INTERFACE cxx_std_20)
target_compile_definitions(conduit INTERFACE CONDUIT_CACHELINE=${CONDUIT_CACHELINE})

if(CONDUIT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
