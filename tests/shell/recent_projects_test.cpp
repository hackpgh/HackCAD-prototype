// The last projects, templates and dropped files on the start screen (SCR-SHELL-01 E6, E8, S4, I4): R-APP-015 TC-1 to TC-3.
#include "graphics.h"
#include "left_behind.h"
#include "pictures.h"
#include "start_recent.h"
#include "start_screen.h"
#include "start_window.h"

#include <QAction>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QPushButton>
#include <QRadioButton>
#include <QTemporaryDir>
#include <QThread>
#include <QUrl>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

// The app as it starts, for a member whose settings are in this file.
struct App {
    explicit App(const QString &file = {}) : settings(file) { window.show(); }
    Project project;
    Settings settings;
    StartWindow window{project, settings};
    StartScreen &screen = window.startScreen();

    template <typename Widget = QWidget> Widget *find(const QString &name) const { return screen.findChild<Widget *>(name); }
    // The names on the rows of the list, the first first.
    QStringList names() const {
        QStringList names;
        for (int number = 1; auto *row = find(u"recent-%1"_s.arg(number)); ++number)
            names << row->property("projectName").toString();
        return names;
    }
    // The setting of this name, as {id, formula}.
    QJsonObject setting(const QString &name) const {
        const auto view = QJsonDocument::fromJson(project.query(u"parameters"_s).value_or(QByteArray())).object();
        for (const auto &one : view["parameters"_L1].toArray())
            if (one.toObject()["name"_L1].toString() == name)
                return one.toObject();
        return {};
    }
    QString formula(const QString &name) const { return setting(name)["formula"_L1].toString(); }
};

// A project file that opens.
bool saveProject(const QString &path) {
    Project project;
    return runCommand(project, "create_part", R"({"name":"Shelf"})") && project.save(path);
}

QWidget *recentRow(const App &app, int number) { return app.find(u"recent-%1"_s.arg(number)); }
template <typename Widget> Widget *inRow(const App &app, int number, const QString &name) {
    auto *row = recentRow(app, number);
    return row ? row->findChild<Widget *>(name) : nullptr;
}

} // namespace

class RecentProjectsTest : public QObject {
    Q_OBJECT
private slots:
    void theLastTen();
    void missingFilesAndSlowDrives();
    void removeFromList();
    void aSavedProjectHasAThumbnail();
    void templatesAndDroppedFiles();
};

// TC-1: newest first, one file once however it was reached, and of this member only.
void RecentProjectsTest::theLastTen() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QVERIFY(QDir(folder.path()).mkpath(u"projects/inner"_s));
    const QDir projects(folder.filePath(u"projects"_s));
    const QStringList newestFirst{u"p5"_s, u"p11"_s, u"p10"_s, u"p9"_s, u"p8"_s, u"p7"_s, u"p6"_s, u"p4"_s, u"p3"_s, u"p2"_s};
    {
        App app(folder.filePath(u"member.ini"_s));
        const QDateTime start(QDate(2026, 3, 1), QTime(9, 0));
        for (int i = 1; i <= 11; ++i) {
            const auto path = projects.filePath(u"p%1.hackcad"_s.arg(i));
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            app.settings.addRecent(path, start.addSecs(i * 60));
        }
        // p5 again, through another way to the same file: a link to the folder where links can be made, a detour otherwise.
        auto other = projects.filePath(u"inner/../p5.hackcad"_s);
        if (QFile::link(projects.path(), folder.filePath(u"link"_s)))
            other = folder.filePath(u"link/p5.hackcad"_s);
        app.settings.addRecent(other, start.addSecs(20 * 60));
        QApplication::processEvents();
        QCOMPARE(app.names(), newestFirst);
        auto *menu = app.window.findChild<QMenu *>(u"fileRecent"_s);
        QVERIFY(menu);
        QStringList inMenu;
        for (const auto *action : menu->actions())
            if (action->objectName().startsWith(u"fileRecent-"_s))
                inMenu << action->property("projectName").toString();
        QCOMPARE(inMenu, newestFirst);
        // C1: the menu too has the folder and the date of each.
        const auto first = menu->actions().first()->text();
        QVERIFY2(first.startsWith(u"&1 p5 — "_s) && first.contains(u"projects"_s), qPrintable(first));
        QVERIFY2(first.endsWith(whenItWas(start.addSecs(20 * 60), QDateTime::currentDateTime())), qPrintable(first));
    }
    App another(folder.filePath(u"another member.ini"_s));
    QVERIFY(another.settings.recent().isEmpty());
    QVERIFY(another.find<QLabel>(u"noProjects"_s));
    App again(folder.filePath(u"member.ini"_s)); // the same member later
    QCOMPARE(again.names(), newestFirst);
}

// TC-2: the screen does not wait for a slow folder; a deleted file says so; Locate… finds the moved one and corrects the entry.
void RecentProjectsTest::missingFilesAndSlowDrives() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QVERIFY(QDir(folder.path()).mkpath(u"slow"_s) && QDir(folder.path()).mkpath(u"moved"_s));
    const auto slow = folder.filePath(u"slow/far away.hackcad"_s), gone = folder.filePath(u"lamp.hackcad"_s),
               moved = folder.filePath(u"moved/lamp.hackcad"_s);
    QVERIFY(saveProject(slow));
    QVERIFY(saveProject(moved));
    const auto slowFolder = QFileInfo(folder.filePath(u"slow"_s)).canonicalFilePath();
    App app;
    app.screen.recentLooks().setLayer([slowFolder](const QString &path, const JobToken &token) {
        if (path.startsWith(slowFolder)) // a network drive that answers after 10 s
            for (int i = 0; i < 200 && !token.isCancelled(); ++i)
                QThread::msleep(50);
        return lookAt(path, {});
    });
    QElapsedTimer clock;
    clock.start();
    app.settings.addRecent(slow);
    app.settings.addRecent(gone);
    QApplication::processEvents();
    QVERIFY2(clock.elapsed() < 1000, qPrintable(QString::number(clock.elapsed())));
    app.find<QAbstractButton>(u"type-woodworking"_s)->click(); // usable
    QVERIFY(app.find<QPushButton>(u"SCR-SHELL-01.E5"_s)->isEnabled());
    QTRY_VERIFY_WITH_TIMEOUT(inRow<QPushButton>(app, 1, u"locate"_s), 1000);
    QVERIFY(clock.elapsed() < 1500);
    auto *missing = recentRow(app, 1);
    QVERIFY(missing->findChild<QLabel *>(u"fileNotFound"_s));
    QCOMPARE(missing->findChild<QLabel *>(u"fileNotFound"_s)->text(), u"File not found"_s);
    QVERIFY(missing->findChild<QPushButton *>(u"forget"_s));
    auto *distant = recentRow(app, 2);
    QCOMPARE(distant->property("projectName").toString(), u"far away"_s);
    QVERIFY(distant->findChild<Picture *>()->isBlank()); // no thumbnail until the folder answers
    QVERIFY(!distant->findChild<QPushButton *>(u"locate"_s));

    app.window.files().askWhatToOpen = [moved](const QString &) { return moved; };
    missing->findChild<QPushButton *>(u"locate"_s)->click();
    QTRY_COMPARE(app.window.windowTitle(), u"lamp — HackCAD"_s);
    QCOMPARE(app.settings.recent().size(), 2);
    QCOMPARE(app.settings.recent().first().path, QFileInfo(moved).canonicalFilePath());
    QCOMPARE(QFileInfo(app.settings.recent().last().path).fileName(), u"far away.hackcad"_s);
}

// S4: "Remove from list" takes the entry out, and nothing else.
void RecentProjectsTest::removeFromList() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const auto kept = folder.filePath(u"kept.hackcad"_s);
    QVERIFY(saveProject(kept));
    App app;
    app.settings.addRecent(kept);
    app.settings.addRecent(folder.filePath(u"gone.hackcad"_s));
    QTRY_VERIFY(inRow<QPushButton>(app, 1, u"forget"_s));
    inRow<QPushButton>(app, 1, u"forget"_s)->click();
    QTRY_COMPARE(app.names(), QStringList{u"kept"_s});
    QVERIFY(QFileInfo::exists(kept));
}

// C1: the row of a project that was saved shows a picture of it.
void RecentProjectsTest::aSavedProjectHasAThumbnail() {
    if (const auto missing = missingGraphics(); !missing.isEmpty() && !graphicsRequired())
        QSKIP(qPrintable(missing));
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    App app(folder.filePath(u"member.ini"_s));
    app.find<QAbstractButton>(u"type-print3d"_s)->click();
    app.find<QPushButton>(u"SCR-SHELL-01.E5"_s)->click();
    QTRY_VERIFY(!app.project.isClosed());
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Shelf"})"));
    const auto path = folder.filePath(u"shelf.hackcad"_s);
    app.window.files().askWhereToSave = [path](const QString &) { return path; };
    QVERIFY(app.window.files().save());
    const auto thumbnail = thumbnailFile(app.settings.thumbnailFolder(), QFileInfo(path).canonicalFilePath());
    QVERIFY(!thumbnail.isEmpty());
    QTRY_VERIFY(QFileInfo::exists(thumbnail));
    QVERIFY(!QImage(thumbnail).isNull());
    QVERIFY(app.window.files().close());
    QTRY_VERIFY(inRow<Picture>(app, 1, {}) && inRow<Picture>(app, 1, {})->hasImage());
    const auto *entry = app.window.findChild<QAction *>(u"fileRecent-1"_s);
    QVERIFY(entry && !entry->icon().isNull() && entry->isIconVisibleInMenu());
}

// TC-3: a template makes a new, unsaved project and stays as it is; a dropped file opens.
void RecentProjectsTest::templatesAndDroppedFiles() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const auto dropped = folder.filePath(u"dropped.hackcad"_s);
    QVERIFY(saveProject(dropped));
    App app;
    QVERIFY(!app.find<QAbstractButton>(u"template-box"_s)->isEnabled()); // nothing chosen yet
    app.find<QAbstractButton>(u"type-woodworking"_s)->click();
    for (const auto *name : {"box", "enclosure", "bracket", "bookshelf"}) {
        auto *card = app.find<QAbstractButton>(u"template-"_s + QLatin1StringView(name));
        QVERIFY2(card, name);
        QVERIFY2(card->isEnabled(), name);
    }
    app.find<QLineEdit>(u"projectName"_s)->setText(u"crate"_s);
    app.find<QRadioButton>(u"unitsInches"_s)->click();
    app.find<QAbstractButton>(u"template-box"_s)->click();
    QTRY_COMPARE(app.window.windowTitle(), u"crate — HackCAD"_s);
    QVERIFY(app.project.path().isEmpty());
    QVERIFY(app.project.units().id.startsWith(u"in"_s));
    QCOMPARE(app.project.type(), u"woodworking"_s);
    QVERIFY(!app.project.parts().isEmpty());
    const auto width = app.formula(u"width"_s);
    QVERIFY2(width.contains(u"in"_s), qPrintable(width));
    const auto id = app.setting(u"width"_s)["id"_L1].toString().toUtf8();
    QVERIFY(runCommand(app.project, "edit_parameter", R"({"parameter":")" + id + R"(","formula":"9 in"})"));
    QCOMPARE(app.formula(u"width"_s), u"9 in"_s);
    app.project.close(); // without saving
    QTRY_VERIFY(app.screen.isVisible());
    app.find<QAbstractButton>(u"type-woodworking"_s)->click();
    app.find<QRadioButton>(u"unitsInches"_s)->click();
    app.find<QAbstractButton>(u"template-box"_s)->click();
    QTRY_VERIFY(!app.project.isClosed());
    QTRY_COMPARE(app.formula(u"width"_s), width);
    app.project.close();
    QTRY_VERIFY(app.screen.isVisible());

    const QPointF at(50, 50);
    QMimeData text;
    text.setText(u"not a project"_s);
    QDragEnterEvent other(at, Qt::CopyAction, &text, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&app.screen, &other);
    QVERIFY(!other.isAccepted());

    QMimeData data;
    data.setUrls({QUrl::fromLocalFile(dropped)});
    QDragEnterEvent enter(at, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&app.screen, &enter);
    QVERIFY(enter.isAccepted());
    QDropEvent drop(at, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(&app.screen, &drop);
    QTRY_COMPARE(app.window.windowTitle(), u"dropped — HackCAD"_s);
}

QTEST_MAIN(RecentProjectsTest)
#include "recent_projects_test.moc"
