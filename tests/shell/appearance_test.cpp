// The interface scale, the themes and less motion (R-APP-026), on every screen that is built, in the smallest window there is.
#include "camera_turn.h"
#include "dialogs.h"
#include "graphics.h"
#include "interface_scale.h"
#include "screen_check.h"
#include "screen_states.h"
#include "see_through.h"
#include "selection.h"
#include "settings_dialog.h"
#include "shard.h"
#include "short_label.h"
#include "start_window.h"
#include "status_block.h"
#include "theme.h"
#include "viewport.h"
#include "waiting.h"
#include "workspace_tabs.h"
#include "wrapped_label.h"

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QMainWindow>
#include <QSignalSpy>
#include <QTabBar>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr QSize SMALLEST{1280, 800}; // UXR-SHELL-004 C3
constexpr int SCALES[] = {100, 125, 150, 175, 200};

QString nameOf(const QWidget &part) {
    QString text;
    if (const auto *button = qobject_cast<const QAbstractButton *>(&part))
        text = button->text();
    if (const auto *label = qobject_cast<const QLabel *>(&part))
        text = label->text();
    return QLatin1StringView(part.metaObject()->className()) + u" \""_s + (part.objectName().isEmpty() ? text : part.objectName()) + u'"';
}

bool isControl(const QWidget &part) {
    return qobject_cast<const QAbstractButton *>(&part) || qobject_cast<const QComboBox *>(&part) || qobject_cast<const QLineEdit *>(&part)
           || qobject_cast<const QAbstractSpinBox *>(&part);
}

/** The area that scrolls a part into view, or nothing. */
const QWidget *scrollsIn(const QWidget &part) {
    for (const auto *above = part.parentWidget(); above && !part.isWindow(); above = above->parentWidget()) {
        if (const auto *area = qobject_cast<const QAbstractScrollArea *>(above); area && area->viewport()->isAncestorOf(&part))
            return area;
        if (above->isWindow())
            break;
    }
    return nullptr;
}

QRect placeIn(const QWidget &part, const QWidget &window) { return {part.mapTo(&window, QPoint()), part.size()}; }

/** Where a part can be seen: its place, less what the areas around it that scroll (one in another, as the table of the variants in its
 *  page) do not show. */
QRect seenIn(const QWidget &part, const QWidget &window) {
    auto place = placeIn(part, window);
    for (const auto *area = scrollsIn(part); area; area = scrollsIn(*area))
        place &= placeIn(*static_cast<const QAbstractScrollArea *>(area)->viewport(), window);
    return place;
}

/** Whether `upper` is in a side panel that is open over the view in a narrow window, and `lower` in what that panel covers there. */
bool covers(const QWidget &upper, const QWidget &lower) {
    for (const QWidget *at = &upper; at->parentWidget(); at = at->parentWidget()) {
        const auto *area = at->parentWidget();
        if (!area->inherits("PanelArea"))
            continue;
        if (!at->objectName().endsWith(u"Panel"))
            return false;
        for (const QWidget *low = &lower; low->parentWidget(); low = low->parentWidget())
            if (low->parentWidget() == area)
                return area->children().indexOf(low) < area->children().indexOf(at);
        return false;
    }
    return false;
}

/** The parts that can be seen, or scrolled to, of all the window or only of one part of it. What stands in a window of its own over this
 *  one is not among them. */
QList<QWidget *> partsOf(const QWidget &window, const QWidget *within = nullptr) {
    auto parts = window.findChildren<QWidget *>();
    parts.removeIf([&](const QWidget *part) { return !part->isVisible() || part->window() != &window || (within && !within->isAncestorOf(part)); });
    return parts;
}

/** What is cut off, outside the window, or on top of something else; in all the window, or only among the parts of one part of it. */
QStringList problemsOf(const QWidget &window, const QWidget *within = nullptr) {
    QStringList problems;
    const auto parts = partsOf(window, within);
    for (const auto *part : parts) {
        const auto needed = part->sizeHint();
        if (const auto *label = qobject_cast<const QLabel *>(part); label && !label->text().isEmpty()) {
            if (qobject_cast<const ShortLabel *>(label)) {
                const auto shown = label->fontMetrics().horizontalAdvance(label->text()) <= label->contentsRect().width();
                if (!shown && label->toolTip().isEmpty())
                    problems << nameOf(*part) + u" is shortened and does not say the rest"_s;
            } else if (const auto *lines = qobject_cast<const WrappedLabel *>(label);
                       lines && lines->shownText() != label->text() && (label->toolTip() != label->text() || label->accessibleName() != label->text())) {
                problems << nameOf(*part) + u" is shortened and does not say the rest"_s;
            } else if (label->wordWrap() ? label->heightForWidth(label->width()) > label->height()
                                         : needed.width() > label->width() || needed.height() > label->height()) {
                problems << nameOf(*part) + u" has no room for its text, %1x%2 of %3x%4"_s.arg(part->width()).arg(part->height()).arg(needed.width()).arg(needed.height());
            }
        }
        if (const auto *button = qobject_cast<const QAbstractButton *>(part); button && !button->text().isEmpty()) {
            const auto letters = button->fontMetrics().size(Qt::TextShowMnemonic, button->text());
            const bool saysItElsewhere = !button->accessibleName().isEmpty() && button->toolTip().contains(button->accessibleName());
            if ((needed.width() > button->width() && !saysItElsewhere) || letters.height() > button->height())
                problems << nameOf(*part) + u" has no room for its text, %1x%2 of %3x%4"_s.arg(part->width()).arg(part->height()).arg(needed.width()).arg(needed.height());
        }
        if (!isControl(*part) && !qobject_cast<const QLabel *>(part))
            continue;
        const auto *area = scrollsIn(*part);
        const auto *outermost = area; // a table that scrolls may be in a panel that scrolls too
        while (const auto *around = outermost ? scrollsIn(*outermost) : nullptr)
            outermost = around;
        const auto place = placeIn(outermost ? *outermost : *part, window);
        if (!window.rect().contains(place))
            problems << nameOf(*part) + u" is not inside the window"_s;
        if (const auto *scroll = qobject_cast<const QScrollArea *>(area)) {
            if (!scroll->widget()->rect().contains(placeIn(*part, *scroll->widget())))
                problems << nameOf(*part) + u" cannot be scrolled to"_s;
        }
    }
    QList<const QWidget *> solid;
    std::copy_if(parts.begin(), parts.end(), std::back_inserter(solid), [](const QWidget *part) {
        const auto *label = qobject_cast<const QLabel *>(part);
        return (isControl(*part) && !part->parentWidget()->inherits("AxisWidget")) || (label && !label->text().isEmpty()); // its balls pass each other
    });
    for (qsizetype i = 0; i < solid.size(); ++i)
        for (qsizetype j = i + 1; j < solid.size(); ++j) {
            const auto &a = *solid[i], &b = *solid[j];
            if (a.isAncestorOf(&b) || b.isAncestorOf(&a) || covers(a, b) || covers(b, a))
                continue;
            const auto *inA = scrollsIn(a), *inB = scrollsIn(b);
            // Of two that do not scroll together, only what their areas show can meet.
            const auto seen = [&](const QWidget &part, const QWidget *area) {
                return area && inA != inB ? seenIn(part, window) & seenIn(*area, window) : placeIn(part, window);
            };
            if (seen(a, inA).intersects(seen(b, inB)))
                problems << nameOf(a) + u" is on top of "_s + nameOf(b);
        }
    return problems;
}

/** A part of a window: what it is, where, and how large its letters are. */
struct Place {
    QString name;
    QRect at;
    double letters;
};

/** Where everything is, to compare a window that changed with one that was opened so. */
QList<Place> placesIn(const QWidget &window) {
    QList<Place> places;
    for (const auto *part : partsOf(window)) {
        if (part->inherits("QScrollBar") || part->objectName().startsWith(u"qt_scrollarea_"))
            continue; // barsOf() and sizes() compare them
        // Whether marks give way goes with the camera, which was set at another size, and with the sizes before (R-SKT-046 C5);
        // so does the count of them, and the room it leaves the hint beside it, which takes what there is.
        if (part->inherits("HiddenMarks"))
            continue;
        const auto *counted = part->parentWidget() ? part->parentWidget()->findChild<const QWidget *>(u"SCR-SKETCH-01.E14"_s, Qt::FindDirectChildrenOnly) : nullptr;
        const bool besideCount = counted && part->inherits("ShortLabel") && part->sizePolicy().horizontalPolicy() == QSizePolicy::Ignored;
        const bool random = part->inherits("ShortLabel") && part->objectName().isEmpty(); // the path of a test's own folder
        auto at = placeIn(*part, window);
        if (besideCount)
            at.setWidth(0);
        places << Place{random ? QString() : nameOf(*part), at, part->font().pointSizeF()};
    }
    return places;
}

/** Where two windows differ by more than a number of pixels. */
QStringList differences(const QList<Place> &now, const QList<Place> &wanted, int nearby) {
    if (now.size() != wanted.size()) {
        QStringList more, missing; // by their names: which ones they are says what happened
        for (const auto &place : now)
            more << place.name;
        for (const auto &place : wanted)
            if (!more.removeOne(place.name))
                missing << place.name;
        return {u"%1 parts and not %2; more: %3; missing: %4"_s.arg(now.size()).arg(wanted.size()).arg(more.join(u", "_s), missing.join(u", "_s))};
    }
    QStringList found;
    for (qsizetype i = 0; i < now.size(); ++i) {
        const auto &a = now[i], &b = wanted[i];
        const auto corners = [&](QPoint by) { return std::max(std::abs(by.x()), std::abs(by.y())) <= nearby; };
        if (a.name != b.name || std::abs(a.letters - b.letters) > 0.01 || !corners(a.at.topLeft() - b.at.topLeft())
            || !corners(a.at.bottomRight() - b.at.bottomRight()))
            found << u"%1 at %2,%3 size %4x%5 letters %6, and not %7 at %8,%9"_s.arg(a.name).arg(a.at.x()).arg(a.at.y()).arg(a.at.width())
                             .arg(a.at.height()).arg(a.letters).arg(b.name).arg(b.at.x()).arg(b.at.y())
                         + u" size %1x%2 letters %3"_s.arg(b.at.width()).arg(b.at.height()).arg(b.letters);
    }
    return found;
}

/** How large a window is, and which of its areas have a scroll bar. */
QString sizesOf(const QWidget &window) {
    auto sizes = u"%1x%2"_s.arg(window.width()).arg(window.height());
    for (const auto *area : window.findChildren<QScrollArea *>())
        if (area->isVisible())
            sizes += u", an area of %1x%2%3%4"_s.arg(area->viewport()->width()).arg(area->viewport()->height())
                             .arg(area->verticalScrollBar()->isVisible() ? u" with a scroll bar"_s : QString(),
                                  area->horizontalScrollBar()->isVisible() ? u" and one below"_s : QString());
    return sizes;
}

/** A screen in the smallest window. Dialogs take the size they need. */
/** Lets a window settle, with what the status block says about the parts in front of a selection, which is found beside the window. */
bool settled(StartWindow *window) {
    settleLayout();
    if (!window || window->selection().items().empty() || !window->viewport().isVisible())
        return true;
    if (!drawnAnew(window->viewport()))
        return false;
    const bool ended = QTest::qWaitFor([window] { return std::ranges::none_of(window->findChildren<SeeThrough *>(), &SeeThrough::isLooking); }, 20000);
    settleLayout();
    return ended;
}

/**
 * Chooses anew what is chosen while parts in front of it are see-through: those stay so a little longer than they would be found, against
 * flicker, which a window that was just opened knows nothing of.
 */
bool chosenAnew(StartWindow *window) {
    if (!window || window->viewport().inFront().empty())
        return true;
    auto &block = *window->findChild<StatusBlock *>();
    const bool wasExpanded = block.isExpanded();
    const auto items = window->selection().items();
    window->selection().clear(); // which closes the list
    window->selection().set(items);
    const bool isSettled = settled(window);
    if (wasExpanded && !block.isExpanded())
        block.pill().click();
    settleLayout();
    return isSettled;
}

/**
 * Scrolls the panel of a tool to its top. An area keeps the field with the keyboard in sight while its height changes, and the steps
 * above it change that height (SCR-HELP-02): how far it is scrolled then tells how the window came to its size, not how it looks.
 */
void scrollToTop(const QWidget &window) {
    if (const auto *card = window.findChild<QWidget *>(u"stepCard"_s))
        for (auto *area : card->parentWidget()->findChildren<QScrollArea *>())
            area->verticalScrollBar()->setValue(0);
}

Opened openSmall(const QString &screen, const QString &state) {
    auto opened = openScreen(screen, state);
    if (opened.window)
        takePicture(*opened.window, SMALLEST);
    settleLayout(); // the panel of a tutorial goes over the view in a narrow window: its lines need more rounds to find their height
    if (!settled(qobject_cast<StartWindow *>(opened.window.get())))
        opened.window.reset();
    if (opened.window)
        scrollToTop(*opened.window);
    return opened;
}

} // namespace

class AppearanceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void init() {
        setInterfaceScale(100);
        useTheme(Theme::Light);
    }
    void cleanupTestCase() { setInterfaceScale(100); }

    void everyScreen_data();
    void everyScreen();
    void startScreenIsNotOfTheClock();
    void theTopRowFits();
    void theConflictCardSaysAll_data();
    void theConflictCardSaysAll();
    void theSameWhicheverWay_data();
    void theSameWhicheverWay();
    void noSizeIsLeftFromTheScaleBefore_data();
    void noSizeIsLeftFromTheScaleBefore();
    void theChoicesAreKept();
    void oldAndDamagedSettings();
    void theDialogWorksAtOnce();
    void aScaleThatIsTooLargeCanBeUndone();
    void highContrast();
    void lessMotion();
};

// Letters as wide as those of another system, in percent: a second run of this test has them.
void AppearanceTest::initTestCase() {
    if (const int percent = qEnvironmentVariableIntValue("HACKCAD_TEST_LETTERS"); percent > 0) {
        auto letters = QApplication::font();
        letters.setLetterSpacing(QFont::PercentageSpacing, percent);
        QApplication::setFont(letters);
    }
}

void AppearanceTest::everyScreen_data() {
    QTest::addColumn<QString>("screen");
    QTest::addColumn<QString>("state");
    QStringList mistakes;
    Shard shard;
    for (const auto &screen : readScreens(QStringLiteral(HACKCAD_SCREENS), mistakes))
        for (const auto &state : screen.states())
            if (shard.takes(needsGraphics(screen.id)))
                QTest::newRow(qPrintable(screen.id + u' ' + state)) << screen.id << state;
    if (shard.takesNone())
        QTest::newRow(Shard::NOT_HERE) << QString() << QString();
    QCOMPARE(mistakes, QStringList());
}

// R-APP-026 TC-1
void AppearanceTest::everyScreen() {
    QFETCH(const QString, screen);
    QFETCH(const QString, state);
    if (screen.isEmpty())
        QSKIP(Shard::NOT_HERE);
    if (const auto missing = needsGraphics(screen) ? missingGraphics() : QString(); !missing.isEmpty()) {
        QVERIFY2(!graphicsRequired(), qPrintable(missing));
        QSKIP(qPrintable(missing));
    }
    const bool isScreen = screen != u"SCR-PARAM-02"; // which is a row of fields that the test puts beside each other
    const auto opened = openSmall(screen, state);
    QVERIFY(opened.window);
    auto &window = *opened.window;
    const auto atFirst = placesIn(window);
    for (const auto *part : partsOf(window))
        if (screen.startsWith(u"DLG") && !qobject_cast<QMainWindow *>(&window) && isControl(*part) && !isControl(*part->parentWidget()))
            QVERIFY2(part->width() >= 24 && part->height() >= 24, qPrintable(nameOf(*part) + u" is %1x%2"_s.arg(part->width()).arg(part->height())));
    const bool isDialog = screen.startsWith(u"DLG");
    for (const int percent : {100, 125, 150, 175, 200, 150, 200, 175, 125}) {
        setInterfaceScale(percent);
        QVERIFY(settled(qobject_cast<StartWindow *>(&window)));
        const auto problems = problemsOf(window);
        QVERIFY2(problems.isEmpty(), qPrintable(u"At %1 %:\n   "_s.arg(percent) + problems.join(u"\n   "_s)));
        if (!isScreen)
            continue;
        const bool fits = window.width() <= window.screen()->size().width() && window.height() <= window.screen()->size().height();
        QVERIFY2(fits, qPrintable(u"At %1 %: %2x%3"_s.arg(percent).arg(window.width()).arg(window.height())));
        const auto fresh = openSmall(screen, state);
        QVERIFY(fresh.window);
        QVERIFY(chosenAnew(qobject_cast<StartWindow *>(&window)));
        scrollToTop(window);
        if (isDialog)
            QCOMPARE(sizesOf(window), sizesOf(*fresh.window));
        // a line of text may move what is below it, and what stands beside shapes goes with a camera that was set at another size
        const bool isAlone = isDialog && !qobject_cast<QMainWindow *>(&window);
        const auto others = differences(placesIn(window), placesIn(*fresh.window), isAlone ? 0 : scaled(24));
        QVERIFY2(others.isEmpty(), qPrintable(u"Changed to %1 % and opened so:\n   "_s.arg(percent) + others.join(u"\n   "_s)));
    }
    setInterfaceScale(100);
    QVERIFY(settled(qobject_cast<StartWindow *>(&window)) && chosenAnew(qobject_cast<StartWindow *>(&window)));
    scrollToTop(window);
    const auto others = differences(placesIn(window), atFirst, scaled(24));
    QVERIFY2(others.isEmpty() || !isScreen, qPrintable(u"Back at 100 %:\n   "_s + others.join(u"\n   "_s)));
}

// The test screens compare two start screens opened one after the other: neither may read the time of day
// ('Today 19:33' and a minute later 'Today 19:34'), nor a day that can change at midnight or at New Year.
void AppearanceTest::startScreenIsNotOfTheClock() {
    const auto opened = openScreen(u"SCR-SHELL-01"_s, {});
    QVERIFY(opened.window);
    int dates = 0;
    for (const auto *label : opened.window->findChildren<QLabel *>()) {
        QVERIFY2(!label->text().contains(u"Today"_s) && !label->text().contains(u"Yesterday"_s), qPrintable(label->text()));
        if (label->text().contains(u"2019"_s) || label->text().contains(u"2020"_s))
            ++dates;
    }
    QVERIFY2(dates > 0, "the recent projects show their fixed old dates");
}

// R-APP-026 TC-5. The tabs, the type and the search (SCR-SHELL-02.E1 to E3) of a 3D print project at 200 % in the smallest window, with
// the letters of each run, up to three times as wide: the search becomes its icon first, then the tabs shorten their names (#189).
void AppearanceTest::theTopRowFits() {
    const int letters = qEnvironmentVariableIntValue("HACKCAD_TEST_LETTERS");
    const auto opened = openSmall(u"SCR-SHELL-02"_s, {});
    QVERIFY(opened.window);
    auto &window = *opened.window;
    QVERIFY(opened.project->create(u"print3d"_s)); // which has all five workspaces
    setInterfaceScale(200);
    settleLayout();
    QVERIFY2(window.width() <= SMALLEST.width(), qPrintable(u"%1 px wide"_s.arg(window.width())));
    const auto problems = problemsOf(window);
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join(u"\n   "_s)));
    auto *tabs = window.findChild<QTabBar *>(u"SCR-SHELL-02.E1"_s);
    auto *type = window.findChild<QWidget *>(u"SCR-SHELL-02.E2"_s);
    auto *search = window.findChild<QLineEdit *>(u"SCR-SHELL-02.E3"_s);
    QVERIFY(tabs && type && search);
    QRect last;
    for (const auto *part : {static_cast<QWidget *>(tabs), type, static_cast<QWidget *>(search)}) {
        const auto at = placeIn(*part, window);
        QVERIFY2(part->isVisible() && window.rect().contains(at) && at.left() >= last.right(), qPrintable(nameOf(*part)));
        QVERIFY(part->width() >= 24 && part->height() >= 24);
        last = at;
    }
    for (int i = 0; i < tabs->count(); ++i) // every tab is there to click, its whole name to read
        if (tabs->isTabVisible(i))
            QVERIFY2(tabs->rect().contains(tabs->tabRect(i)) && tabs->tabRect(i).width() >= 24, qPrintable(tabs->tabText(i)));
    if (letters <= 130) {
        QVERIFY2(search->placeholderText().contains(u"Search"_s) && tabs->width() >= tabs->sizeHint().width(), "whole while there is room");
        const auto *names = qobject_cast<WorkspaceTabs *>(tabs);
        QVERIFY(names);
        for (int i = 0; i < tabs->count(); ++i)
            QCOMPARE(names->shownText(i), tabs->tabText(i));
    }
    if (letters >= 300)
        QVERIFY2(search->placeholderText().isEmpty() && search->toolTip().contains(u"Search"_s) && tabs->width() < tabs->sizeHint().width(),
                 "an icon that says what it is for, and shortened names");
    QVERIFY(search->focusPolicy() & Qt::TabFocus);
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTest::mouseClick(search, Qt::LeftButton, {}, search->rect().center());
    auto *found = window.findChild<QWidget *>(u"SCR-SHELL-03"_s);
    QVERIFY(found && found->isVisible());
    found->close();
    QTest::mouseClick(tabs, Qt::LeftButton, {}, tabs->tabRect(2).center());
    QCOMPARE(tabs->currentIndex(), 2);
}

void AppearanceTest::theConflictCardSaysAll_data() {
    QTest::addColumn<QString>("state");
    QTest::addColumn<bool>("otherWays");
    QTest::newRow("another rule could go instead") << QString() << true;
    QTest::newRow("several rules go") << u"several rules go"_s << false;
}

// DLG-SKETCH-03 at every scale, with the letters of each run: each button says all its sentence, in more lines where it must (#219).
// everyScreen checks it with the sketch around it, whose hint bar is made to fit such letters apart (SCR-SKETCH-01).
void AppearanceTest::theConflictCardSaysAll() {
    QFETCH(const QString, state);
    QFETCH(const bool, otherWays);
    if (const auto missing = missingGraphics(); !missing.isEmpty()) {
        QVERIFY2(!graphicsRequired(), qPrintable(missing));
        QSKIP(qPrintable(missing));
    }
    const auto opened = openSmall(u"DLG-SKETCH-03"_s, state);
    QVERIFY(opened.window);
    for (const int percent : {100, 125, 150, 175, 200, 100}) {
        setInterfaceScale(percent);
        settleLayout();
        const auto *card = opened.window->findChild<QWidget *>(u"DLG-SKETCH-03"_s);
        QVERIFY(card && card->isVisible());
        const auto *others = card->findChild<QAbstractButton *>(u"DLG-SKETCH-03.E6"_s);
        QVERIFY2(others && others->isVisible() == otherWays, "the button of the other ways");
        auto problems = problemsOf(*card->window(), card);
        for (const auto *button : card->findChildren<QAbstractButton *>()) // a sentence takes the lines it needs
            if (button->isVisible() && button->hasHeightForWidth() && button->heightForWidth(button->width()) > button->height())
                problems << nameOf(*button) + u" has %1 px of the %2 its lines need"_s.arg(button->height()).arg(button->heightForWidth(button->width()));
        QVERIFY2(problems.isEmpty(), qPrintable(u"At %1 %:\n   "_s.arg(percent) + problems.join(u"\n   "_s)));
        QVERIFY2(card->window()->rect().contains(placeIn(*card, *card->window())), qPrintable(u"At %1 %"_s.arg(percent)));
    }
}

void AppearanceTest::noSizeIsLeftFromTheScaleBefore_data() {
    QTest::addColumn<int>("page");
    QTest::newRow("the tester page is hidden") << 0;
    QTest::newRow("the tester page shows") << 4;
}

// From any scale to any other in one step, the settings are as large as when they open so. With a token saved, the form of the
// tester page is wider at a large scale than any page at a small one, and it lies in a layout inside another (#167).
void AppearanceTest::noSizeIsLeftFromTheScaleBefore() {
    QFETCH(const int, page);
    const auto openPage = [page] {
        auto opened = openSmall(u"DLG-HELP-02"_s, {});
        if (opened.window)
            opened.window->findChild<QListWidget *>(u"settingsPages"_s)->setCurrentRow(page);
        settleLayout();
        return opened;
    };
    for (const int before : SCALES)
        for (const int after : SCALES) {
            if (before == after)
                continue;
            setInterfaceScale(before);
            const auto opened = openPage();
            QVERIFY(opened.window);
            setInterfaceScale(after);
            settleLayout();
            const auto fresh = openPage();
            QVERIFY(fresh.window);
            const auto way = u"From %1 % to %2 %: "_s.arg(before).arg(after);
            QCOMPARE(way + sizesOf(*opened.window), way + sizesOf(*fresh.window));
            const auto others = differences(placesIn(*opened.window), placesIn(*fresh.window), 0);
            QVERIFY2(others.isEmpty(), qPrintable(way + u"\n   "_s + others.join(u"\n   "_s)));
        }
}

void AppearanceTest::theSameWhicheverWay_data() {
    QTest::addColumn<QString>("screen");
    for (const auto &screen : {u"DLG-SHELL-01"_s, u"DLG-SHELL-03"_s, u"SCR-SHELL-01"_s})
        QTest::newRow(qPrintable(screen)) << screen;
}

// What scrolls looks the same in a window of one size, made larger to it or smaller: the scroll bar takes room, and what is there
// with it and without it must not depend on what was there before. At any width, as other systems have other letters.
void AppearanceTest::theSameWhicheverWay() {
    QFETCH(const QString, screen);
    for (const int percent : SCALES) {
        setInterfaceScale(percent);
        const auto opened = openSmall(screen, {});
        QVERIFY(opened.window);
        auto &window = *opened.window;
        const auto first = window.size();
        for (const int wider : {-120, -60, -45, -30, -20, -10, 0, 20, 60})
            for (const int higher : {-60, -30, -20, -12, -6, 0, 6, 30}) {
                const auto size = (first + QSize(wider, higher)).expandedTo(window.minimumSizeHint());
                QList<Place> places[2];
                QString sizes[2];
                for (const int from : {0, 1}) {
                    window.resize(from == 0 ? size + QSize(200, 300) : window.minimumSizeHint());
                    settleLayout();
                    window.resize(size);
                    settleLayout();
                    places[from] = placesIn(window);
                    sizes[from] = sizesOf(window);
                    const auto problems = problemsOf(window);
                    QVERIFY2(problems.isEmpty(), qPrintable(u"At %1 %, %2:\n   "_s.arg(percent).arg(sizes[from]) + problems.join(u"\n   "_s)));
                }
                QCOMPARE(sizes[0], sizes[1]);
                const auto others = differences(places[0], places[1], 0);
                QVERIFY2(others.isEmpty(), qPrintable(u"At %1 %, %2, made smaller and larger:\n   "_s.arg(percent).arg(sizes[0]) + others.join(u"\n   "_s)));
            }
    }
}

void AppearanceTest::theChoicesAreKept() {
    QTemporaryDir folder;
    const auto file = folder.filePath(u"settings.ini"_s);
    {
        Settings settings(file);
        QCOMPARE(settings.scale(), 100);
        QCOMPARE(settings.theme(), ThemeChoice::System);
        QSignalSpy scale(&settings, &Settings::scaleChanged), theme(&settings, &Settings::themeChanged);
        settings.setScale(175);
        settings.setScale(175);
        settings.setTheme(ThemeChoice::HighContrast);
        QCOMPARE(scale.count(), 1);
        QCOMPARE(theme.count(), 1);
        QCOMPARE(interfaceScale(), 1); // nobody follows these settings
    }
    Settings again(file);
    QCOMPARE(again.scale(), 175);
    QCOMPARE(again.theme(), ThemeChoice::HighContrast);
    followAppearance(again);
    QCOMPARE(interfaceScale(), 1.75);
    QCOMPARE(currentTheme(), Theme::HighContrast);
}

// Settings from before there was a scale, and ones that a program or a person has spoiled.
void AppearanceTest::oldAndDamagedSettings() {
    const std::pair<const char *, int> files[] = {{"180", 175}, {"9000", 200}, {"-3", 100}, {"\"large\"", 100}, {"null", 100}, {nullptr, 100}};
    for (const auto &[value, scale] : files) {
        QTemporaryDir folder;
        const auto ini = folder.filePath(u"settings.ini"_s);
        {
            Settings settings(ini, [] { return 1000; }); // a time that does not have the number in it
            settings.setNavigation(Navigation::Fusion);
            if (value) {
                settings.setScale(175);
                settings.setTheme(ThemeChoice::Dark);
            }
        }
        const auto written = QDir(folder.path()).entryInfoList({u"*.json"_s}, QDir::Files);
        QCOMPARE(written.size(), 1);
        QFile file(written.first().filePath());
        QVERIFY(file.open(QIODevice::ReadOnly));
        auto text = file.readAll();
        file.close();
        QCOMPARE(text.contains("interfaceScale"), value != nullptr);
        text.replace("175", value).replace("\"dark\"", "\"pink\"");
        QVERIFY(file.open(QIODevice::WriteOnly) && file.write(text) == text.size());
        file.close();
        Settings settings(ini);
        QCOMPARE(settings.navigation(), Navigation::Fusion);
        QCOMPARE(settings.scale(), scale);
        QCOMPARE(settings.theme(), ThemeChoice::System);
    }
}

// DLG-SHELL-03.E1 and I2
void AppearanceTest::theDialogWorksAtOnce() {
    Settings settings;
    followAppearance(settings);
    ProjectTypes types(settings);
    SettingsDialog dialog(settings, types);
    dialog.show();
    auto *scale = dialog.findChild<QComboBox *>(u"interfaceScale"_s);
    QStringList steps;
    for (int i = 0; i < scale->count(); ++i)
        steps << scale->itemText(i);
    QCOMPARE(steps, (QStringList{u"100 %"_s, u"125 %"_s, u"150 %"_s, u"175 %"_s, u"200 %"_s}));
    const auto letters = scale->font().pointSizeF();
    const auto height = scale->height();
    for (int i = 1; i < scale->count(); ++i) {
        QTest::keyClick(scale, Qt::Key_Down);
        QTRY_COMPARE(interfaceScale(), SCALES[i] / 100.0);
        QCOMPARE(settings.scale(), SCALES[i]);
        QTRY_COMPARE(scale->font().pointSizeF(), letters * SCALES[i] / 100);
    }
    QVERIFY(scale->height() > 1.5 * height);

    const std::pair<const char *, Theme> themes[] = {{"themeDark", Theme::Dark}, {"themeHighContrast", Theme::HighContrast}, {"themeLight", Theme::Light}};
    QList<QRgb> grounds;
    for (const auto &[button, theme] : themes) {
        dialog.findChild<QRadioButton *>(QLatin1StringView(button))->click();
        QTRY_COMPARE(currentTheme(), theme);
        QCOMPARE(QApplication::palette().window(), themePalette(theme).window());
        grounds << takePicture(dialog, dialog.size()).pixel(2, 2);
        QCOMPARE(interfaceScale(), 2); // and stays
    }
    QVERIFY(grounds[0] != grounds[1] && grounds[1] != grounds[2] && grounds[0] != grounds[2]);

    const auto *language = dialog.findChild<QComboBox *>(u"language"_s);
    QVERIFY(language->isEnabled() && !language->toolTip().isEmpty()); // reachable, and says where translations come from
}

// The way back, for a member whose screen is too small for what they chose: by the menu, and by the search.
void AppearanceTest::aScaleThatIsTooLargeCanBeUndone() {
    Project project;
    Settings settings;
    settings.setScale(200);
    followAppearance(settings);
    QCOMPARE(interfaceScale(), 2);
    StartWindow window(project, settings);
    window.resize(SMALLEST);
    window.show();
    int ways = 0;
    const auto undo = [&](SettingsDialog &dialog) {
        settleLayout();
        auto *scale = dialog.findChild<QComboBox *>(u"interfaceScale"_s);
        if (window.screen()->availableGeometry().contains(dialog.geometry()) && problemsOf(dialog).isEmpty() && scale->isVisible()) {
            QTest::keyClick(scale, Qt::Key_Home);
            settleLayout();
            ways += settings.scale() == 100;
        }
        dialog.close();
    };
    dialogCame<SettingsDialog>([&] { window.findChild<QAction *>(u"fileSettings"_s)->trigger(); }, undo);
    QCOMPARE(ways, 1);
    QTRY_COMPARE(interfaceScale(), 1);

    settings.setScale(200);
    QTRY_COMPARE(interfaceScale(), 2);
    dialogCame<SettingsDialog>([&] { window.showSetting(u"interfaceScale"_s); }, undo); // what the search does with it
    QCOMPARE(ways, 2);
    const auto entries = SettingsDialog::searchEntries();
    QVERIFY(std::any_of(entries.begin(), entries.end(), [](const auto &entry) { return entry.id == u"interfaceScale"; }));
}

// R-APP-026 TC-2; the texts and lines of the themes are compared in screens_test and viewport_render_test.
void AppearanceTest::highContrast() {
    const auto palette = themePalette(Theme::HighContrast);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        QVERIFY(contrast(palette.color(QPalette::Disabled, role), palette.color(QPalette::Disabled, QPalette::Window)) >= 4.5);
    Settings settings;
    settings.setTheme(ThemeChoice::HighContrast);
    followAppearance(settings);
    const auto opened = openSmall(u"DLG-SHELL-03"_s, {});
    QVERIFY(opened.window);
    QCOMPARE(problemsOf(*opened.window), QStringList());
}

// R-APP-026 TC-4
void AppearanceTest::lessMotion() {
    for (const bool less : {false, true}) {
        render::Camera camera{{0, 0, 0}, 0, 0, 100};
        QWidget view;
        view.show();
        CameraTurn turn(camera, view, [less] { return less; });
        QList<double> seen;
        connect(&turn, &CameraTurn::moved, &view, [&] { seen << camera.azimuth; });
        const auto start = camera;
        auto wanted = camera;
        wanted.azimuth = 90;
        bool between = false;
        for (int round = 0; round < 10 && !between; ++round) { // a busy computer may miss all steps of one turn
            camera = start;
            seen.clear();
            turn.goTo(wanted);
            QTRY_VERIFY(!turn.isRunning());
            QCOMPARE(camera.azimuth, 90);
            QVERIFY(!seen.isEmpty());
            between = std::any_of(seen.begin(), seen.end(), [](double azimuth) { return azimuth > 0 && azimuth < 90; });
        }
        QCOMPARE(between, !less);
    }
}

QTEST_MAIN(AppearanceTest)
#include "appearance_test.moc"
