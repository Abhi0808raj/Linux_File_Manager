# Tests that open widgets (QApplication + windows) carry LABELS ui. Run the
# rest with `ctest -LE ui`; give any new widget test the same label.

# test_filesystem, test_error_handler, test_logger, test_file_creation,
# test_file_operations, test_navigation_history, test_folder_fallback, test_tab_restore,
# test_context_menu_action_state, test_display_rules, test_icon_size, test_workspace_state:
# Qt-free: they link only fm_core. Include dirs come from it (PUBLIC).

add_executable(test_filesystem test_file_system.cpp)
target_link_libraries(test_filesystem PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_filesystem)

add_executable(test_error_handler test_error_handler.cpp)
target_link_libraries(test_error_handler PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_error_handler)

add_executable(test_logger test_logger.cpp)
target_link_libraries(test_logger PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_logger)

add_executable(test_file_creation test_file_creation.cpp)
target_link_libraries(test_file_creation PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_file_creation)

add_executable(test_file_operations test_file_operations.cpp)
target_link_libraries(test_file_operations PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_file_operations)

add_executable(test_navigation_history test_navigation_history.cpp)
target_link_libraries(test_navigation_history PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_navigation_history)

add_executable(test_folder_fallback test_folder_fallback.cpp)
target_link_libraries(test_folder_fallback PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_folder_fallback)

add_executable(test_tab_restore test_tab_restore.cpp)
target_link_libraries(test_tab_restore PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_tab_restore)

add_executable(test_display_rules test_display_rules.cpp)
target_link_libraries(test_display_rules PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_display_rules)

add_executable(test_icon_size test_icon_size.cpp)
target_link_libraries(test_icon_size PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_icon_size)

add_executable(test_workspace_state test_workspace_state.cpp)
target_link_libraries(test_workspace_state PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_workspace_state)

# preview_rules: what the preview pane shows and how much it reads (Qt-free)
add_executable(test_preview_rules test_preview_rules.cpp)
target_link_libraries(test_preview_rules PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_preview_rules)

# add_test (not gtest_discover_tests) because this target depends on .so files
# that are not guaranteed to exist at CMake configure/build time for POST_BUILD discovery.
add_executable(test_plugin_manager test_plugin_manager.cpp)
target_link_libraries(test_plugin_manager PRIVATE fm_core GTest::gtest_main ${CMAKE_DL_LIBS})
target_compile_definitions(test_plugin_manager PRIVATE PLUGIN_BUILD_DIR="${PLUGIN_BUILD_DIR}")
add_dependencies(test_plugin_manager copy_plugin move_plugin delete_plugin)
add_test(NAME PluginManagerTests COMMAND test_plugin_manager)

# FileView unit + property-based tests (RapidCheck + GoogleTest)
# Source file created in task 8.2.
add_executable(test_file_view test_file_view.cpp)
target_link_libraries(test_file_view
    PRIVATE
        file_manager_gui
        GTest::gtest_main
        rapidcheck
        rapidcheck_gtest
        Qt6::Test
)
gtest_discover_tests(test_file_view PROPERTIES LABELS ui)

# ClipboardManager unit + property-based tests (RapidCheck + GoogleTest)
add_executable(test_clipboard_manager test_clipboard_manager.cpp)
target_link_libraries(test_clipboard_manager
    PRIVATE
        fm_controllers
        GTest::gtest_main
        rapidcheck
        rapidcheck_gtest
)
gtest_discover_tests(test_clipboard_manager)

# QString <-> std::filesystem::path: one encoding for core and Qt
add_executable(test_path_conversion test_path_conversion.cpp)
target_link_libraries(test_path_conversion PRIVATE fm_controllers GTest::gtest_main)
gtest_discover_tests(test_path_conversion)

# ContextMenuController: right-click decisions without the gui or its menus
add_executable(test_context_menu_controller test_context_menu_controller.cpp)
target_link_libraries(test_context_menu_controller PRIVATE fm_controllers GTest::gtest_main Qt6::Test)
gtest_discover_tests(test_context_menu_controller PROPERTIES LABELS ui)

# ContextMenuActionState unit + property-based tests (RapidCheck + GoogleTest)
add_executable(test_context_menu_action_state test_context_menu_action_state.cpp)
target_link_libraries(test_context_menu_action_state
    PRIVATE
        fm_core
        GTest::gtest_main
        rapidcheck
        rapidcheck_gtest
)
gtest_discover_tests(test_context_menu_action_state)

# CutStateProxyModel unit + property-based tests (RapidCheck + GoogleTest)
add_executable(test_cut_state_proxy_model test_cut_state_proxy_model.cpp)
target_link_libraries(test_cut_state_proxy_model
    PRIVATE
        file_manager_gui
        GTest::gtest_main
        rapidcheck
        rapidcheck_gtest
        Qt6::Test
)
gtest_discover_tests(test_cut_state_proxy_model PROPERTIES LABELS ui)

# PropertiesDialog unit + property-based tests (RapidCheck + GoogleTest)
add_executable(test_properties_dialog test_properties_dialog.cpp)
target_link_libraries(test_properties_dialog
    PRIVATE
        file_manager_gui
        GTest::gtest_main
        rapidcheck
        rapidcheck_gtest
        Qt6::Test
)
gtest_discover_tests(test_properties_dialog PROPERTIES LABELS ui)

# Theme: design tokens -> stylesheet, palette, font, metrics
add_executable(test_theme test_theme.cpp)
target_link_libraries(test_theme
    PRIVATE
        file_manager_gui
        GTest::gtest_main
        Qt6::Test
)
gtest_discover_tests(test_theme PROPERTIES LABELS ui)

# FileFormat: sizes, dates, kinds and status text from the workspace design
add_executable(test_file_format test_file_format.cpp)
target_link_libraries(test_file_format PRIVATE file_manager_gui GTest::gtest_main)
gtest_discover_tests(test_file_format)

# Workspace v3 widgets: view toggle, operation status, coming soon page, New button
add_executable(test_workspace_widgets test_workspace_widgets.cpp)
target_link_libraries(test_workspace_widgets PRIVATE file_manager_gui GTest::gtest_main Qt6::Test)
gtest_discover_tests(test_workspace_widgets PROPERTIES LABELS ui)

# FileView empty-space menu and hidden files (file creation: test_file_creation)
add_executable(test_file_view_menus test_file_view_menus.cpp)
target_link_libraries(test_file_view_menus PRIVATE file_manager_gui GTest::gtest_main Qt6::Test)
gtest_discover_tests(test_file_view_menus PROPERTIES LABELS ui)

# transfer::run: chunked copy, progress, pause/cancel, conflicts (Qt-free)
add_executable(test_file_transfer test_file_transfer.cpp)
target_link_libraries(test_file_transfer PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_file_transfer)

# Background file operations: queue, wording, FM / Progress, Toast, Conflict
# dialog and the File operations screen
add_executable(test_file_operation_queue test_file_operation_queue.cpp)
target_link_libraries(test_file_operation_queue PRIVATE file_manager_gui GTest::gtest_main Qt6::Test)
gtest_discover_tests(test_file_operation_queue PROPERTIES TIMEOUT 120 LABELS ui)

# FileOperationQueue cases that need no window (QCoreApplication only)
add_executable(test_file_operation_queue_logic test_file_operation_queue_logic.cpp)
target_link_libraries(test_file_operation_queue_logic PRIVATE fm_controllers GTest::gtest_main Qt6::Test)
gtest_discover_tests(test_file_operation_queue_logic PROPERTIES TIMEOUT 120)

# Saved Light/Dark and density choice (QCoreApplication, temporary settings)
add_executable(test_theme_settings test_theme_settings.cpp)
target_link_libraries(test_theme_settings PRIVATE fm_controllers GTest::gtest_main)
gtest_discover_tests(test_theme_settings)

# volume_rules: which mounted drives the sidebar lists (Qt-free)
add_executable(test_volume_rules test_volume_rules.cpp)
target_link_libraries(test_volume_rules PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_volume_rules)

# sidebar_places: system lookups behind the sidebar (QtCore only, no window)
add_executable(test_sidebar_places test_sidebar_places.cpp)
target_link_libraries(test_sidebar_places PRIVATE fm_controllers GTest::gtest_main)
gtest_discover_tests(test_sidebar_places)

# Location field and breadcrumb path rules: "~", cleaning, crumbs (Qt-free)
add_executable(test_path_input test_path_input.cpp)
target_link_libraries(test_path_input PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_path_input)

# WorkspaceSystem: settings and system lookups for the main window (QCoreApplication only)
add_executable(test_workspace_system test_workspace_system.cpp)
target_link_libraries(test_workspace_system PRIVATE fm_controllers GTest::gtest_main)
gtest_discover_tests(test_workspace_system)

# PreviewLoader: reads previews off the GUI thread, answers only the newest (QCoreApplication only)
add_executable(test_preview_loader test_preview_loader.cpp)
target_link_libraries(test_preview_loader PRIVATE fm_controllers GTest::gtest_main Qt6::Test)
gtest_discover_tests(test_preview_loader)

# folder_counts: which subfolders the grid counts and which counts it keeps (Qt-free)
add_executable(test_folder_counts test_folder_counts.cpp)
target_link_libraries(test_folder_counts PRIVATE fm_core GTest::gtest_main)
gtest_discover_tests(test_folder_counts)

# FolderItemCounter: counts folder entries off the GUI thread (QCoreApplication only)
add_executable(test_folder_item_counter test_folder_item_counter.cpp)
target_link_libraries(test_folder_item_counter PRIVATE fm_controllers GTest::gtest_main Qt6::Test)
gtest_discover_tests(test_folder_item_counter)

# file_order: name order in the file list (QCollator, QtCore only, no window)
add_executable(test_file_order test_file_order.cpp)
target_link_libraries(test_file_order PRIVATE fm_controllers GTest::gtest_main)
gtest_discover_tests(test_file_order)
