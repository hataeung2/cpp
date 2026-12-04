# Backend layer (spec 030-01): layers core <- libs <- backend; backend and engine never use each
# other. Public headers in include/atugcc/backend/ hold standard and atugcc headers only; a
# backend's third-party library is linked PRIVATE by the task that adds it (rules:
# .agent/rules/impl.md §5).
#
# ATUGCC_BACKEND_DATABASE_BACKENDS lists the database backends built besides "scripted", which is
# always built (spec 030-01 Assumption 12).
set(ATUGCC_BACKEND_DATABASE_BACKENDS "scripted" CACHE STRING
  "Database backends to build (scripted is always built; postgres comes with task 030-02)")
foreach(_atugcc_db_backend IN LISTS ATUGCC_BACKEND_DATABASE_BACKENDS)
  if(NOT _atugcc_db_backend STREQUAL "scripted")
    message(FATAL_ERROR
      "ATUGCC_BACKEND_DATABASE_BACKENDS: unknown value '${_atugcc_db_backend}' "
      "(known: scripted; postgres is added by task 030-02)")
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
