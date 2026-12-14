// The save state in the status bar (R-APP-007 TC-4) and the question after a crash (R-APP-008 TC-3).
#include "left_behind.h"
#include "project.h"
#include "restore_dialog.h"
#include "start_window.h"
#include "status_bar.h"

#include <QApplication>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr auto PART = R"({"name":"Box"})";

// Presses a button of the open dialog, which must be in front of everything else.
void press(const QString &button) {
    auto *dialog = QApplication::activeModalWidget();
    QVERIFY(dialog);
    auto *found = dialog->findChild<QPushButton *>(button);
    QVERIFY(found);
    QVERIFY(found->isVisible());
    QTest::mouseClick(found, Qt::LeftButton);
}

} // namespace

class RecoveryTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void theStatusBarShowsIt();
    void theThreeChoices();
    void aProjectThatWasNeverSaved();
    void whatCouldNotBeRestored();
    void severalProjects();

private:
    // Starts the app and answers the question with `answer`; returns what the dialog said.
    QStringList start(Project &project, const std::function<void()> &answer);
    Project::Recovery recovery() const {
        return {m_folder->filePath(u"recovery"_s), [this] { return m_now; }};
    }
    QString file() const { return m_folder->filePath(u"bracket.hackcad"_s); }

    std::unique_ptr<QTemporaryDir> m_folder;
    QDateTime m_now;
};

void RecoveryTest::init() {
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_now = QDateTime(QDate::currentDate(), QTime(14, 31));
}

QStringList RecoveryTest::start(Project &project, const std::function<void()> &answer) {
    Settings settings;
    StartWindow window(project, settings);
    window.show();
    QStringList said;
    QTimer::singleShot(0, &window, [&] {
        auto *dialog = QApplication::activeModalWidget();
        if (!dialog)
            return;
        for (const auto *part : {"DLG-SHELL-02.E1", "DLG-SHELL-02.E2"})
            said << dialog->findChild<QLabel *>(QLatin1StringView(part))->text();
        said << (dialog->isModal() ? u"the window is blocked"_s : u"the window is free"_s);
        answer();
    });
    offerRecovery(project, &window);
    return said;
}

// R-APP-007 TC-4
void RecoveryTest::theStatusBarShowsIt() {
    Project project(recovery());
    StatusBar bar(project);
    const auto *state = bar.findChild<QLabel *>(u"saveState"_s), *copy = bar.findChild<QLabel *>(u"saveCopy"_s),
               *warning = bar.findChild<QLabel *>(u"saveWarning"_s);
    QCOMPARE(state->text(), u"Saved"_s);
    QVERIFY(runCommand(project, "create_part", PART));
    QCOMPARE(state->text(), u"Unsaved changes"_s);
    QVERIFY(copy->isHidden());
    QVERIFY(warning->isHidden());

    const auto tick = [&] { project.tick(); return project.saveState(); };
    m_now = m_now.addSecs(60);
    project.tick();
    QTRY_VERIFY(tick().copied.isValid());
    QCOMPARE(state->text(), u"Unsaved changes"_s);
    QCOMPARE(copy->text(), u"· recovery copy 14:32"_s);
    QVERIFY(!copy->isHidden());

    QVERIFY(runCommand(project, "create_part", PART));
    const QDir root(recovery().folder);
    const auto place = root.filePath(root.entryList(QDir::Dirs | QDir::NoDotAndDotDot).value(0));
#ifdef Q_OS_WIN
    // A folder can always be written to there, so something is in the way of the copy.
    QVERIFY(QDir().mkpath(place + u"/copy-2.hackcad/in the way"_s));
#else
    const auto before = QFile::permissions(place);
    QVERIFY(QFile::setPermissions(place, QFile::ReadOwner | QFile::ExeOwner));
#endif
    m_now = m_now.addSecs(60);
    project.tick();
    QTRY_VERIFY(!tick().problem.isEmpty());
    QVERIFY2(state->text().startsWith(u"Can't autosave: "), qPrintable(state->text()));
    QVERIFY(state->text().size() > 20);
    QCOMPARE(warning->text(), u"!"_s);
    QVERIFY(!warning->isHidden());
    QVERIFY(copy->isHidden());
#ifndef Q_OS_WIN
    QVERIFY(QFile::setPermissions(place, before));
#endif

    QStringList seen;
    connect(&project, &Project::saveStateChanged, this, [&] { seen << state->text(); });
    QVERIFY(project.save(file()));
    QCOMPARE(seen, QStringList({u"Saving…"_s, u"Saved"_s}));
    QVERIFY(warning->isHidden());
    QVERIFY(!project.save(m_folder->filePath(u"no such folder/a.hackcad"_s)));
    QCOMPARE(state->text(), u"Saved"_s);
    QVERIFY(!project.problem().isEmpty());
}

// R-APP-008 TC-3
void RecoveryTest::theThreeChoices() {
    const QStringList expected{u"HackCAD closed unexpectedly. Your work on bracket was kept"_s,
                               u"Last change 14:31 · 7 changes since you last saved"_s, u"the window is blocked"_s};
    QVERIFY(leaveBehind(recovery(), file(), 7));
    {
        Project project(recovery());
        QCOMPARE(start(project, [] { press(u"DLG-SHELL-02.E5"_s); }), expected);
        QCOMPARE(project.recoverable().size(), 1);
        QVERIFY(project.path().isEmpty());
    }
    {
        Project project(recovery());
        QCOMPARE(start(project, [] { QTest::keyClick(QApplication::activeModalWidget(), Qt::Key_Escape); }), expected);
        QCOMPARE(project.recoverable().size(), 1);
    }
    {
        Project project(recovery());
        QCOMPARE(start(project, [] { press(u"DLG-SHELL-02.E3"_s); }), expected);
        StatusBar bar(project);
        QCOMPARE(bar.findChild<QLabel *>(u"saveState"_s)->text(), u"Unsaved changes"_s);
        QCOMPARE(QFileInfo(project.path()), QFileInfo(file()));
        QVERIFY(project.recoverable().isEmpty());
        int steps = 0;
        for (; project.undoStep(); ++steps)
            project.undo();
        QCOMPARE(steps, 7);
    }
    QVERIFY(leaveBehind(recovery(), file(), 7));
    QFile saved(file());
    QVERIFY(saved.open(QIODevice::ReadOnly));
    const auto before = saved.readAll();
    saved.close();
    Project project(recovery());
    QCOMPARE(start(project, [] { press(u"DLG-SHELL-02.E4"_s); }), expected);
    QVERIFY(project.recoverable().isEmpty());
    QVERIFY(!project.saveState().unsaved);
    QVERIFY(!project.undoStep());
    const auto again = m_folder->filePath(u"again.hackcad"_s);
    QVERIFY(project.save(again)); // equal documents give equal files
    for (const auto &path : {file(), again}) {
        QFile now(path);
        QVERIFY(now.open(QIODevice::ReadOnly));
        QCOMPARE(now.readAll(), before);
    }
    QCOMPARE(start(project, [] { QFAIL("there is nothing to ask"); }), QStringList());
}

void RecoveryTest::aProjectThatWasNeverSaved() {
    QVERIFY(leaveBehind(recovery(), {}, 1));
    Project project(recovery());
    const auto discard = [&](const QString &button) {
        return start(project, [=] {
            auto *dialog = QApplication::activeModalWidget();
            QCOMPARE(dialog->findChild<QPushButton *>(u"DLG-SHELL-02.E4"_s)->text(), u"Discard"_s);
            QTimer::singleShot(0, dialog, [=] {
                auto *question = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
                QVERIFY(question);
                QCOMPARE(question->text(), u"Discard work on untitled? This can't be undone"_s);
                for (auto *choice : question->buttons()) {
                    if (choice->text().remove(u'&') == button)
                        QTimer::singleShot(0, choice, &QAbstractButton::click);
                }
            });
            press(u"DLG-SHELL-02.E4"_s);
            if (dialog->isVisible())
                press(u"DLG-SHELL-02.E5"_s);
        });
    };
    const auto said = discard(u"Cancel"_s);
    QCOMPARE(said.value(0), u"HackCAD closed unexpectedly. Your work on untitled was kept"_s);
    QCOMPARE(said.value(1), u"Last change 14:31 · 1 change since you last saved"_s);
    QCOMPARE(project.recoverable().size(), 1);
    discard(u"Discard"_s);
    QVERIFY(project.recoverable().isEmpty());
}

void RecoveryTest::whatCouldNotBeRestored() {
    QVERIFY(leaveBehind(recovery(), file(), 5));
    QDirIterator at(recovery().folder, {u"journal.jsonl"_s}, QDir::Files, QDirIterator::Subdirectories);
    QFile journal(at.next());
    QVERIFY(journal.open(QIODevice::ReadWrite));
    auto lines = journal.readAll().split('\n');
    lines[4].replace("create_part", "create_prat");
    journal.resize(0);
    journal.write(lines.join('\n'));
    journal.close();
    Project project(recovery());
    const auto says = [&](const QString &text) {
        auto *dialog = QApplication::activeModalWidget();
        QVERIFY(dialog && dialog->isVisible());
        const auto said = dialog->findChild<QLabel *>(u"DLG-SHELL-02.E1"_s)->text();
        QVERIFY2(said.contains(text), qPrintable(said));
        press(u"DLG-SHELL-02.E5"_s);
    };
    start(project, [&] {
        press(u"DLG-SHELL-02.E3"_s);
        says(u"Restored up to 14:31. The last 2 changes couldn't be replayed"_s);
    });
    QVERIFY(project.saveState().unsaved);
    QVERIFY(project.save(file()));

    // Neither the file nor a copy is there: the data stays.
    QVERIFY(leaveBehind(recovery(), file(), 2));
    QVERIFY(QFile::remove(file()));
    for (const auto &button : {u"DLG-SHELL-02.E3"_s, u"DLG-SHELL-02.E4"_s}) {
        start(project, [&] {
            press(button);
            says(u"bracket"_s);
        });
        QCOMPARE(project.recoverable().size(), 1);
    }
}

void RecoveryTest::severalProjects() {
    QVERIFY(leaveBehind(recovery(), file(), 1));
    m_now = m_now.addSecs(60);
    QVERIFY(leaveBehind(recovery(), m_folder->filePath(u"shelf.hackcad"_s), 2));
    Project project(recovery());
    QCOMPARE(project.recoverable().size(), 2);
    const auto said = start(project, [] { press(u"DLG-SHELL-02.E3"_s); });
    QVERIFY2(said.value(0).contains(u"shelf"), "the last one changed first");
    QCOMPARE(project.recoverable().size(), 1); // asked about at the next start
    QCOMPARE(project.recoverable().first().name, u"bracket"_s);
}

QTEST_MAIN(RecoveryTest)
#include "recovery_test.moc"
