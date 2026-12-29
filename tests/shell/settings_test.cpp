// The settings (DLG-SHELL-03), the project types of the space folder (R-TYPE-002) and the camera (R-VIEW-002.C2).
#include "dialogs.h"
#include "settings_dialog.h"
#include "start_window.h"
#include "viewport.h"

#include <QAction>
#include <QCheckBox>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QRadioButton>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;

bool writeFile(const QString &path, const QByteArray &content) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

QStringList names(const ProjectTypes &types) {
    QStringList result;
    const auto json = QJsonDocument::fromJson(hc_profiles_text(types.profiles())).object();
    for (const auto &type : json[u"types"_s].toArray())
        result << type.toObject()[u"id"_s].toString();
    return result;
}

} // namespace

class SettingsTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void choicesAreKept();
    void theLastTenProjects();
    void oneProjectIsThereOnce();
    void theWindowFollowsTheNavigation();
    void theGesturesAreListed();
    void bringStepIntoViewSetting();
    void typesOfTheSpaceFolder();
    void aFolderThatCannotBeReached();
    void faultyFilesAreNamed();
    void theLastFolderCounts();
    void theMenuOpensIt();

private:
    QString file() const { return m_folder->filePath(u"settings.ini"_s); }
    // A space folder with one new type, in a folder whose name is not ASCII.
    QString space(const QByteArray &jewelry = R"({"id":"jewelry","name":"Jewelry","basedOn":"print3d"})") const {
        const auto folder = m_folder->filePath(u"Werkstatt Köln"_s);
        return QDir().mkpath(folder + u"/profiles"_s) && writeFile(folder + u"/profiles/jewelry.json"_s, jewelry) ? folder
                                                                                                              : QString();
    }
    std::unique_ptr<QTemporaryDir> m_folder;
};

void SettingsTest::init() {
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
}

void SettingsTest::choicesAreKept() {
    {
        Settings settings(file());
        QCOMPARE(settings.navigation(), Navigation::SketchUp);
        QVERIFY(settings.spaceFolder().isEmpty());
        ProjectTypes types(settings);
        SettingsDialog dialog(settings, types);
        dialog.findChild<QRadioButton *>(u"navigationFusion"_s)->click();
        auto *folder = dialog.findChild<QLineEdit *>(u"spaceFolder"_s);
        folder->setText(space());
        QTest::keyClick(folder, Qt::Key_Return);
    }
    Settings again(file());
    QCOMPARE(again.navigation(), Navigation::Fusion);
    QCOMPARE(again.spaceFolder(), space());
    ProjectTypes types(again);
    SettingsDialog dialog(again, types);
    QVERIFY(dialog.findChild<QRadioButton *>(u"navigationFusion"_s)->isChecked());
    QCOMPARE(dialog.findChild<QLineEdit *>(u"spaceFolder"_s)->text(), QDir::toNativeSeparators(space()));
}

// R-VIEW-002.C2
void SettingsTest::theLastTenProjects() {
    const QDateTime noon(QDate(2026, 3, 1), QTime(12, 0));
    const auto project = [](int i) { // with the drive, on Windows
        return QFileInfo(u"/projects/Küche & Bad %1, \"new\".hackcad"_s.arg(i)).absoluteFilePath();
    };
    {
        Settings settings(file());
        QVERIFY(settings.recent().isEmpty());
        QSignalSpy changed(&settings, &Settings::recentChanged);
        for (int i = 1; i <= 12; ++i)
            settings.addRecent(project(i), noon.addSecs(i));
        settings.addRecent(project(5), noon.addSecs(60)); // opened again
        QCOMPARE(changed.size(), 13);
    }
    Settings settings(file());
    QCOMPARE(settings.recent().size(), 10);
    QCOMPARE(settings.recent().front(), (Settings::Recent{project(5), noon.addSecs(60)}));
    QCOMPARE(settings.recent()[1].path, project(12));
    QCOMPARE(settings.recent().back().path, project(3));
}

// However its path is written, it is one project.
void SettingsTest::oneProjectIsThereOnce() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    QVERIFY(QDir(folder.path()).mkdir(u"Boxes"_s));
    const auto path = folder.filePath(u"Boxes/Küche.hackcad"_s), other = folder.filePath(u"boxes/KÜCHE.hackcad"_s);
    for (const auto &name : {path, folder.filePath(u"Lid.hackcad"_s)}) {
        QFile made(name);
        QVERIFY(made.open(QIODevice::WriteOnly));
    }
    Settings settings;
    settings.addRecent(path);
    settings.addRecent(QDir::toNativeSeparators(path));
    settings.addRecent(folder.filePath(u"Boxes/../Boxes//Küche.hackcad"_s));
    QCOMPARE(settings.recent().size(), 1);
    QCOMPARE(settings.recent().front().path, QFileInfo(path).canonicalFilePath()); // the file's own path
    settings.addRecent(folder.filePath(u"Lid.hackcad"_s));
    const bool caseMatters = !QFileInfo::exists(other);
    settings.addRecent(other);
    QCOMPARE(settings.recent().size(), caseMatters ? 3 : 2);
    QCOMPARE(settings.recent().front().path, QFileInfo(other).canonicalFilePath());
}

void SettingsTest::theWindowFollowsTheNavigation() {
    Project project;
    Settings settings;
    settings.setNavigation(Navigation::Fusion);
    StartWindow window(project, settings);
    QCOMPARE(window.viewport().navigation(), Navigation::Fusion);
    settings.setNavigation(Navigation::SketchUp);
    QCOMPARE(window.viewport().navigation(), Navigation::SketchUp);
}

// R-VIEW-002 TC-6
void SettingsTest::theGesturesAreListed() {
#ifdef Q_OS_MACOS
    const bool mac = true;
#else
    const bool mac = false;
#endif
    const auto option = mac ? u"Option"_s : u"Alt"_s, control = mac ? u"Control"_s : u"Ctrl"_s;
    const QStringList wanted{u"Left drag"_s,          u"Orbit"_s, option + u" + left drag"_s, u"Pan"_s, u"Shift + left drag"_s, u"Select with a box"_s,
                             u"Scroll up and down"_s, u"Zoom at the pointer"_s, u"Scroll sideways"_s, u"Pan"_s, option + u" + scroll"_s, u"Orbit"_s,
                             control + u" + scroll"_s, u"Pan"_s, u"Pinch"_s, u"Zoom at the pointer"_s};
    Settings settings(file());
    ProjectTypes types(settings);
    for (const auto navigation : {Navigation::SketchUp, Navigation::Fusion}) {
        settings.setNavigation(navigation);
        SettingsDialog dialog(settings, types);
        dialog.showSetting(u"navigationSketchUp"_s);
        dialog.show();
        QStringList texts;
        const auto *table = dialog.findChild<QWidget *>(u"scrollTable"_s);
        QVERIFY(table);
        for (const auto *label : table->findChildren<QLabel *>()) {
            QVERIFY(label->isVisible());
            texts << label->text();
        }
        QCOMPARE(texts, wanted);
        const auto labels = dialog.findChildren<QLabel *>();
        QVERIFY(std::ranges::any_of(labels, [](const QLabel *label) { return label->text() == u"Mouse and trackpad"_s; }));
        const auto *zoom = dialog.findChild<QLabel *>(u"macZoom"_s);
        QCOMPARE(zoom != nullptr, mac);
        if (zoom) {
            QVERIFY(zoom->isVisible());
            QCOMPARE(zoom->text(), u"If macOS Zoom is set to use Control with scrolling, macOS takes that gesture first. Change it in "
                                   "System Settings › Accessibility › Zoom, or pan with the Pan button."_s);
        }
    }
}

// R-VIEW-018 TC-3, its first part: the checkbox on the Navigation page, checked at first, with its line under it; the choice is the
// member's, read back by settings made anew, and not in the project file.
void SettingsTest::bringStepIntoViewSetting() {
    const auto project = m_folder->filePath(u"board.hackcad"_s);
    {
        Settings settings(file());
        QVERIFY(settings.bringsStepIntoView());
        ProjectTypes types(settings);
        SettingsDialog dialog(settings, types);
        dialog.showSetting(u"bringStepIntoView"_s);
        dialog.show();
        auto *box = dialog.findChild<QCheckBox *>(u"bringStepIntoView"_s);
        QVERIFY(box && box->isVisible());
        QCOMPARE(box->text(), u"Bring a chosen step into view"_s);
        QVERIFY(box->isChecked());
        const auto *line = dialog.findChild<QLabel *>(u"bringStepIntoViewLine"_s);
        QVERIFY(line && line->isVisible());
        QCOMPARE(line->text(), u"When you choose a step, the view moves to it without zooming in. Shift+F does it any time."_s);
        QVERIFY(line->mapTo(&dialog, QPoint()).y() > box->mapTo(&dialog, QPoint()).y()); // under it
        const auto *table = dialog.findChild<QWidget *>(u"scrollTable"_s);
        QVERIFY(box->mapTo(&dialog, QPoint()).y() > table->mapTo(&dialog, QPoint()).y()); // under the table
        QSignalSpy changes(&settings, &Settings::stepIntoViewChanged);
        box->click();
        QVERIFY(!settings.bringsStepIntoView());
        QCOMPARE(changes.count(), 1);
        settings.setBringsStepIntoView(true); // the box follows the setting
        QVERIFY(box->isChecked());
        box->click();
        Project made;
        QVERIFY(made.create(u"woodworking"_s));
        QVERIFY(made.save(project));
    }
    Settings again(file());
    QVERIFY(!again.bringsStepIntoView());
    ProjectTypes types(again);
    SettingsDialog dialog(again, types);
    QVERIFY(!dialog.findChild<QCheckBox *>(u"bringStepIntoView"_s)->isChecked());
    QFile saved(project);
    QVERIFY(saved.open(QIODevice::ReadOnly));
    const auto text = saved.readAll().toLower();
    QVERIFY(!text.contains("intoview") && !text.contains("bring"));
}

void SettingsTest::typesOfTheSpaceFolder() {
    Settings settings;
    ProjectTypes types(settings);
    const QStringList builtIn{u"woodworking"_s, u"print3d"_s, u"electronics"_s, u"machining"_s};
    QCOMPARE(names(types), builtIn);
    QSignalSpy changes(&types, &ProjectTypes::changed);
    settings.setSpaceFolder(space());
    QVERIFY(changes.wait());
    QCOMPARE(names(types), builtIn + QStringList{u"jewelry"_s});
    QVERIFY(types.unreachable().isEmpty());
    QVERIFY(types.faulty().isEmpty());

    Project project;
    QVERIFY(project.create(u"jewelry"_s, types.profiles()));
    QCOMPARE(project.units().id, u"mm"_s);
}

// R-TYPE-002.C4
void SettingsTest::aFolderThatCannotBeReached() {
    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(u"^Project types: The space folder .* can't be reached"_s));
    Settings settings;
    ProjectTypes types(settings);
    SettingsDialog dialog(settings, types);
    const auto *said = dialog.findChild<QLabel *>(u"spaceFolderUnreachable"_s);
    QVERIFY(said->isHidden());
    QSignalSpy changes(&types, &ProjectTypes::changed);
    const auto missing = m_folder->filePath(u"gone"_s);
    settings.setSpaceFolder(missing);
    QVERIFY(QTest::qWaitFor([&] { return types.unreachable() == missing; }));
    QCOMPARE(said->text(), u"Can't reach %1. Using the built-in project types"_s.arg(QDir::toNativeSeparators(missing)));
    QVERIFY(!said->isHidden());
    QCOMPARE(names(types).size(), 4);

    settings.setSpaceFolder({});
    QVERIFY(QTest::qWaitFor([&] { return types.unreachable().isEmpty(); }));
    QVERIFY(said->isHidden());
}

// R-TYPE-002.C3
void SettingsTest::faultyFilesAreNamed() {
    const auto line = QRegularExpression(u"^Project types: jewelry.json is ignored: .*units"_s);
    QTest::ignoreMessage(QtWarningMsg, line); // once, though it is read twice
    Settings settings;
    settings.setSpaceFolder(space(R"({"id":"jewelry","name":"Jewelry","basedOn":"print3d","units":"furlongs"})"));
    ProjectTypes types(settings);
    SettingsDialog dialog(settings, types);
    QSignalSpy changes(&types, &ProjectTypes::changed);
    QVERIFY(changes.wait());
    QCOMPARE(names(types).size(), 4);
    const auto *said = dialog.findChild<QLabel *>(u"spaceFolderFaulty"_s);
    QVERIFY2(said->text().startsWith(u"jewelry.json"_s) && said->text().contains(u"units"_s), qPrintable(said->text()));
    QVERIFY(!said->isHidden());

    QTest::failOnWarning();
    types.reload();
    QVERIFY(changes.wait());
    QCOMPARE(types.faulty().size(), 1);
}

void SettingsTest::theLastFolderCounts() {
    Settings settings;
    ProjectTypes types(settings);
    QSignalSpy changes(&types, &ProjectTypes::changed);
    settings.setSpaceFolder(m_folder->filePath(u"gone"_s));
    settings.setSpaceFolder(space());
    QVERIFY(changes.wait());
    QTest::qWait(100);
    QCOMPARE(changes.size(), 1);
    QCOMPARE(names(types).size(), 5);
}

void SettingsTest::theMenuOpensIt() {
    Project project;
    Settings settings;
    StartWindow window(project, settings);
    window.show();
    auto *action = window.findChild<QAction *>(u"fileSettings"_s);
    QCOMPARE(action->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_Comma));
    QVERIFY(action->isEnabled());
    QStringList pages;
    QVERIFY(dialogCame([action] { action->trigger(); }, [&](QDialog &dialog) {
        const auto *list = dialog.findChild<QListWidget *>(u"settingsPages"_s);
        for (int row = 0; row < list->count(); ++row)
            pages << list->item(row)->text();
        dialog.close();
    }));
    QCOMPARE(pages, (QStringList{u"Appearance"_s, u"Navigation"_s, u"Learning"_s, u"Files"_s, u"Network"_s, u"Tool library"_s}));
}

QTEST_MAIN(SettingsTest)
#include "settings_test.moc"
