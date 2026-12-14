# Fails if controllers code includes a GUI header. fm_controllers sits
# between the widgets (file_manager_gui) and fm_core; it may use Qt, but the
# GUI depends on it, never the other way round.
#
# Run: cmake -DSOURCE_DIR=<repo root> -P cmake/CheckNoGuiInControllers.cmake
#
# include/ is on the controllers include path and Qt is linked, so
# "gui/file_view.hpp" would compile and link fine: this scan is the guard.
# Flags #include of any path with a gui/ directory, and of the bare file
# name of any header in include/gui (e.g. "file_view.hpp").

if(NOT SOURCE_DIR)
    message(FATAL_ERROR "Pass -DSOURCE_DIR=<repo root>")
endif()

set(_globs)
foreach(_dir file_manager/controllers include/controllers)
    foreach(_ext cpp hpp h)
        list(APPEND _globs "${SOURCE_DIR}/${_dir}/*.${_ext}")
    endforeach()
endforeach()
file(GLOB_RECURSE _files LIST_DIRECTORIES false ${_globs})

set(_patterns "#include[ \t]*[<\"]([^\">]*/)?gui/")
file(GLOB_RECURSE _gui_headers LIST_DIRECTORIES false
    "${SOURCE_DIR}/include/gui/*.hpp" "${SOURCE_DIR}/include/gui/*.h")
foreach(_header IN LISTS _gui_headers)
    get_filename_component(_name "${_header}" NAME)
    string(REPLACE "." "\\." _name "${_name}")
    list(APPEND _patterns "#include[ \t]*[<\"]${_name}[\">]")
endforeach()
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
    message(FATAL_ERROR "${_hits} GUI include(s) found: controllers must not include gui headers")
endif()
list(LENGTH _files _count)
message(STATUS "No GUI includes in ${_count} controllers files.")
