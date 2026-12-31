cmake_minimum_required(VERSION 3.28)

# Catch a missing VCPKG_ROOT here, before it causes confusing errors later.
if(CMAKE_TOOLCHAIN_FILE AND NOT EXISTS "${CMAKE_TOOLCHAIN_FILE}")
  message(FATAL_ERROR
    "Could not find the toolchain file '${CMAKE_TOOLCHAIN_FILE}'.\n"
    "Set VCPKG_ROOT to your vcpkg folder, then try again:\n"
    "  export VCPKG_ROOT=\"$HOME/vcpkg\"\n"
    "See 'Working on the library' in README.md.")
endif()

project(wqc_orderbook VERSION 0.1.0 LANGUAGES CXX)

# On when this repo is built by itself. Off when another project includes it,
# so that project doesn't need GoogleTest or build our tests.
option(WQC_ORDERBOOK_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(WQC_ORDERBOOK_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})

include(cmake/ProjectOptions.cmake)

# The library. Add new .cpp files to this list.
add_library(wqc_orderbook
  src/version.cpp
)
# The name other projects link to.
add_library(wqc::orderbook ALIAS wqc_orderbook)

# PUBLIC settings also apply to anyone who links to the library.
target_include_directories(wqc_orderbook PUBLIC include)
target_compile_features(wqc_orderbook PUBLIC cxx_std_23)
# PRIVATE settings apply only to our own code. BUILD_LOCAL_INTERFACE keeps them
# out of the way if the library is ever installed.
target_link_libraries(wqc_orderbook PRIVATE $<BUILD_LOCAL_INTERFACE:wqc_orderbook_options>)

if(WQC_ORDERBOOK_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(WQC_ORDERBOOK_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
