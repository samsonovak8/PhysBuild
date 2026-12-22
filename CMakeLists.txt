cmake_minimum_required(VERSION 3.22)
project(physbuild VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic -Wshadow)

find_package(nlohmann_json 3.2 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBZIP REQUIRED IMPORTED_TARGET libzip)

add_library(physbuild_common STATIC
    common/TextUtils.cpp
    common/JsonFile.cpp)
target_include_directories(physbuild_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(physbuild_common PUBLIC nlohmann_json::nlohmann_json)

add_library(physbuild_store STATIC
    store/FileStore.cpp
    store/SubmissionRepository.cpp)
target_link_libraries(physbuild_store PUBLIC physbuild_common)

add_library(physbuild_analyze STATIC
    analyze/AnalysisService.cpp
    analyze/ArtifactInspector.cpp
    analyze/ReportRepository.cpp
    analyze/Rules.cpp)
target_link_libraries(physbuild_analyze PUBLIC physbuild_common PRIVATE PkgConfig::LIBZIP)

add_library(physbuild_facade STATIC facade/SubmissionFacade.cpp)
target_link_libraries(physbuild_facade PUBLIC physbuild_common)

add_executable(physbuild
    console/ConsoleMenu.cpp
    console/main.cpp)
target_link_libraries(physbuild PRIVATE physbuild_facade physbuild_store physbuild_analyze)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest REQUIRED)

    add_executable(physbuild_tests tests/tests.cpp)
    target_link_libraries(physbuild_tests PRIVATE
        physbuild_facade
        physbuild_store
        physbuild_analyze
        PkgConfig::LIBZIP
        GTest::gtest_main)
    add_test(NAME physbuild_tests COMMAND physbuild_tests)
endif()