# Fails if gui code includes a header that reaches the disk, settings,
# processes or the system. gui only draws and forwards input: anything that
# touches the system belongs in a controller, any rule in a pure core function.
#
# Run: cmake -DSOURCE_DIR=<repo root> -P cmake/CheckNoSystemInGui.cmake
#
# A script cannot tell drawing from logic, so this guards the part it can see:
# system access. QFileInfo is allowed because QFileSystemModel hands it to the
# view; calling QFileInfo(path).isDir() on a typed path is still banned by
# CLAUDE.md, just not by this check.

if(NOT SOURCE_DIR)
    message(FATAL_ERROR "Pass -DSOURCE_DIR=<repo root>")
endif()

set(_banned
    QFile QDir QDirIterator QStorageInfo QSettings QProcess QCollator
    QStandardPaths QSaveFile QTemporaryFile QTemporaryDir QFileSystemWatcher
    QLockFile filesystem fstream cstdio stdio\\.h unistd\\.h fcntl\\.h
    dirent\\.h "sys/[A-Za-z_]+\\.h")
list(JOIN _banned "|" _alt)
set(_regex "^[ \t]*#[ \t]*include[ \t]*[<\"](${_alt})[\">]")

# Code written before this check. Each entry is "<file>|<header>" and must go
# when that code moves out; the check fails on a stale entry so the list only
# shrinks. Never add to it.
set(_baseline
    "file_manager/gui/breadcrumb_bar.cpp|QDir"
    "file_manager/gui/file_format.cpp|QDir"
    "file_manager/gui/file_view.cpp|QDir"
    "file_manager/gui/main_window.cpp|QDir"
    "file_manager/gui/main_window.cpp|QSettings"
    "file_manager/gui/main_window.cpp|QStandardPaths"
    "file_manager/gui/main_window.cpp|QStorageInfo"
    "file_manager/gui/navigation_sidebar.cpp|QDir"
    "file_manager/gui/navigation_sidebar.cpp|QStandardPaths"
    "file_manager/gui/navigation_sidebar.cpp|QStorageInfo"
    "file_manager/gui/operation_text.cpp|QDir"
    "file_manager/gui/properties_dialog.cpp|filesystem"
    "file_manager/gui/theme.cpp|QDir"
    "file_manager/gui/theme.cpp|QFile"
    "file_manager/gui/theme.cpp|QSettings"
)

set(_globs)
foreach(_dir file_manager/gui include/gui)
    foreach(_ext cpp hpp h)
        list(APPEND _globs "${SOURCE_DIR}/${_dir}/*.${_ext}")
    endforeach()
endforeach()
file(GLOB_RECURSE _files LIST_DIRECTORIES false ${_globs})

set(_hits 0)
set(_seen)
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
            set(_key "${_rel}|${CMAKE_MATCH_1}")
            if(_key IN_LIST _baseline)
                list(APPEND _seen "${_key}")
            else()
                string(STRIP "${_line}" _line)
                message("${_rel}:${_lineno}: ${_line}")
                math(EXPR _hits "${_hits} + 1")
            endif()
        endif()
        string(LENGTH "${_rest}" _len)
    endwhile()
endforeach()

set(_stale 0)
foreach(_entry IN LISTS _baseline)
    if(NOT _entry IN_LIST _seen)
        message("Stale baseline entry, remove it from cmake/CheckNoSystemInGui.cmake: ${_entry}")
        math(EXPR _stale "${_stale} + 1")
    endif()
endforeach()

if(_hits GREATER 0)
    message(FATAL_ERROR "${_hits} system include(s) found in gui: move that code to a controller (system access) or core (pure rules)")
endif()
if(_stale GREATER 0)
    message(FATAL_ERROR "${_stale} stale baseline entr(y/ies) in cmake/CheckNoSystemInGui.cmake")
endif()
list(LENGTH _files _count)
list(LENGTH _baseline _left)
message(STATUS "No new system includes in ${_count} gui files (${_left} baseline entries left).")
