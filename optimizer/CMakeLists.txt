cmake_minimum_required(VERSION 3.16)
project(iMOPSE)

set(CMAKE_CXX_STANDARD 17)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_TESTS "Build tests instead of production executable" OFF)

file(GLOB_RECURSE SOURCES "src/*.h" "src/*.cpp")

include_directories(src)

find_package (Eigen3 REQUIRED NO_MODULE)

if (DEBUG_MODE)
    message(STATUS "DEBUG flags enabled")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -ggdb")
endif()

if (OPTIMIZATION_MODE)
    message(STATUS "OPTIMIZATION flags enabled")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG -fno-omit-frame-pointer")
endif()

if (BUILD_TESTS)
    message(STATUS "Building TEST configuration")

    list(FILTER SOURCES EXCLUDE REGEX "/main\\.cpp$")

    add_library(imopse ${SOURCES})
    
    target_link_libraries(imopse Eigen3::Eigen)

    target_include_directories(imopse PUBLIC src)

    add_compile_definitions(BUILDTEST)

    add_subdirectory(tests)
else()
    message(STATUS "Building PRODUCTION configuration")

    add_executable(imopse ${SOURCES})

    target_link_libraries(imopse Eigen3::Eigen)
endif()
