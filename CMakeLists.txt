cmake_minimum_required(VERSION 3.20)

project(FixedPoint VERSION 0.1.0 LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(FIXEDPOINT_IS_TOP_LEVEL ON)
else()
    set(FIXEDPOINT_IS_TOP_LEVEL OFF)
endif()

option(FIXEDPOINT_BUILD_TESTS "Build FixedPoint tests" ${FIXEDPOINT_IS_TOP_LEVEL})
option(FIXEDPOINT_BUILD_BENCHMARKS "Build FixedPoint benchmarks" ${FIXEDPOINT_IS_TOP_LEVEL})

add_library(FixedPoint INTERFACE)
target_include_directories(FixedPoint INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(FixedPoint INTERFACE cxx_std_20)

if(FIXEDPOINT_BUILD_TESTS)
    find_package(Python3 COMPONENTS Interpreter QUIET)

    add_executable(FixedPointPublicApiTest
        tests/FixedPointPublicApiTest.cpp
    )
    target_link_libraries(FixedPointPublicApiTest PRIVATE FixedPoint)

    add_executable(FixedPointCustomNamespaceTest
        tests/FixedPointCustomNamespaceTest.cpp
    )
    target_link_libraries(FixedPointCustomNamespaceTest PRIVATE FixedPoint)

    add_executable(FixedPointSingleHeaderTest
        tests/FixedPointSingleHeaderTest.cpp
    )
    target_include_directories(FixedPointSingleHeaderTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/single_include
    )
    target_compile_features(FixedPointSingleHeaderTest PRIVATE cxx_std_20)

    add_executable(FixedPointCoreTest
        tests/FixedPointCoreTest.cpp
    )
    target_link_libraries(FixedPointCoreTest PRIVATE FixedPoint)

    add_executable(FixedPointMathTest
        tests/FixedPointMathTest.cpp
    )
    target_link_libraries(FixedPointMathTest PRIVATE FixedPoint)
endif()

if(FIXEDPOINT_BUILD_BENCHMARKS)
    add_executable(FixedPointBenchmark
        benchmarks/FixedPointBenchmark.cpp
    )
    target_link_libraries(FixedPointBenchmark PRIVATE FixedPoint)
    target_compile_definitions(FixedPointBenchmark PRIVATE "FIXEDPOINT_BENCH_BUILD_CONFIG=\"$<CONFIG>\"")
endif()

if(FIXEDPOINT_BUILD_TESTS AND FIXEDPOINT_BUILD_BENCHMARKS)
    add_executable(FixedPointBenchmarkContractTest
        tests/FixedPointBenchmarkContractTest.cpp
    )
    target_link_libraries(FixedPointBenchmarkContractTest PRIVATE FixedPoint)
    target_compile_definitions(FixedPointBenchmarkContractTest PRIVATE "FIXEDPOINT_BENCHMARK_EXECUTABLE=\"$<TARGET_FILE:FixedPointBenchmark>\"")
    add_dependencies(FixedPointBenchmarkContractTest FixedPointBenchmark)
endif()

if(FIXEDPOINT_BUILD_TESTS)
    include(CTest)

    add_test(NAME FixedPointPublicApiTest COMMAND FixedPointPublicApiTest)
    add_test(NAME FixedPointCustomNamespaceTest COMMAND FixedPointCustomNamespaceTest)
    add_test(NAME FixedPointSingleHeaderTest COMMAND FixedPointSingleHeaderTest)
    add_test(NAME FixedPointCoreTest COMMAND FixedPointCoreTest)
    add_test(NAME FixedPointMathTest COMMAND FixedPointMathTest)

    if(Python3_Interpreter_FOUND)
        add_test(
            NAME FixedPointLutGenerationCheck
            COMMAND
                ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_luts.py
                --check
                ${CMAKE_CURRENT_SOURCE_DIR}/include/FixedPoint/FixedPointPrecomputedLutData.h
        )
        add_test(
            NAME FixedPointSingleHeaderGenerationCheck
            COMMAND
                ${Python3_EXECUTABLE}
                ${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_single_header.py
                --include-root
                ${CMAKE_CURRENT_SOURCE_DIR}/include
                --entry
                ${CMAKE_CURRENT_SOURCE_DIR}/include/FixedPoint/FixedPoint.h
                --check
                ${CMAKE_CURRENT_SOURCE_DIR}/single_include/FixedPoint/FixedPoint.h
        )
    else()
        message(STATUS "Python3 not found; skipping FixedPointLutGenerationCheck and FixedPointSingleHeaderGenerationCheck")
    endif()

    if(FIXEDPOINT_BUILD_BENCHMARKS)
        add_test(NAME FixedPointBenchmarkContractTest COMMAND FixedPointBenchmarkContractTest)
    endif()
endif()
