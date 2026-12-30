// The windows of the app against the clauses of their screens (R-APP-915). A screen is added in two places: screens/built.json with
// clauses.json (tools/screen_clauses.py writes it), and a file of its own, screens/<screen>.cpp, that says how it opens. This test
// reads both and has no list of screens or states in it.
#include "graphics.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_check.h"
#include "screen_states.h"
#include "selection.h"
#include "shard.h"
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
#include <QList>
#include <QMenu>
#include <QMenuBar>
#include <QProxyStyle>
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

/** The name of the style that draws the app, which is below the one that adds the scale and the outlines. */
QString styleName() {
    const auto *proxy = qobject_cast<const QProxyStyle *>(QApplication::style());
    return proxy ? proxy->baseStyle()->name() : QApplication::style()->name();
}

} // namespace

class ScreensTest : public QObject {
    Q_OBJECT
private slots:
    void init() { useTheme(Theme::Light); }

    void cleanupTestCase();

    void everyScreenMatchesItsClauses_data();
    void everyScreenMatchesItsClauses();
    void everyRegistrationIsOfAScreenInTheList();
    void aMissingOrRewordedElementFails();
    void fusionInLightAndDark();
    void followsTheSystem();

    void wordingIsExactExceptForPlaceholders();
    void saysWhatItDidNotCheck();
    void anElementOfAnotherStateNeedsThatState();
    void hiddenDoubleAndUnlistedControlsFail();
    void mistakesInTheListFail();
    void picturesShowLetters();

private:
    QList<Screen> m_screens;
    QStringList m_report;
    bool m_isFirst = true;
};

void ScreensTest::everyScreenMatchesItsClauses_data() {
    QTest::addColumn<QString>("id");
    QTest::addColumn<QString>("state");
    QStringList mistakes;
    m_screens = readScreens(QStringLiteral(HACKCAD_SCREENS), mistakes);
    Shard shard;
    for (const auto &screen : std::as_const(m_screens))
        for (const auto &state : screen.states())
            if (shard.takes(needsGraphics(screen.id)))
                QTest::newRow(qPrintable(screen.id + u' ' + state)) << screen.id << state;
    if (shard.takesNone())
        QTest::newRow(Shard::NOT_HERE) << QString() << QString();
    QCOMPARE(mistakes, QStringList());
    QVERIFY(!m_screens.isEmpty());
}

// Also takes the pictures that the CI run offers (C5); cleanupTestCase() puts the report beside them.
void ScreensTest::everyScreenMatchesItsClauses() {
    QFETCH(const QString, id);
    QFETCH(const QString, state);
    if (id.isEmpty())
        QSKIP(Shard::NOT_HERE);
    const QDir pictures(QStringLiteral(HACKCAD_PICTURES));
    // A picture of a screen that is gone would look like a new one. Runs that share the work share the folder too, and a test
    // before them empties it (tests/CMakeLists.txt).
    if (std::exchange(m_isFirst, false) && !Shard().isPart())
        QVERIFY(QDir(pictures).removeRecursively());
    QVERIFY(pictures.mkpath(u"."_s));

    static const QRegularExpression partName(u"^((?:SCR|DLG)-[A-Z]+-\\d+)\\.E\\d+[a-z]?$"_s);
    const auto screenOf = [this](const QString &wanted) {
        return std::find_if(m_screens.cbegin(), m_screens.cend(), [&](const Screen &one) { return one.id == wanted; });
    };
    const auto &screen = *screenOf(id);
    const auto *setup = setupOf(id);
    const auto name = state.isEmpty() ? id : id + u' ' + state;
    // Without graphics the view shows a message instead of its controls.
    if (const auto missing = needsGraphics(id) ? missingGraphics() : QString(); !missing.isEmpty()) {
        QVERIFY2(!graphicsRequired(), qPrintable(missing));
        m_report << name + u" not checked, because it shows the model: "_s + missing;
        QSKIP(qPrintable(missing));
    }
    Findings all;
    const auto opened = openScreen(screen.id, state);
    QVERIFY2(opened.window, qPrintable(name + u": no file in screens/ registers how to open it"_s));
    const auto image = pictureOf(opened);
    if (image.isNull() || !image.save(pictures.filePath(name + u".png"_s)))
        all.failures << name + u": no picture could be taken"_s;
    const auto findings = checkScreen(screen, *opened.window, state);
    all.failures << findings.failures;
    all.report << findings.report;
    for (const auto *part : opened.window->findChildren<QObject *>()) {
        const auto match = partName.match(part->objectName());
        if (match.hasMatch() && screenOf(match.captured(1)) == m_screens.cend())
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
    if (const auto smaller = openScreen(screen.id, state); qobject_cast<StartWindow *>(smaller.window.get()))
        pictureOf(smaller, {1280, 720}).save(pictures.filePath(name + u" at 1280 x 720.png"_s));
    if (setup && setup->morePictures)
        setup->morePictures(state, name, pictures);
    for (const auto &other : state.isEmpty() && setup ? setup->pictureStates : QStringList()) { // in which no clause of its own has a control
        const auto path = [&](const QString &what) { return pictures.filePath(screen.id + u' ' + other + what + u".png"_s); };
        for (const auto theme : {Theme::Light, Theme::Dark, Theme::HighContrast}) {
            useTheme(theme);
            if (!pictureOf(openScreen(screen.id, other)).save(path(theme == Theme::Light ? u""_s : theme == Theme::Dark ? u" dark"_s : u" high contrast"_s)))
                all.failures << screen.id + u' ' + other + u": no picture could be taken"_s;
        }
        useTheme(Theme::Light);
        setInterfaceScale(200);
        pictureOf(openScreen(screen.id, other), {1280, 800}).save(path(u" at 200 %"_s));
        setInterfaceScale(100);
    }
    m_report << all.report;
    QVERIFY2(all.failures.isEmpty(), qPrintable(all.failures.join(u'\n')));
}

void ScreensTest::cleanupTestCase() {
    if (m_report.isEmpty())
        return;
    const auto text = m_report.join(u'\n') + u'\n';
    const Shard shard;
    QFile report(QDir(QStringLiteral(HACKCAD_PICTURES)).filePath(shard.isPart() ? u"report "_s + shard.name() + u".txt"_s : u"report.txt"_s));
    QVERIFY(report.open(QIODevice::WriteOnly));
    report.write(text.toUtf8());
    qInfo().noquote() << text;
}

// A file of screens/ that registers a screen no longer in built.json, or one screen twice, is a mistake that nothing else would show.
void ScreensTest::everyRegistrationIsOfAScreenInTheList() {
    QStringList mistakes;
    QStringList ids;
    for (const auto &screen : readScreens(QStringLiteral(HACKCAD_SCREENS), mistakes))
        ids << screen.id;
    QCOMPARE(mistakes, QStringList());
    QVERIFY(!registeredScreens().empty());
    QStringList seen;
    for (const auto &setup : registeredScreens()) {
        QVERIFY2(!seen.contains(setup.id), qPrintable(setup.id + u" is registered twice"_s));
        seen << setup.id;
        QVERIFY2(ids.contains(setup.id), qPrintable(setup.id + u" is registered, but is not in built.json"_s));
        QVERIFY2(setup.open, qPrintable(setup.id + u" is registered without a way to open it"_s));
        for (const auto &state : setup.pictureStates)
            QVERIFY2(setup.knows(state), qPrintable(setup.id + u" is to be pictured in the state \""_s + state + u"\", which it does not open"_s));
    }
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
    QCOMPARE(styleName(), u"fusion"_s);
    Project project;
    Settings settings;
    const auto light = takePicture(*std::make_unique<StartWindow>(project, settings));
    QCOMPARE(light.size(), QSize(1440, 900));
    QCOMPARE(light.devicePixelRatio(), 1.0);
    QCOMPARE(light.pixelColor(720, 880), themePalette(Theme::Light).window().color());

    useTheme(Theme::Dark); // reaches windows that are already open only while the app's event loop runs
    QCOMPARE(styleName(), u"fusion"_s);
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
    QCOMPARE(styleName(), u"fusion"_s);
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
