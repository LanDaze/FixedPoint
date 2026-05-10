cmake_minimum_required(VERSION 3.20)

project(FixedPointConsumer LANGUAGES CXX)

add_subdirectory(../../.. FixedPointBuild)

add_executable(FixedPointConsumer main.cpp)
target_link_libraries(FixedPointConsumer PRIVATE FixedPoint)

if(TARGET FixedPointPublicApiTest)
    message(FATAL_ERROR "FixedPointPublicApiTest should not be created for subdirectory consumers by default")
endif()

if(TARGET FixedPointBenchmark)
    message(FATAL_ERROR "FixedPointBenchmark should not be created for subdirectory consumers by default")
endif()
