cmake_minimum_required(VERSION 3.16)
project(prism VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

file(GLOB LIB_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM LIB_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp)
add_library(prism_lib STATIC ${LIB_SOURCES})
target_include_directories(prism_lib PUBLIC src)

add_executable(prism src/main.cpp)
target_link_libraries(prism prism_lib)

enable_testing()
file(GLOB TEST_SOURCES CONFIGURE_DEPENDS tests/test_*.cpp)
add_executable(prism_tests tests/main.cpp ${TEST_SOURCES})
target_link_libraries(prism_tests prism_lib)
target_compile_definitions(prism_tests PRIVATE PRISM_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
add_test(NAME prism_tests COMMAND prism_tests)
