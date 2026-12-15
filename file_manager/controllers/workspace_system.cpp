#include "controllers/workspace_system.hpp"

#include <QSettings>

namespace {
const char* kShowHiddenKey = "view/showHiddenFiles";
} // namespace

namespace WorkspaceSystem {

bool showHiddenFiles()
{
    return QSettings().value(kShowHiddenKey, true).toBool();
}

void setShowHiddenFiles(bool show)
{
    QSettings().setValue(kShowHiddenKey, show);
}

} // namespace WorkspaceSystem
