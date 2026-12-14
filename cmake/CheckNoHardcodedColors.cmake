# Fails if a hex color literal (#RRGGBB) appears in app code, stylesheets or
# .ui files. Colors belong in docs/design/tokens.json and are reached through
# Theme (include/gui/theme.hpp) by role name.
#
# Run: cmake -DSOURCE_DIR=<repo root> -P cmake/CheckNoHardcodedColors.cmake
#
# Not scanned: docs/ (tokens.json is the source of truth) and SVG icons
# (their fills are part of the icon assets, recolored in a later step).

if(NOT SOURCE_DIR)
    message(FATAL_ERROR "Pass -DSOURCE_DIR=<repo root>")
endif()

set(_globs)
foreach(_dir app file_manager include plugins resources)
    foreach(_ext cpp hpp h ui qss in)
        list(APPEND _globs "${SOURCE_DIR}/${_dir}/*.${_ext}")
    endforeach()
endforeach()
file(GLOB_RECURSE _files LIST_DIRECTORIES false ${_globs})

set(_hits 0)
foreach(_file IN LISTS _files)
    file(STRINGS "${_file}" _lines REGEX "#[0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f]")
    foreach(_line IN LISTS _lines)
        file(RELATIVE_PATH _rel "${SOURCE_DIR}" "${_file}")
        string(STRIP "${_line}" _line)
        message("${_rel}: ${_line}")
        math(EXPR _hits "${_hits} + 1")
    endforeach()
endforeach()

if(_hits GREATER 0)
    message(FATAL_ERROR "${_hits} hardcoded color(s) found. Use a token role via Theme instead.")
endif()
list(LENGTH _files _count)
message(STATUS "No hardcoded colors in ${_count} files.")
