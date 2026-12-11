cmake_minimum_required(VERSION 3.20)
project(sis VERSION 0.3.0 DESCRIPTION "Student Information System CLI" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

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
