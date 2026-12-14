/**
 * @file
 * Starts the desktop app.
 */
#include "project.h"
#include "restore_dialog.h"
#include "settings.h"
#include "start_window.h"
#include "theme.h"

#include "hackcad/hc_api.h"

#include <QApplication>
#include <QStandardPaths>

int main(int argc, char *argv[]) {
    QApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings); // only the 3D view has a window of its own
    QApplication app(argc, argv);
    QApplication::setApplicationName(QString::fromUtf8(hc_app_name())); // also names the folder for its data
    followSystemTheme();
    Project project(Project::Recovery{QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) +
                                      QStringLiteral("/recovery")});
    Settings settings(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + QStringLiteral("/settings.ini"));
    StartWindow window(project, settings);
    window.show();
    offerRecovery(project, &window);
    return app.exec();
}
