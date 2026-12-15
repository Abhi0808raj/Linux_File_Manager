#pragma once

#include <QCollator>
#include <QModelIndex>

class QFileSystemModel;

// How the file list orders two entries of a QFileSystemModel. Reads the
// values the model already has; the rule itself is display::sortsBefore.
class FileOrder {
public:
    FileOrder();

    // Whether left goes before right in an ascending pass on left.column()
    // (0 Name, 1 Size, 2 Kind, 3 Modified). Names compare as QFileSystemModel
    // compares them: "file2" before "file10", case ignored.
    bool lessThan(const QFileSystemModel& model, const QModelIndex& left,
                  const QModelIndex& right, bool descending, bool foldersFirst) const;

    // <0, 0 or >0: names (and kinds) as the list orders them.
    int compareNames(const QString& left, const QString& right) const;

private:
    QCollator collator_;  // one for all comparisons: building one per pair is slow
};
