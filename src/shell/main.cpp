/**
 * @file
 * Starts the desktop app.
 */
#include "project.h"
#include "start_window.h"
#include "theme.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    followSystemTheme();
    Project project;
    StartWindow window(project);
    window.show();
    return app.exec();
}
