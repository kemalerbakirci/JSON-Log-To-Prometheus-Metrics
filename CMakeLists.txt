cmake_minimum_required(VERSION 3.12)
project(JsonLogToPrometheusMetrics VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")
endif()

# Find required packages
find_package(Threads REQUIRED)

# Try to find nlohmann_json
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json not found, will use FetchContent")
    include(FetchContent)
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.2
    )
    FetchContent_MakeAvailable(nlohmann_json)
    # Create an alias for the target
    add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Source files
set(JSONMETRICS_SOURCES
    src/parser.cpp
    src/metric_store.cpp
    src/exporter.cpp
    src/server.cpp
    src/log_ingestor.cpp
)

# Header files
set(JSONMETRICS_HEADERS
    include/jsonmetrics/parser.hpp
    include/jsonmetrics/metric_store.hpp
    include/jsonmetrics/exporter.hpp
    include/jsonmetrics/server.hpp
    include/jsonmetrics/log_ingestor.hpp
)

# Create static library
add_library(jsonmetrics STATIC ${JSONMETRICS_SOURCES} ${JSONMETRICS_HEADERS})

# Link libraries
target_link_libraries(jsonmetrics 
    PUBLIC 
        nlohmann_json::nlohmann_json
        Threads::Threads
)

# Set include directories for the library
target_include_directories(jsonmetrics 
    PUBLIC 
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

# Create executable (example/main application)
add_executable(jsonmetrics_app
    src/main.cpp
)

target_link_libraries(jsonmetrics_app 
    PRIVATE 
        jsonmetrics
)

# Testing
option(BUILD_TESTS "Build unit tests" ON)

if(BUILD_TESTS)
    # Try to find Catch2
    find_package(Catch2 3 QUIET)
    
    if(NOT Catch2_FOUND)
        message(STATUS "Catch2 not found, will use FetchContent")
        include(FetchContent)
        FetchContent_Declare(
            Catch2
            GIT_REPOSITORY https://github.com/catchorg/Catch2.git
            GIT_TAG v3.4.0
        )
        FetchContent_MakeAvailable(Catch2)
    endif()

    # Test sources
    set(TEST_SOURCES
        tests/test_parser.cpp
        tests/test_metric_store.cpp
        tests/test_exporter.cpp
    )

    # Create test executable
    add_executable(jsonmetrics_tests ${TEST_SOURCES})

    target_link_libraries(jsonmetrics_tests 
        PRIVATE 
            jsonmetrics
            Catch2::Catch2WithMain
    )

    # Enable testing
    enable_testing()
    
    # Add test
    add_test(NAME jsonmetrics_unit_tests COMMAND jsonmetrics_tests)
    
    # Discover Catch2 tests
    if(TARGET Catch2::Catch2WithMain)
        include(CTest)
        include(Catch)
        catch_discover_tests(jsonmetrics_tests)
    endif()
endif()

# Installation
install(TARGETS jsonmetrics jsonmetrics_app
    EXPORT JsonMetricsTargets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
    INCLUDES DESTINATION include
)

install(DIRECTORY include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.hpp"
)

install(EXPORT JsonMetricsTargets
    FILE JsonMetricsTargets.cmake
    NAMESPACE JsonMetrics::
    DESTINATION lib/cmake/JsonMetrics
)

# Create config file
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    JsonMetricsConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/JsonMetricsConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/JsonMetricsConfig.cmake
    INSTALL_DESTINATION lib/cmake/JsonMetrics
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/JsonMetricsConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/JsonMetricsConfigVersion.cmake
    DESTINATION lib/cmake/JsonMetrics
)

# CPack configuration for packaging
set(CPACK_PACKAGE_NAME "JsonLogToPrometheusMetrics")
set(CPACK_PACKAGE_VENDOR "Your Organization")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Convert JSON logs to Prometheus metrics")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY ${CPACK_PACKAGE_NAME})
set(CPACK_RESOURCE_FILE_LICENSE ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE)
set(CPACK_RESOURCE_FILE_README ${CMAKE_CURRENT_SOURCE_DIR}/README.md)

include(CPack)
# Debug executable
add_executable(debug_test debug_test.cpp)
target_link_libraries(debug_test PRIVATE jsonmetrics)

# Integration test
add_executable(test_integration test_integration.cpp)
target_link_libraries(test_integration PRIVATE jsonmetrics)
