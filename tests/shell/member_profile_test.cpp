// The guided mode and the profile folder of a member: R-TYPE-009 TC-1 to TC-3.
#include "model.h"
#include "settings_dialog.h"
#include "start_window.h"
#include "workspace_frame.h"

#include <QAction>
#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTemporaryDir>
#include <QtTest>

#ifndef Q_OS_WIN
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr int LONGER = 15000; // than a busy computer needs for a small file

const QString STORED = u"hackcad-settings.json"_s;

QByteArray read(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool write(const QString &path, const QByteArray &text) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
}

// The value of a setting in the profile folder.
QJsonValue stored(const QString &folder, const QString &name) {
    return QJsonDocument::fromJson(read(QDir(folder).filePath(STORED)))[u"settings"][name][u"value"];
}

QString hintOf(const StartWindow &window) { return window.findChild<QLabel *>(u"hint"_s)->text(); }

} // namespace

class MemberProfileTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void twoMembersOneComputer();
    void aFolderThatWasAway();
    void aFolderThatDoesNotAnswer();
    void guidedModeFromEverywhere();
    void theSamePartEitherWay();
    void notWhileTyping();
    void theLastChangeCounts();
    void aDamagedFile();
    void aFileOfANewerVersion();
    void settingsFromBefore();
    void anotherComputerAtTheSameTime();
    void theSettingsShowTheFolder();

private:
    // A folder for a member or a computer, whose name is not ASCII.
    QString folder(const QString &name) const {
        const auto path = m_folder->filePath(name + u" Müller"_s);
        return QDir().mkpath(path) ? path : QString();
    }
    QString computer(const QString &name) const { return folder(name) + u"/settings.ini"_s; }
    std::unique_ptr<QTemporaryDir> m_folder;
};

void MemberProfileTest::init() {
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
}

// R-TYPE-009 TC-1
void MemberProfileTest::twoMembersOneComputer() {
    const auto file = m_folder->filePath(u"lamp.hackcad"_s);
    { // Ana
        Project project;
        Settings settings(computer(u"one"_s));
        settings.setProfileFolder(folder(u"Ana"_s));
        StartWindow window(project, settings);
        QVERIFY(settings.isGuided());
        QVERIFY(project.create(Project::Start{u"print3d"_s, u"lamp"_s, {}, {}}));
        window.show();
        QVERIFY(QTest::qWaitForWindowActive(&window));
        window.frame().viewport().setFocus();
        QTest::keyClick(&window.frame().viewport(), Qt::Key_G);
        QVERIFY(!settings.isGuided());
        QVERIFY(project.save(file));
    }
    { // Ben
        Settings settings(computer(u"one"_s));
        settings.setProfileFolder(folder(u"Ben"_s));
        QTRY_VERIFY_WITH_TIMEOUT(settings.profile().isStored(), LONGER);
        QVERIFY(settings.isGuided());
    }
    { // Ana, where she never was
        Settings settings(computer(u"two"_s));
        settings.setProfileFolder(folder(u"Ana"_s));
        QTRY_VERIFY_WITH_TIMEOUT(!settings.isGuided(), LONGER);
    }
    { // Ana after Ben; her folder is away, and the copy on the computer is hers
        QVERIFY(QDir(folder(u"Ana"_s)).removeRecursively());
        Settings settings(computer(u"one"_s));
        settings.setProfileFolder(m_folder->filePath(u"Ana Müller"_s));
        QVERIFY(!settings.isGuided());
    }
    const auto content = read(file);
    QVERIFY(content.contains("print3d")); // nothing in it is packed, so the words below would be found
    for (const char *word : {"guided", "navigation", "allTools", "profile"})
        QVERIFY2(!content.contains(word), word);
}

// R-TYPE-009 TC-2. The scale and the theme have no control yet; the store keeps every setting by its name.
void MemberProfileTest::aFolderThatWasAway() {
    auto now = std::make_shared<qint64>(1000);
    const auto clock = [now] { return *now; };
    const auto away = m_folder->filePath(u"Ana"_s), elsewhere = m_folder->filePath(u"Ana, away"_s);
    QVERIFY(QDir().mkdir(away));
    ProfileStore store(folder(u"one"_s), clock);
    store.setFolder(away);
    QTRY_VERIFY_WITH_TIMEOUT(store.isStored(), LONGER);
    QVERIFY(QDir().rename(away, elsewhere));
    QElapsedTimer waited;
    waited.start();
    *now = 5000;
    store.set(u"guided"_s, false);
    store.set(u"scale"_s, 150);
    QVERIFY(waited.elapsed() < ProfileStore::PATIENCE);
    QTRY_VERIFY_WITH_TIMEOUT(store.isUnreachable(), LONGER);
    QCOMPARE(store.value(u"scale"_s, 100).toInt(), 150);

    { // the other computer: guided mode earlier, the theme later
        ProfileStore other(folder(u"two"_s), clock);
        *now = 2000;
        other.set(u"guided"_s, true);
        *now = 9000;
        other.set(u"theme"_s, u"dark"_s);
        QVERIFY(write(elsewhere + u'/' + STORED,
                      profileText({{u"guided"_s, {true, 2000}}, {u"theme"_s, {u"dark"_s, 9000}}})));
    }
    QVERIFY(QDir().rename(elsewhere, away));
    const QSignalSpy changed(&store, &ProfileStore::changed);
    store.synchronise(); // as it does from time to time
    QTRY_VERIFY_WITH_TIMEOUT(store.isStored(), LONGER);
    QCOMPARE(changed.size(), 1);
    QCOMPARE(store.value(u"theme"_s, u"light"_s).toString(), u"dark"_s);
    QCOMPARE(stored(away, u"guided"_s), QJsonValue(false));
    QCOMPARE(stored(away, u"scale"_s), QJsonValue(150));
    QCOMPARE(stored(away, u"theme"_s), QJsonValue(u"dark"_s));
}

// A network drive that is gone may not say so, but let everybody wait.
void MemberProfileTest::aFolderThatDoesNotAnswer() {
#ifdef Q_OS_WIN
    QSKIP("A file that never answers is only made on macOS and Linux");
#else
    const auto slow = folder(u"Ana"_s), pipe = slow + u'/' + STORED;
    QCOMPARE(mkfifo(QFile::encodeName(pipe).constData(), 0600), 0); // who opens it waits until somebody writes into it
    QElapsedTimer waited;
    waited.start();
    {
        Settings settings(computer(u"one"_s));
        settings.setProfileFolder(slow);
        settings.setGuided(false);
        QVERIFY(waited.elapsed() < ProfileStore::PATIENCE);
        QVERIFY(!settings.profile().isUnreachable());
        QTRY_VERIFY_WITH_TIMEOUT(settings.profile().isUnreachable(), LONGER);
        QVERIFY(!settings.isGuided());
        waited.restart();
    }
    QVERIFY2(waited.elapsed() < ProfileStore::PATIENCE, "Closing waits for a folder that is known not to answer");
    const int end = open(QFile::encodeName(pipe).constData(), O_WRONLY | O_NONBLOCK); // lets the thread go on and end
    QVERIFY(end >= 0);
    ::close(end);
    Settings again(computer(u"one"_s));
    QVERIFY(!again.isGuided());
    QVERIFY(QFile::remove(pipe) || !QFile::exists(pipe));
    again.setNavigation(Navigation::Fusion);
#endif
}

// R-TYPE-009.C2
void MemberProfileTest::guidedModeFromEverywhere() {
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    auto *menu = window.findChild<QAction *>(u"helpGuided"_s);
    QVERIFY(menu->isChecked());
    QCOMPARE(menu->shortcut(), QKeySequence(Qt::Key_G));
    window.show();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    QTest::keyClick(&window, Qt::Key_G); // on the start screen
    QVERIFY(!settings.isGuided() && !menu->isChecked());
    QTest::keyClick(&window, Qt::Key_G);

    window.files().create({u"print3d"_s, u"lamp"_s, {}, {}});
    QVERIFY(addBlock(project, 1));
    const auto steps = project.features().size();
    for (const auto workspace : {WorkspaceFrame::Model, WorkspaceFrame::Assembly, WorkspaceFrame::Drawing, WorkspaceFrame::Print}) {
        window.frame().setWorkspace(workspace);
        QTest::keyClick(&window, Qt::Key_G);
        QVERIFY(!settings.isGuided());
        QCOMPARE(hintOf(window), QString());
        QTest::keyClick(&window, Qt::Key_G);
        QVERIFY(settings.isGuided());
    }
    window.frame().setWorkspace(WorkspaceFrame::Model);
    QVERIFY(!hintOf(window).isEmpty());

    QTimer::singleShot(0, &window, [&] {
        auto *dialog = QApplication::activeModalWidget();
        QVERIFY(dialog);
        auto *choice = dialog->findChild<QCheckBox *>(u"guidedMode"_s);
        QVERIFY(choice->isVisible() && choice->isChecked());
        choice->click();
        QVERIFY(!settings.isGuided() && !menu->isChecked());
        QCOMPARE(hintOf(window), QString()); // at once, behind the open dialog
        menu->trigger();
        QVERIFY(choice->isChecked());
        dialog->close();
    });
    window.showSetting(u"guidedMode"_s);
    QVERIFY(settings.isGuided());
    QCOMPARE(project.features().size(), steps);
}

// R-TYPE-009 TC-3. Blocks, until there are tools for the steps of the Gridfinity tutorial.
void MemberProfileTest::theSamePartEitherWay() {
    const auto build = [this](bool guided) {
        Project project;
        Settings settings;
        settings.setGuided(guided);
        StartWindow window(project, settings);
        window.files().create({u"print3d"_s, u"lamp"_s, {}, {}});
        const auto file = m_folder->filePath(guided ? u"with.hackcad"_s : u"without.hackcad"_s);
        if (!addBlock(project, 1) || !addBlock(project, 2) || !runCommand(project, "rename_feature", R"({"feature":"extrude-2","name":"Lid"})") ||
            !runCommand(project, "set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":["casting"]})") || !project.save(file))
            return QByteArray();
        return read(file);
    };
    const auto guided = build(true);
    QVERIFY(guided.contains("Lid") && // nothing in the file is packed
            guided.contains("casting"));
    QCOMPARE(build(false), guided);
}

// UXR-SHELL-003
void MemberProfileTest::notWhileTyping() {
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    window.show();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    auto *name = window.findChild<QLineEdit *>(u"projectName"_s);
    name->setFocus();
    name->clear();
    QTest::keyClicks(name, u"gag"_s);
    QCOMPARE(name->text(), u"gag"_s);
    QVERIFY(settings.isGuided());
}

void MemberProfileTest::theLastChangeCounts() {
    const ProfileValues one{{u"a"_s, {1, 10}}, {u"b"_s, {1, 30}}, {u"c"_s, {1, 5}}}, other{{u"a"_s, {2, 20}}, {u"b"_s, {2, 20}}, {u"d"_s, {2, 0}}};
    const ProfileValues both{{u"a"_s, {2, 20}}, {u"b"_s, {1, 30}}, {u"c"_s, {1, 5}}, {u"d"_s, {2, 0}}};
    QCOMPARE(newest(one, other), both);
    QCOMPARE(newest(other, one), both);
    bool newer = true;
    QCOMPARE(readProfile(profileText(both), newer), std::optional(both));
    QVERIFY(!newer);

    // A change here wins over one from a computer whose clock is ahead.
    const auto ana = folder(u"Ana"_s);
    QVERIFY(write(ana + u'/' + STORED, profileText({{u"guided"_s, {false, 999999}}})));
    ProfileStore store({}, [] { return qint64(1000); });
    store.setFolder(ana);
    QTRY_VERIFY_WITH_TIMEOUT(store.isStored(), LONGER);
    QCOMPARE(store.value(u"guided"_s, true), QJsonValue(false));
    store.set(u"guided"_s, true);
    QTRY_VERIFY_WITH_TIMEOUT(store.isStored(), LONGER);
    QCOMPARE(stored(ana, u"guided"_s), QJsonValue(true));
}

void MemberProfileTest::aDamagedFile() {
    const auto ana = folder(u"Ana"_s), path = ana + u'/' + STORED;
    QVERIFY(write(path, "{ not settings"));
    Settings settings(computer(u"one"_s));
    settings.setGuided(false);
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"can't be read and are replaced"_s));
    settings.setProfileFolder(ana);
    QTRY_VERIFY_WITH_TIMEOUT(settings.profile().isStored(), LONGER);
    QVERIFY(!settings.isGuided());
    QCOMPARE(stored(ana, u"guided"_s), QJsonValue(false));
    QCOMPARE(read(path + u".damaged"_s), "{ not settings");
}

void MemberProfileTest::aFileOfANewerVersion() {
    const auto ana = folder(u"Ana"_s), path = ana + u'/' + STORED;
    const QByteArray text = R"({"schema":2,"more":true,"settings":{"guided":{"value":false,"changed":5}}})";
    QVERIFY(write(path, text));
    Settings settings(computer(u"one"_s));
    settings.setProfileFolder(ana);
    QTRY_VERIFY_WITH_TIMEOUT(!settings.isGuided(), LONGER);
    settings.setNavigation(Navigation::Fusion);
    QTRY_VERIFY_WITH_TIMEOUT(settings.profile().isStored(), LONGER);
    QCOMPARE(settings.navigation(), Navigation::Fusion);
    QCOMPARE(read(path), text); // its other content would be lost
}

// Until this version the navigation was in the settings of the computer.
void MemberProfileTest::settingsFromBefore() {
    QSettings(computer(u"one"_s), QSettings::IniFormat).setValue("navigation", "fusion");
    {
        Settings settings(computer(u"one"_s));
        QCOMPARE(settings.navigation(), Navigation::Fusion);
        settings.setProfileFolder(folder(u"Ana"_s)); // the first folder gets what was chosen before
        QTRY_VERIFY_WITH_TIMEOUT(settings.profile().isStored(), LONGER);
        QCOMPARE(stored(folder(u"Ana"_s), u"navigation"_s), QJsonValue(u"fusion"_s));
    }
    Settings settings(computer(u"one"_s));
    QCOMPARE(settings.navigation(), Navigation::Fusion);
    settings.setProfileFolder(folder(u"Ben"_s)); // and the next member starts with the usual ones
    QCOMPARE(settings.navigation(), Navigation::SketchUp);
}

void MemberProfileTest::anotherComputerAtTheSameTime() {
    const auto ana = folder(u"Ana"_s);
    Settings one(computer(u"one"_s)), two(computer(u"two"_s));
    one.setProfileFolder(ana);
    two.setProfileFolder(ana);
    QTRY_VERIFY_WITH_TIMEOUT(one.profile().isStored() && two.profile().isStored(), LONGER);
    one.setGuided(false);
    QTRY_VERIFY_WITH_TIMEOUT(one.profile().isStored(), LONGER);
    two.setNavigation(Navigation::Fusion);
    QTRY_VERIFY_WITH_TIMEOUT(two.profile().isStored(), LONGER);
    QVERIFY(!two.isGuided()); // it came with the answer
    QCOMPARE(stored(ana, u"guided"_s), QJsonValue(false));
    QCOMPARE(stored(ana, u"navigation"_s), QJsonValue(u"fusion"_s));
}

void MemberProfileTest::theSettingsShowTheFolder() {
    Settings settings(computer(u"one"_s));
    ProjectTypes types(settings);
    SettingsDialog dialog(settings, types);
    dialog.showSetting(u"profileFolder"_s);
    QCOMPARE(dialog.findChild<QListWidget *>(u"settingsPages"_s)->currentItem()->text(), u"Files"_s);
    auto *field = dialog.findChild<QLineEdit *>(u"profileFolder"_s);
    const auto *problem = dialog.findChild<QLabel *>(u"profileFolderUnreachable"_s);
    const auto missing = m_folder->filePath(u"missing"_s);
    field->setText(QDir::toNativeSeparators(missing));
    QTest::keyClick(field, Qt::Key_Return);
    QCOMPARE(settings.profile().folder(), missing); // "/" inside the app
    QTRY_VERIFY_WITH_TIMEOUT(problem->isVisibleTo(&dialog), LONGER);
    QCOMPARE(problem->text(), u"Can't reach %1. Using this computer's copy until it's back"_s.arg(QDir::toNativeSeparators(missing)));
    QVERIFY(QDir().mkdir(missing));
    QVERIFY(QMetaObject::invokeMethod(const_cast<ProfileStore *>(&settings.profile()), "synchronise"));
    QTRY_VERIFY_WITH_TIMEOUT(!problem->isVisibleTo(&dialog), LONGER);
    QCOMPARE(field->text(), QDir::toNativeSeparators(missing));
}

QTEST_MAIN(MemberProfileTest)
#include "member_profile_test.moc"
