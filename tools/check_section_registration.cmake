# ── Gate: the registered sections ARE the sections the binary has ────────────────
# CMake derives the ctest list by parsing the drivers' SEC(...) table and keeping
# the ids whose section body is compiled into the target. That derivation can only
# drift from the executable if a section is left registered behind a guard the
# build no longer mirrors (or vice versa) — and a stale entry is worse than none:
# it is a green test that runs nothing. This script compares the two lists.
#
#   cmake -DBINARY=<test binary> -DREGISTERED=<id list file> [-DSUITE=<label>]
#        -P tools/check_section_registration.cmake
#
# Exit 0 on agreement, non-zero with both directions of the difference printed.
# Script mode has no project to inherit policies from; IN_LIST needs CMP0057 NEW.
cmake_policy(SET CMP0057 NEW)

if(NOT DEFINED BINARY OR NOT DEFINED REGISTERED)
    message(FATAL_ERROR "usage: cmake -DBINARY=<bin> -DREGISTERED=<file> -P tools/check_section_registration.cmake")
endif()

execute_process(COMMAND "${BINARY}" --list
                RESULT_VARIABLE rc OUTPUT_VARIABLE listed ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "${BINARY} --list failed (rc=${rc}): ${err}")
endif()

# execute_process hands back one string, not a list: normalise the line endings
# into CMake's list separator before walking it (the binary may emit \r\n).
string(REPLACE "\r" "" listed "${listed}")
string(REPLACE "\n" ";" listed "${listed}")

set(actual "")
foreach(line IN LISTS listed)
    string(STRIP "${line}" line)
    if(NOT line MATCHES "^([A-Za-z0-9_]+)\t")
        continue()   # blank lines carry no id; anything else is a format change
    endif()
    list(APPEND actual "${CMAKE_MATCH_1}")
endforeach()

file(STRINGS "${REGISTERED}" expected)
list(REMOVE_ITEM expected "")

set(missing "")   # registered by ctest, absent from the binary
set(extra "")     # in the binary, not registered by ctest
foreach(id IN LISTS actual)
    if(NOT id IN_LIST expected)
        list(APPEND extra "${id}")
    endif()
endforeach()
foreach(id IN LISTS expected)
    if(NOT id IN_LIST actual)
        list(APPEND missing "${id}")
    endif()
endforeach()

if(missing OR extra)
    message(FATAL_ERROR
        "section registration drift\n"
        "  registered but not in the binary: ${missing}\n"
        "  in the binary but not registered: ${extra}")
endif()
message(STATUS "ok: ${SUITE} section list agrees (${actual})")