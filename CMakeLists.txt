cmake_minimum_required(VERSION 4.0)

# vcpkg toolchain (optional, must be chosen before project()):
# an explicit -DCMAKE_TOOLCHAIN_FILE wins, then the vcpkg root in ATUGCC_VCPKG_ROOT,
# then VCPKG_ROOT (set by the VS developer environment to its bundled vcpkg). With a
# toolchain, vcpkg installs the manifest (vcpkg.json) on configure; without one,
# find_package() uses system packages.
# Machine paths stay out of CMakePresets.json (docs/agent_start_prompt.md, rule 1).
# PostgreSQL (libpqxx) is optional. The vcpkg manifest feature must be chosen before
# project(), so the option is declared here.
option(ATUGCC_ENABLE_PQXX "Enable PostgreSQL support" OFF)
if(ATUGCC_ENABLE_PQXX)
  list(APPEND VCPKG_MANIFEST_FEATURES pqxx)
endif()

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  foreach(_atugcc_vcpkg_env ATUGCC_VCPKG_ROOT VCPKG_ROOT)
    if(DEFINED ENV{${_atugcc_vcpkg_env}} AND EXISTS "$ENV{${_atugcc_vcpkg_env}}/scripts/buildsystems/vcpkg.cmake")
      set(CMAKE_TOOLCHAIN_FILE "$ENV{${_atugcc_vcpkg_env}}/scripts/buildsystems/vcpkg.cmake" CACHE FILEPATH "vcpkg toolchain")
      message(STATUS "atugcc: vcpkg toolchain from ${_atugcc_vcpkg_env}")
      break()
    endif()
  endforeach()
endif()

project(
  atugcc
  VERSION 0.1.0
  DESCRIPTION "C++23 framework library"
  LANGUAGES CXX
)

# Options
option(ATUGCC_BUILD_TESTS "Build tests" ON)
option(ATUGCC_BUILD_SAMPLES "Build samples" ON)
option(ATUGCC_BUILD_LESSONS "Build lessons (lessons/, spec 070-01)" ON)
option(ATUGCC_WARNINGS_AS_ERRORS "Treat compiler warnings as errors (zero-warnings policy)" OFF)
set(ATUGCC_SANITIZERS "" CACHE STRING "Sanitizers, e.g. address;undefined or thread (MSVC: address only)")

# C++20 modules are always on (spec 070-13): the presets set CMAKE_CXX_SCAN_FOR_MODULES,
# this only checks it.
if(NOT CMAKE_CXX_SCAN_FOR_MODULES)
  message(FATAL_ERROR "atugcc always builds with C++20 modules: configure through a preset of CMakePresets.json (base sets CMAKE_CXX_SCAN_FOR_MODULES=ON)")
endif()


# Tools
# Note: symbolization is provided via the Python tool `tools/symbolize_dump.py`
# which works on both Unix (addr2line) and Windows (DbgHelp via ctypes).

# Platform specific settings / Output directories
if (CMAKE_SYSTEM_NAME MATCHES "Windows")
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
else()
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
endif()

# Boost (header-only lockfree queue): from vcpkg (see the toolchain block at the top)
# or from the system (e.g. libboost-dev on Ubuntu).
find_package(Boost CONFIG REQUIRED)

# Core library (Headers)
add_library(atugcc_headers INTERFACE)
target_include_directories(atugcc_headers INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
# 이 부분을 추가하세요!
target_link_libraries(atugcc_headers INTERFACE Boost::boost) 
target_compile_features(atugcc_headers INTERFACE cxx_std_23)

if (CMAKE_SYSTEM_NAME MATCHES "Windows")
  target_compile_options(atugcc_headers INTERFACE /W4 /EHsc /wd4109 /utf-8)
else()
  target_compile_options(atugcc_headers INTERFACE -Wall -Wextra)
endif()

if (ATUGCC_WARNINGS_AS_ERRORS)
  target_compile_options(atugcc_headers INTERFACE $<IF:$<CXX_COMPILER_ID:MSVC>,/WX,-Werror>)
endif()

if (ATUGCC_SANITIZERS)
  if (MSVC)
    if (NOT ATUGCC_SANITIZERS STREQUAL "address")
      message(FATAL_ERROR "MSVC supports only ATUGCC_SANITIZERS=address (got '${ATUGCC_SANITIZERS}')")
    endif()
    target_compile_options(atugcc_headers INTERFACE /fsanitize=address)
  else()
    list(JOIN ATUGCC_SANITIZERS "," _atugcc_sanitizers)
    target_compile_options(atugcc_headers INTERFACE -fsanitize=${_atugcc_sanitizers} -fno-omit-frame-pointer)
    target_link_options(atugcc_headers INTERFACE -fsanitize=${_atugcc_sanitizers})
  endif()
endif()

# Core framework (Sources)
set(CORE_SOURCES
  src/core/ring_buffer.cpp
  src/core/timestamp.cpp
  src/core/logger.cpp
  src/core/thread_log_buffer.cpp
  src/core/log_registry.cpp
  src/core/thread_crash_prep.cpp
  src/core/log_service.cpp
  src/core/log_file.cpp
  src/core/memory_dump.cpp
  src/core/log_map.cpp
  src/core/log_map_recover.cpp
)
# Crash handlers (spec 010-09 plan D5) and mapped log files (spec 010-10 plan D1): one platform file each
if(WIN32)
  list(APPEND CORE_SOURCES src/core/crash_handler_win.cpp src/core/log_map_win.cpp)
else()
  list(APPEND CORE_SOURCES src/core/crash_handler_posix.cpp src/core/log_map_posix.cpp)
endif()
add_library(atugcc_core STATIC ${CORE_SOURCES})
target_link_libraries(atugcc_core PUBLIC atugcc_headers)

# C++20 module interface units (spec 070-13): `import atugcc.core;` for every target that links atugcc_core
target_sources(atugcc_core
  PUBLIC
  FILE_SET CXX_MODULES
  BASE_DIRS modules
  FILES
    modules/atugcc/core.cppm
)

# Engine (spec 060-01): target atugcc_engine in src/engine/CMakeLists.txt (spec 040-03)
add_subdirectory(src/engine)

# Backend layer (spec 030-01): target atugcc_backend in src/backend/CMakeLists.txt
add_subdirectory(src/backend)

# Dependencies: PQXX (optional, spec 030-03). libpqxx with its libpq comes from the
# vcpkg manifest feature "pqxx" (selected above) or, without vcpkg, from system
# packages: its CMake config, else pkg-config (Ubuntu: libpqxx-dev pkg-config).
if (ATUGCC_ENABLE_PQXX)
  find_package(libpqxx CONFIG QUIET)
  if (NOT TARGET libpqxx::pqxx)
    find_package(PkgConfig QUIET)
    if (PkgConfig_FOUND)
      pkg_check_modules(libpqxx QUIET IMPORTED_TARGET libpqxx)
    endif()
    if (NOT TARGET PkgConfig::libpqxx)
      message(FATAL_ERROR
        "ATUGCC_ENABLE_PQXX=ON but libpqxx was not found. Use vcpkg (VCPKG_ROOT or "
        "ATUGCC_VCPKG_ROOT; the manifest feature 'pqxx' installs it) or install the "
        "system packages (Ubuntu: libpqxx-dev pkg-config).")
    endif()
    add_library(libpqxx::pqxx ALIAS PkgConfig::libpqxx)
  endif()
endif()

# Libraries
add_subdirectory(libs)

# Helper: split debug symbols for UNIX targets when requested (RelWithDebInfo)
if(UNIX)
  function(add_debug_symbol_split target)
    # Use generator expressions to obtain the exact target file paths at build time
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E echo "Splitting debug symbols for ${target}"
      COMMAND /bin/sh -lc "set -e; objcopy --only-keep-debug \"$<TARGET_FILE:${target}>\" \"$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_NAME:${target}>.debug\" && objcopy --strip-debug \"$<TARGET_FILE:${target}>\" && objcopy --add-gnu-debuglink=\"$<TARGET_FILE_DIR:${target}>/$<TARGET_FILE_NAME:${target}>.debug\" \"$<TARGET_FILE:${target}>\""
      WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>"
      VERBATIM
    )
  endfunction()
endif()

# Samples
if (ATUGCC_BUILD_SAMPLES)
  set(SAMPLE_SOURCES
    main.cpp
  )
  add_subdirectory(sample/libs)
  add_executable(atugcc_sample ${SAMPLE_SOURCES})
  target_link_libraries(atugcc_sample PRIVATE atugcc_core shape sound)

  # Pattern visualizer example
  add_executable(atugcc_pattern_example src/pattern/example_visualizer.cpp)
  target_link_libraries(atugcc_pattern_example PRIVATE atugcc_core)
  if(UNIX)
    add_debug_symbol_split(atugcc_pattern_example)
  endif()
  if (ATUGCC_ENABLE_PQXX)
    target_link_libraries(atugcc_sample PRIVATE libpqxx::pqxx)
    target_compile_definitions(atugcc_sample PRIVATE ATUGCC_ENABLE_PQXX)
  endif()
  if(UNIX)
    add_debug_symbol_split(atugcc_sample)
  endif()
endif()


# Test launcher shared by tests/ and lessons/.
# ThreadSanitizer can abort with "unexpected memory mapping" under the high ASLR entropy of
# current kernels (seen with GCC 13 on WSL2, Ubuntu 24.04): run test executables without ASLR.
set(ATUGCC_TEST_LAUNCHER "")
if(UNIX AND "thread" IN_LIST ATUGCC_SANITIZERS)
  find_program(ATUGCC_SETARCH setarch)
  if(ATUGCC_SETARCH)
    set(ATUGCC_TEST_LAUNCHER ${ATUGCC_SETARCH} ${CMAKE_HOST_SYSTEM_PROCESSOR} -R)
  endif()
endif()

# Tests
if (ATUGCC_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)

  # Sample console smoke tests (spec 040-03), label sample: the table, every safe demo, an unknown
  # name (exit 2). Run in the build directory: MemoryDump prepares its target under log/ there.
  if (TARGET atugcc_sample)
    set(SAMPLE_TEST_ENVIRONMENT "")
    if(ATUGCC_SANITIZERS MATCHES "thread")
      set(SAMPLE_TEST_ENVIRONMENT "TSAN_OPTIONS=suppressions=${PROJECT_SOURCE_DIR}/tests/tsan.supp")
    endif()
    add_test(NAME sample.list COMMAND ${ATUGCC_TEST_LAUNCHER} $<TARGET_FILE:atugcc_sample>
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    add_test(NAME sample.all COMMAND ${ATUGCC_TEST_LAUNCHER} $<TARGET_FILE:atugcc_sample> all
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    add_test(NAME sample.unknown COMMAND ${ATUGCC_TEST_LAUNCHER} $<TARGET_FILE:atugcc_sample> no-such-demo
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
    set_tests_properties(sample.list sample.all sample.unknown PROPERTIES LABELS "sample")
    # not WILL_FAIL: that would also pass a crash. The message is printed only on the exit-2 path.
    set_tests_properties(sample.unknown PROPERTIES PASS_REGULAR_EXPRESSION "unknown demo: no-such-demo")
    if(SAMPLE_TEST_ENVIRONMENT)
      set_tests_properties(sample.list sample.all sample.unknown PROPERTIES ENVIRONMENT "${SAMPLE_TEST_ENVIRONMENT}")
    endif()
  endif()
endif()

# Lessons (spec 070-01): one executable and one smoke test per lessons/tracks/*/*/lesson.toml
if (ATUGCC_BUILD_LESSONS)
  add_subdirectory(lessons)
  add_subdirectory(tools/diagram_replay)
endif()


# Install
install(TARGETS atugcc_core atugcc_engine atugcc_backend atugcc_headers
  EXPORT atugccTargets
  FILE_SET CXX_MODULES DESTINATION include  # BASE_DIRS modules: include/atugcc/core.cppm, next to the headers
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)
install(DIRECTORY include/ 
  DESTINATION include
  FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp"
)
install(EXPORT atugccTargets
  FILE atugccTargets.cmake        # 파일 이름
  NAMESPACE atugcc::              # 사용자가 쓸 때 붙일 접두사 (예: atugcc::atugcc_core)
  DESTINATION lib/cmake/atugcc    # 파일이 설치될 경로
  CXX_MODULES_DIRECTORY cxx-modules
)