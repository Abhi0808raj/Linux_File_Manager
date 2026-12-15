# CLAUDE.md

Notes for anyone (human or AI) changing this code. The product goals are in
[docs/design/PRD.md](docs/design/PRD.md); where work stands is in [HANDOFF.md](HANDOFF.md).

## Layers

- `fm_core` (`file_manager/core`, `include/core`) has no Qt. The `NoQtInCore` test fails the build if Qt appears there.
- `fm_controllers` may use Qt but never `include/gui`. The `NoGuiInControllers` test checks this.
- `gui` only draws and forwards input. Decisions belong in a controller or the core.
  Before adding code to `gui`, ask: could this be tested without creating a widget? If yes, it is not gui code.
  - Rules (rounding, picking a fallback, cleaning or expanding a path, naming) are pure core functions with tests.
    `gui` only turns their result into translated text.
  - Disk, settings, processes and mounted drives go through a controller, never straight from `gui`. This also keeps
    slow calls off the GUI thread.
  - A new file in `gui` defines a widget, delegate, model proxy or dialog. A namespace of free helper functions
    there belongs in core or a controller.
  - The `NoSystemInGui` test fails if `gui` includes `QFile`, `QDir`, `QSettings`, `QStorageInfo`, `QProcess`,
    `QStandardPaths`, `<filesystem>` and similar. Its baseline lists code written before the check; when you move
    that code out, delete its entry. Never add one.
- Nothing slow runs on the GUI thread. Disk work goes through `FileOperationQueue` (worker thread, progress, cancel).
  A slow disk or network share must never freeze the window.

## Keep the logic pure

Put the decision in a pure core function, with no disk, clock or Qt, and keep the code that touches the
system thin. Pure functions can be tested on any OS without fixtures.

- Pass time in as a parameter (`now`) instead of reading the clock. Speed and time-left can then be
  tested with made-up timestamps.
- Split batch work into *compute* (work out every result and report errors per item) and *apply* (do it).
  Example: bulk rename computes all new names and flags duplicates, clashes with other files and invalid
  names, then plans a safe order of renames so a swap (a→b, b→a) works.
- Keep spec formats (such as the freedesktop `.trashinfo` file) in pure functions with their own tests.

## File operations: rules

`core/file_transfer.cpp` and `FileOperationQueue` follow these rules. Keep them when you change that code:

- Never report a file as copied unless all of it arrived. Remove the partial file on failure or cancel.
- A move to another volume (`EXDEV`) is a copy, then deleting the source only if everything arrived.
- Replace moves the existing item to Trash first. It never deletes before the new item is in place.
- Dismissing a conflict dialog never means Replace.
- Copy a symlink as a link. Keep permissions and times.
- Cancelling is a normal result (`cancelled = true`), not an error. The summary counts what finished,
  what was skipped and what failed.

Open gaps against these rules (remove a line when it is fixed):

- `copyFile` writes under the final name while copying. A crash or power loss leaves a truncated file
  that looks complete. Fix: write to a hidden temp name in the same folder (`.name.part`), `fsync`,
  then `rename` into place.
- `FileSystem::move(..., overwrite = true)` deletes the destination *before* renaming. If the rename fails,
  the old item is lost. Nothing calls it with `true` today; do not start. Use `transfer::` for anything
  the user can replace.
- `copyFile` keeps permissions but not modified/access times (no `futimens`): every copy looks new.
- `ConflictInfo` has no sizes or modified times, so the dialog cannot show which copy is newer or bigger.
- There is no "keep both, under a name I choose". A name the user types that is already taken should get
  a number, never turn into a Replace.
- A file and a folder with the same name cannot replace each other. Offer only Skip and Keep both.

## Linux platform: check Qt first

Use the Qt feature when it does the job, and write platform code only for what it cannot do.

| Need | Use first | Only if that is not enough |
|---|---|---|
| Folder changes | `QFileSystemModel` (already watches) | inotify; group bursts of events, and past a few hundred names re-list the folder |
| Name sort ("file2" before "file10", locale order for CJK) | `QCollator` with `setNumericMode(true)` | — |
| Trash | `QFile::moveToTrash` (follows the freedesktop spec) | Own module for listing, restore and empty: `$XDG_DATA_HOME/Trash/{files,info}` |
| Mounted drives | `QStorageInfo::mountedVolumes()` | `/sys/class/block`, `/run/udev/data`, `/proc/self/mountinfo`; mount with `udisksctl` |
| "File is in use" | — | Read `/proc/*/fd`. Linux allows deleting an open file, so only *name* the program, never block |
| Desktop accent / dark mode | `QStyleHints::colorScheme()` | KDE `kdeglobals`, GNOME `gsettings`, pywal |

## Settings and user data

- If a settings file cannot be read, rename it to `<name>.corrupt-<time>` before writing defaults, so a
  save cannot wipe out what the user had.
- Tests and manual runs use a separate settings folder, never the developer's real one.
- A new setting is off by default (unless it fixes a bug) and has its own switch in Settings.
- Themes: the user-editable layer should be a small set of named colours per light/dark mode. A colour
  left out falls back to the default from `docs/design/tokens.json`.

## Performance

Measure before setting targets (PRD). Method: fixed test folders (empty, 1k, 10k, 100k files, a folder
of pictures), the median of 3 runs after a warm-up, named hardware, cold start and warm start reported
separately, and memory with the largest folder listed. Write the method down next to the numbers.

## Plugins

Native plugins run with the app's full trust (PRD). A separate approach is add-ons as separate programs
installed from a catalogue with a sha256 for each download: safer, but they cannot add actions inside
the file view. Decide plugin trust before shipping plugins to others.

## Working on a change

- One change per branch or PR. No unrelated refactoring, renaming or reformatting beside it.
- Find and name the cause before writing the fix.
- Add a test for logic that can break: parsing, sorting, naming, file operations.
- A test fails? Run it on a clean `main` first. If it fails there too, say so; do not skip or loosen it.
- Say what you did not try ("not run on a real window", "untested on macOS"). Passing tests are not proof
  that the feature works.
- Commit titles say what changed for the person using the app, in plain English, under 72 characters.
- Comments explain *why*, in one line where possible.
