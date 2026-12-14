#include <gtest/gtest.h>

#include "controllers/path_conversion.hpp"

// "café é.txt" with precomposed é (U+00E9), as a user types it.
TEST(PathConversion, NonAsciiNameRoundTripsUnchanged)
{
    const QByteArray typed("caf\xC3\xA9 \xC3\xA9.txt");
    const QString name = QString::fromUtf8(typed);

    EXPECT_EQ(toQString(toPath(name)), name);
    // Same bytes QFile/QDir use, so core and Qt name the file the same way.
    EXPECT_EQ(toPath(name).string(), QFile::encodeName(name).toStdString());
#ifndef Q_OS_DARWIN
    EXPECT_EQ(toPath(name).string(), typed.toStdString());
#endif
}
