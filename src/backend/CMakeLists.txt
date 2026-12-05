# Backend layer (spec 030-01): layers core <- libs <- backend; backend and engine never use each
# other. Public headers in include/atugcc/backend/ hold standard and atugcc headers only; a
# backend's third-party library is linked PRIVATE by the task that adds it (rules:
# .agent/rules/impl.md §5).
#
# ATUGCC_BACKEND_DATABASE_BACKENDS (declared in the root CMakeLists.txt, before project(), because
# "postgres" selects a vcpkg feature) lists the database backends; "scripted" is always built
# (spec 030-01 Assumption 12, spec 030-02 Assumption 4).
foreach(_atugcc_db_backend IN LISTS ATUGCC_BACKEND_DATABASE_BACKENDS)
  if(NOT _atugcc_db_backend MATCHES "^(scripted|postgres)$")
    message(FATAL_ERROR
      "ATUGCC_BACKEND_DATABASE_BACKENDS: unknown value '${_atugcc_db_backend}' (known: scripted, postgres)")
  endif()
endforeach()

add_library(atugcc_backend STATIC
  error.cpp
  database.cpp
  database_script.cpp
  backends/scripted_database.cpp
)
target_link_libraries(atugcc_backend PUBLIC atugcc_core)
# Internal headers (database_connection.hpp, backend_access.hpp) for the backends/ sources
target_include_directories(atugcc_backend PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(atugcc_backend
  PUBLIC
  FILE_SET CXX_MODULES
  BASE_DIRS ${PROJECT_SOURCE_DIR}/modules
  FILES
    ${PROJECT_SOURCE_DIR}/modules/atugcc/backend.cppm
)

# PostgreSQL backend (spec 030-02): libpqxx with its libpq from the vcpkg manifest feature "pqxx"
# (selected in the root CMakeLists.txt) or, without vcpkg, from system packages: their CMake
# config, else pkg-config (Ubuntu: libpqxx-dev pkg-config). Only this target sees libpqxx.
if("postgres" IN_LIST ATUGCC_BACKEND_DATABASE_BACKENDS)
  find_package(libpqxx CONFIG QUIET)
  if(NOT TARGET libpqxx::pqxx)
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
      pkg_check_modules(libpqxx QUIET IMPORTED_TARGET libpqxx)
    endif()
    if(NOT TARGET PkgConfig::libpqxx)
      message(FATAL_ERROR
        "ATUGCC_BACKEND_DATABASE_BACKENDS has postgres but libpqxx was not found. Use vcpkg "
        "(VCPKG_ROOT or ATUGCC_VCPKG_ROOT; the manifest feature 'pqxx' installs it) or install "
        "the system packages (Ubuntu: libpqxx-dev pkg-config).")
    endif()
    add_library(libpqxx::pqxx ALIAS PkgConfig::libpqxx)
  endif()
  target_sources(atugcc_backend PRIVATE backends/postgres_database.cpp)
  target_link_libraries(atugcc_backend PRIVATE libpqxx::pqxx)
  target_compile_definitions(atugcc_backend PRIVATE ATUGCC_BACKEND_POSTGRES)
endif()
