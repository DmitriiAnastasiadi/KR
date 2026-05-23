cmake_minimum_required(VERSION 3.20)

project(DeferredDeletionModule
    VERSION 1.0.0
    DESCRIPTION "Production-like deferred file deletion library for DMS"
    LANGUAGES CXX)

option(DEFERRED_DELETE_BUILD_TESTS "Build unit tests" ON)
option(DEFERRED_DELETE_BUILD_EXAMPLES "Build example DMS integration app" ON)
option(DEFERRED_DELETE_ENABLE_POSTGRES "Build PostgreSQL/libpqxx adapter" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(deferred_delete
    src/api/DeferredDeletionModule.cpp
    src/cleanup/CleanupService.cpp
    src/core/DefaultRetentionPolicy.cpp
    src/core/DeferredDeletionOrchestrator.cpp
    src/filesystem/SafeFileSystem.cpp
    src/logging/FileLogger.cpp
    src/validation/PathValidator.cpp
    src/util/Uuid.cpp)

add_library(deferred_delete::deferred_delete ALIAS deferred_delete)

target_include_directories(deferred_delete
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)

if(DEFERRED_DELETE_ENABLE_POSTGRES)
    find_package(PostgreSQL REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(PQXX REQUIRED libpqxx)

    target_sources(deferred_delete PRIVATE
        src/storage/PostgresDeletedFileRepository.cpp
        src/storage/PostgresConnectionFactory.cpp)

    target_compile_definitions(deferred_delete PUBLIC DEFERRED_DELETE_ENABLE_POSTGRES=1)
    target_include_directories(deferred_delete PRIVATE
        ${PQXX_INCLUDE_DIRS}
        ${PostgreSQL_INCLUDE_DIRS})
    target_link_directories(deferred_delete PRIVATE ${PQXX_LIBRARY_DIRS})
    target_link_libraries(deferred_delete PRIVATE
        ${PQXX_LIBRARIES}
        PostgreSQL::PostgreSQL)
endif()

target_compile_options(deferred_delete PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>)

if(DEFERRED_DELETE_BUILD_EXAMPLES)
    add_executable(dms_integration_example examples/dms_integration.cpp)
    target_link_libraries(dms_integration_example PRIVATE deferred_delete::deferred_delete)

    add_executable(showcase_demo examples/showcase_demo.cpp)
    target_link_libraries(showcase_demo PRIVATE deferred_delete::deferred_delete)
endif()

if(DEFERRED_DELETE_BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    add_executable(deferred_delete_tests
        tests/FakeDeletedFileRepository.cpp
        tests/FakeFileSystem.cpp
        tests/MemoryLogger.cpp
        tests/DeferredDeletionTests.cpp)
    target_link_libraries(deferred_delete_tests
        PRIVATE
            deferred_delete::deferred_delete
            GTest::gtest
            GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(deferred_delete_tests)
endif()
