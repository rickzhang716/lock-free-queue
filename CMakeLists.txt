cmake_minimum_required(VERSION 3.16)
project(LockFreeQueue VERSION 1.0.0)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pthread")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")

# Include directories
include_directories(include)

# Create library
add_library(lock_free_queue INTERFACE)
target_include_directories(lock_free_queue INTERFACE include)

# Find Google Test
find_package(GTest QUIET)

if(GTest_FOUND)
    # Enable testing
    enable_testing()
    
    # Add test executable
    add_executable(test_lock_free_queue
        tests/test_basic_operations.cpp
        tests/test_concurrent_operations.cpp
    )
    
    target_link_libraries(test_lock_free_queue
        lock_free_queue
        GTest::gtest
        GTest::gtest_main
        pthread
    )
    
    # Register test with CTest
    add_test(NAME LockFreeQueueTests COMMAND test_lock_free_queue)
    
    message(STATUS "Google Test found. Tests will be built.")
else()
    message(WARNING "Google Test not found. Tests will not be built.")
    message(STATUS "To install Google Test on macOS: brew install googletest")
endif()


option(BUILD_BENCHMARKS "Build standalone benchmarks" ON)

if (BUILD_BENCHMARKS)
    add_executable(benchmark_standalone benchmarks/benchmark.cpp)
    target_link_libraries(benchmark_standalone PRIVATE lock_free_queue)
endif()