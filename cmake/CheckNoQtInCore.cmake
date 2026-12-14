# Fails if core or utilities code uses Qt. fm_core (file system, plugin
# manager, error handler, logger) is plain C++17 and links no Qt; Qt lives
# in file_manager_gui and the app.
#
# Run: cmake -DSOURCE_DIR=<repo root> -P cmake/CheckNoQtInCore.cmake
#
# Flags Qt includes (<Q...> or "Q..."), Q_OBJECT, Q_DECLARE_* macros and
# tr( calls.

if(NOT SOURCE_DIR)
    message(FATAL_ERROR "Pass -DSOURCE_DIR=<repo root>")
endif()

set(_globs)
foreach(_dir file_manager/core include/core file_manager/utilities include/utilities)
    foreach(_ext cpp hpp h)
        list(APPEND _globs "${SOURCE_DIR}/${_dir}/*.${_ext}")
    endforeach()
endforeach()
file(GLOB_RECURSE _files LIST_DIRECTORIES false ${_globs})

# CMake regex has no \b, so tr( must follow start of line or a non-identifier
# character.
set(_patterns
    "#include[ \t]*<Q"
    "#include[ \t]*\"Q"
    "Q_OBJECT"
    "Q_DECLARE_"
    "(^|[^A-Za-z0-9_])tr\\("
)
list(JOIN _patterns "|" _regex)

set(_hits 0)
foreach(_file IN LISTS _files)
    file(RELATIVE_PATH _rel "${SOURCE_DIR}" "${_file}")
    # Walk the file line by line on "\n". (A CMake list of lines would split
    # on every ';' and break the line numbers.)
    file(READ "${_file}" _rest)
    set(_lineno 0)
    string(LENGTH "${_rest}" _len)
    while(_len GREATER 0)
        math(EXPR _lineno "${_lineno} + 1")
        string(FIND "${_rest}" "\n" _nl)
        if(_nl EQUAL -1)
            set(_line "${_rest}")
            set(_rest "")
        else()
            string(SUBSTRING "${_rest}" 0 ${_nl} _line)
            math(EXPR _next "${_nl} + 1")
            string(SUBSTRING "${_rest}" ${_next} -1 _rest)
        endif()
        if("${_line}" MATCHES "${_regex}")
            string(STRIP "${_line}" _line)
            message("${_rel}:${_lineno}: ${_line}")
            math(EXPR _hits "${_hits} + 1")
        endif()
        string(LENGTH "${_rest}" _len)
    endwhile()
endforeach()

if(_hits GREATER 0)
    message(FATAL_ERROR "${_hits} Qt use(s) found: core and utilities must not use Qt")
endif()
list(LENGTH _files _count)
message(STATUS "No Qt in ${_count} core and utilities files.")
