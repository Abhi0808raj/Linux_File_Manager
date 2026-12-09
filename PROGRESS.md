# Project Progress Log

How this file manager was built, stage by stage, from the commit history. For the current task list, see [HANDOFF.md](HANDOFF.md). For the full audit and roadmap, see [CodeBaseAnalysis.md](CodeBaseAnalysis.md).

> **Last updated:** 2026-12-09 · **Covers:** `77380f2` (2025-06-19) → `6f0422e` (2026-12-09), 70 commits

---

## Timeline at a glance

| Stage | Dates | What it delivered |
|---|---|---|
| 1. Skeleton and utilities | 19–21 Jun 2025 | Folder layout, CMake, Logger, ErrorHandler |
| 2. Core engine | 22–23 Jun 2025 | `FileSystem` operations, plugin interface, `PluginManager` |
| 3. Cleanup, plugins, first tests | 24–26 Jun 2025 | Copy, move and delete plugins, `example_plugin`, hand-written tests |
| 4. First GUI | 26 Jun – 2 Aug 2025 | First Qt window, `mainwindow.ui`, README |
| *Gap* | Aug 2025 – Feb 2026 | No commits |
| 5. GUI restyle | 16 Feb 2026 | New layout, SVG icons, `stylesheet.qss` |
| 6. Phase 1: stability and tests | 19–22 May 2026 | Audit, bug fixes, logging overhaul, GoogleTest, CI |
| 7. Phase 2 begins | 25 May 2026 | `FileView` refactor, right-click context menu |
| 8. Design system | 30 Sep – 9 Dec 2026 | PRD, tokens, Figma library v0.1 → v0.3, docs refresh |

---

## Stage 1: Skeleton and utilities (19–21 Jun 2025)

**Commits:** `77380f2` Initial Commit, `e5da1c3` Begin

- Laid out the folders first: `app/`, `file_manager/{core,gui,utilities}/`, `plugins/`, `tests/` and `cmake/`, with the plan in `structure/structure.txt`. Every file was an empty placeholder except `logger.hpp`.
- Moved the headers into a separate `include/` tree.
- Wrote the first `CMakeLists.txt` and `app/main.cpp`, and completed `error_handler.hpp` and `logger.hpp`.

**Outcome:** the architecture was planned and the logging and error-handling utilities existed. Nothing ran yet.

## Stage 2: Core engine (22–23 Jun 2025)

**Commits:** `3f112d5` → `478c7c2`

- `include/core/plugin_interface.hpp`: the contract every plugin implements.
- `file_manager/core/file_system.cpp`: create, remove, copy, move and other disk operations.
- `file_manager/core/plugin_manager.cpp`: loads plugin shared libraries at runtime. The commit was marked "Buggy! Testing Required".

**Outcome:** the non-GUI core: a file-operations layer and a runtime plugin loader.

## Stage 3: Cleanup, plugins and first tests (24–26 Jun 2025)

**Commits:** `a7a46fc` → `cf00e1e`

- Split `error_handler` and `logger` into `.hpp` and `.cpp` files.
- `2e9293d`: added the first real plugins:
  - `basic_operations`: copy, delete and move;
  - `example_plugin`.

  Each plugin has its own `metadata.json`.
- `05a14d4`: added stand-alone test programs in `tests/*_Test/` for ErrorHandler, Logger, FileSystem and PluginManager. These do not use a test framework.

**Outcome:** the core and the plugins compiled, with basic checks that they worked.

## Stage 4: First GUI (26 Jun – 2 Aug 2025)

**Commits:** `862c4f4` "Gui Works finally!!! Only beginning", `65388ca`, `2c73bdd`, `7667de8`

- First Qt window: `MainWindow` and a stub `FileView`.
- Wrote a full README (378 lines).
- Added the Qt Designer layout `mainwindow.ui` and expanded `main_window.cpp`.

**Outcome:** a window that opened.

## Stage 5: GUI restyle (16 Feb 2026)

**Commit:** `4b0702b`

- Rebuilt `mainwindow.ui`.
- Added SVG icons (back, forward, up, refresh, folder, search) through `resources/resources.qrc`.
- Added `resources/stylesheet.qss` (about 300 lines).
- Removed the CLion `.idea/` files from the repo.

**Outcome:** the app started to look like a file manager, with a toolbar, a sidebar and a file list.

## Stage 6: Phase 1, stability and tests (19–22 May 2026)

**Commits:** `aab5250` → `ecd55c1` (about 30 commits)

1. **Audit:** added `CodeBaseAnalysis.md`, with a bug list and a phased roadmap.
2. **Bug fixes:**
   - `plugin_manager` and `error_handler`;
   - recursive copy in `file_system.cpp`;
   - logger timestamps;
   - a new `INFO` level;
   - the `PluginConfig.cmake` include path.
3. **Logging overhaul:**
   - the Logger is injected into ErrorHandler;
   - log files go to the OS AppData folder (`QStandardPaths`);
   - file operations log through `FM_INFO`, `FM_WARNING` and `FM_ERROR`.
4. **Testing:**
   - GoogleTest through FetchContent, with `ctest`;
   - unit tests for FileSystem, ErrorHandler, Logger and PluginManager;
   - an end-to-end integration test for `copy_plugin`.
5. **CI:** a GitHub Actions workflow builds and tests on Ubuntu 22.04 (`.github/workflows/ci.yml`).
6. Filled in `example_plugin` with working code.

**Outcome:** Phase 1 complete. The core is tested and checked in CI.

## Stage 7: Phase 2 begins (25 May 2026)

**Commits:** `d82a942`, `d711cdc`, `b525b7b`

- **`d711cdc`, FileView refactor:** moved the browsing logic out of `MainWindow` into a separate `FileView` widget. It holds:
  - the `QFileSystemModel`;
  - the table and list views;
  - the back/forward history;
  - the navigation signals.

  `MainWindow` now only connects the toolbar and sidebar to `FileView`. The commit also added RapidCheck property-based tests.
- **`b525b7b`, right-click context menu (+3,000 lines):** Open, Open With, Copy, Cut, Paste, Rename, Delete, New Folder and Properties. Supporting classes:
  - `ClipboardManager`;
  - `CutStateProxyModel` (shows cut items greyed out);
  - `ContextMenuActionState` (decides which menu items are enabled);
  - `PropertiesDialog`.

  Each class has unit tests, and there are about 1,000 lines of integration tests.

**Outcome:** you can manage files in the app.

## Stage 8: Design system (30 Sep – 9 Dec 2026)

**Commits:** `9392fea`, `a704799`, `0fe2f36`, `9e8106f`, merged as PR #1 (`6f0422e`)

- **v0.1 (Sep), `docs/design/`:**
  - `PRD.md` (requirements FM-01…FM-12);
  - a Material 3–based `design-system.md`;
  - `tokens.json`;
  - a contrast report;
  - a Figma library and a Figma builder plugin.

  The same commit also fixed Windows portability issues.
- **Docs refresh (Dec):**
  - README and `CodeBaseAnalysis.md` updated to match the code;
  - `HANDOFF.md` added.
- **v0.3 (Dec):** the design docs now match the reworked Figma file:
  - Light/Dark as variable modes;
  - 27 component sets, 215 variants and 102 variables;
  - all 21 contrast pairs pass.

**Outcome:** the design is complete, but it is **not yet applied to the Qt app**. `docs/design/index.html` and the Figma builder still produce v0.1.

---

## Where things stand (2026-12-09)

| Area | Status |
|---|---|
| Phase 1: Stability and tests | Done |
| Design system 0.3 | Done in Figma and docs. Not applied to the app |
| Phase 2: Core UX | About 35% (FileView and context menu done) |
| Phase 3: Plugin integration | Not started. Plugins are built and tested but the app does not load them |
| Phase 4: Packaging and release | Not started. There is no LICENSE file |
| **Overall to v1.0** | **About 50%** |

**What a user can do today:**
- browse folders, with Back, Forward, Up and Refresh;
- use the sidebar shortcuts (Home, Desktop, Downloads, Filesystem);
- double-click to open a folder or file;
- use the full right-click menu.

**Verification (2026-12-10):** the app builds on macOS and all tests pass (146 after the M5 and M6 fixes), after a fix that lets the plugin loader find `.dylib` plugins on macOS. CI results for the latest commits have not been checked. See [HANDOFF.md §3](HANDOFF.md#3-verification-status-read-before-trusting-anything-above).

**Open bugs:** M7–M9 in [HANDOFF.md §4](HANDOFF.md#4-known-open-bugs-priority-order). M5 (duplicate history entry on each sidebar click) and M6 (File menu items did nothing) were fixed on 2026-12-10. The open ones are:
- moves that fail between drives;
- paste that fails when the name already exists;
- "Open With" that only works on Linux.

## Next milestones

1. ~~Build the app and run `ctest`; record the results.~~ Done on macOS, 2026-12-10 (143/143). Check CI.
2. ~~Fix M5 and M6, each with a test.~~ Done 2026-12-10.
3. Add keyboard shortcuts (Phase 2.4).
4. Add an address bar (Phase 2.5).
5. Add a theme adapter that turns `tokens.json` into Qt styling (Phase 2.11). This is the step that brings the design into the app.
6. Add trash support, a paste-conflict dialog, and background file operations with progress.
7. Add sidebar rework, search, tabs and split view, then connect the plugins to the app (Phase 3).

---

## Keeping this log current

When a meaningful piece of work lands:
- add a stage, or extend the latest one, with the commit range, what changed and the outcome;
- update the timeline table, the "Last updated" line and "Where things stand".

To list the commits since this log was last updated:

```bash
git log --reverse --date=short --format='%h | %ad | %s' 6f0422e..HEAD
```
