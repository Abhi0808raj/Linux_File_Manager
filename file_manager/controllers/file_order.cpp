#include "controllers/file_order.hpp"

#include <QFileSystemModel>

#include "core/display_rules.hpp"

namespace {
template <typename T>
int threeWay(const T& a, const T& b)
{
    return a < b ? -1 : (b < a ? 1 : 0);
}
} // namespace

FileOrder::FileOrder()
{
    collator_.setNumericMode(true);
    collator_.setCaseSensitivity(Qt::CaseInsensitive);
}

bool FileOrder::lessThan(const QFileSystemModel& model, const QModelIndex& left,
                         const QModelIndex& right, bool descending, bool foldersFirst) const
{
    int columnOrder = 0;
    switch (left.column()) {
    case 1:
        columnOrder = threeWay(display::sizeSortKey(model.isDir(left), model.size(left)),
                               display::sizeSortKey(model.isDir(right), model.size(right)));
        break;
    case 2: columnOrder = compareNames(model.type(left), model.type(right)); break;
    case 3: columnOrder = threeWay(model.lastModified(left), model.lastModified(right)); break;
    default: columnOrder = compareNames(model.fileName(left), model.fileName(right)); break;
    }
    // Name only when needed: it is the costly part on big folders.
    const int nameOrder = columnOrder == 0 && left.column() != 0
        ? compareNames(model.fileName(left), model.fileName(right)) : 0;
    return display::sortsBefore(model.isDir(left), model.isDir(right), columnOrder, nameOrder,
                                descending, foldersFirst);
}

int FileOrder::compareNames(const QString& left, const QString& right) const
{
    return collator_.compare(left, right);
}
