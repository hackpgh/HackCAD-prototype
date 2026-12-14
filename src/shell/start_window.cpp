#include "start_window.h"

#include "hackcad/hc_api.h"

#include <QLabel>

StartWindow::StartWindow(QWidget *parent) : QMainWindow(parent) {
    const QString appName = QString::fromUtf8(hc_app_name());
    setObjectName(QStringLiteral("startWindow"));
    setWindowTitle(appName);

    auto *name = new QLabel(appName, this);
    name->setObjectName(QStringLiteral("appName"));
    name->setAccessibleName(appName);
    setCentralWidget(name);
    resize(640, 400);
}
