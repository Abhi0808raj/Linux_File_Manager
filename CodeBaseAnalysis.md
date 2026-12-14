# Codebase Analysis & Production Roadmap
## Qt C++ Cross-Platform File Manager

> **Document Date:** 2026-12-09 (Phase 1 complete · Phase 2 in progress · Design system 0.3 complete)
> **Analyzed Revision:** `9392fea` (branch: `main`)
> **Previous Revision Analyzed:** `4b0702b` (2026-05-25)
> **Analyst:** Claude Code (Opus 5.5)
> **Partial update 2026-12-15** (branch `refactor/qt-free-core`): GUI → Core, Build System Structure, M7, M8 and the File Inventory reflect the layered refactor and background copy/move. The rest is still the 2026-12-09 snapshot.
> **Target Platforms:** Linux · Windows · macOS
> **Design Source:** [Figma: File Manager](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=4-3) · [`docs/design/`](docs/design/README.md)

> **Verification note:** This revision of the analysis comes from reading the code. The project was **not** built or tested for this update, because the analysis machine (macOS) has no CMake or Qt installed, and CI results could not be fetched because the `gh` CLI is unavailable. Statements about tests describe what the tests cover, not a fresh pass/fail result.

---

## Table of Contents

1. [Executive Summary](#1-executive-summary)
2. [Architecture Overview](#2-architecture-overview)
3. [Module-by-Module Analysis](#3-module-by-module-analysis)
4. [Design System & Figma](#4-design-system--figma)
5. [Cross-Platform Readiness](#5-cross-platform-readiness)
6. [Known Bugs & Code Quality Issues](#6-known-bugs--code-quality-issues)
7. [Production Readiness Checklist](#7-production-readiness-checklist)
8. [Phased Roadmap](#8-phased-roadmap)

---

## 1. Executive Summary

This project is a **Qt6/C++17 cross-platform file manager** with a plugin architecture. Since the last analysis (May 2026), three significant changes have landed:

1. **`FileView` extracted** (`d711cdc`). All browsing logic (model, table/list views, navigation history, capability signals) moved out of `MainWindow` into a self-contained, tested widget. `MainWindow` is now a thin host.
2. **Right-click context menu** (`b525b7b`). The menu offers Open, Open With, Copy, Cut, Paste, Rename, Delete, New Folder and Properties. Each item is enabled or disabled by a pure function of the selection, folder writability and clipboard state. The UI now performs real file operations through `FileSystem`.
3. **Design system v0.1** (`9392fea`). The commit adds a PRD, a Material 3–based design specification, design tokens, an HTML preview, a Figma builder plugin, and a reviewed Figma library (85 variables, 17 component sets / 198 variants, 4 workspace pattern screens). It also includes small Windows-portability fixes (`ERROR` macro collision, `S_ISLNK`/`S_ISSOCK` guards, `${CMAKE_DL_LIBS}`).

### What Works Today

| Component | Status |
|---|---|
| Qt6 main window with toolbar, sidebar, status bar | Working |
| `FileView` widget: `QFileSystemModel` + table/list views in a `QStackedWidget` | Working (tested) |
| Back / Forward / Up / Refresh with history and flip-only capability signals | Working (tested) |
| Double-click to open folders, or open files with the default app | Working |
| Right-click context menu with state-driven enable/disable | Working (tested) |
| Copy / Cut / Paste through internal `ClipboardManager` | Working (same-filesystem only for Cut) |
| Cut-state visual indicator (`CutStateProxyModel`) | Working (tested) |
| Rename / New Folder (`QInputDialog`) | Working |
| Delete with confirmation | Working (permanent, no trash) |
| Properties dialog (path, type, size, modified, octal permissions) | Working (tested) |
| `FileSystem`, `PluginManager`, `ErrorHandler`, `Logger` core layer | Working (tested) |
| Copy, Move, Delete, Example plugins | Working (not used by the GUI) |
| GoogleTest + RapidCheck suite (~130 test cases) | Present |
| GitHub Actions CI (Ubuntu 22.04, build + ctest) | Configured |
| Design system 0.3 (Figma + `docs/design/`) | Complete as a static design; not applied to Qt |

### What Is Broken or Missing

- **The GUI and plugin system are still disconnected.** `PluginManager` is never created by the app.
- **The design system is not applied to the app.** The Qt app still uses the older `stylesheet.qss` (light only). There is no token → QPalette/QSS adapter, no dark mode and no density switching.
- **No keyboard shortcuts.** Even the File-menu actions in `mainwindow.ui` are not connected to anything (see bug **M6**).
- **The sidebar is still hardcoded** (string matching), "Bookmarks" is a stub, and the click handler runs twice per click (bug **M5**).
- **No address bar, search, tabs, split view, per-type icons, undo/redo, progress/cancel, conflict resolution, or trash.**
- **No packaging and no LICENSE file.**

### Production Readiness Score

```
Overall:  ~50% toward a deployable v1.0   (was ~40%)
  Core Logic:         ████████████░░░░  75%   (unchanged)
  GUI / UX:           ███████░░░░░░░░░  45%   (was 25%)
  Design System:      ██████████░░░░░░  60%   (new: designed, not implemented)
  Plugin Integration: ██░░░░░░░░░░░░░░  10%   (unchanged)
  Testing:            ███████████░░░░░  70%   (was 60%)
  Packaging/Release:  ░░░░░░░░░░░░░░░░   0%   (unchanged)
```

Phase 2 is roughly 35% complete:

- **Done:** 2.1 FileView and 2.2 context menu.
- **Mostly done:** 2.3 file operations from the UI.
- **Partly done:** 2.9 Properties.
- **Next:** fix the two GUI wiring bugs (M5, M6), then add keyboard shortcuts (2.4), the address bar (2.5) and the theme adapter that brings the Figma design into Qt (new item 2.11).

---

## 2. Architecture Overview

### Current Layered Architecture

```
┌─────────────────────────────────────────────────────────┐
│  app/main.cpp  — QApplication, loads :/stylesheet.qss   │
└─────────────────────────┬───────────────────────────────┘
                          │
┌─────────────────────────▼───────────────────────────────┐
│  GUI Layer                                              │
│  MainWindow (thin host: toolbar, sidebar, status bar)   │
│     └── FileView (model, views, history, context menu)  │
│           ├── ClipboardManager       (internal paths)   │
│           ├── CutStateProxyModel     (dim cut items)    │
│           ├── ContextMenuActionState (pure enable rules)│
│           └── PropertiesDialog                          │
└─────────────────────────┬───────────────────────────────┘
                          │  FileSystem::copy/move/remove/createDirectory  ✅ connected
┌─────────────────────────▼───────────────────────────────┐
│  Core Layer                                             │
│   FileSystem (static)            PluginManager          │
└──────────────┬────────────────────────┬─────────────────┘
               │                        │  ❌ not instantiated by the app
┌──────────────▼──────┐  ┌──────────────▼─────────────────┐
│  Utilities          │  │  Plugins (IFileManagerPlugin)  │
│  ErrorHandler       │  │  copy / move / delete / example│
│   └── Logger        │  └────────────────────────────────┘
└─────────────────────┘
```

### Current Reality

- **GUI → Controllers → Core:** connected, in that direction only (ctest checks it). `FileActions` (controllers) handles every file action; Paste hands the job to `FileOperationQueue`, delete and rename use core `FileOperations`, new files use core `FileCreation`.
- **GUI → Plugins:** not connected. The plugin `.so` files are built and exercised only by tests.
- **Copy and move run on a worker thread** (`FileOperationQueue` → core `transfer::run`) with progress, pause, cancel and a conflict dialog. Delete, rename and new folder still run on the GUI thread.

### Build System Structure

```
CMakeLists.txt (root) — requires Qt6 Widgets + Test, C++17, AUTOMOC/UIC/RCC
├── fm_core             (STATIC, PIC)  ← file_manager/{core,utilities}/*.cpp · no Qt · links Threads
├── fm_controllers      (STATIC, PIC)  ← file_manager/controllers/*.cpp · Qt, no include/gui · links fm_core
├── file_manager_gui    (STATIC, PIC)  ← file_manager/gui/*.cpp + theme resources · links fm_controllers
├── file_manager        (exe → build/bin/)  ← app/main.cpp + resources.qrc
├── plugins/basic_operations → copy_plugin, move_plugin, delete_plugin (SHARED → build/plugins/)
├── plugins/example_plugin   → example_plugin (SHARED → build/plugins/)
└── tests/  (always built; FetchContent: GoogleTest v1.14.0 + RapidCheck HEAD)
    ├── unit/         19 executables (widget ones labelled `ui`; run the rest with `ctest -LE ui`)
    ├── integration/  4 executables
    └── checks:       NoQtInCore, NoGuiInControllers, NoHardcodedColors (cmake/Check*.cmake)
    └── *_Test/       legacy suites, opt-in via -DTEST_*_ONLY=ON
```

**Build observations:**
- RapidCheck is fetched with no `GIT_TAG`, so builds are not reproducible. Pin it to a commit.
- The CI cache key mentions only GoogleTest, but `build/_deps` now also holds RapidCheck.
- `APP_SOURCES` still lists plugin headers (harmless). The duplicate `error_handler.cpp`/`logger.cpp` were removed on 2026-12-15.
- `cmake/PluginConfig.cmake` defines an `add_plugin()` macro that none of the bundled plugins use.
- Tests are always configured, so the first configure needs network access.

---

## 3. Module-by-Module Analysis

### 3.1 `FileSystem` — `include/core/file_system.hpp` / `file_manager/core/file_system.cpp`

Static wrapper over `std::filesystem` that uses `std::error_code` and `std::optional`, with errors routed through `FM_ERROR`.

| Issue | Status |
|---|---|
| `create_directory` → `create_directories` | **Fixed** (Phase 1) |
| Recursive copy | **Fixed** (Phase 1) |
| Errors bypassed `ErrorHandler` | **Fixed** (Phase 1) |
| `move` uses `fs::rename`, which fails across filesystems/devices (`EXDEV`). Cut-paste or rename to another drive fails. Needs a copy-then-delete fallback. | **Open** (new) |
| `remove` is `remove_all`: permanent, with no trash/recycle-bin integration (PRD open question). | **Open** |
| No symlink-aware, hidden-filter or permissions API (the Properties dialog reads permissions directly through `std::filesystem::status`). | Open |
| Excessive inline comments in the header. | Open (low) |

### 3.2 `PluginManager` — `include/core/plugin_manager.hpp` / `file_manager/core/plugin_manager.cpp`

API: `loadPlugins(dir)`, `unloadPlugins()`, `plugins()`, `getPluginByName(name)`, `pluginCount()`.

| Issue | Status |
|---|---|
| `plugins()` static-local data race | **Fixed** (Phase 1) |
| `windows.h` `ERROR` macro collided with `ErrorSeverity::ERROR` | **Fixed** (`9392fea`) |
| No ABI version check | Open (Phase 3) |
| No `reloadPlugin(name)` | Open (Phase 3) |
| No default plugin directory; never called from `main.cpp` / `MainWindow` | Open (Phase 3) |
| `metadata.json` not read | Open (Phase 3) |

### 3.3 `ErrorHandler` — `include/utilities/error_handler.hpp`

All Phase 1 bugs are fixed (duplicate `warning`/`critical`, `info` severity, Logger connection). Still open: unused `OUT_OF_MEMORY` / `GUI_LOAD_FAILED` codes (low priority). The singleton creates its `Logger("file_manager.log")` on first use. If anything logs before `QApplication` sets the organization and application names, the log lands in a differently named AppData folder.

### 3.4 `Logger` — `include/utilities/logger.hpp`

Thread-safe, with `localtime_r`/`localtime_s`, an `INFO` level and its path resolved through `QStandardPaths::AppDataLocation`. Still open: no log rotation (low priority).

### 3.5 `MainWindow` — `include/gui/main_window.hpp` / `file_manager/gui/main_window.cpp` (109 lines)

**Now:** a thin host. It configures the splitter and toolbar, disables Back/Forward/Up at startup, connects `FileView` signals (`pathChanged` sets the title and status bar; `statusChanged` updates the sidebar count label; the `canGo*` signals enable/disable actions), connects toolbar actions to `FileView` slots, and navigates to `$HOME`.

| Issue | Status |
|---|---|
| **Sidebar click handler runs twice per click.** The slot is named `on_navigationTreeWidget_itemClicked`, so uic's `setupUi()` → `connectSlotsByName()` auto-connects it, and `setupConnections()` *also* connects it explicitly. Each click calls `navigateTo()` twice and pushes a duplicate history entry, so Back appears to do nothing on the first press. | **Fixed 2026-12-10 (M5):** slot renamed to `onSidebarItemClicked`; covered by `SidebarClickAddsOneHistoryEntry`. |
| **File-menu actions are not connected.** `actionNewFolder`, `actionCopy`, `actionPaste` and `actionDelete` exist in `mainwindow.ui` but have no handler and no shortcut. The View menu is empty. | **Fixed 2026-12-10 (M6):** connected to `FileView`; enabled state comes from `FileView::currentActionState()` when the menu opens. Still no shortcuts; View menu still empty. |
| Sidebar locations matched by display-string comparison; "Bookmarks" opens `$HOME`; Desktop/Downloads use hardcoded `/Desktop` and `/Downloads` instead of `QStandardPaths`. | Open (Phase 2.7) |
| No toolbar control to switch table/list view (`FileView::setViewMode` exists but nothing in the UI calls it). | Open |
| No keyboard shortcuts. | Open (Phase 2.4) |
| Mixed-sign `int` vs `qsizetype` comparisons (now in `FileView`). | Open (minor) |

### 3.6 `FileView` — `include/gui/file_view.hpp` / `file_manager/gui/file_view.cpp` (582 lines)

**No longer a placeholder.** It is a self-contained widget:

- **Model and views:** `QFileSystemModel` (with hidden files) → `CutStateProxyModel` → `QTableView` (sortable, alternating rows) and `QListView` in a `QStackedWidget`.
- **Navigation:** `navigateTo`, `goBack`, `goForward`, `goUp`, `refresh`. History truncates forward entries when you navigate from the middle. `refresh` walks up to the nearest existing ancestor if the current folder was deleted.
- **Signals:** `pathChanged`, `statusChanged(dirs, files)`, and `canGoBack/Forward/UpChanged`, which are emitted only when the value changes.
- **Context menu:**
  - The menu and its `QAction`s are built once and reused.
  - Right-clicking an unselected item selects it; right-clicking empty space clears the selection.
  - Enabled states come from `ContextMenuActionState::compute()`.
  - Errors are shown in `QMessageBox` dialogs that list the paths that failed.

| Issue | Status |
|---|---|
| **No conflict handling.** Paste into a folder that already has an item of the same name fails (including paste into the same folder). There is no keep-both / replace / skip dialog (PRD FM-04). | Open |
| **Open With** launches `xdg-open`, which (a) opens the *default* app rather than offering a choice and (b) exists only on Linux. On macOS/Windows it falls through to a free-text "application command" prompt. | Open |
| Operations are synchronous on the GUI thread, with no progress or cancel (PRD FM-05). | Open |
| The clipboard is internal to one `FileView`, not the system `QClipboard`, so copy/paste does not work with other apps (or a second pane later). | Open |
| `refresh()` resets the model root to `""` and back, which reloads more than necessary. | Open (minor) |
| Rename/New Folder use `QInputDialog` rather than inline editing. | Acceptable for now |
| Comments still say "Stub implementations… filled in by subsequent tasks" although everything is implemented. | Cleanup |

### 3.7 Context-menu helpers (new)

| Class | Purpose | Notes |
|---|---|---|
| `ClipboardManager` | Holds paths + `Copy`/`Cut` operation; `set()` with an empty list does nothing | Plain C++ / QtCore; property-tested |
| `ContextMenuActionState` | Pure `compute(selectionCount, isWritable, clipboardEmpty, selectionIsFile)` → 9 enable flags | No Qt widgets; property-tested |
| `CutStateProxyModel` | `QIdentityProxyModel` that dims items in the cut set | Emits `dataChanged` when the cut set changes |
| `PropertiesDialog` | Shows path, type, 1024-based size, `yyyy-MM-dd HH:mm:ss` modified time, 4-digit octal permissions | No created date; permissions are read-only (no toggle UI) |

### 3.8 Plugins — `plugins/basic_operations/` · `plugins/example_plugin/`

| Issue | Status |
|---|---|
| Placeholder vendor in `metadata.json` | **Fixed** |
| `example_plugin` had no source | **Fixed.** It implements `"file_info"`, now with portable `S_ISLNK`/`S_ISSOCK` guards. |
| `metadata.json` never read | Open (Phase 3) |
| No `initialize`/`shutdown` lifecycle | Open (Phase 3) |
| No ABI versioning | Open (Phase 3) |
| Native plugins run with full app privileges. The PRD requires trust rules to be defined before public distribution. | Open (Phase 3) |

### 3.9 Tests — `tests/`

| Suite | Cases (approx.) | Kind |
|---|---|---|
| `unit/test_file_system` | 22 | Unit |
| `unit/test_error_handler` | 20 | Unit |
| `unit/test_file_view` | 19 | Unit + RapidCheck properties (`FileViewTestAccess` friend) |
| `unit/test_cut_state_proxy_model` | 11 | Unit + properties |
| `unit/test_clipboard_manager` | 8 | Unit + properties |
| `unit/test_logger` | 7 | Unit (incl. concurrent writes) |
| `unit/test_plugin_manager` | 7 | Unit (loads built `.so`) |
| `unit/test_properties_dialog` | 6 | Unit + properties |
| `unit/test_context_menu_action_state` | 2 | Exhaustive property checks |
| `integration/test_context_menu_integration` | 19 | GUI + filesystem |
| `integration/test_copy_plugin` | 4 | Plugin end-to-end |
| `integration/test_file_view_integration` | 3 | MainWindow ↔ FileView wiring |
| **Total** | **~128** | |

Gaps:

- No test covers the sidebar (bug M5 would be caught by one), the File menu, cross-device moves, or paste conflicts.
- The legacy `tests/*_Test/` suites duplicate the newer `tests/unit/` coverage and could be retired.

### 3.10 Stray / stale files

- `test_log.txt` (root) is a committed log output from May 2026 and should be deleted.
- `structure/structure.txt` is a hand-maintained tree that drifts out of date. It was refreshed in this update; consider deleting it in favour of the README.
- Agent tooling configs (`.agent/`, `.kiro/`, `.codex/`, `.cursor/`, `.claude/settings.local.json`) are committed. `.kiro/` is in `.gitignore` but already tracked. Decide which of these belong in the repo.

---

## 4. Design System & Figma

**Source of truth:** [Figma: File Manager](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=4-3) (file key `qNyVuZx39G2xR9wX65e380`), mirrored in [`docs/design/`](docs/design/README.md).

| Page | Node | Contents |
|---|---|---|
| 01 · Foundations & components | `4:3` | Frames *Foundations* (`7:972`), *Component review · Light* (`7:1021`) and *Component review · Dark* (`70:2597`); 102 variables in `FM / Primitives`, `FM / Color` (Light/Dark modes) and `FM / Metrics`; 7 text styles; 27 component sets / 215 variants; 32 icons (theme comes from the variable mode) |
| 02 · Workspace patterns | `8:325` | *Light workspace* (`8:326`), *Dark workspace · split* (`8:459`), *Plugins and settings* (`8:625`), *Operations and recovery* (`8:671`), 143 linked instances in total |
| 03 · Complete flows & preferences | `23:643` | 36 flow and settings frames, 758 linked instances; start at *START HERE · v0.3* (`26:2391`) |

**Component sets (27):** Button Filled (Primary/Danger), Tonal, Outlined, Text; Icon button; Field; Select; Checkbox; Radio option; Switch; Setting row; Navigation item; Tab; Breadcrumb; Pane divider; File row; File tile; Column header; Menu item; Context menu; Tooltip; Toast; Dialog (conflict / destructive / input); Status badge; Progress; State panel (loading / empty / no results / access error); Plugin card. Full inventory: [`docs/design/design-system.md`](docs/design/design-system.md).

**Repository artifacts:**

| File | Purpose |
|---|---|
| `docs/design/PRD.md` | Product requirements FM-01…FM-12, key journeys, quality bar |
| `docs/design/design-system.md` | Component inventory, token contract, workspace/plugin rules, accessibility |
| `docs/design/tokens.json` | Exported tokens (theme, typography, density, space, shape) |
| `docs/design/contrast-report.json` | 18 text pairs ≥ 4.5:1 (min 5.47:1), 2 boundary pairs ≥ 3:1 |
| `docs/design/index.html` | Interactive preview with sample data (theme, density, split view, plugins) |
| `docs/design/figma-builder/` | Desktop dev-plugin that rebuilds the library in an empty file (not rerun end-to-end) |
| `docs/design/figma-state.json` / `figma-validation.json` | Exact node IDs and review record |

**How the code compares with the design:**

| Design element | Qt status |
|---|---|
| Light/Dark semantic color roles | ❌ Only a fixed light QSS. Its colors do not come from `tokens.json`. |
| Comfortable/Compact density | ❌ |
| Roboto typography roles | ⚠️ QSS lists `"Segoe UI", "Ubuntu", "Roboto"`; no bundled font |
| File row states (hover/selected/focus/**cut**) | ⚠️ Cut state is implemented (`CutStateProxyModel`); focus vs selection styling has not been checked against the design |
| Menu item with shortcut label | ⚠️ Menu exists; no shortcuts |
| Tabs, split view | ❌ (FM-02) |
| Field (path bar), search | ❌ (FM-01, FM-12) |
| Progress, conflict Dialog, State panel | ❌ (FM-04, FM-05) |
| Plugin card, settings | ❌ (FM-08…FM-10) |

**Note:** Some design docs link to the same Figma file under its old name `…/Untitled?…`. Figma links resolve by file key, so those links still work. They have been updated to the current name where convenient.

---

## 5. Cross-Platform Readiness

| Platform | Compiles | Runs | Packaged |
|---|---|---|---|
| Linux (X11/Wayland) | Yes (CI, Ubuntu 22.04) | Yes | No |
| Windows (MSVC/MinGW) | Likely (portability fixes landed in `9392fea`) | Untested | No |
| macOS | Likely | Untested | No |

**Platform-specific gaps in the current code:**

| Area | Linux | Windows | macOS |
|---|---|---|---|
| "Open With" (`xdg-open`) | ✅ (opens the default app) | ❌ falls back to a typed command | ❌ falls back to a typed command |
| Sidebar paths (`/`, `~/Desktop`) | ✅ | ⚠️ `/` is not a drive root; no drive list | ⚠️ no `/Volumes`, iCloud etc. |
| Permissions (octal) in Properties | ✅ | ⚠️ not meaningful | ✅ |
| Cross-device move | ❌ (`EXDEV`) | ❌ | ❌ |
| Trash | ❌ | ❌ | ❌ |

**To do for all three platforms:**

1. ~~Thread-safe time formatting.~~ **Done**
2. ~~`QStandardPaths` log location.~~ **Done**
3. ~~Fix `windows.h` `ERROR` macro collision and POSIX-only macros in the example plugin.~~ **Done**
4. Platform-appropriate plugin search path.
5. Use `QStandardPaths`/`QStorageInfo` for the sidebar; use the platform "Open With" / trash APIs.
6. Add Windows and macOS to the CI matrix.
7. CMake install targets and packaging.

---

## 6. Known Bugs & Code Quality Issues

### Critical (crash or compile failure)

| # | Description | Status |
|---|---|---|
| ~~C1–C3~~ | Duplicate `warning`/`critical`, `critical` recursion, `plugins()` race | **Fixed** (Phase 1) |

**No known critical bugs.**

### Major (wrong behavior, silent failures)

| # | File | Description | Status |
|---|---|---|---|
| ~~M1–M4~~ | various | create_directories, recursive copy, info severity, localtime | **Fixed** (Phase 1) |
| ~~M5 (old)~~ | `CMakeLists.txt` | `test.cpp` in core library | **Fixed** (Phase 1) |
| **M5** | `main_window.cpp:76-77,85` | Sidebar slot is auto-connected by `connectSlotsByName` *and* explicitly connected. It fires twice per click and pushes duplicate history entries. **Fix:** rename the slot (e.g. `onSidebarItemClicked`) or delete the explicit `connect`. | **Fixed** (2026-12-10, slot renamed) |
| **M6** | `mainwindow.ui` / `main_window.cpp` | File menu → New Folder / Copy / Paste / Delete do nothing when clicked. **Fix:** route them to `FileView` (expose the action handlers as public slots) or remove them until they are connected. | **Fixed** (2026-12-10, connected to `FileView`) |
| **M7** | `file_system.cpp:86-106` | `FileSystem::move` → `fs::rename` fails across filesystems. Cut-paste to another drive or mount fails with an error. **Fix:** on `EXDEV`/`cross_device_link`, fall back to copy-then-remove. | **Fixed for Paste** (2026-12-15: `transfer::run` copies, then deletes the source on `EXDEV`). `FileSystem::move` itself is now used only by Rename, which stays in one folder. |
| **M8** | `file_actions.cpp` `onPaste` | No name-conflict handling. Pasting where the name already exists (including the same folder) fails rather than offering keep-both / replace / skip. | **Fixed** (2026-12-15: conflict dialog; same folder saves "name (copy)") |
| **M9** | `file_actions.cpp` `onOpenWith` | Uses `xdg-open`, which is Linux-only and does not offer a choice of app. | **Open** |

### Minor (quality, warnings, maintainability)

| # | File | Description | Status |
|---|---|---|---|
| m1 | `file_view.cpp` | Mixed `int` / `qsizetype` comparisons in history code | Open |
| m2 | `main_window.cpp` | Sidebar matched by display string; Bookmarks is a stub | Open (2.7) |
| ~~m3, m4~~ | — | Placeholder vendor names | **Fixed** |
| ~~m5~~ | — | FileSystem errors bypass ErrorHandler | **Fixed** |
| m6 | `error_handler.hpp` | Unused `OUT_OF_MEMORY`, `GUI_LOAD_FAILED` | Open (low) |
| m7 | `file_system.hpp` | Excessive inline comments | Open (low) |
| ~~m8~~ | `file_view.cpp` | FileView placeholder | **Fixed** (`d711cdc`) |
| ~~m9~~ | — | Two build dirs / `.gitignore` | **Fixed** |
| m10 | `tests/CMakeLists.txt` | RapidCheck not pinned to a tag/commit | Open |
| m11 | `.github/workflows/ci.yml` | Cache key ignores RapidCheck; Linux only | Open |
| m12 | root | `test_log.txt` committed; agent-tool configs tracked (`.kiro/` despite ignore rule) | Open |
| m13 | `file_view.cpp` | Stale "stub implementations" comments | Open |
| m14 | `CMakeLists.txt` | Utility sources compiled twice; unused `add_plugin()` macro | Open (low) |
| m15 | repo | No `LICENSE` file (README previously claimed MIT) | Open |

---

## 7. Production Readiness Checklist

### Core Functionality

| Feature | Status |
|---|---|
| Browse filesystem | Done |
| Navigate (back/forward/up/refresh) | Done |
| Open files with system default app | Done |
| Copy / Cut / Paste | Done (context menu, internal clipboard) |
| Rename | Done (dialog) |
| Delete (with confirmation) | Done (permanent) |
| Create new folder | Done (dialog) |
| Right-click context menu | **Done** |
| Properties dialog | Done (no created date, no permission editing) |
| Keyboard shortcuts | Not implemented |
| File-menu actions | Present in UI but not connected (M6) |
| Conflict resolution (keep both / replace / skip) | Not implemented |
| Progress / cancellation | Not implemented |
| Trash / restore | Not implemented |
| System clipboard interop | Not implemented |
| Drag and drop | Not implemented |
| Undo / Redo | Not implemented |
| Search / filter | Not implemented |
| Bookmarks | Stub only |
| Hidden files toggle | Always shown; no toggle |

### UI / UX

| Feature | Status |
|---|---|
| Table / list view | Done in `FileView`; no UI toggle |
| Sort by name/size/type/date | Done |
| Column resizing | Done |
| Cut-state visual indicator | Done |
| File type icons | Qt default only |
| File preview panel | Not implemented |
| Tabs | Not implemented |
| Split view | Not implemented |
| Address bar / breadcrumbs | Not implemented |
| Dark mode / theme switching | Designed (Figma), not implemented |
| Density (comfortable/compact) | Designed (Figma), not implemented |
| Design tokens applied to Qt | Not implemented |

### Quality & Stability

| Feature | Status |
|---|---|
| Unit tests: FileSystem, PluginManager, ErrorHandler, Logger | Done |
| Unit/property tests: FileView, clipboard, action state, proxy, properties | Done |
| Integration: MainWindow↔FileView, context menu, copy plugin | Done |
| Sidebar / menu-bar tests | Not implemented |
| No known crash-level bugs | Passing |
| CI (GitHub Actions) | Linux only |

### Design

| Feature | Status |
|---|---|
| PRD v0.1 | Done (requirements are proposals) |
| Figma foundations, components, workspace patterns | Done (static review) |
| Token export + contrast check | Done |
| HTML preview | Done (sample data) |
| Usability testing | Not started |
| Qt theme adapter | Not started |

### Packaging & Distribution

| Feature | Status |
|---|---|
| Linux AppImage / .deb / AUR | Not implemented |
| Windows installer | Not implemented |
| macOS .app / .dmg | Not implemented |
| Application icon | Not implemented (Figma icon set exists for UI glyphs only) |
| Release CI | Not implemented |
| Versioning / CHANGELOG | Not implemented |
| LICENSE | Missing |

---

## 8. Phased Roadmap

### Phase 1 — Stability & Quality ✅ COMPLETE (2026-05-25)

All items done; see git history `0fdfd1b…d82a942`. Summary: fixed critical and major bugs, cleaned up the build, connected Logger↔ErrorHandler, routed FileSystem errors, added the GoogleTest suite and integration test, set up Linux CI, replaced placeholders.

---

### Design Track — Design System v0.1 ✅ COMPLETE (2026-09-30)

- [x] PRD with confirmed direction and requirements FM-01…FM-12
- [x] Material 3–based design specification, token contract, accessibility rules
- [x] Figma library: 85 variables, 7 text styles, 17 component sets / 198 variants, 24 icons (v0.1)
- [x] Design system 0.3 (2026-12-09): 102 variables, 27 component sets / 215 variants, 32 icons; theme as variable mode; Foundations sheet and Light/Dark review boards
- [x] Four workspace pattern screens (light, dark split, plugins/settings, operations/recovery)
- [x] Token export, contrast report, HTML preview, standalone Figma builder
- [ ] Usability test of the three key journeys (PRD §Validation)
- [ ] Browser visual review and keyboard/focus review of the preview
- [ ] Publish the Figma library (currently local to the file)

---

### Phase 2 — Core UX 🟡 IN PROGRESS (~35%)

#### 2.0 Fix GUI wiring bugs — *do first*
- [ ] M5: stop the sidebar handler from firing twice
- [ ] M6: connect the File-menu actions to `FileView` (or remove them)
- [ ] Add an integration test for each

#### 2.1 Refactor FileView ✅
- [x] `FileView` = `QFileSystemModel` + `QTableView` + `QListView` (stacked)
- [x] Move model/history logic out of `MainWindow`
- [x] `MainWindow` hosts a `FileView` (ready to host two for split view)
- [ ] UI control for table/list toggle (View menu / toolbar)

#### 2.2 Context Menu ✅
- [x] `customContextMenuRequested` handler on both views
- [x] Open, Open With, Copy, Cut, Paste, Rename, Delete, New Folder, Properties
- [x] State-driven enable/disable (`ContextMenuActionState`)
- [ ] Platform-native "Open With" (M9)

#### 2.3 File Operations from UI — mostly done
- [x] Copy / Cut / Paste with internal clipboard + cut indicator
- [x] Delete with confirmation
- [x] Rename (`QInputDialog`)
- [x] New Folder (`QInputDialog`)
- [ ] Cross-device move fallback (M7)
- [ ] Conflict dialog: keep both / replace / skip (M8, PRD FM-04)
- [ ] Mirror to system `QClipboard` (`text/uri-list`)
- [ ] Move to trash instead of permanent delete (`QFile::moveToTrash`)
- [ ] Run operations off the GUI thread with progress and cancellation (PRD FM-05)

#### 2.4 Keyboard Shortcuts
- [ ] F2 rename · Delete · Ctrl+C/X/V · F5 refresh · Alt+←/→/↑ · Ctrl+L · Ctrl+H · Ctrl+F
- [ ] Use `QKeySequence::StandardKey` where it exists, for platform conventions

#### 2.5 Address Bar
- [ ] Editable path field (Figma *Field* component); syncs with `pathChanged`; Enter navigates
- [ ] Breadcrumbs (stretch)

#### 2.6 File Icons
- [ ] `QFileIconProvider` / `QIcon::fromTheme`; align UI glyphs with the Figma icon set

#### 2.7 Sidebar Enhancement
- [ ] Enum/`QVariant`-tagged items instead of string matching
- [ ] `QStandardPaths` for Desktop/Downloads/Documents
- [ ] `QStorageInfo` volumes
- [ ] Persisted bookmarks (`QSettings`) and drag-to-bookmark

#### 2.8 Search
- [ ] Ctrl+F live filter (`QSortFilterProxyModel`, chained with `CutStateProxyModel`)
- [ ] "No results" vs "access error" state panels (Figma *State panel*)

#### 2.9 Properties Dialog — partly done
- [x] Path, type, size, modified, octal permissions
- [ ] Created date; permissions toggle UI on Linux

#### 2.10 Undo / Redo
- [ ] `QUndoStack` with reversible copy/move/rename/delete (trash makes delete reversible)

#### 2.11 Theme Adapter (new — implements the design system)
- [ ] Generate QPalette + QSS from `docs/design/tokens.json` (Light/Dark, Comfortable/Compact)
- [ ] Follow-system / Light / Dark preference persisted in `QSettings` (PRD FM-06, FM-07)
- [ ] Bundle Roboto or verify fallbacks
- [ ] Visible focus distinct from selection; check contrast in the running app

#### 2.12 Tabs & Split View (PRD FM-02)
- [ ] Tabs per pane; optional second `FileView`; selection stays confined to its pane

---

### Phase 3 — Plugin Integration (not started)

#### 3.1 Wire PluginManager to startup
- [ ] App-level `PluginManager`; load from the platform plugin dir at startup; report loaded plugins

#### 3.2 ABI Versioning
- [ ] `virtual int apiVersion() const = 0`; reject incompatible plugins with a clear reason (PRD FM-08)

#### 3.3 Lifecycle
- [ ] `initialize(const PluginContext&)` / `shutdown()`; context gives current path, selection, config

#### 3.4 Metadata
- [ ] Read `metadata.json` at load time

#### 3.5 Plugin Manager UI
- [ ] Plugins panel using Figma *Plugin card* (enabled / disabled / incompatible)

#### 3.6 Plugin actions in the context menu
- [ ] "Plugins" submenu for applicable operations → `execute(op, selectedPaths)` → status feedback (PRD FM-09)

#### 3.7 Plugin previews & settings (PRD FM-10)
- [ ] Host preview surface; plugin settings using shared controls

#### 3.8 Documentation
- [ ] `PLUGIN_DEVELOPMENT.md`: ABI contract, versioning, trust model, tutorial based on `example_plugin`

---

### Phase 4 — Packaging & Release (not started)

#### 4.1 Application Identity
- [ ] Final name, semver version, app icon (`.ico`, `.icns`, PNG sizes), LICENSE

#### 4.2 CI/CD
- [ ] Ubuntu / Windows / macOS matrix; cache Qt + FetchContent deps; pin RapidCheck
- [ ] Artifacts on `main`; release workflow on `v*.*.*` tags

#### 4.3 Linux — AppImage (`linuxdeploy`), `.deb` (CPack), AUR `PKGBUILD`, `.desktop` + AppStream
#### 4.4 Windows — `windeployqt`, NSIS/WiX, manifest, `.rc` icon
#### 4.5 macOS — `macdeployqt`, `Info.plist`, `.dmg`, signing & notarization docs
#### 4.6 Release — `CHANGELOG.md`, tag v1.0.0, release notes

---

## Appendix: File Inventory

| Path | Purpose | Status |
|---|---|---|
| `app/main.cpp` | Entry point, stylesheet load | Working |
| `file_manager/core/file_system.cpp` | FileSystem | Working (cross-device move open) |
| `file_manager/core/plugin_manager.cpp` | Plugin loader | Working (not used by app) |
| `file_manager/gui/main_window.cpp` | Main window host | Working (M5, M6) |
| `file_manager/gui/mainwindow.ui` | Layout: sidebar, toolbar, menus, `FileView` | Working |
| `file_manager/gui/file_view.cpp` | Browsing widget; creates and connects the controllers | Working |
| `file_manager/gui/file_context_menu.cpp` | Builds the two right-click menus | Working |
| `file_manager/controllers/file_actions.cpp` | File actions with dialogs | Working |
| `file_manager/controllers/context_menu_controller.cpp` | Right-click decisions | Working |
| `file_manager/controllers/file_operation_queue.cpp` | Background copy/move jobs | Working |
| `file_manager/controllers/clipboard_manager.cpp` | Internal clipboard | Working |
| `file_manager/core/context_menu_action_state.cpp` | Menu enable rules | Working |
| `file_manager/core/file_creation.cpp`, `file_operations.cpp`, `navigation_history.cpp` | New files, delete/rename, back/forward history (no Qt) | Working |
| `file_manager/core/file_transfer.cpp` | Chunked copy engine: pause, cancel, conflicts (no Qt) | Working |
| `file_manager/gui/cut_state_proxy_model.cpp` | Cut-item dimming | Working |
| `file_manager/gui/properties_dialog.cpp` | Properties dialog | Working |
| `file_manager/utilities/error_handler.cpp` | Error handling | Working |
| `file_manager/utilities/logger.cpp` | File logger | Working |
| `include/core/plugin_interface.hpp` | Plugin ABI | Good (needs versioning) |
| `include/gui/*.hpp` | GUI headers (6) | Good |
| `plugins/basic_operations/src/*.cpp` | Copy / Move / Delete plugins | Working |
| `plugins/example_plugin/src/example_plugin.cpp` | `file_info` template plugin | Working |
| `resources/stylesheet.qss` | Light stylesheet (pre-design-system) | To be replaced by theme adapter |
| `resources/icons/*.svg` | 7 toolbar/UI icons | Partial |
| `docs/design/` | PRD, design system, tokens, preview, Figma builder | Complete (v0.1) |
| `tests/unit/`, `tests/integration/` | GoogleTest + RapidCheck | Working |
| `tests/*_Test/` | Legacy flag-gated suites | Candidate for removal |
| `.github/workflows/ci.yml` | Linux CI | Working |
| `structure/structure.txt` | Directory tree | Refreshed; candidate for removal |
| `test_log.txt` | Stray log output | Delete |
| `README.md` | Project docs | Updated 2026-12-09 |
| `HANDOFF.md` | Current status & next steps | New 2026-12-09 |

---

*Update this document at the start of each phase and after each significant feature lands.*
