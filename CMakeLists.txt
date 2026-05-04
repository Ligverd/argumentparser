cmake_minimum_required(VERSION 3.0)
project(test_argumentparser)

SET(CMAKE_CXX_STANDARD 11)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")

file(GLOB CppFiles *.cpp lig/*.cpp)
file(GLOB HeaderFiles lig/*.h ut/*.h)

add_executable(${PROJECT_NAME} ${CppFiles} ${HeaderFiles})
