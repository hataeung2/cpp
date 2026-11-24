# Engine (spec 060-01): layers core <- libs <- engine, never the other way. Public headers in
# include/atugcc/engine/ hold standard and atugcc headers only; a backend's third-party library
# is linked PRIVATE by the task that adds it (rules: .agent/rules/impl.md §5).
# Own file since spec 040-03; the root CMakeLists.txt adds it right after atugcc_core and installs it.
add_library(atugcc_engine STATIC
  error.cpp
  recording.cpp
)
target_link_libraries(atugcc_engine PUBLIC atugcc_core)
target_sources(atugcc_engine
  PUBLIC
  FILE_SET CXX_MODULES
  BASE_DIRS ${PROJECT_SOURCE_DIR}/modules
  FILES
    ${PROJECT_SOURCE_DIR}/modules/atugcc/engine.cppm
)
