/**
 * @file
 * Starts the desktop app.
 */
#include "start_window.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    StartWindow window;
    window.show();
    return app.exec();
}
