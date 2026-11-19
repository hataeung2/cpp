# Run one compile-fail check (spec 010-11). Arguments (-D): SOURCE, BUILD_DIR, TARGET, CONFIG,
# EXPECT (regex of the expected error: MSVC wording | Clang wording).
# Passes, printing COMPILE_FAIL_OK, only when
#   1. the build fails,
#   2. its output matches EXPECT, and
#   3. every error reported for SOURCE is on the one `// FORBIDDEN:` line,
# so an error on another line (a broken Owner call, a warning turned into an error) fails the check
# even when the expected text also appears. The source is touched first, so the build compiles it
# again even when it was restored with an older time stamp.
file(STRINGS ${SOURCE} _lines)
set(_n 0)
set(_forbidden "")
foreach(_line IN LISTS _lines)
  math(EXPR _n "${_n} + 1")
  if(_line MATCHES "// FORBIDDEN:")
    list(APPEND _forbidden ${_n})
  endif()
endforeach()
list(LENGTH _forbidden _count)
if(NOT _count EQUAL 1)
  message(FATAL_ERROR "COMPILE_FAIL_BAD: ${SOURCE} needs exactly one '// FORBIDDEN:' line, found ${_count}")
endif()

execute_process(COMMAND ${CMAKE_COMMAND} -E touch_nocreate ${SOURCE})
# EXPECT holds English wording: MSVC translates its diagnostics in a non-English install unless
# VSLANG selects English (1033). Clang does not translate.
set(ENV{VSLANG} 1033)
execute_process(
  COMMAND ${CMAKE_COMMAND} --build ${BUILD_DIR} --target ${TARGET} --config ${CONFIG}
  RESULT_VARIABLE _result
  OUTPUT_VARIABLE _out
  ERROR_VARIABLE _out)
message("${_out}")

if(_result EQUAL 0)
  message(FATAL_ERROR "COMPILE_FAIL_BAD: ${TARGET} built; the FORBIDDEN line compiled")
endif()
if(NOT _out MATCHES "${EXPECT}")
  message(FATAL_ERROR "COMPILE_FAIL_BAD: the build failed, but not with the expected error: ${EXPECT}")
endif()

# Every error diagnostic in the output, whatever file it names: MSVC `<file>(<line>[,<col>]): error`,
# Clang `<file>:<line>:<col>: error:`. Each has to name SOURCE and the FORBIDDEN line, so an error
# inside an included header (a template that no longer instantiates) fails the check too.
get_filename_component(_name ${SOURCE} NAME)
string(REGEX MATCHALL "[^ \t\r\n/\\\\(]+(\\([0-9]+(,[0-9]+)?\\)|:[0-9]+:[0-9]+:) *:? *(fatal )?error" _errors "${_out}")
if(NOT _errors)
  message(FATAL_ERROR "COMPILE_FAIL_BAD: no error diagnostic found in the build output")
endif()
foreach(_error IN LISTS _errors)
  string(REGEX MATCH "^([^(:]+)[(:]([0-9]+)" _ignored "${_error}")
  if(NOT CMAKE_MATCH_1 STREQUAL _name OR NOT CMAKE_MATCH_2 EQUAL _forbidden)
    message(FATAL_ERROR "COMPILE_FAIL_BAD: error at ${CMAKE_MATCH_1} line ${CMAKE_MATCH_2}, expected only ${_name} line ${_forbidden}: ${_error}")
  endif()
endforeach()
message("COMPILE_FAIL_OK: ${TARGET} fails only on line ${_forbidden} with the expected error")
