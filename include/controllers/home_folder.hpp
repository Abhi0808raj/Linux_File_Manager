#pragma once

#include <QDir>
#include <QString>

// Read here so the gui never asks the system for it.
inline QString homeFolder() { return QDir::homePath(); }
