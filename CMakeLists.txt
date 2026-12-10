cmake_minimum_required(VERSION 3.14)
project(mydiff LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(difflib STATIC
  src/file_data.cpp
  src/normalize.cpp
  src/myers.cpp
  src/diff_output.cpp
  src/diff_engine.cpp
  src/cli.cpp)
target_include_directories(difflib PUBLIC include)
target_compile_options(difflib PRIVATE -Wall -Wextra)

add_executable(mydiff src/main.cpp)
target_link_libraries(mydiff PRIVATE difflib)

option(BUILD_TESTS "Build unit tests" ON)
if(BUILD_TESTS)
  enable_testing()
  find_package(GTest QUIET)
  if(NOT GTest_FOUND)
    include(FetchContent)
    FetchContent_Declare(googletest
      URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
    FetchContent_MakeAvailable(googletest)
  endif()

  add_executable(diff_test tests/diff_test.cpp)
  target_link_libraries(diff_test PRIVATE difflib GTest::gtest GTest::gtest_main)
  add_test(NAME diff_test COMMAND diff_test)
endif()