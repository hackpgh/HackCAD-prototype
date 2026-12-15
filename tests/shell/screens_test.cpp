// The windows of the app against the clauses of their screens (R-APP-915). A screen is added in three places: screens/built.json,
// clauses.json (tools/screen_clauses.py writes it) and openScreen() below.
#include "delete_parameter_dialog.h"
#include "fake_reports.h"
#include "graphics.h"
#include "left_behind.h"
#include "project.h"
#include "report_dialog.h"
#include "restore_dialog.h"
#include "screen_check.h"
#include "selection.h"
#include "settings_dialog.h"
#include "start_window.h"
#include "status_bar.h"
#include "tester_reports.h"
#include "theme.h"
#include "type_dialog.h"
#include "value_field.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QApplication>
#include <QBoxLayout>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHelpEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

// A window and the project it shows.
struct Opened {
    std::unique_ptr<QTemporaryDir> folder; // for recovery data, when the screen shows some
    std::unique_ptr<Project> project = std::make_unique<Project>();
    std::unique_ptr<Settings> settings = std::make_unique<Settings>();
    std::unique_ptr<ProjectTypes> types;
    std::unique_ptr<Selection> selection;
    std::unique_ptr<FakeStore> store;            // tester reports: never the computer's own store
    std::unique_ptr<RecordingSink> sink;         // nor GitHub
    std::unique_ptr<TesterReports> reports;
    std::unique_ptr<QWidget> window;
    std::function<QWidget *()> popup; // opens what stands over the window, once that is shown
};

bool addParameter(Project &project, const QByteArray &name, const QByteArray &formula) {
    return runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":"length"})");
}

// The value field as in its mockup: while a name is typed, while a formula is, and while nobody edits it.
void openValueFields(Opened &opened) {
    auto &project = *opened.project;
    for (const auto &[name, value] : {std::pair{"r_corner", "12"}, {"r_grip", "30"}, {"r_bend", "3"}, {"height", "105"}})
        addParameter(project, name, value);
    runCommand(project, "create_part", R"({"name":"Body"})");
    for (int i = 0; i < 2; ++i) // in the place of the mockup's fillets
        runCommand(project, "add_extrude", R"({"part":"part-1","width":"r_corner","depth":40,"distance":20})");

    opened.window = std::make_unique<QWidget>();
    auto *columns = new QHBoxLayout(opened.window.get());
    columns->setContentsMargins(16, 16, 16, 16);
    columns->setSpacing(28);
    QList<ValueField *> fields;
    const QString texts[][3] = {{u"While a name is typed"_s, u"Fillet"_s, u"Radius:"_s}, {u"While a formula is typed"_s, u"Extrude"_s, u"Distance:"_s},
                                {u"When the field is not being edited"_s, u"Fillet"_s, u"Radius:"_s}};
    for (const auto &[when, feature, label] : texts) {
        auto *column = new QVBoxLayout;
        column->setSpacing(10);
        auto *grey = new QLabel(when);
        grey->setForegroundRole(QPalette::PlaceholderText);
        auto *title = new QLabel(feature);
        auto bold = title->font();
        bold.setBold(true);
        title->setFont(bold);
        column->addWidget(grey);
        column->addWidget(title);
        auto *row = new QHBoxLayout;
        row->setSpacing(8);
        auto *beside = new QLabel(label);
        beside->setFixedWidth(60);
        fields << new ValueField(project);
        fields.last()->setFixedWidth(190);
        beside->setBuddy(fields.last()->line());
        row->addWidget(beside, 0, Qt::AlignTop);
        row->addWidget(fields.last(), 0, Qt::AlignTop);
        row->addStretch();
        column->addLayout(row);
        column->addStretch();
        columns->addLayout(column);
    }
    fields[2]->setOwner(u"extrude-2"_s);
    fields[2]->setFormula(u"r_corner"_s);
    opened.window->setMinimumHeight(190); // for what stands over it
    opened.popup = [fields]() -> QWidget * {
        const auto type = [](ValueField *field, const QString &text) {
            QFocusEvent focus(QEvent::FocusIn); // only one can have it, and the mockup shows two
            QApplication::sendEvent(field->line(), &focus);
            QTest::keyClicks(field->line(), text);
        };
        type(fields[1], u"height - 20"_s);
        type(fields[0], u"=r_"_s);
        QHelpEvent hover(QEvent::ToolTip, {5, 5}, fields[2]->line()->mapToGlobal(QPoint(5, 5)));
        QApplication::sendEvent(fields[2]->line(), &hover);
        for (int i = 0; i < fields.size(); ++i) // the same parts of the other fields
            for (auto *part : fields[i]->findChildren<QWidget *>(QRegularExpression(u"^SCR-PARAM-02"_s)))
                if (!part->isVisible() || (i == 1 && part == fields[i]->line()))
                    part->setObjectName(QString());
        return fields[0]->findChild<QListWidget *>();
    };
}

// Opens a screen in a state that built.json names, or in that of its mockup. Without a window when nobody has said how.
Opened openScreen(const QString &screen, const QString &state) {
    Opened opened;
    if (screen == u"SCR-SHELL-01" && state.isEmpty()) {
        opened.folder = std::make_unique<QTemporaryDir>();
        const auto now = QDateTime::currentDateTime();
        const std::pair<QString, int> files[] = {{u"desk organizer"_s, 210}, {u"Glowforge tray"_s, 45}, {u"cam slider"_s, 12},
                                                 {u"flying toaster"_s, 5}, {u"bit bins"_s, 3}, {u"bookshelf"_s, 1}, {u"phone stand"_s, 0}};
        for (const auto &[name, days] : files) // the oldest first
            opened.settings->addRecent(opened.folder->filePath(u"HackCAD/"_s + name + u".hackcad"_s), now.addDays(-days));
        auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
        window->findChild<QAbstractButton *>(u"type-print3d"_s)->click();
        window->findChild<QAbstractButton *>(u"add-motion"_s)->click();
        window->findChild<QLineEdit *>(u"projectName"_s)->setText(u"phone stand"_s);
        opened.window = std::move(window);
    }
    if (screen == u"SCR-SHELL-05" && (state.isEmpty() || state == u"all tools")) {
        if (!state.isEmpty()) {
            opened.settings->setShowsAllTools(true);
            opened.settings->setShrunkGroups({u"Woodworking"_s, u"Motion"_s});
        }
        opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {u"motion"_s, u"electronics"_s}});
        runCommand(*opened.project, "create_part", R"({"name":"Body"})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":80,"depth":50,"distance":40})");
        opened.window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    }
    if ((screen == u"SCR-SHELL-02" && state.isEmpty()) || (screen == u"SCR-SHELL-06" && (state.isEmpty() || state == u"axes chosen"))) {
        if (!state.isEmpty())
            opened.settings->setCornerWidget(CornerWidget::Axes);
        opened.project->create(Project::Start{u"woodworking"_s, u"bookshelf"_s, {}, {}});
        // Boards stand in for the mockups' models, which need sketches, joints and holes.
        runCommand(*opened.project, "create_part", R"({"name":"Shelf"})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":600,"depth":240,"distance":18})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":18,"depth":240,"distance":300})");
        opened.window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
    }
    if (screen == u"SCR-SHELL-04" && state.isEmpty()) {
        opened.folder = std::make_unique<QTemporaryDir>();
        auto now = std::make_shared<QDateTime>(QDate::currentDate(), QTime(14, 31));
        opened.project = std::make_unique<Project>(Project::Recovery{opened.folder->path(), [now] { return *now; }});
        runCommand(*opened.project, "create_part", R"({"name":"Cube"})");
        runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":40,"depth":40,"distance":10})");
        opened.selection = std::make_unique<Selection>();
        *now = now->addSecs(60);
        const auto copied = [&] {
            opened.project->tick();
            return opened.project->saveState().copied.isValid();
        };
        if (QTest::qWaitFor(copied)) {
            auto bar = std::make_unique<StatusBar>(*opened.project, opened.selection.get());
            bar->setMessage(u"2 things free: height, position"_s); // the sketcher will say it
            for (std::uint32_t face = 1; face <= 6; ++face)
                if (const auto size = opened.project->measureFace(u"extrude-1"_s, face); size && size->area > 1000)
                    opened.selection->set({{"extrude-1", render::Kind::face, face}});
            opened.window = std::move(bar);
        }
    }
    if ((screen == u"DLG-SHELL-03" && QStringList{u""_s, u"page Learning"_s, u"page Files"_s, u"page Tester reports"_s}.contains(state)) ||
        (screen == u"DLG-HELP-02" && state.isEmpty())) {
        opened.types = std::make_unique<ProjectTypes>(*opened.settings);
        opened.store = std::make_unique<FakeStore>();
        opened.sink = std::make_unique<RecordingSink>();
        opened.reports = std::make_unique<TesterReports>(*opened.settings, *opened.store, *opened.sink);
        opened.window = std::make_unique<SettingsDialog>(*opened.settings, *opened.types, nullptr, opened.reports.get());
        const int page = screen == u"DLG-HELP-02" || state == u"page Tester reports" ? 3 : state.isEmpty() ? 0 : state == u"page Learning" ? 1 : 2;
        opened.window->findChild<QListWidget *>(u"settingsPages"_s)->setCurrentRow(page);
        if (screen == u"DLG-HELP-02") { // as in the mockup: a token was just saved
            opened.reports->saveToken(u"ghp_EXAMPLE"_s);
            if (!QTest::qWaitFor([&] { return opened.reports->tokenState() == TesterReports::TokenState::Saved; }))
                opened.window.reset();
        }
    }
    if (screen == u"DLG-HELP-01" && state.isEmpty()) {
        opened.store = std::make_unique<FakeStore>();
        opened.store->saved = u"ghp_EXAMPLE"_s;
        opened.sink = std::make_unique<RecordingSink>();
        opened.reports = std::make_unique<TesterReports>(*opened.settings, *opened.store, *opened.sink);
        opened.reports->setDetails([] { // those of the mockup
            return report::Details{"0.1.0", "214", "Windows 11, x86_64", "Intel(R) UHD Graphics", "31.0.101", "Model"};
        });
        opened.reports->setDraft(u"Fillet fails on the lip of the phone stand"_s,
                                 u"I picked the short edge at the front of the lip and typed 2 mm.\nI expected a round edge. "
                                 "The fillet turned red and the edge stayed sharp."_s);
        opened.window = std::make_unique<ReportDialog>(*opened.reports);
    }
    if (screen == u"DLG-SHELL-01" && state.isEmpty()) {
        opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {u"motion"_s}});
        opened.types = std::make_unique<ProjectTypes>(*opened.settings);
        opened.window = std::make_unique<TypeDialog>(*opened.project, *opened.types);
    }
    if (screen == u"SCR-SHELL-03" && (state.isEmpty() || state == u"no match")) {
        opened.project->create(Project::Start{u"print3d"_s, u"flying toaster"_s, {}, {}});
        auto window = std::make_unique<StartWindow>(*opened.project, *opened.settings);
        window->tools().build(u"edges"_s, [] {}, [] {}); // a later issue will; the mockup has it
        window->frame().setWorkspace(WorkspaceFrame::Drawing);
        opened.popup = [&frame = window->frame(), state] {
            frame.searchFor(state.isEmpty() ? u"fil"_s : u"qqq"_s);
            return QApplication::activePopupWidget();
        };
        opened.window = std::move(window);
    }
    if (screen == u"SCR-PARAM-02" && state.isEmpty())
        openValueFields(opened);
    if (screen == u"DLG-PARAM-02" && (state.isEmpty() || state == u"places open" || state == u"no other")) {
        addParameter(*opened.project, "wall", "2");
        if (state != u"no other")
            addParameter(*opened.project, "fit_slip", "0.2"), addParameter(*opened.project, "lid_h", "12");
        runCommand(*opened.project, "create_part", R"({"name":"Body"})");
        for (int i = 0; i < 5; ++i)
            runCommand(*opened.project, "add_extrude", R"({"part":"part-1","width":"wall","depth":40,"distance":"wall"})");
        opened.selection = std::make_unique<Selection>();
        for (const auto &parameter : readParameters(*opened.project))
            if (parameter.name == u"wall")
                opened.window = std::make_unique<DeleteParameterDialog>(*opened.project, *opened.selection, parameter);
        if (state == u"places open" && opened.window)
            opened.window->findChild<QAbstractButton *>(u"DLG-PARAM-02.E4"_s)->click();
    }
    if (screen == u"DLG-SHELL-02" && state.isEmpty())
        opened.window = std::make_unique<RestoreDialog>(*opened.project,
            Project::Recoverable{u"id"_s, u"bookshelf"_s, u"bookshelf.hackcad"_s, 7, QDateTime(QDate::currentDate(), QTime(14, 32))});
    return opened;
}

// The window with what stands over it. A popup is a window of its own, which is not in the picture of the one below.
QImage pictureOf(const Opened &opened, QSize size = {1440, 900}) {
    auto picture = takePicture(*opened.window, size);
    if (opened.popup) {
        auto *popup = opened.popup();
        if (!popup || !QTest::qWaitForWindowExposed(popup))
            return {};
        picture = opened.window->grab().toImage(); // opening it may have changed what is below
        QPainter painter(&picture);
        painter.drawPixmap(opened.window->mapFromGlobal(popup->pos()), popup->grab());
        for (auto *other : opened.window->findChildren<QWidget *>())
            if (other != popup && other->isWindow() && other->isVisible())
                painter.drawPixmap(opened.window->mapFromGlobal(other->pos()), other->grab());
    }
    return picture;
}

// The contrast of two colours as WCAG defines it, from 1 to 21.
double contrast(const QColor &a, const QColor &b) {
    const auto luminance = [](const QColor &colour) {
        const auto linear = [](double part) { return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(colour.redF()) + 0.7152 * linear(colour.greenF()) + 0.0722 * linear(colour.blueF());
    };
    const auto [dark, light] = std::minmax({luminance(a), luminance(b)});
    return (light + 0.05) / (dark + 0.05);
}

// A screen that is in no design, with one clause of each sort.
Screen trialScreen(const QJsonObject &built) {
    return {u"SCR-TRIAL-01"_s, u"Trial"_s,
            {{u"E1"_s, u"\"Create\" button | — | primary"_s},
             {u"E2"_s, u"Message \"Save changes to ‹name›?\" | the project | such as \"lamp\""_s},
             {u"E3"_s, u"\"Section on\" chip | — | while the panel is closed"_s},
             {u"E4"_s, u"Picture | the model | no words"_s}},
            {u"E3"_s}, built};
}

} // namespace

class ScreensTest : public QObject {
    Q_OBJECT
private slots:
    void init() { useTheme(Theme::Light); }

    void everyScreenMatchesItsClauses();
    void aMissingOrRewordedElementFails();
    void fusionInLightAndDark();
    void followsTheSystem();

    void wordingIsExactExceptForPlaceholders();
    void saysWhatItDidNotCheck();
    void anElementOfAnotherStateNeedsThatState();
    void hiddenDoubleAndUnlistedControlsFail();
    void mistakesInTheListFail();
    void picturesShowLetters();
};

// Also takes the pictures that the CI run offers (C5), and writes the report beside them.
void ScreensTest::everyScreenMatchesItsClauses() {
    const QDir pictures(QStringLiteral(HACKCAD_PICTURES));
    QVERIFY(QDir(pictures).removeRecursively()); // a picture of a screen that is gone would look like a new one
    QVERIFY(pictures.mkpath(u"."_s));

    Findings all;
    const auto screens = readScreens(QStringLiteral(HACKCAD_SCREENS), all.failures);
    QVERIFY(!screens.isEmpty());
    QStringList ids;
    for (const auto &screen : screens)
        ids << screen.id;
    static const QRegularExpression partName(u"^((?:SCR|DLG)-[A-Z]+-\\d+)\\.E\\d+[a-z]?$"_s);
    const auto noGraphics = missingGraphics(); // then the view shows a message instead of its controls
    QVERIFY2(noGraphics.isEmpty() || !graphicsRequired(), qPrintable(noGraphics));
    for (const auto &screen : screens) {
        for (const auto &state : screen.states()) {
            const auto name = state.isEmpty() ? screen.id : screen.id + u' ' + state;
            if (!noGraphics.isEmpty() && QStringList{u"SCR-SHELL-02"_s, u"SCR-SHELL-03"_s, u"SCR-SHELL-05"_s, u"SCR-SHELL-06"_s}.contains(screen.id)) {
                all.report << name + u" not checked, because it shows the model: "_s + noGraphics;
                continue;
            }
            const auto opened = openScreen(screen.id, state);
            if (!opened.window) {
                all.failures << name + u": openScreen() in screens_test.cpp does not know how to open it"_s;
                continue;
            }
            const auto image = pictureOf(opened);
            if (image.isNull() || !image.save(pictures.filePath(name + u".png"_s)))
                all.failures << name + u": no picture could be taken"_s;
            const auto findings = checkScreen(screen, *opened.window, state);
            all.failures << findings.failures;
            all.report << findings.report;
            for (const auto *part : opened.window->findChildren<QObject *>()) {
                const auto match = partName.match(part->objectName());
                if (match.hasMatch() && !ids.contains(match.captured(1)))
                    all.failures << part->objectName() + u" has a control, but its screen is not in built.json"_s;
            }
            useTheme(Theme::Dark); // only to be looked at
            if (const auto dark = openScreen(screen.id, state); dark.window)
                pictureOf(dark).save(pictures.filePath(name + u" dark.png"_s));
            useTheme(Theme::Light);
            if (const auto small = openScreen(screen.id, state); qobject_cast<StartWindow *>(small.window.get())) {
                pictureOf(small, {1280, 720}).save(pictures.filePath(name + u" at 1280 x 720.png"_s));
            }
            if (screen.id == u"SCR-SHELL-05" && !state.isEmpty()) { // the groups in other ways, to be looked at
                const QStringList others{u"All crafts"_s, u"Woodworking"_s, u"3D print"_s, u"Machining"_s,
                                         u"Motion"_s, u"CNC toolpaths"_s, u"Casting"_s};
                const std::pair<QString, QStringList> ways[] = {{u" none shrunk"_s, {}}, {u" only Electronics"_s, others},
                                                                {u" every one shrunk"_s, others + QStringList{u"Electronics"_s}}};
                for (const auto &[what, shrunk] : ways) {
                    const auto groups = openScreen(screen.id, state);
                    groups.settings->setShrunkGroups(shrunk);
                    pictureOf(groups, {1280, 720}).save(pictures.filePath(name + what + u".png"_s));
                }
            }
            if (screen.id == u"SCR-SHELL-06") { // with a button on, which no clause of its own describes
                for (const auto theme : {Theme::Light, Theme::Dark}) {
                    useTheme(theme);
                    const auto panning = openScreen(screen.id, state);
                    panning.window->findChild<QAbstractButton *>(u"SCR-SHELL-06.E9"_s)->click();
                    pictureOf(panning).save(pictures.filePath(name + (theme == Theme::Light ? u" Pan on.png"_s : u" Pan on dark.png"_s)));
                    const auto tilted = openScreen(screen.id, state); // S5
                    auto &view = static_cast<StartWindow &>(*tilted.window).viewport();
                    auto camera = view.camera();
                    camera.rotate(camera.back(), 35, camera.centre);
                    view.setCamera(camera);
                    pictureOf(tilted).save(pictures.filePath(name + (theme == Theme::Light ? u" tilted.png"_s : u" tilted dark.png"_s)));
                }
                useTheme(Theme::Light);
            }
        }
    }
    const auto text = all.report.join(u'\n') + u'\n';
    QFile report(pictures.filePath(u"report.txt"_s));
    QVERIFY(report.open(QIODevice::WriteOnly));
    report.write(text.toUtf8());
    qInfo().noquote() << text;
    QVERIFY2(all.failures.isEmpty(), qPrintable(all.failures.join(u'\n')));
}

// R-APP-915 TC-1
void ScreensTest::aMissingOrRewordedElementFails() {
    QStringList mistakes;
    const auto screens = readScreens(QStringLiteral(HACKCAD_SCREENS), mistakes);
    QCOMPARE(mistakes, QStringList());
    const auto screen = std::find_if(screens.begin(), screens.end(), [](const Screen &s) { return s.id == u"SCR-SHELL-02"; });
    QVERIFY(screen != screens.end());
    auto onlyMenu = *screen;
    onlyMenu.built = {{u"E13"_s, screen->built[u"E13"]}}; // so that this stays true when E8 is built

    Project project;
    Settings settings;
    StartWindow window(project, settings);
    for (auto *part : window.findChildren<QWidget *>()) {
        if (part->objectName().startsWith(screen->id) && part->objectName() != u"SCR-SHELL-02.E13")
            part->setObjectName(QString());
    }
    auto findings = checkScreen(onlyMenu, window);
    QCOMPARE(findings.failures, QStringList());
    QVERIFY(findings.report.contains(u"  E8 not built yet: "_s + screen->clauses[u"E8"].toString().section(u" | "_s, 0, 0)));

    auto *edit = window.findChild<QMenu *>(u"editMenu"_s);
    QVERIFY(edit);
    edit->setTitle(u"&Change"_s);
    findings = checkScreen(onlyMenu, window);
    QCOMPARE(findings.failures.size(), 1);
    QVERIFY(findings.failures.first().contains(u"SCR-SHELL-02.E13"));
    QVERIFY(findings.failures.first().contains(u"\"Edit\""));
    edit->setTitle(u"&Edit"_s);
    QCOMPARE(checkScreen(onlyMenu, window).failures, QStringList());

    window.menuBar()->setObjectName(QString());
    findings = checkScreen(onlyMenu, window);
    QCOMPARE(findings.failures.size(), 1);
    QVERIFY(findings.failures.first().contains(u"SCR-SHELL-02.E13"));
}

// R-APP-915 TC-2; each system's CI run repeats it
void ScreensTest::fusionInLightAndDark() {
    QCOMPARE(QApplication::style()->name(), u"fusion"_s);
    Project project;
    Settings settings;
    const auto light = takePicture(*std::make_unique<StartWindow>(project, settings));
    QCOMPARE(light.size(), QSize(1440, 900));
    QCOMPARE(light.devicePixelRatio(), 1.0);
    QCOMPARE(light.pixelColor(720, 880), themePalette(Theme::Light).window().color());

    useTheme(Theme::Dark); // reaches windows that are already open only while the app's event loop runs
    QCOMPARE(QApplication::style()->name(), u"fusion"_s);
    QCOMPARE(takePicture(*std::make_unique<StartWindow>(project, settings)).pixelColor(720, 880), themePalette(Theme::Dark).window().color());

    for (const auto theme : {Theme::Light, Theme::Dark}) {
        const auto palette = themePalette(theme);
        for (const auto &[text, ground] : std::initializer_list<std::pair<QPalette::ColorRole, QPalette::ColorRole>>{
                 {QPalette::WindowText, QPalette::Window}, {QPalette::Text, QPalette::Base},
                 {QPalette::Text, QPalette::AlternateBase}, {QPalette::ButtonText, QPalette::Button},
                 {QPalette::HighlightedText, QPalette::Highlight}, {QPalette::PlaceholderText, QPalette::Base},
                 {QPalette::Link, QPalette::Base}, {QPalette::LinkVisited, QPalette::Base},
                 {QPalette::ToolTipText, QPalette::ToolTipBase}})
            QVERIFY2(contrast(palette.color(text), palette.color(ground)) >= 4.5,
                     qPrintable(u"theme %1, text %2"_s.arg(int(theme)).arg(int(text))));
    }
}

void ScreensTest::followsTheSystem() {
    followSystemTheme();
    const auto wanted = [] {
        return themePalette(QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? Theme::Dark : Theme::Light);
    };
    QCOMPARE(QApplication::palette().window(), wanted().window());
    const auto before = QGuiApplication::styleHints()->colorScheme();
    const auto other = before == Qt::ColorScheme::Dark ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark;
    QGuiApplication::styleHints()->setColorScheme(other);
    if (QGuiApplication::styleHints()->colorScheme() != other)
        QSKIP("Without a display there is no system theme to change; run with QT_QPA_PLATFORM=cocoa, windows or xcb");
    QTRY_COMPARE(QApplication::palette().window(), wanted().window());
    QCOMPARE(QApplication::palette("QMenu").window(), wanted().window());
    QCOMPARE(QApplication::style()->name(), u"fusion"_s);
    QGuiApplication::styleHints()->unsetColorScheme();
}

void ScreensTest::wordingIsExactExceptForPlaceholders() {
    QWidget window;
    auto *layout = new QVBoxLayout(&window);
    auto *create = new QPushButton(u"&Create"_s);
    auto *message = new QLabel(u"Save changes to lamp?"_s);
    layout->addWidget(create);
    layout->addWidget(message);
    create->setObjectName(u"SCR-TRIAL-01.E1"_s);
    message->setObjectName(u"SCR-TRIAL-01.E2"_s);
    const auto screen = trialScreen({{u"E1"_s, QJsonObject()}, {u"E2"_s, QJsonObject{{u"except"_s, QJsonObject{{u"lamp"_s, u"example"_s}}}}}});
    QCOMPARE(checkScreen(screen, window).failures, QStringList());

    for (const auto &text : {u"Create project"_s, u"create"_s, QString()}) {
        create->setText(text);
        const auto failures = checkScreen(screen, window).failures;
        QCOMPARE(failures.size(), 1);
        QVERIFY(failures.first().startsWith(u"SCR-TRIAL-01.E1 does not say \"Create\""));
    }
    create->setText(u"Create"_s);
    message->setText(u"Save changes?"_s);
    QCOMPARE(checkScreen(screen, window).failures.size(), 1);
}

void ScreensTest::saysWhatItDidNotCheck() {
    QWidget window;
    auto *layout = new QVBoxLayout(&window);
    auto *message = new QLabel(u"Save changes to lamp?"_s), *picture = new QLabel;
    layout->addWidget(message);
    layout->addWidget(picture);
    message->setObjectName(u"SCR-TRIAL-01.E2"_s);
    picture->setObjectName(u"SCR-TRIAL-01.E4"_s);
    const auto findings = checkScreen(
        trialScreen({{u"E2"_s, QJsonObject{{u"except"_s, QJsonObject{{u"lamp"_s, u"example"_s}}}}}, {u"E4"_s, QJsonObject()}}), window);
    QCOMPARE(findings.failures, QStringList());
    QCOMPARE(findings.report, QStringList({u"SCR-TRIAL-01 Trial"_s, u"  E1 not built yet: \"Create\" button"_s,
                                           u"  E2 built, 1 wordings checked; not checked: \"lamp\" (example)"_s,
                                           u"  E3 not built yet: \"Section on\" chip (not in the mockup: exists only in another state)"_s,
                                           u"  E4 built, no fixed wording to check"_s}));
}

void ScreensTest::anElementOfAnotherStateNeedsThatState() {
    const auto screen = trialScreen({{u"E3"_s, QJsonObject{{u"state"_s, u"panel closed"_s}}}});
    QCOMPARE(screen.states(), QStringList({QString(), u"panel closed"_s}));
    QWidget window;
    const auto here = checkScreen(screen, window);
    QCOMPARE(here.failures, QStringList());
    QVERIFY(here.report.contains(u"  E3 not checked here, but in the state \"panel closed\""_s));
    QCOMPARE(checkScreen(screen, window, u"panel closed"_s).failures.size(), 1); // and there it is missing
    QVERIFY(!openScreen(screen.id, u"panel closed"_s).window); // which fails the test of every screen
}

void ScreensTest::hiddenDoubleAndUnlistedControlsFail() {
    QWidget window;
    auto *layout = new QVBoxLayout(&window);
    auto *first = new QPushButton(u"Create"_s), *second = new QPushButton(u"Create"_s);
    layout->addWidget(first);
    layout->addWidget(second);
    first->setObjectName(u"SCR-TRIAL-01.E1"_s);
    const auto failure = [&](const QJsonObject &built) { return checkScreen(trialScreen(built), window).failures.join(u'\n'); };
    const QJsonObject built{{u"E1"_s, QJsonObject()}};
    QCOMPARE(failure(built), QString());
    QVERIFY(failure({}).contains(u"SCR-TRIAL-01.E1 has a control, but is not listed as built"));
    first->hide();
    QVERIFY(failure(built).contains(u"its control is hidden"));
    first->show();
    second->setObjectName(first->objectName());
    QVERIFY(failure(built).contains(u"several controls"));
}

void ScreensTest::mistakesInTheListFail() {
    QTemporaryDir folder;
    const auto write = [&](const QString &name, const QByteArray &text) {
        QFile file(folder.filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
    };
    write(u"clauses.json"_s, R"({"SCR-TRIAL-01":{"title":"Trial","clauses":{"E1":"\"Create\" button","E3":"Chip"},"not_in_mockup":["E3"]}})");
    write(u"built.json"_s, R"({"SCR-TRIAL-01":{"E1":{"word":[],"words":["Make"],"except":{"Delete":"later"}},"E3":{},"E9":{}},"SCR-TRIAL-02":{}})");
    QStringList failures;
    readScreens(folder.path(), failures);
    const auto text = failures.join(u'\n');
    QCOMPARE(failures.size(), 6);
    for (const auto &part : {u"unknown option \"word\""_s, u"\"Make\""_s, u"\"Delete\""_s, u"SCR-TRIAL-01.E3 is not in the mockup"_s,
                             u"SCR-TRIAL-01.E9 is listed as built"_s, u"SCR-TRIAL-02 is not in clauses.json"_s})
        QVERIFY2(text.contains(part), qPrintable(text));

    write(u"built.json"_s, "{");
    failures.clear();
    QVERIFY(readScreens(folder.path(), failures).isEmpty());
    QCOMPARE(failures.size(), 1);
}

// Without a usable font every letter is the same box, and the pictures are worthless.
void ScreensTest::picturesShowLetters() {
    QLabel label(u"O"_s);
    label.setFixedSize(40, 40);
    const auto round = label.grab().toImage();
    label.setText(u"L"_s);
    QVERIFY2(label.grab().toImage() != round, "No font was found for the pictures");
}

QTEST_MAIN(ScreensTest)
#include "screens_test.moc"
