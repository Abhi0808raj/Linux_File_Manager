# Project Handoff — Qt C++ File Manager

> **As of:** 2026-12-10 · **Branch:** `main`
> **Repo:** https://github.com/Abhi0808raj/Linux_File_Manager
> **Design:** [Figma: File Manager](https://www.figma.com/design/qNyVuZx39G2xR9wX65e380/File-Manager?node-id=4-3) · local mirror in [`docs/design/`](docs/design/README.md)
> **Deeper detail:** [CodeBaseAnalysis.md](CodeBaseAnalysis.md) (full audit, bug list, roadmap) · [README.md](README.md) (build, usage, API)

---

## 1. Objective

Build an open-source, cross-platform (Linux, Windows, macOS) desktop file manager in **Qt 6 / C++17**. It should have:

- a plugin architecture, so third parties can add file actions, previews and settings;
- a neutral, dense desktop design (design system 0.4) with light/dark themes and comfortable/compact density;
- a single pane with tabs by default, and an optional split view.

Product requirements are FM-01…FM-12 in [`docs/design/PRD.md`](docs/design/PRD.md).

**Confirmed decisions (do not change without discussion):**
- Stay on Qt/C++. The design does not imply a framework migration.
- Design system 0.4: neutral surfaces, quiet selection and sparing accent, following rustyfiles' design language (decided 2026-12-16; replaces Material 3). Roboto for type.
- Default layout is a single pane with tabs; split view is opt-in.
- v0.1 plugins contribute actions, previews and settings only. They cannot replace the file view or the layout.
- `docs/design/tokens.json` is the token source of truth and is compiled into the app; Figma follows it.

---

## 2. Where things stand

| Area | State |
|---|---|
| **Phase 1 — Stability & tests** | ✅ Complete (May 2026) |
| **Design system 0.4** | 🟡 Tokens compiled into the app; Figma updated 2026-12-16 (v0.1 Sept 2026, 0.3 Dec 2026). Widgets not yet rebuilt to 0.4. The `docs/design` preview and Figma builder are still v0.1. |
| **Phase 2 — Core UX** | 🟡 About 35%. FileView and the context menu are done; file operations are mostly done. |
| **Phase 3 — Plugin integration** | ⬜ Not started. Plugins are built and tested but not loaded by the app. |
| **Phase 4 — Packaging & release** | ⬜ Not started. No LICENSE file. |
| **Overall to v1.0** | About 50% |

### What a user can do today
- Browse folders in a table view (with hidden files shown); sort and resize columns.
- Use Back, Forward, Up and Refresh, and the sidebar entries Home, Desktop, Downloads and Filesystem.
- Double-click to open a folder, or to open a file in its default app.
- Right-click to Open, Open With, Copy, Cut, Paste, Rename, Delete (with confirmation; permanent), create a New Folder, or view Properties.

### What landed since the last analysis (May → Dec 2026)
| Commit | Change |
|---|---|
| `d711cdc` | `FileView` extracted from `MainWindow` (model, table/list stack, history, signals) + RapidCheck property tests |
| `b525b7b` | Right-click menu + `ClipboardManager`, `CutStateProxyModel`, `ContextMenuActionState`, `PropertiesDialog` and their tests |
| `9392fea` | Design system v0.1 (`docs/design/`), Figma library, plus Windows portability fixes (`ERROR` macro, `S_ISLNK`/`S_ISSOCK`, `${CMAKE_DL_LIBS}`) |

### Work done in this handoff session (2026-12-09)
- Rewrote `README.md` to match the current code:
  - Qt 6 only (it previously claimed Qt 5.15+);
  - corrected clone/build/run/test commands;
  - feature list split into working vs. missing;
  - links to Figma and the design docs;
  - corrected API names (`getPluginByName`);
  - license claim removed because no LICENSE file exists.
- Updated `CodeBaseAnalysis.md` to revision `9392fea`: new modules, a design-system section, newly found bugs M5–M9 and m10–m15, revised scores and roadmap.
- Refreshed `structure/structure.txt`.
- Updated Figma links in `docs/design/*.md` from the old file name `Untitled` to `File-Manager`. Same file key, so the links work either way.
- **No application code was changed.**

---

## 3. Verification status (read before trusting anything above)

| Check | Result |
|---|---|
| Local build | ✅ **Passes on macOS** (2026-12-10). macOS 27.2.1 arm64, Apple clang 21.0.0, Qt 6.12.1 (Homebrew), CMake 4.5.1, Ninja, Debug. |
| Local tests | ✅ **146/146 pass on macOS** (2026-12-10, after the M5 and M6 fixes; 143/143 before them; `QT_QPA_PLATFORM=offscreen ctest`). The first run was 141/144: the plugin loader only accepted `.so` outside Windows, so it skipped the `.dylib` plugins on macOS (6 test cases in `PluginManagerTests` and `CopyPluginIntegration` failed). That is now fixed. The 144th entry, `test_workspace_NOT_BUILT`, was a stale build-folder entry and disappeared after a reconfigure. |
| Local tests, `refactor/qt-free-core` | ✅ **142/142 non-UI tests pass on macOS** (2026-12-15, `ctest -LE ui`), including the layer checks `NoQtInCore` and `NoGuiInControllers`. The 130 widget tests (label `ui`) were built but not run: they open windows. |
| Local build/tests on Linux and Windows | ❓ **Not run locally.** Linux is covered by CI only. |
| CI status | ❓ **Unknown.** The GitHub Actions results for recent commits have not been checked. |
| Figma file | ❓ **Not opened live.** The connected Figma account could not access file `qNyVuZx39G2xR9wX65e380`. All Figma facts come from the repo's own records (`docs/design/figma-state.json`, `figma-validation.json`, `validation.md`), which were written after a visual review on 2026-09-30. |
| Bugs M5–M9 | Found by **reading the code**; not reproduced at runtime. M5 (sidebar handler connected twice) follows from Qt's documented `connectSlotsByName` behaviour and the explicit `connect` at `main_window.cpp:76-77`. |
| Test count | 146 ctest entries (2026-12-10). |

**To re-verify:**
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build --parallel
cd build && ctest -LE ui --output-on-failure   # skips the widget tests that open windows
```
Still to do: check the latest Actions run at https://github.com/Abhi0808raj/Linux_File_Manager/actions.

---

## 4. Known open bugs (priority order)

| ID | Where | Problem | Suggested fix |
|---|---|---|---|
| ~~M5~~ | `file_manager/gui/main_window.cpp` | ~~The sidebar click handler was connected twice, so each click pushed two identical history entries.~~ | ✅ **Fixed 2026-12-10.** Slot renamed to `onSidebarItemClicked`; test `SidebarClickAddsOneHistoryEntry` (failed before the fix, passes after). |
| ~~M6~~ | `file_manager/gui/main_window.cpp` (File menu) | ~~New Folder, Copy, Paste and Delete in the menu bar did nothing.~~ | ✅ **Fixed 2026-12-10.** Connected to the `FileView` handlers (now public slots); the menu items are enabled from `FileView::currentActionState()` each time the menu opens. Tests `FileMenuStatesWithNoSelection` and `FileMenuCopyThenPasteCopiesFile`. Keyboard shortcuts are still to do (Phase 2.4); they will need the enabled state to update on selection change, not only when the menu opens. |
| **M7** | `file_manager/core/file_system.cpp:86-106` | `move()` uses `fs::rename`, which fails across devices or mounts. | On `std::errc::cross_device_link`, copy and then remove. |
| ~~M8~~ | `FileView::onPaste` | ~~Pasting where the name already exists fails, including paste into the same folder.~~ | ✅ **Fixed 2026-12-15.** Paste runs in the background (`FileOperationQueue`, `transfer::run`). A name conflict opens the Figma *Dialog → Conflict* (Cancel transfer / Skip / Keep both / Replace, apply to the rest); dismissing it cancels and never replaces; Replace moves the existing item to Trash. Pasting into the same folder saves "name (copy)". |
| **M9** | `FileView::onOpenWith` | Uses `xdg-open`, which is Linux-only and opens the default app instead of offering a choice. | Per-platform implementation; keep the typed-command prompt only as a fallback. |

Minor items m1–m15 are listed in [CodeBaseAnalysis.md §6](CodeBaseAnalysis.md#6-known-bugs--code-quality-issues). Quick wins:
- delete the committed `test_log.txt`;
- pin RapidCheck to a commit in `tests/CMakeLists.txt`;
- remove the stale "stub implementations" comments in `file_view.cpp`;
- add a LICENSE.

---

## 5. Recommended next steps

1. **Verify:** ✅ Done on macOS, 143/143 pass (see §3). Still to do: check CI.
2. ✅ **Fix M5 and M6,** each with a test. Done 2026-12-10. These are small, visible bugs.
3. **Phase 2.4, keyboard shortcuts:** F2, Del, Ctrl+C/X/V, F5, Alt+←/→/↑, Ctrl+H. Use `QKeySequence::StandardKey` where available.
4. **Phase 2.5, address bar:** a `QLineEdit` (Figma *Field*) synced with `FileView::pathChanged`; Enter navigates.
5. **Phase 2.11, theme adapter:** the loader exists. `file_manager/gui/theme.cpp` reads `docs/design/tokens.json` (compiled in) and builds the QPalette and QSS with Light/Dark and Comfortable/Compact. Still to do: rebuild the widgets to 0.4.
6. **M7 and trash for Delete** (`QFile::moveToTrash`). Copy and move already run off the GUI thread with progress, pause, cancel, per-file errors and retry (PRD FM-05; Figma *Progress*, *Toast* and the *File operations* screen 24:2235). Delete still runs on the GUI thread.
7. Then: sidebar rework (2.7), search (2.8), tabs and split view (2.12), and Phase 3 plugin wiring.

---

## 6. Key files to know

| File | Why it matters |
|---|---|
| `file_manager/gui/file_view.cpp` | The file list widget: model, table view, theme sizing, hidden files. Creates the controllers and connects them to its menus |
| `file_manager/controllers/file_actions.cpp` | Every file action with its dialogs: Open, Copy, Cut, Paste, Rename, Delete, New File/Folder, Properties |
| `file_manager/controllers/context_menu_controller.cpp` | Right-click: fixes the selection, picks the menu, sets which items are enabled |
| `file_manager/controllers/file_operation_queue.cpp` + `file_manager/core/file_transfer.cpp` | Background copy and move: worker thread, progress, pause, cancel, conflicts |
| `file_manager/gui/main_window.cpp` + `mainwindow.ui` | Host window: toolbar, sidebar, menus (bugs M5 and M6 are here) |
| `include/core/context_menu_action_state.hpp` | Pure rules for which menu items are enabled. Change these rules here and in its tests. |
| `cmake/CheckNoQtInCore.cmake`, `cmake/CheckNoGuiInControllers.cmake`, `cmake/CheckNoSystemInGui.cmake` | Layer checks run by ctest: no Qt in core, no gui headers in controllers, no disk/settings/system headers in gui (with a shrinking baseline) |
| `file_manager/core/file_system.cpp` | All disk operations (M7) |
| `include/core/plugin_interface.hpp` | Plugin ABI. Changing it breaks the bundled plugins; versioning is planned for Phase 3.2. |
| `tests/unit/test_file_view.cpp` | Uses the `FileViewTestAccess` friend class to read private history state |
| `docs/design/PRD.md`, `design-system.md`, `tokens.json` | What to build and how it should look |
| `docs/design/figma-state.json` | Exact Figma node IDs for every component and screen |

**Figma map:** page `4:3` *01 · Foundations & components* (frames `7:972` Foundations, `7:1021` Components). Page `8:325` *02 · Workspace patterns* (frames `8:326` light, `8:459` dark split, `8:625` plugins/settings, `8:671` operations/recovery).

---

## 7. Conventions and gotchas

- **Qt 6 only.** Widget tests carry the ctest label `ui` and open windows; run the rest with `ctest -LE ui`. Give any new widget test `PROPERTIES LABELS ui`.
- **Three layers, checked by ctest:** `gui` → `controllers` → `core`. Core has no Qt; controllers may use Qt but never `include/gui`; gui never includes disk, settings or system headers. See [CLAUDE.md](CLAUDE.md).
- **The first configure downloads GoogleTest and RapidCheck,** so it needs network access.
- **Plugins build to `build/plugins/`.** The plugin tests get this path from the `PLUGIN_BUILD_DIR` compile definition.
- **Errors go through `FM_INFO` / `FM_WARNING` / `FM_ERROR`,** never `std::cerr`. The log is `file_manager.log` in `QStandardPaths::AppDataLocation`; the logger has no Qt, so `app/main.cpp` sets that folder at startup (`Logger::setLogDirectory`).
- **New GUI logic follows the existing pattern:** put the decision in core (pure, like `ContextMenuActionState`) or a controller (like `ContextMenuController`) and test it there without windows. Keep widgets thin.
- **`FileView` capability signals (`canGo*Changed`) fire only when the value changes.** `MainWindow` therefore sets the initial disabled state itself.
- **Commit hygiene:** agent-tool configs (`.agent/`, `.kiro/`, `.codex/`, `.cursor/`, `.claude/`) are tracked. `.kiro/` is tracked even though `.gitignore` lists it. Decide which of these should stay before going public.

---

## 8. Open questions for the owner

1. Which license (MIT was previously claimed in the README, but no file exists)?
2. Should delete use the trash by default? (This is also an open question in the PRD.)
3. Should the legacy `tests/*_Test/` suites and `structure/structure.txt` be removed?
4. Which OS versions should be supported, and which distribution formats come first (AppImage vs. `.deb`)?
5. Should the Figma library be published as a team library?
