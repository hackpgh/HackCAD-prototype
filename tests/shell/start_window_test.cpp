// The starting window, checked without a display (QT_QPA_PLATFORM=offscreen is set by ctest).
#include "start_window.h"

#include <QLabel>
#include <QtTest>

class StartWindowTest : public QObject {
    Q_OBJECT
private slots:
    void showsTheNameTheCoreGives() {
        Project project;
        StartWindow window(project);
        QCOMPARE(window.windowTitle(), QStringLiteral("HackCAD"));
        const auto *name = window.findChild<QLabel *>(QStringLiteral("appName"));
        QVERIFY(name != nullptr);
        QCOMPARE(name->text(), QStringLiteral("HackCAD"));
    }
};

QTEST_MAIN(StartWindowTest)
#include "start_window_test.moc"
