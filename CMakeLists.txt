cmake_minimum_required(VERSION 3.16)
project(fairslot LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(fairslot_lib
  src/scheduler.cpp
  src/trace.cpp
  src/parse.cpp
  src/cgroup_v2.cpp
  src/mps.cpp
)
target_include_directories(fairslot_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(fairslot_lib PRIVATE -Wall -Wextra)

function(fairslot_bin target)
  target_link_libraries(${target} PRIVATE fairslot_lib)
  target_compile_options(${target} PRIVATE -Wall -Wextra)
endfunction()

add_executable(fairslot src/cli.cpp)
fairslot_bin(fairslot)

add_executable(test_backfill tests/test_backfill.cpp)
fairslot_bin(test_backfill)

add_executable(test_cli tests/test_cli.cpp)
fairslot_bin(test_cli)

add_executable(test_isolate tests/test_isolate.cpp)
fairslot_bin(test_isolate)

enable_testing()
add_test(NAME backfill COMMAND test_backfill ${CMAKE_SOURCE_DIR}/traces/jobs_200.csv)
add_test(NAME cli COMMAND test_cli)
add_test(NAME isolate COMMAND test_isolate)
