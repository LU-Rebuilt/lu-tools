#include "window.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QSettings>
#include <QTimer>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    app.setOrganizationName("LU-Rebuilt");
    app.setApplicationName("LUTools");
    QString folder = QCoreApplication::applicationDirPath();
#ifdef Q_OS_MACOS
    folder = QDir::cleanPath(folder + "/../../..");  // out of LUTools.app/Contents/MacOS
#endif
    lu_tools::Window window(folder);
    window.show();
    const QSettings settings;
    if (settings.value("look_daily", true).toBool() && settings.value("looked").toDateTime().addDays(1) < QDateTime::currentDateTimeUtc()) QTimer::singleShot(300, &window, &lu_tools::Window::look);
    return app.exec();
}
