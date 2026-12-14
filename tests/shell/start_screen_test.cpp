// The start screen, SCR-SHELL-01: R-TYPE-003 TC-1 to TC-3, and the list of the last projects.
#include "cards.h"
#include "left_behind.h"
#include "project_name.h"
#include "short_label.h"
#include "start_screen.h"
#include "start_window.h"
#include "workspace_frame.h"

#include <QAction>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;

// The app as it starts.
struct App {
    Project project;
    Settings settings;
    StartWindow window{project, settings};
    StartScreen &screen = window.startScreen();

    App() { window.show(); }
    template <typename Widget = QAbstractButton> Widget *find(const QString &name) const { return screen.findChild<Widget *>(name); }
    void click(const QString &name) const {
        auto *button = find(name);
        QVERIFY2(button, qPrintable(name));
        button->click();
    }
    QPushButton *create() const { return find<QPushButton>(u"SCR-SHELL-01.E5"_s); }
    QLineEdit *name() const { return find<QLineEdit>(u"projectName"_s); }
    bool inches() const { return find<QRadioButton>(u"unitsInches"_s)->isChecked(); }
};

} // namespace

class StartScreenTest : public QObject {
    Q_OBJECT
private slots:
    void createsAProject();
    void addsToolSets();
    void unitsFollowTheType();
    void namesThatCannotBe_data();
    void namesThatCannotBe();
    void withoutAName();
    void aDoubleClickCreates();
    void everythingWithTheKeyboard();
    void theLastProjects();
    void saysWhenItWas();
    void aLongFolderIsShortened();
    void theFocusIsNoChoice();
};

// TC-1
void StartScreenTest::createsAProject() {
    App app;
    QVERIFY(app.screen.isVisible());
    QVERIFY(!app.window.frame().isVisible());
    QVERIFY(!app.create()->isEnabled());
    QVERIFY(!app.window.findChild<QAction *>(u"fileSave"_s)->isEnabled());
    app.click(u"type-print3d"_s);
    QVERIFY(app.create()->isEnabled());
    QTest::keyClicks(app.name(), u"bit-bins"_s);
    app.create()->click();
    QVERIFY(app.window.frame().isVisible());
    QVERIFY(!app.screen.isVisible());
    QCOMPARE(app.window.frame().workspace(), WorkspaceFrame::Model);
    QCOMPARE(app.window.windowTitle(), u"bit-bins — HackCAD"_s);
    QCOMPARE(app.project.units().id, u"mm"_s);
    QCOMPARE(app.project.toolSets(), QStringList());
    QVERIFY(app.project.parts().isEmpty());
    QVERIFY(!app.project.saveState().unsaved);
    app.window.findChild<QAction *>(u"fileClose"_s)->trigger(); // an empty project is not worth a question
    QVERIFY(app.screen.isVisible());
    QVERIFY(app.name()->text().isEmpty());
    QVERIFY(!app.create()->isEnabled());
    QCOMPARE(app.window.windowTitle(), u"HackCAD"_s);
}

// TC-2
void StartScreenTest::addsToolSets() {
    App app;
    app.click(u"type-print3d"_s);
    QVERIFY(!app.find(u"add-print3d"_s));
    app.click(u"add-motion"_s);
    app.click(u"add-electronics"_s);
    app.name()->setText(u"flying-toaster"_s);
    app.create()->click();
    QCOMPARE(app.project.type(), u"print3d"_s);
    QCOMPARE(app.project.toolSets(), QStringList({u"motion"_s, u"electronics"_s}));
    QCOMPARE(app.project.units().id, u"mm"_s);

    QVERIFY(app.window.files().close());
    app.click(u"type-woodworking"_s);
    QVERIFY(app.find(u"add-print3d"_s));
    QVERIFY(app.find(u"template-bookshelf"_s));
    app.click(u"add-print3d"_s);
    app.click(u"type-machining"_s); // what was chosen stays where it can
    QCOMPARE(app.screen.choice().toolSets, QStringList(u"print3d"_s));
}

// TC-3
void StartScreenTest::unitsFollowTheType() {
    App app;
    app.click(u"type-woodworking"_s);
    QVERIFY(app.inches());
    QCOMPARE(app.screen.choice().units, u"in_fractions"_s);
    app.click(u"type-machining"_s);
    QVERIFY(app.inches());
    QCOMPARE(app.screen.choice().units, u"in_decimals"_s);
    app.click(u"unitsMillimetres"_s);
    QVERIFY(!app.inches());
    app.click(u"type-woodworking"_s);
    QVERIFY(!app.inches());
    app.create()->click();
    QCOMPARE(app.project.units().id, u"mm"_s);
}

void StartScreenTest::namesThatCannotBe_data() {
    QTest::addColumn<QString>("name");
    for (const auto *name : {"a:b", "CON", "con.txt", "part.", "part ", "a/b", "a\\b", "a*b", "tab\there", "LPT1"})
        QTest::newRow(name) << QString::fromLatin1(name);
}

void StartScreenTest::namesThatCannotBe() {
    QFETCH(QString, name);
    App app;
    app.click(u"type-print3d"_s);
    const auto *problem = app.find<QLabel>(u"nameProblem"_s);
    QVERIFY(problem->text().isEmpty() || problem->isHidden());
    app.name()->setText(name);
    QCOMPARE(app.name()->text(), name);
    QVERIFY(!nameProblem(name).isEmpty());
    QVERIFY(!app.create()->isEnabled());
    QVERIFY(problem->isVisible());
    QCOMPARE(problem->text(), nameProblem(name));
    QTest::keyClick(app.name(), Qt::Key_Return);
    QVERIFY(app.project.isClosed());
    app.name()->setText(u"Köln 2.0 — ½ inch"_s);
    QVERIFY(app.create()->isEnabled());
    QVERIFY(problem->text().isEmpty() || problem->isHidden());
}

void StartScreenTest::withoutAName() {
    App app;
    QTest::keyClick(app.name(), Qt::Key_Return);
    QVERIFY(app.project.isClosed()); // no type yet
    app.click(u"type-machining"_s);
    app.name()->setText(u"a:b"_s);
    app.name()->clear();
    QTest::keyClick(app.name(), Qt::Key_Return);
    QVERIFY(!app.project.isClosed());
    QCOMPARE(app.window.windowTitle(), u"untitled — HackCAD"_s);
}

void StartScreenTest::aDoubleClickCreates() {
    App app;
    QTest::mouseDClick(app.find(u"type-electronics"_s), Qt::LeftButton);
    QCOMPARE(app.project.type(), u"electronics"_s);
    QVERIFY(app.window.frame().isVisible());
}

void StartScreenTest::everythingWithTheKeyboard() {
    App app;
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    auto *card = app.find(u"type-print3d"_s);
    card->setFocus();
    QTest::keyClick(card, Qt::Key_Space);
    QCOMPARE(app.screen.choice().type, u"print3d"_s);
    QApplication::processEvents(); // the tool sets show themselves
    QSet<QWidget *> reached;
    for (int i = 0; i < 60; ++i) {
        reached << app.window.focusWidget();
        QTest::keyClick(app.window.focusWidget(), Qt::Key_Tab);
    }
    for (auto *must : {static_cast<QWidget *>(app.name()), static_cast<QWidget *>(app.create()),
                       static_cast<QWidget *>(app.find(u"add-motion"_s)), static_cast<QWidget *>(app.find(u"SCR-SHELL-01.E7"_s))})
        QVERIFY2(reached.contains(must), qPrintable(must->objectName()));
}

void StartScreenTest::theLastProjects() {
    QTemporaryDir folder;
    QVERIFY(folder.isValid());
    const auto file = folder.filePath(u"Küche & Bad.hackcad"_s);
    {
        Project project;
        QVERIFY(runCommand(project, "create_part", R"({"name":"Shelf"})"));
        QVERIFY(project.save(file));
    }
    App app;
    QVERIFY(app.find<QLabel>(u"noProjects"_s));
    app.settings.addRecent(file);
    QVERIFY(!app.find<QLabel>(u"noProjects"_s));
    auto *list = app.find<QWidget>(u"SCR-SHELL-01.E6"_s);
    QAbstractButton *row = nullptr;
    for (auto *button : list->findChildren<QAbstractButton *>())
        if (button->accessibleName().contains(u"Küche & Bad"_s))
            row = button;
    QVERIFY(row);
    row->click();
    QTRY_COMPARE(app.window.windowTitle(), u"Küche & Bad — HackCAD"_s);
}

void StartScreenTest::saysWhenItWas() {
    const QDateTime now(QDate(2026, 3, 1), QTime(9, 0));
    QCOMPARE(whenItWas(now.addSecs(-3600), now), u"Today 08:00"_s);
    QCOMPARE(whenItWas(now.addSecs(-10 * 3600), now), u"Yesterday"_s);
    QCOMPARE(whenItWas(QDateTime(QDate(2026, 2, 12), QTime(9, 0)), now), u"12 Feb"_s);
    QVERIFY(whenItWas(QDateTime(QDate(2025, 12, 12), QTime(9, 0)), now).contains(u"2025"_s));
    QCOMPARE(folderName(u"/home/a/Documents/HackCAD"_s, u"/home/a"_s), QDir::toNativeSeparators(u"Documents/HackCAD"_s));
    QCOMPARE(folderName(u"/srv/HackCAD"_s, u"/home/a"_s), QDir::toNativeSeparators(u"/srv/HackCAD"_s));
}

// A long folder keeps its beginning and its end.
void StartScreenTest::aLongFolderIsShortened() {
    const auto folder = u"/projects/%1/boxes"_s.arg(u"a very long name of a folder "_s.repeated(4).trimmed());
    App app;
    app.settings.addRecent(folder + u"/lid.hackcad"_s);
    app.settings.addRecent(u"/p/box.hackcad"_s);
    QApplication::processEvents();
    const auto whole = QDir::toNativeSeparators(app.settings.recent().at(1).path);
    const auto labels = app.find<QWidget>(u"SCR-SHELL-01.E6"_s)->findChildren<ShortLabel *>();
    const ShortLabel *place = nullptr;
    for (const auto *label : labels)
        if (label->text().endsWith(u"boxes"_s))
            place = label;
    QVERIFY(place);
    QVERIFY2(place->shownText().contains(u'…'), qPrintable(place->shownText()));
    QVERIFY2(place->shownText().endsWith(u"boxes"_s), qPrintable(place->shownText()));
    QVERIFY(place->fontMetrics().horizontalAdvance(place->shownText()) <= place->width());
    QCOMPARE(place->parentWidget()->toolTip(), whole);
    QVERIFY(std::any_of(labels.begin(), labels.end(), [](const auto *label) { return label->text() == u"box"_s && label->shownText() == u"box"_s; }));
}

// The border says what is chosen, also while the focus is on another card.
void StartScreenTest::theFocusIsNoChoice() {
    App app;
    QVERIFY(QTest::qWaitForWindowActive(&app.window));
    app.name()->setFocus();
    auto *chosen = app.find(u"type-print3d"_s), *other = app.find(u"type-woodworking"_s);
    chosen->setChecked(true);
    const auto border = [](QWidget *card) { return card->grab().toImage().pixelColor(card->width() / 2, 1); };
    const auto plain = other->grab().toImage();
    const auto unchosen = border(other), highlight = border(chosen);
    QVERIFY(unchosen != highlight);
    other->setFocus(Qt::TabFocusReason);
    QVERIFY(other->hasFocus());
    QVERIFY(chosen->isChecked());
    QCOMPARE(border(other), unchosen);
    QCOMPARE(border(chosen), highlight);
    QVERIFY(other->grab().toImage() != plain); // but it shows
}

QTEST_MAIN(StartScreenTest)
#include "start_screen_test.moc"
