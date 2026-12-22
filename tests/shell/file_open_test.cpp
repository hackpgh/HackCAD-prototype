// A .hackcad file that the system asks the app to open (R-APP-018 C4): the event macOS sends, and the argument elsewhere.
#include "file_open.h"

#include <QFileOpenEvent>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

} // namespace

class FileOpenTest : public QObject {
    Q_OBJECT
private slots:
    void theEventOpensTheFile() {
        QStringList opened;
        const FileOpenRequests requests([&opened](const QString &file) { opened.append(file); });
        QFileOpenEvent event(u"/projects/bracket.hackcad"_s);
        QVERIFY(QCoreApplication::sendEvent(QCoreApplication::instance(), &event));
        QCOMPARE(opened, QStringList{u"/projects/bracket.hackcad"_s});
        QEvent other(QEvent::User);
        QCoreApplication::sendEvent(QCoreApplication::instance(), &other);
        QCOMPARE(opened.size(), 1);
    }

    void theArgumentNamesTheFile() {
        QCOMPARE(FileOpenRequests::projectArgument({u"HackCAD"_s}), QString());
        QCOMPARE(FileOpenRequests::projectArgument({u"HackCAD"_s, u"--version"_s}), QString());
        QCOMPARE(FileOpenRequests::projectArgument({u"HackCAD"_s, u"notes.txt"_s}), QString());
        const auto file = FileOpenRequests::projectArgument({u"HackCAD"_s, u"bracket.HACKCAD"_s});
        QVERIFY(QFileInfo(file).isAbsolute());
        QCOMPARE(QFileInfo(file).fileName(), u"bracket.HACKCAD"_s);
    }
};

QTEST_MAIN(FileOpenTest)
#include "file_open_test.moc"
