// Saving, opening and closing without losing work: R-APP-011 TC-1 to TC-3, R-APP-006.C4, R-TYPE-002 TC-3, R-VIEW-001.C6.
#include "dialogs.h"
#include "left_behind.h"
#include "start_screen.h"
#include "start_window.h"
#include "workspace_frame.h"

#include <QAction>
#include <QFileInfo>
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

QByteArray bytes(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// The app with one window.
struct App {
    Project project;
    Settings settings;
    StartWindow window;
    QStringList suggested; // what the dialogs for a file began with
    QStringList chosen;    // what they answer; nothing left is Cancel

    explicit App(const Project::Recovery &recovery, const QString &settingsFile = {})
        : project(recovery), settings(settingsFile), window(project, settings) {
        const auto choose = [this](const QString &from) {
            suggested << from;
            return chosen.isEmpty() ? QString() : chosen.takeFirst();
        };
        window.files().askWhereToSave = choose;
        window.files().askWhatToOpen = choose;
        window.show();
    }
    void newProject(const QString &name = u"cube"_s) {
        QVERIFY(window.files().create({u"print3d"_s, name, {}, {}}));
        QVERIFY(runCommand(project, "create_part", R"({"name":"Cube"})"));
        QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":10})"));
    }
    void press(const char *action) { window.findChild<QAction *>(QLatin1StringView(action))->trigger(); }
    QString state() const { return window.findChild<QLabel *>(u"saveState"_s)->text(); }
};

} // namespace

class ProjectFilesTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void savesAndShowsIt();
    void closingAsksFirst();
    void neverSavedAndCancelled();
    void aSaveThatFailsOffersAnotherPlace();
    void readOnlyFiles();
    void addsTheEnding();
    void openingAnother();
    void whatCannotBeOpened();
    void newerFiles();
    void aRestoredProject();
    void aTypeFromTheSpace();

private:
    Project::Recovery recovery() const { return {path(u"recovery"_s)}; }
    QString path(const QString &name) const { return m_folder->filePath(name); }
    int kept() const { return int(QDir(recovery().folder).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size()); }
    std::unique_ptr<QTemporaryDir> m_folder;
};

void ProjectFilesTest::init() {
    m_folder = std::make_unique<QTemporaryDir>(QDir::tempPath() + u"/hackcad Köln XXXXXX"_s);
    QVERIFY(m_folder->isValid());
}

// R-APP-011 TC-1; status_bar_test has its selection.
void ProjectFilesTest::savesAndShowsIt() {
    App app(recovery());
    app.newProject();
    QCOMPARE(app.state(), u"Unsaved changes"_s);
    QCOMPARE(app.window.findChild<QAbstractButton *>(u"SCR-SHELL-04.E2"_s)->text(), u"mm · 0.01"_s);
    app.chosen << path(u"cube.hackcad"_s);
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    QTest::keyClick(&app.window, Qt::Key_S, Qt::ControlModifier); // Cmd on macOS
    QCOMPARE(app.suggested.size(), 1);
    QCOMPARE(QFileInfo(app.suggested.first()).fileName(), u"cube.hackcad"_s);
    QCOMPARE(app.state(), u"Saved"_s);
    QCOMPARE(kept(), 0); // the work is in the file now
    QCOMPARE(app.settings.recent().first().path, QFileInfo(path(u"cube.hackcad"_s)).canonicalFilePath());

    QVERIFY(runCommand(app.project, "edit_extrude", R"({"feature":"extrude-1","distance":12})"));
    QCOMPARE(app.state(), u"Unsaved changes"_s);
    QTest::keyClick(&app.window, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(app.state(), u"Saved"_s);

    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Lid"})"));
    QTest::keyClick(&app.window, Qt::Key_S, Qt::ControlModifier);
    QCOMPARE(app.suggested.size(), 1); // it has a file, so nothing is asked
    QCOMPARE(app.state(), u"Saved"_s);

    app.chosen << path(u"second.hackcad"_s);
    QTest::keyClick(&app.window, Qt::Key_S, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(QFileInfo(app.suggested.last()).fileName(), u"cube.hackcad"_s);
    QCOMPARE(app.window.windowTitle(), u"second — HackCAD"_s);
}

// R-APP-011 TC-2
void ProjectFilesTest::closingAsksFirst() {
    App app(recovery());
    const auto file = path(u"cube.hackcad"_s);
    app.newProject();
    app.chosen << file;
    QVERIFY(app.window.files().save());
    const auto before = bytes(file);
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Lid"})"));
    {
        Answers answers({u"Cancel"_s});
        QVERIFY(!app.window.close());
        QCOMPARE(answers.asked, QStringList(u"saveQuestion"_s));
        QCOMPARE(answers.said.first(), u"Save changes to cube?"_s);
        QStringList offered = answers.offered;
        offered.sort();
        QCOMPARE(offered, QStringList({u"Cancel"_s, u"Don't save"_s, u"Save"_s}));
    }
    QVERIFY(app.window.isVisible());
    QCOMPARE(app.state(), u"Unsaved changes"_s);
    QCOMPARE(kept(), 1);

    // A folder in the place of the file refuses on every system.
    QVERIFY(QFile::rename(file, file + u".aside"_s));
    QVERIFY(QDir().mkpath(file + u"/in the way"_s));
    {
        Answers answers({u"Save"_s, u"Cancel"_s});
        QVERIFY(!app.window.close());
        QCOMPARE(answers.asked, QStringList({u"saveQuestion"_s, u"saveProblem"_s}));
        const auto reason = answers.said.value(2);
        QVERIFY2(reason.startsWith(u"Can't save: "), qPrintable(reason));
        QVERIFY2(reason.size() > 20, qPrintable(reason));
        QCOMPARE(answers.said.value(3), u"Your changes are still here"_s);
    }
    QVERIFY(app.window.isVisible());
    QVERIFY(!app.project.isClosed());
    QCOMPARE(app.project.parts().size(), 2);
    QCOMPARE(kept(), 1); // a crash now would lose nothing
    QVERIFY(QDir(file).removeRecursively());
    QVERIFY(QFile::rename(file + u".aside"_s, file));

    {
        Answers answers({u"Don't save"_s});
        QVERIFY(app.window.close());
        QVERIFY(answers.allUsed());
    }
    QCOMPARE(bytes(file), before);

    // The same question when only the project closes.
    app.window.show();
    {
        Answers answers({u"Cancel"_s, u"Save"_s});
        app.press("fileClose");
        QVERIFY(!app.project.isClosed());
        app.press("fileNew");
        QVERIFY(answers.allUsed());
    }
    QVERIFY(app.project.isClosed());
    QVERIFY(app.window.startScreen().isVisible());
    QVERIFY(bytes(file) != before);
    QCOMPARE(kept(), 0);
}

void ProjectFilesTest::neverSavedAndCancelled() {
    App app(recovery());
    app.newProject();
    {
        Answers answers({u"Save"_s}); // and then Cancel in the dialog for the file
        QVERIFY(!app.window.close());
        QCOMPARE(app.suggested.size(), 1);
    }
    QVERIFY(app.window.isVisible());
    QVERIFY(!app.project.isClosed());
    QCOMPARE(kept(), 1);
    app.window.files().saveAs();
    QCOMPARE(app.state(), u"Unsaved changes"_s);
    app.chosen << path(u"cube.hackcad"_s);
    {
        Answers answers({u"Save"_s});
        QVERIFY(app.window.close());
    }
    QVERIFY(QFileInfo::exists(path(u"cube.hackcad"_s)));
}

void ProjectFilesTest::aSaveThatFailsOffersAnotherPlace() {
    App app(recovery());
    app.newProject();
    app.chosen << path(u"no such folder/cube.hackcad"_s) << path(u"here.hackcad"_s);
    Answers answers({u"Save as…"_s});
    QVERIFY(app.window.files().save());
    QCOMPARE(answers.asked, QStringList(u"saveProblem"_s));
    QCOMPARE(app.suggested.last(), path(u"no such folder/cube.hackcad"_s));
    QCOMPARE(app.state(), u"Saved"_s);
    QCOMPARE(app.project.path(), path(u"here.hackcad"_s));
}

// R-APP-011 TC-3, first half; status_bar_test has the message.
void ProjectFilesTest::readOnlyFiles() {
    const auto file = path(u"cube.hackcad"_s);
    {
        Project project;
        QVERIFY(runCommand(project, "create_part", R"({"name":"Cube"})"));
        QVERIFY(project.save(file));
    }
    QVERIFY(QFile::setPermissions(file, QFile::ReadOwner | QFile::ReadUser));
    const auto before = bytes(file);
    App app(recovery());
    QVERIFY(app.window.files().open(file));
    if (!app.project.isReadOnly()) // the administrator of a computer may write to everything
        QSKIP("This user can write to read-only files.");
    QCOMPARE(app.window.windowTitle(), u"cube — HackCAD · Read-only"_s);
    QVERIFY(runCommand(app.project, "create_part", R"({"name":"Lid"})"));
    app.press("fileSave"); // and then Cancel
    QCOMPARE(app.suggested.size(), 1);
    QCOMPARE(app.state(), u"Unsaved changes"_s);
    app.chosen << path(u"mine.hackcad"_s);
    app.press("fileSave");
    QCOMPARE(app.state(), u"Saved"_s);
    QCOMPARE(app.window.windowTitle(), u"mine — HackCAD"_s);
    QCOMPARE(bytes(file), before);
    QVERIFY(QFile::setPermissions(file, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadUser | QFile::WriteUser));
}

// An ending that the app adds must not replace a file that nobody was asked about.
void ProjectFilesTest::addsTheEnding() {
    App app(recovery());
    app.newProject();
    QFile other(path(u"cube.hackcad"_s));
    QVERIFY(other.open(QIODevice::WriteOnly) && other.write("another") > 0);
    other.close();
    app.chosen << path(u"cube"_s) << path(u"block"_s);
    QVERIFY(app.window.files().save());
    QCOMPARE(app.suggested.size(), 2);
    QCOMPARE(app.suggested.last(), path(u"cube.hackcad"_s));
    QCOMPARE(bytes(path(u"cube.hackcad"_s)), QByteArray("another"));
    QCOMPARE(app.project.path(), path(u"block.hackcad"_s));
}

void ProjectFilesTest::openingAnother() {
    const auto file = path(u"other.hackcad"_s);
    {
        Project project;
        QVERIFY(project.create(u"woodworking"_s));
        QVERIFY(runCommand(project, "create_part", R"({"name":"Shelf"})"));
        QVERIFY(project.save(file));
    }
    App app(recovery());
    app.newProject();
    app.chosen << file << file;
    {
        Answers answers({u"Cancel"_s});
        app.press("fileOpen");
        QVERIFY(answers.allUsed());
    }
    QCOMPARE(app.project.parts().first().name, u"Cube"_s);
    QCOMPARE(kept(), 1);
    {
        Answers answers({u"Don't save"_s});
        app.press("fileOpen");
        QVERIFY(answers.allUsed());
    }
    QCOMPARE(app.project.parts().first().name, u"Shelf"_s);
    QCOMPARE(app.window.windowTitle(), u"other — HackCAD"_s);
    QCOMPARE(app.state(), u"Saved"_s);
    QCOMPARE(QFileInfo(app.settings.recent().first().path), QFileInfo(file));
}

void ProjectFilesTest::whatCannotBeOpened() {
    const auto file = path(u"broken.hackcad"_s);
    QFile broken(file);
    QVERIFY(broken.open(QIODevice::WriteOnly) && broken.write("no archive") > 0);
    broken.close();
    App app(recovery());
    const auto *problem = app.window.startScreen().findChild<QLabel *>(u"openProblem"_s);
    QVERIFY(problem->isHidden());
    QVERIFY(!app.window.files().open(file));
    QVERIFY(!problem->isHidden());
    QCOMPARE(problem->text(), u"broken.hackcad can't be opened: it is not a zip file."_s);
    QVERIFY(app.project.isClosed());

    app.newProject();
    {
        // "Don't save" is for the case that the other one opens.
        Answers answers({u"Don't save"_s, u"OK"_s});
        QVERIFY(!app.window.files().open(file));
        QTRY_VERIFY(answers.allUsed());
        QCOMPARE(answers.asked.last(), u"openProblem"_s);
    }
    QCOMPARE(app.project.parts().size(), 1);
    QCOMPARE(app.state(), u"Unsaved changes"_s);
    QCOMPARE(kept(), 1);
    QVERIFY(app.settings.recent().isEmpty());
}

// R-APP-006.C4, SCR-SHELL-01.S6
void ProjectFilesTest::newerFiles() {
    const auto file = QStringLiteral(HACKCAD_SAMPLES) + u"/newer.hackcad"_s;
    QVERIFY(QFileInfo::exists(file));
    App app(recovery());
    {
        Answers answers({u"Cancel"_s});
        QVERIFY(!app.window.files().open(file));
        QCOMPARE(answers.asked, QStringList(u"newerQuestion"_s));
        QVERIFY2(answers.said.first().startsWith(u"Made with HackCAD "), qPrintable(answers.said.first()));
        QVERIFY2(answers.said.first().contains(u"You can open it"), qPrintable(answers.said.first()));
    }
    QVERIFY(app.project.isClosed());
    Answers answers({u"Open"_s});
    QVERIFY(app.window.files().open(file));
    QVERIFY(!app.project.isClosed());
}

// What a crash left is kept until it is saved, or knowingly thrown away.
void ProjectFilesTest::aRestoredProject() {
    const auto file = path(u"bracket.hackcad"_s);
    QVERIFY(leaveBehind(recovery(), file, 3));
    const auto before = bytes(file);
    App app(recovery());
    const auto id = app.project.recoverable().value(0).id;
    QVERIFY(app.project.restore(id));
    QVERIFY(!app.project.isClosed());
    QCOMPARE(app.window.windowTitle(), u"bracket — HackCAD"_s);
    QCOMPARE(app.state(), u"Unsaved changes"_s);
    QCOMPARE(kept(), 1);
    {
        Answers answers({u"Cancel"_s});
        QVERIFY(!app.window.close());
    }
    QCOMPARE(kept(), 1);
    {
        Answers answers({u"Don't save"_s});
        app.press("fileClose");
    }
    QVERIFY(app.project.isClosed());
    QCOMPARE(kept(), 0);
    QCOMPARE(bytes(file), before);

    QVERIFY(leaveBehind(recovery(), file, 3));
    QVERIFY(app.project.restore(app.project.recoverable().value(0).id));
    app.press("fileSave");
    QCOMPARE(app.state(), u"Saved"_s);
    QCOMPARE(kept(), 0);
    Project again;
    QVERIFY(again.open(file));
    QCOMPARE(again.parts().size(), 1 + 3);
}

// R-TYPE-002 TC-3
void ProjectFilesTest::aTypeFromTheSpace() {
    const auto space = path(u"space"_s), file = path(u"ring.hackcad"_s);
    QVERIFY(QDir().mkpath(space + u"/profiles"_s));
    QFile type(space + u"/profiles/jewelry.json"_s);
    QVERIFY(type.open(QIODevice::WriteOnly) && type.write(R"({"id":"jewelry","name":"Jewelry","basedOn":"print3d"})") > 0);
    type.close();
    QStringList parts;
    {
        App app(recovery());
        app.settings.setSpaceFolder(space);
        QTRY_VERIFY(app.window.types().type(u"jewelry"_s));
        QVERIFY(app.window.files().create({u"jewelry"_s, u"ring"_s, {}, {}}));
        QVERIFY(runCommand(app.project, "create_part", R"({"name":"Band"})"));
        app.chosen << file;
        QVERIFY(app.window.files().save());
    }
    {
        App app(recovery());
        Answers answers({u"OK"_s});
        QVERIFY(app.window.files().open(file));
        QTRY_VERIFY(answers.allUsed());
        QCOMPARE(answers.said.first(), u"ring opens as 3D print"_s);
        QCOMPARE(app.window.findChild<QAbstractButton *>(u"SCR-SHELL-02.E2"_s)->text().contains(u"3D print"), true);
        QCOMPARE(app.state(), u"Saved"_s); // opening it is no change
        QVERIFY(runCommand(app.project, "create_part", R"({"name":"Stone"})"));
        QVERIFY(app.window.files().save());
        app.window.types().reload();
        QTRY_VERIFY(!app.window.types().isReading());
        QTest::qWait(50);
        QCOMPARE(answers.asked.size(), 1); // one notice
    }
    App app(recovery());
    app.settings.setSpaceFolder(space);
    Answers answers({});
    QVERIFY(app.window.files().open(file)); // also while the folder is still being read
    QTRY_VERIFY(app.window.types().type(u"jewelry"_s));
    QTest::qWait(50);
    QVERIFY(answers.asked.isEmpty());
    QCOMPARE(app.project.type(), u"jewelry"_s);
    QCOMPARE(app.project.usedType(app.window.types().profiles()), u"jewelry"_s);
    QCOMPARE(app.project.parts().size(), 2);
}

QTEST_MAIN(ProjectFilesTest)
#include "project_files_test.moc"
