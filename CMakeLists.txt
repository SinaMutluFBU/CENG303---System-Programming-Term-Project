cmake_minimum_required(VERSION 3.20)
project(sis VERSION 0.9.0 DESCRIPTION "Student Information System CLI" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SIS_BUILD_TESTS "Build unit and integration tests (downloads GoogleTest)" OFF)

# libpqxx ships a pkg-config file on Ubuntu and Homebrew.
find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

# The C++ standard must match the one libpqxx was compiled with, otherwise the
# linker fails (e.g. std::source_location in pqxx exceptions).
# libpqxx 7.x packages are built as C++17; libpqxx 8 requires C++20.
if(PQXX_VERSION VERSION_GREATER_EQUAL 8)
  set(CMAKE_CXX_STANDARD 20)
else()
  set(CMAKE_CXX_STANDARD 17)
endif()
message(STATUS "libpqxx ${PQXX_VERSION} -> C++${CMAKE_CXX_STANDARD}")

configure_file(include/sis/version.hpp.in ${CMAKE_CURRENT_BINARY_DIR}/generated/sis/version.hpp @ONLY)

# ---------- core library (everything except main) ----------
add_library(sis_core STATIC
  src/cli.cpp
  src/config.cpp
  src/logger.cpp
  src/pg_repository.cpp
  src/validator.cpp
)
target_include_directories(sis_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${CMAKE_CURRENT_BINARY_DIR}/generated
)
target_link_libraries(sis_core PUBLIC PkgConfig::PQXX)
target_compile_options(sis_core PRIVATE -Wall -Wextra -Wpedantic)

# ---------- executable ----------
add_executable(sis src/main.cpp)
target_link_libraries(sis PRIVATE sis_core)
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)
install(TARGETS sis RUNTIME DESTINATION bin)

# ---------- tests ----------
if(SIS_BUILD_TESTS)
  include(FetchContent)
  # Pinned to the exact commit of tag v1.15.2 so the dependency cannot change underneath us.
  FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        b514bdc898e2951020cbdca1304b75f5950d1f59 # v1.15.2
  )
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  enable_testing()
  include(GoogleTest)

  add_executable(sis_unit_tests
    tests/unit/test_validator.cpp
    tests/unit/test_cli.cpp
    tests/unit/test_config.cpp
  )
  target_link_libraries(sis_unit_tests PRIVATE sis_core GTest::gtest_main)
  gtest_discover_tests(sis_unit_tests PROPERTIES LABELS unit)

  add_executable(sis_integration_tests tests/integration/test_pg_repository.cpp)
  target_link_libraries(sis_integration_tests PRIVATE sis_core GTest::gtest_main)
  target_compile_definitions(sis_integration_tests PRIVATE
    SIS_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/data")
  gtest_discover_tests(sis_integration_tests PROPERTIES LABELS integration)
endif()
