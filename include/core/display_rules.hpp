#pragma once

#include <cstdint>
#include <filesystem>

namespace fs = std::filesystem;

// Rules behind sizes and folder names on screen. Plain C++17: no Qt, no I/O.
// The gui turns the result into localized, translated text.
namespace display {

// A size in decimal units (1 KB = 1000 bytes).
struct SizeParts {
    int unit;      // -1: bytes; 0..4: KB, MB, GB, TB, PB
    double value;  // in that unit; a whole number of bytes when unit is -1
    int decimals;  // 1 below 10 ("2.4 MB"), 0 from 10 up and when the decimal would be ".0"
};

// Negative sizes count as 0.
SizeParts sizeParts(std::int64_t bytes);

enum class FolderKind { Home, Root, Named };

struct FolderLabel {
    FolderKind kind;
    fs::path name;  // the folder's own name, for Named only
};

// "." and ".." resolved and a trailing slash ignored, as with QDir::cleanPath.
FolderLabel folderLabel(const fs::path& folder, const fs::path& home);

// The folder whose name goes before this one in "Parent / Folder"; empty when
// the folder is home or a root, which show their own name only.
fs::path placeParent(const fs::path& folder, const fs::path& home);

// Whether the left entry sorts before the right one in an ascending pass of
// the file list. columnOrder and nameOrder are <0, 0 or >0 as left compares
// to right on the sorted column and by name; name breaks ties. With
// foldersFirst, a folder beats a file in either direction: a descending
// sort asks the reverse question, so the answer flips with `descending`.
bool sortsBefore(bool leftIsDir, bool rightIsDir, int columnOrder, int nameOrder,
                 bool descending, bool foldersFirst);

// What the Size column sorts by. A folder has no size of its own, so it sorts
// below every file (-1) and folders stay together even with foldersFirst off.
std::int64_t sizeSortKey(bool isDir, std::int64_t bytes);

} // namespace display
