cmake_minimum_required(VERSION 3.16)
project(file_manager VERSION 1.0 LANGUAGES CXX)

# Modern CMake features
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt6 setup
find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Test)
find_package(Threads REQUIRED)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)  # This is important for .qrc files
set(CMAKE_AUTOUIC ON)

# Project structure
set(MAIN_EXECUTABLE_NAME file_manager)
set(PLUGINS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/plugins)
set(RESOURCES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/resources)

# Include directories come from the targets below (PUBLIC), so fm_core
# never sees include/gui.

# Source files
file(GLOB_RECURSE GUI_HEADERS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/gui/*.hpp"
)

file(GLOB_RECURSE CORE_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/file_manager/core/*.cpp"
)
file(GLOB_RECURSE GUI_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/file_manager/gui/*.cpp"
)
file(GLOB_RECURSE CONTROLLER_HEADERS
        "${CMAKE_CURRENT_SOURCE_DIR}/include/controllers/*.hpp"
)
file(GLOB_RECURSE CONTROLLER_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/file_manager/controllers/*.cpp"
)
file(GLOB_RECURSE UTILITY_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/file_manager/utilities/*.cpp"
)
set(APP_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/app/main.cpp
        plugins/basic_operations/include/copy_plugin.hpp
        plugins/basic_operations/include/delete_plugin.hpp
        plugins/basic_operations/include/move_plugin.hpp
        plugins/example_plugin/include/example_plugin.hpp
)

# Resource file - CHANGE THIS PART
set(QRC_FILE ${CMAKE_CURRENT_SOURCE_DIR}/resources/resources.qrc)

# Qt-free core: file system, plugin manager, error handler and logger.
# Nothing here links Qt, so a Qt include in core/ or utilities/ fails to
# compile (the NoQtInCore test below catches it by scanning the sources too).
add_library(fm_core STATIC)

target_sources(fm_core
        PRIVATE
        ${CORE_SOURCES}
        ${UTILITY_SOURCES}
)

# transfer::Control uses std::mutex and std::condition_variable.
target_link_libraries(fm_core PUBLIC Threads::Threads)

target_include_directories(fm_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/include/core
        ${CMAKE_CURRENT_SOURCE_DIR}/include/utilities
)

# Static, but linked into the shared plugin libraries, which need PIC on Linux.
set_target_properties(fm_core PROPERTIES
        AUTOMOC OFF
        AUTOUIC OFF
        AUTORCC OFF
        POSITION_INDEPENDENT_CODE ON
)

# Controllers: file actions between the widgets and fm_core. May use Qt
# (dialogs included) but never include/gui; NoGuiInControllers below checks
# that, since include/ is on this include path.
add_library(fm_controllers STATIC)

target_sources(fm_controllers
        PRIVATE
        ${CONTROLLER_HEADERS}
        ${CONTROLLER_SOURCES}
)

target_include_directories(fm_controllers PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/include/controllers
)

target_link_libraries(fm_controllers
        PUBLIC fm_core Qt6::Widgets Qt6::Concurrent
)

set_target_properties(fm_controllers PROPERTIES
        POSITION_INDEPENDENT_CODE ON
)

# Qt Widgets GUI on top of fm_controllers and fm_core.
add_library(file_manager_gui STATIC)

target_sources(file_manager_gui
        PRIVATE
        ${GUI_HEADERS}
        ${GUI_SOURCES}
)

target_include_directories(file_manager_gui PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/include/gui
)

target_link_libraries(file_manager_gui
        PUBLIC fm_controllers fm_core Qt6::Widgets
)

# Theme inputs, compiled into the GUI library so the app and the tests
# both read the same tokens: docs/design/tokens.json is the only source of
# truth. They are served as :/theme/tokens.json and :/theme/theme.qss.in.
# (The bundled fonts live in resources/resources.qrc, in the app only.)
qt_add_resources(file_manager_gui "theme_tokens"
        PREFIX "/theme"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/docs/design"
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/docs/design/tokens.json"
)
qt_add_resources(file_manager_gui "theme_template"
        PREFIX "/theme"
        BASE "${RESOURCES_DIR}/theme"
        FILES "${RESOURCES_DIR}/theme/theme.qss.in"
)
# Design icons (Figma "FM / Icon / *"), served as :/icons/fm/<name>.svg and
# recolored at draw time by Theme::icon().
file(GLOB FM_ICONS "${RESOURCES_DIR}/icons/fm/*.svg")
qt_add_resources(file_manager_gui "theme_icons"
        PREFIX "/"
        BASE "${RESOURCES_DIR}"
        FILES ${FM_ICONS}
)

# We compile file_manager_gui (STATIC) with POSITION_INDEPENDENT_CODE ON
# so a shared library (e.g. a plugin with a UI) can link it on Linux.
set_target_properties(file_manager_gui PROPERTIES
        POSITION_INDEPENDENT_CODE ON
)

# Main application executable - UPDATED THIS PART
add_executable(${MAIN_EXECUTABLE_NAME}
        ${APP_SOURCES}
        ${QRC_FILE}  # Add the .qrc file here, not individual resources
)

target_include_directories(${MAIN_EXECUTABLE_NAME}
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(${MAIN_EXECUTABLE_NAME}
        PRIVATE file_manager_gui
)

# Set output directory
set_target_properties(${MAIN_EXECUTABLE_NAME} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Plugin setup
include(cmake/PluginConfig.cmake)

add_subdirectory(plugins/basic_operations)
add_subdirectory(plugins/example_plugin)

# REMOVE THE OLD RESOURCE HANDLING SECTION - Replace with this:
# No need for manual resource handling since CMAKE_AUTORCC handles .qrc files automatically

# Installation
install(TARGETS ${MAIN_EXECUTABLE_NAME}
        DESTINATION bin
)

install(DIRECTORY ${PLUGINS_DIR}/
        DESTINATION plugins
        PATTERN "CMakeLists.txt" EXCLUDE
)

install(DIRECTORY ${RESOURCES_DIR}/
        DESTINATION resources
)

install(DIRECTORY include/
        DESTINATION include
)

# Summary messages
message(STATUS "Project configured successfully")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "Qt version: ${Qt6_VERSION}")
message(STATUS "Source directory: ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "Binary directory: ${CMAKE_BINARY_DIR}")

# GoogleTest-based tests with ctest integration
enable_testing()
add_subdirectory(tests)

# Design-token guard: no #RRGGBB literals outside docs/design/tokens.json.
add_test(NAME NoHardcodedColors
        COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckNoHardcodedColors.cmake
)

# Layering guard: core/ and utilities/ stay Qt-free (fm_core links no Qt).
add_test(NAME NoQtInCore
        COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckNoQtInCore.cmake
)

# Layering guard: controllers/ never includes a gui/ header.
add_test(NAME NoGuiInControllers
        COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckNoGuiInControllers.cmake
)

# Layering guard: gui/ never includes disk, settings or system headers.
add_test(NAME NoSystemInGui
        COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}
                -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckNoSystemInGui.cmake
)

#Only for testing
# --- Modular Testing ---
option(TEST_PLUGIN_MANAGER_ONLY "Plugin Manager test only" OFF)
option(TEST_FILE_SYSTEM_ONLY "Build file system test only" OFF)
option(TEST_LOGGER_ONLY "Build logger test only" OFF)
option(TEST_ERROR_HANDLER_ONLY "Build error handler test only" OFF)

if(TEST_FILE_SYSTEM_ONLY )
    add_subdirectory(tests/File_system_Test)
endif()

if(TEST_LOGGER_ONLY)
    add_subdirectory(tests/Logger_Test)
endif()

if(TEST_ERROR_HANDLER_ONLY)
    add_subdirectory(tests/Error_Handler_Test)
endif()

if(TEST_PLUGIN_MANAGER_ONLY)
    add_subdirectory(tests/Plugin_Manager_Test)
endif()