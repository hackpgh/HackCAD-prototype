// The windows of the app against the clauses of their screens (R-APP-915). A screen is added in three places: screens/built.json,
// clauses.json (tools/screen_clauses.py writes it) and openScreen() in screen_states.cpp.
#include "graphics.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_check.h"
#include "screen_states.h"
#include "selection.h"
#include "start_window.h"
#include "theme.h"
#include "viewport.h"
#include "workspace_frame.h"

#include <QAbstractButton>
#include <QApplication>
#include <QBoxLayout>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QMap>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <initializer_list>
#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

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
            if (!noGraphics.isEmpty() && QStringList{u"SCR-SHELL-02"_s, u"SCR-SHELL-03"_s, u"SCR-SHELL-05"_s, u"SCR-SHELL-06"_s, u"SCR-SKETCH-01"_s, u"SCR-SKETCH-02"_s, u"DLG-SKETCH-02"_s,
                                                        u"SCR-PARAM-01"_s}.contains(screen.id)) {
                all.report << name + u" not checked, because it shows the model: "_s + noGraphics;
                continue;
            }
            const auto opened = openScreen(screen.id, state);
            if (!opened.window) {
                all.failures << name + u": openScreen() in screen_states.cpp does not know how to open it"_s;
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
            useTheme(Theme::HighContrast);
            if (const auto contrasting = openScreen(screen.id, state); contrasting.window)
                pictureOf(contrasting).save(pictures.filePath(name + u" high contrast.png"_s));
            useTheme(Theme::Light);
            for (const int percent : {125, 150, 200}) { // R-APP-026 C2: in the smallest window
                setInterfaceScale(percent);
                if (const auto large = openScreen(screen.id, state); large.window)
                    pictureOf(large, {1280, 800}).save(pictures.filePath(name + u" at %1 %.png"_s.arg(percent)));
            }
            setInterfaceScale(100);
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
            const QMap<QString, QStringList> others{{u"SCR-SKETCH-01"_s, {u"face lost"_s, u"with shapes"_s, u"drawing a rectangle"_s, u"drawing what cannot be"_s, u"drawing with a crossing"_s,
                                                                                  u"changing a corner"_s, u"changing by an offset"_s, u"changing by a trim"_s}}, {u"DLG-SKETCH-01"_s, {u"in the view"_s}},
                {u"SCR-SKETCH-02"_s, {u"no rules"_s, u"nothing for the selection"_s, u"everything is held"_s, u"rules that disagree"_s}},
                {u"DLG-SKETCH-02"_s, {u"nothing fits"_s}},
                {u"SCR-PARAM-01"_s, {u"with notes"_s, u"nothing"_s}}, {u"DLG-PARAM-03"_s, {u"something is missing"_s, u"the same already"_s}}};
            for (const auto &other : state.isEmpty() ? others.value(screen.id) : QStringList()) { // in which no clause of its own has a control
                const auto path = [&](const QString &what) { return pictures.filePath(screen.id + u' ' + other + what + u".png"_s); };
                for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
                    useTheme(theme);
                    pictureOf(openScreen(screen.id, other)).save(path(theme == Theme::Light ? u""_s : theme == Theme::Dark ? u" dark"_s : u" high contrast"_s));
                }
                useTheme(Theme::Light);
                setInterfaceScale(200);
                pictureOf(openScreen(screen.id, other), {1280, 800}).save(path(u" at 200 %"_s));
                setInterfaceScale(100);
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

    for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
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
    Settings settings; // which leaves the theme to the system
    followAppearance(settings);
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
