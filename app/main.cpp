#include <QApplication>
#include "gui/main_window.hpp"
#include "gui/theme.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    // Set application properties (QSettings uses these for the theme choice)
    app.setApplicationName("File Manager");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("Abhi0808raj");

    // Style, palette, font and stylesheet all come from the design tokens.
    Theme& theme = Theme::instance();
    theme.restoreSettings();
    theme.apply(app);
    QObject::connect(&theme, &Theme::changed, &app, [&theme, &app] {
        theme.apply(app);
        theme.saveSettings();
    });

    MainWindow mainWin;
    mainWin.resize(1200, 800);
    mainWin.show();

    return app.exec();
}
