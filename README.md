# Qt C++ File Manager

A cross-platform desktop file manager built with **Qt 6 and C++17**, with a plugin architecture for extensible file operations and its own token-driven design system.

> **Status (December 2026):** early development, about 50% of the way to v1.0. You can browse and manage files from the right-click menu. The plugin system is built and tested but not yet connected to the UI. Design system 0.4 tokens are compiled into the app; the widgets are still being rebuilt to match it. See [CodeBaseAnalysis.md](CodeBaseAnalysis.md) for the full audit, [HANDOFF.md](HANDOFF.md) for where work stands now, and [PROGRESS.md](PROGRESS.md) for how the project got here.

---

## Design

| Resource | Link |
|---|---|
| Figma design file (foundations, components, workspace patterns) | [File Manager — Figma](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=4-3) |
| Interactive HTML preview (sample data only) | [docs/design/index.html](docs/design/index.html) |
| Product requirements (PRD v0.1) | [docs/design/PRD.md](docs/design/PRD.md) |
| Design system specification | [docs/design/design-system.md](docs/design/design-system.md) |
| Design tokens (light/dark, comfortable/compact) | [docs/design/tokens.json](docs/design/tokens.json) |
| Validation status | [docs/design/validation.md](docs/design/validation.md) |

The Figma file (design system 0.3) has three pages:

- **01 · Foundations & components** (`4:3`): 102 variables across three collections (Light/Dark modes), 7 text styles, 27 component sets with 215 variants, and 32 icons, plus the Foundations sheet and Light/Dark component review boards.
- **02 · Workspace patterns** (`8:325`): a light single-pane workspace, a dark compact split view, plugin and settings screens, and operations/recovery states.
- **03 · Complete flows & preferences** (`23:643`): 36 flow and settings frames; start at *START HERE · v0.3*.

Exact node IDs are recorded in [docs/design/figma-state.json](docs/design/figma-state.json). The Qt app still uses the older stylesheet in `resources/stylesheet.qss`. Applying the design tokens to Qt (a QPalette/QSS theme adapter) is planned work.

---

## Features

### Working today

- **Browsing:** directory listing through `QFileSystemModel`, including hidden files, with table and list view modes. Columns are sortable and resizable.
- **Navigation:** Back, Forward, Up and Refresh buttons, with history handled inside `FileView`. Toolbar buttons are enabled only when the action is possible.
- **Sidebar:** Home, Desktop, Downloads and Filesystem (`/`). "Bookmarks" is a placeholder that opens Home.
- **Opening files:** double-clicking a folder opens it; double-clicking a file opens it in the system's default application.
- **Right-click menu:** Open, Open With…, Copy, Cut, Paste, Rename, Delete, New Folder and Properties. Each item is enabled only when it applies (based on the selection, whether the folder is writable, and the clipboard state).
- **File operations from the menu:**
  - Copy and cut use an internal clipboard. Cut items are shown dimmed until they are pasted.
  - Paste and Rename go through the `FileSystem` layer.
  - Delete asks for confirmation first. Deletion is permanent; there is no trash.
  - New Folder asks for a name.
  - Failures are reported in an error dialog that lists the affected paths.
- **Properties dialog:** full path, type, human-readable size, modified date and octal permissions.
- **Core layer:**
  - `FileSystem` utility for copy (recursive), move, remove, create directories, read/write and metadata.
  - `PluginManager` loads plugins at runtime (`.so` on Linux, `.dylib` on macOS, `.dll` on Windows) and is thread-safe.
  - Typed exceptions, a `Result<T>` type and `FM_*` logging macros, connected to a thread-safe file logger.
- **Plugins:** Copy, Move and Delete plugins, plus a documented example plugin template.
- **Tests:** about 130 GoogleTest cases, including RapidCheck property-based tests. GitHub Actions runs CI on Linux.

### Not yet implemented

Keyboard shortcuts · editable address bar / breadcrumbs · search and filter · tabs and split view · bookmarks · drive and volume detection · per-file-type icons · undo/redo · progress and cancellation for long operations · conflict handling (keep both / replace / skip) · trash · plugin actions in the UI · dark mode and density switching · packaging for any platform.

See the [Phased Roadmap](CodeBaseAnalysis.md#7-phased-roadmap) for the plan.

---

## Building

### Prerequisites

- **Qt 6** (Widgets and Test modules). Qt 5 is **not** supported, because `CMakeLists.txt` requires `Qt6`.
- **CMake 3.16+** (3.18+ recommended for test discovery)
- **A C++17 compiler:** GCC 9+, Clang 10+ or MSVC 2019+
- **Network access on first configure.** GoogleTest v1.14.0 and RapidCheck are downloaded with `FetchContent`.

On Ubuntu 22.04 (matches CI):

```bash
sudo apt-get install -y qt6-base-dev qt6-base-private-dev libgl1-mesa-dev cmake ninja-build git
```

### Build and run

```bash
git clone https://github.com/Abhi0808raj/Linux_File_Manager.git
cd Linux_File_Manager

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel

./build/bin/file_manager
```

Plugins are built to `build/plugins/` (`libcopy_plugin.so`, `libmove_plugin.so`, `libdelete_plugin.so`, `libexample_plugin.so` on Linux; `.dylib` on macOS, `.dll` on Windows).

### Running tests

```bash
cd build
ctest -LE ui --output-on-failure --parallel 4   # everything that does not open a window
```

Tests that create widgets and open windows carry the ctest label `ui`. Run them only when you mean to (`ctest -L ui`); give any new widget test `PROPERTIES LABELS ui`.

| Target | Scope | `ui` |
|---|---|---|
| `test_filesystem`, `test_error_handler`, `test_logger`, `test_plugin_manager` | Core and utility unit tests | |
| `test_file_creation`, `test_file_operations`, `test_file_transfer`, `test_navigation_history`, `test_context_menu_action_state` | Qt-free core logic: new files, delete/rename, background copy engine, history, menu rules | |
| `test_clipboard_manager`, `test_file_format` | Clipboard state; size, date and kind text | |
| `NoQtInCore`, `NoGuiInControllers`, `NoHardcodedColors` | Layer and design-token checks (scripts, no compiler) | |
| `test_copy_plugin_integration` | Loads `copy_plugin` and checks that a file is copied on disk | |
| `test_file_view`, `test_file_view_menus` | FileView navigation, view mode, history, empty-space menu | yes |
| `test_context_menu_controller`, `test_cut_state_proxy_model`, `test_properties_dialog` | Right-click decisions and context-menu pieces | yes |
| `test_theme`, `test_workspace_widgets`, `test_file_operation_queue` | Theme, workspace widgets, background operations screen | yes |
| `test_file_view_integration`, `test_context_menu_integration`, `test_workspace_integration` | MainWindow and FileView wiring, right-click end to end | yes |

The older standalone suites under `tests/*_Test/` are built only when you pass a flag such as `-DTEST_FILE_SYSTEM_ONLY=ON`.

---

## Architecture

Three layers. Each may only use the layers to its right, and ctest checks it:

```
gui (file_manager_gui)  ──►  controllers (fm_controllers)  ──►  core (fm_core)
widgets, menus, drawing      decisions, dialogs, jobs           plain C++17, no Qt
```

```
app/main.cpp ─► MainWindow  (toolbar, sidebar, status line, operations screen)
                   └─► FileView  (model, table view, theme sizing, hidden files)
                         ├─► FileContextMenu ............ gui: builds the two right-click menus
                         ├─► ContextMenuController ...... controllers: selection on right-click, which menu, enabled items
                         ├─► FileActions ................ controllers: Open, Copy, Cut, Paste, Rename, Delete, New…, Properties
                         │     ├─► ClipboardManager
                         │     └─► FileOperationQueue ... controllers: copy/move on a worker thread
                         │           └─► transfer::run .. core: chunked copy, pause, cancel, conflicts
                         └─► NavigationHistory .......... core: back / forward / up
core also has: FileSystem, FileCreation, FileOperations, ContextMenuActionState, PluginManager

PluginManager ─► IFileManagerPlugin (.so/.dll)   ← built and tested, not yet used by the GUI
```

- **Core** (`file_manager/core/`, target `fm_core`): plain C++17, no Qt (`NoQtInCore`). `FileSystem` wraps `std::filesystem` with `std::error_code` and `std::optional`. `PluginManager` handles `dlopen`/`LoadLibraryW` loading, lifetime and name lookup.
- **Controllers** (`file_manager/controllers/`, target `fm_controllers`): may use Qt, never `include/gui` (`NoGuiInControllers`). They reach the view only through `FileViewContext`, which `FileView` implements.
- **GUI** (`file_manager/gui/`, target `file_manager_gui`): draws and forwards input. `MainWindow` connects toolbar and sidebar actions to `FileView`; `FileView` creates the controllers and connects them to its menus.
- **Utilities** (`file_manager/utilities/`, part of `fm_core`): `ErrorHandler` is a singleton providing typed exceptions, `Result<T>`, `safeExecute` and the `FM_*` macros. `Logger` is a mutex-guarded log file; `main.cpp` points it at `QStandardPaths::AppDataLocation`.

### Project structure

```
.
├── app/main.cpp                     # Entry point (QApplication, stylesheet)
├── include/                         # Headers
│   ├── core/                        # no Qt: file_system, file_creation, file_operations,
│   │                                # file_transfer, navigation_history,
│   │                                # context_menu_action_state, plugin_interface, plugin_manager
│   ├── controllers/                 # Qt, no gui: file_actions, context_menu_controller,
│   │                                # file_operation_queue, clipboard_manager,
│   │                                # file_view_context, path_conversion
│   ├── gui/                         # main_window, file_view, file_context_menu, widgets
│   └── utilities/                   # error_handler, logger
├── file_manager/                    # Sources (mirror include/)
│   ├── core/
│   ├── controllers/
│   ├── gui/                         # …plus mainwindow.ui
│   └── utilities/
├── plugins/
│   ├── basic_operations/            # copy / move / delete plugins + metadata.json
│   └── example_plugin/              # Template plugin ("file_info" operation)
├── resources/                       # stylesheet.qss, icons/*.svg, resources.qrc
├── tests/
│   ├── unit/                        # GoogleTest + RapidCheck unit/property tests
│   ├── integration/                 # GUI and plugin integration tests
│   └── *_Test/                      # Legacy flag-gated suites
├── docs/design/                     # PRD, design system, tokens, HTML preview, Figma builder
├── cmake/PluginConfig.cmake         # Plugin output dir + add_plugin() macro
├── cmake/Check*.cmake               # NoQtInCore, NoGuiInControllers, NoHardcodedColors
├── .github/workflows/ci.yml         # Linux build + ctest
├── CodeBaseAnalysis.md              # Audit and phased roadmap
├── HANDOFF.md                       # Current status and next steps
└── PROGRESS.md                      # Stage-by-stage build history
```

---

## Using the core API

```cpp
#include <core/file_system.hpp>

FileSystem::copy("/src/dir", "/dst/dir", /*overwrite=*/false);  // recursive
FileSystem::move("/old/path", "/new/path");                     // rename; same filesystem only
FileSystem::remove("/path");                                    // recursive, permanent
FileSystem::createDirectory("/a/b/c");                          // creates parents

if (auto size = FileSystem::fileSize("/path/file")) { /* *size bytes */ }
if (auto text = FileSystem::readFile("/path/file")) { /* *text */ }
```

```cpp
#include <utilities/error_handler.hpp>

FM_INFO("Loaded ", count, " entries");
FM_WARNING("Slow operation");
FM_ERROR("Copy failed: ", ec.message());

auto result = ErrorHandler::safeExecute([] { return riskyOperation(); }, "risky op");
if (result.isSuccess()) use(result.value());
else                    report(result.errorMessage());
```

Exception types: `FileManagerException`, `FileSystemException`, `PluginException`, `GuiException`.

---

## Plugin development

1. Implement `IFileManagerPlugin` (in `include/core/plugin_interface.hpp`):

```cpp
class MyPlugin : public IFileManagerPlugin {
public:
    std::string name() const override        { return "My Plugin"; }
    std::string version() const override     { return "1.0.0"; }
    std::string description() const override { return "Does something useful"; }
    std::vector<std::string> operations() const override { return {"my_op"}; }
    bool execute(const std::string& op, const std::vector<std::string>& args) override;
};

extern "C" IFileManagerPlugin* create_plugin() { return new MyPlugin(); }
```

2. Build it as a `SHARED` library whose output goes to `${CMAKE_BINARY_DIR}/plugins`. Copy `plugins/example_plugin/CMakeLists.txt` as the starting point. (`cmake/PluginConfig.cmake` also defines an `add_plugin()` macro, but the bundled plugins don't use it yet.)

3. Load it:

```cpp
PluginManager pm;
pm.loadPlugins("build/plugins");
if (auto* p = pm.getPluginByName("My Plugin")) p->execute("my_op", {"/some/file"});
```

> The plugin ABI has no version check yet, `metadata.json` is not read at load time, and the GUI does not load plugins. All three are planned for Phase 3. Native plugins run with the application's full permissions.

---

## Troubleshooting

- **`Could not find a package configuration file provided by "Qt6"`:** install Qt 6 and point CMake at it, for example `-DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64`.
- **The first configure is slow or fails offline:** GoogleTest and RapidCheck are downloaded during configure, so network access is needed once.
- **GUI tests fail on a headless machine:** set `QT_QPA_PLATFORM=offscreen`.
- **Logs:** `file_manager.log`, written to `QStandardPaths::AppDataLocation`. On Linux that is usually `~/.local/share/Abhi0808raj/File Manager/`.

---

## Contributing

1. Create a feature branch from `main`.
2. Add tests next to the existing ones in `tests/unit` or `tests/integration`.
3. Make sure `ctest -LE ui` passes and CI is green.
4. Open a pull request.

For UI work, match the Figma components and `docs/design/tokens.json`. Use C++17 and RAII, keep `const` correctness, and route errors through `FM_*` macros rather than `std::cerr`.

## License

No `LICENSE` file has been added yet. A license still needs to be chosen before the first public release.
