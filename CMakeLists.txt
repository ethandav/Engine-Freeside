cmake_minimum_required(VERSION 3.25)

project(Freeside LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(Engine)

include(CTest)

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()