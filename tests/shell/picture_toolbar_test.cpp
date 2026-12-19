// Pictures on the toolbar, SCR-SHELL-05 E3 to E6 and FL-SHELL-06: R-TYPE-011 TC-1 to TC-3, R-TYPE-012 TC-1 and TC-3.
#include "../core/timing.h"
#include "app_window.h"
#include "picture_toggle.h"
#include "interface_scale.h"
#include "model.h"
#include "pictures.h"
#include "start_window.h"
#include "theme.h"
#include "timeline.h"
#include "tool_bar.h"
#include "tool_button.h"
#include "tool_card.h"
#include "tool_words.h"
#include "waiting.h"

#include <QAction>
#include <QApplication>
#include <QCryptographicHash>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QPushButton>
#include <QSet>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

// The app with a project, its toolbar and what it says about pictures.
struct App : AppWindow {
    using AppWindow::AppWindow;
    ToolBar *bar() const { return find<ToolBar>(u"SCR-SHELL-02.E4"_s); }
    ToolStrip *strip() const { return find<ToolStrip>(u"SCR-SHELL-05.E2"_s); }
    QToolButton *toggle() const { return find<QToolButton>(u"SCR-SHELL-05.E5"_s); }
    QWidget *offer() const { return find(u"SCR-SHELL-05.E6"_s); }
    QList<ToolButton *> shownButtons() const {
        QList<ToolButton *> shown;
        for (auto *button : strip()->findChildren<ToolButton *>())
            if (button->isVisible() && button->defaultAction())
                shown << button;
        return shown;
    }
    ToolButton *button(const QString &tool) {
        for (auto *button : shownButtons())
            if (button->defaultAction() == window.tools().action(tool))
                return button;
        return nullptr;
    }
    // Every visible tool of the bar shows as a card; or none does.
    bool cards() const {
        const auto buttons = shownButtons();
        return !buttons.isEmpty() && std::all_of(buttons.begin(), buttons.end(), [](const ToolButton *b) { return b->isCard(); });
    }
    bool compact() const {
        const auto buttons = shownButtons();
        return !buttons.isEmpty() && std::none_of(buttons.begin(), buttons.end(), [](const ToolButton *b) { return b->isCard(); });
    }
    bool offered() const { return offer()->isVisible(); }
    // The pointer comes onto a button, or leaves it, as the window system says it; QTest::mouseMove depends on the real pointer.
    static void enter(QWidget *button) {
        QEvent entered(QEvent::Enter);
        QApplication::sendEvent(button, &entered);
    }
    static void leave(QWidget *button) {
        QEvent left(QEvent::Leave);
        QApplication::sendEvent(button, &left);
    }
    // Counts uses of a tool as starting it does.
    void use(const QString &tool, int times = 1) {
        for (int i = 0; i < times; ++i)
            settings.addToolUse(tool);
        settleLayout();
    }
};

// The contrast of two colours as WCAG defines it, from 1 to 21.
double contrast(const QColor &a, const QColor &b) {
    const auto luminance = [](const QColor &colour) {
        const auto linear = [](double part) { return part <= 0.04045 ? part / 12.92 : std::pow((part + 0.055) / 1.055, 2.4); };
        return 0.2126 * linear(colour.redF()) + 0.7152 * linear(colour.greenF()) + 0.0722 * linear(colour.blueF());
    };
    const auto [dark, light] = std::minmax({luminance(a), luminance(b)});
    return (light + 0.05) / (dark + 0.05);
}

// A picture as drawPicture() draws it at a size.
QImage drawn(const QString &picture, QSize size) {
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    drawPicture(painter, QRectF(QPointF(), QSizeF(size)), picture);
    return image;
}

// Whether the timeline of a window shows names only.
bool timelineCompact(const QWidget &window) {
    const auto *toggle = window.findChild<Timeline *>()->findChild<QToolButton *>(u"pictureToggle"_s);
    return toggle && toggle->text() == u"Show step pictures"_s;
}

} // namespace

class PictureToolbarTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { useTheme(Theme::Light); }
    void defaultsAndChoice();
    void theCardComesAfterHalfASecond();
    void mirrorSaysWhatItDoes();
    void oneOffer();
    void hidePicturesInTheOffer();
    void noOfferWithoutReason();
    void startingAToolCountsIt();
    void theTimelineFollows();
    void aLowWindowHasNoPictures();
    void aCrowdedRowHasTheToggleSmall();
    void completeAndFromOneSource();
    void aCopyWithMistakesFails();
    void sharpAndReadable_data();
    void sharpAndReadable();
};

// R-TYPE-011 TC-1, C1 and C3: cards while guided mode is on and nothing was chosen, buttons with it off, and the choice afterwards.
void PictureToolbarTest::defaultsAndChoice() {
    App app;
    QVERIFY(app.settings.isGuided());
    QVERIFY(app.cards());
    const int high = app.bar()->height();
    app.settings.setGuided(false);
    settleLayout();
    QVERIFY(app.compact());
    const int low = app.bar()->height();
    QVERIFY2(high - low >= scaled(40), qPrintable(u"%1 and %2 px"_s.arg(high).arg(low))); // a picture of 40 px, and a line more
    app.settings.setGuided(true);
    settleLayout();
    QVERIFY(app.cards());

    QVERIFY(app.toggle() && app.toggle()->isVisible());
    QCOMPARE(app.toggle()->text(), u"Hide tool pictures"_s);
    app.toggle()->click();
    settleLayout();
    QVERIFY(app.compact());
    QCOMPARE(app.toggle()->text(), u"Show tool pictures"_s);
    app.settings.setGuided(false);
    app.settings.setGuided(true);
    settleLayout();
    QVERIFY(app.compact()); // the member's choice, whatever guided mode is
    app.toggle()->click();
    settleLayout();
    QVERIFY(app.cards());
    app.settings.setGuided(false);
    settleLayout();
    QVERIFY(app.cards());
}

// R-TYPE-011 TC-1, C2: with pictures hidden, the card of a tool shows after the pointer rests on it for 500 ms, not at 400 ms.
void PictureToolbarTest::theCardComesAfterHalfASecond() {
    App app;
    app.settings.setShowsPictures(false);
    settleLayout();
    auto *fillet = app.button(u"edges"_s);
    QVERIFY(fillet);
    QVERIFY(!fillet->isCard());
    const auto shown = [&app] { return app.strip()->hoverCard() && app.strip()->hoverCard()->isVisible(); };
    QElapsedTimer clock;
    clock.start();
    App::enter(fillet);
    QTest::qWait(400);
    QVERIFY(!shown() || clock.elapsed() >= ToolStrip::REST_MS); // a slow computer may wake up only after the card came
    // Then within 200 ms here, longer on a slower computer such as GitHub's shared Mac (timing::slower()); qWait() and the
    // events of a busy runner come late too, so the time is counted from what the test saw, not from a clock.
    QTRY_VERIFY_WITH_TIMEOUT(shown(), int(std::lround(200 * timing::slower())));
    auto *card = app.strip()->hoverCard();
    QCOMPARE(card->property("tool").toString(), u"edges"_s);
    QCOMPARE(card->property("picture").toString(), u"tool-fillet"_s);
    QCOMPARE(card->property("brief").toString(), wordsOf(u"edges"_s).brief);
    QCOMPARE(card->property("key").toString(), QKeySequence(Qt::Key_F).toString(QKeySequence::NativeText));
    // Below the button, not over it.
    QVERIFY(card->geometry().top() >= fillet->mapToGlobal(QPoint(0, fillet->height())).y());

    App::leave(fillet);
    QTRY_VERIFY(!card->isVisible());

    // A card needs no second card.
    app.settings.setShowsPictures(true);
    settleLayout();
    fillet = app.button(u"edges"_s);
    App::enter(fillet);
    QTest::qWait(700);
    QVERIFY(!app.strip()->hoverCard() || !app.strip()->hoverCard()->isVisible());
}

// R-FEAT-019 TC-3, SCR-MODEL-11 E12: resting on Mirror for 600 ms shows its card, which says what it does; the sentence
// "Makes a matching copy on the other side" is its line in the command search, as built.
void PictureToolbarTest::mirrorSaysWhatItDoes() {
    App app;
    app.settings.setShowsPictures(false);
    settleLayout();
    auto *mirror = app.button(u"mirror"_s);
    QVERIFY(mirror);
    App::enter(mirror);
    QTest::qWait(600);
    QTRY_VERIFY(app.strip()->hoverCard() && app.strip()->hoverCard()->isVisible());
    auto *card = app.strip()->hoverCard();
    QCOMPARE(card->property("tool").toString(), u"mirror"_s);
    QCOMPARE(card->property("brief").toString(), wordsOf(u"mirror"_s).brief);
    QCOMPARE(wordsOf(u"mirror"_s).line, u"Makes a matching copy on the other side"_s);
    App::leave(mirror);
}

// R-TYPE-011 TC-2, C4 and C5: one offer, after the 20th use of the last tool; "Keep them" keeps the cards and ends it for good.
void PictureToolbarTest::oneOffer() {
    App app;
    QVERIFY(app.offer());
    QVERIFY(!app.offered());
    const auto tools = app.bar()->shownTools();
    QVERIFY2(tools.size() >= 3, qPrintable(tools.join(u", "_s)));
    for (const auto &tool : tools)
        app.use(tool, tool == tools.last() ? 19 : 20);
    QVERIFY(!app.offered());
    app.use(tools.last());
    QVERIFY(app.offered());
    QVERIFY(app.cards());
    const auto size = app.window.size();
    app.window.resize(size.width(), scaled(ToolBar::LOW_WINDOW) - 1); // names only: the offer waits for the pictures
    settleLayout();
    QVERIFY(!app.offered());
    app.window.resize(size);
    settleLayout();
    QVERIFY(app.offered());
    auto *keep = app.offer()->findChild<QPushButton *>(u"keepPictures"_s);
    QVERIFY(keep);
    keep->click();
    settleLayout();
    QVERIFY(!app.offered());
    QVERIFY(app.cards());
    QVERIFY(app.settings.picturesOffered());
    for (const auto &tool : tools)
        app.use(tool, 20);
    QVERIFY(!app.offered());
    QVERIFY(app.cards()); // C5: never by itself
}

// FL-SHELL-06 N7 and N8: "Hide pictures" in the offer is the member's choice.
void PictureToolbarTest::hidePicturesInTheOffer() {
    App app;
    for (const auto &tool : app.bar()->shownTools())
        app.use(tool, 20);
    QVERIFY(app.offered());
    app.offer()->findChild<QPushButton *>(u"hidePictures"_s)->click();
    settleLayout();
    QVERIFY(!app.offered());
    QVERIFY(app.compact());
    QVERIFY(app.settings.picturesOffered());
    app.settings.setGuided(false);
    app.settings.setGuided(true);
    settleLayout();
    QVERIFY(app.compact());
}

// FL-SHELL-06 N2 and N6: no offer to a member who chose, nor while a tool of the bar has fewer uses.
void PictureToolbarTest::noOfferWithoutReason() {
    App chosen;
    chosen.settings.setShowsPictures(true);
    for (const auto &tool : chosen.bar()->shownTools())
        chosen.use(tool, 20);
    QVERIFY(!chosen.offered());

    App unused;
    const auto tools = unused.bar()->shownTools();
    for (const auto &tool : tools)
        if (tool != tools.first())
            unused.use(tool, 50);
    unused.use(u"chamfer"_s, 50); // not on the bar
    QVERIFY(!unused.offered());
}

// A tool is used when it starts.
void PictureToolbarTest::startingAToolCountsIt() {
    App app;
    QCOMPARE(app.settings.toolUses(u"sketch"_s), 0);
    app.window.tools().start(u"sketch"_s);
    QTRY_COMPARE(app.settings.toolUses(u"sketch"_s), 1);
}

// R-TYPE-011 TC-3, C6 and V1: one choice for the toolbar and the timeline, also after a restart.
void PictureToolbarTest::theTimelineFollows() {
    QTemporaryDir folder;
    const auto file = folder.filePath(u"settings.ini"_s);
    {
        Project project;
        Settings settings(file);
        StartWindow window(project, settings);
        window.files().create({u"print3d"_s, u"bracket"_s, {}, {}});
        window.resize(1600, 1000);
        window.show();
        QVERIFY(addBlock(project, 1));
        QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":10,"depth":10,"distance":30})"));
        QVERIFY(runCommand(project, "add_extrude", R"({"part":"part-1","width":5,"depth":5,"distance":40})"));
        QVERIFY(rebuilt(project));
        settleLayout();
        QVERIFY(!timelineCompact(window));
        QVERIFY(window.findChild<ToolStrip *>(u"SCR-SHELL-05.E2"_s)->hasCards());
        window.findChild<QToolButton *>(u"SCR-SHELL-05.E5"_s)->click();
        settleLayout();
        QVERIFY(timelineCompact(window));
        QVERIFY(!window.findChild<ToolStrip *>(u"SCR-SHELL-05.E2"_s)->hasCards());
    }
    Project project;
    Settings settings(file);
    StartWindow window(project, settings);
    window.files().create({u"print3d"_s, u"bracket"_s, {}, {}});
    window.resize(1600, 1000);
    window.show();
    QVERIFY(addBlock(project, 1));
    QVERIFY(rebuilt(project));
    settleLayout();
    QVERIFY(!settings.showsPictures());
    QVERIFY(!window.findChild<ToolStrip *>(u"SCR-SHELL-05.E2"_s)->hasCards());
    QVERIFY(timelineCompact(window));
}

// As those of the timeline, the pictures of the toolbar give way in a low window, and so does the toggle; the setting stays.
void PictureToolbarTest::aLowWindowHasNoPictures() {
    App app;
    QVERIFY(app.cards());
    app.window.resize(1600, scaled(ToolBar::LOW_WINDOW) - 1);
    settleLayout();
    QVERIFY(app.compact());
    QVERIFY(!app.toggle()->isVisible());
    QVERIFY(app.settings.showsPictures());
    app.window.resize(1600, scaled(ToolBar::LOW_WINDOW));
    settleLayout();
    QVERIFY(app.cards());
    QVERIFY(app.toggle()->isVisible());
}

// SCR-SHELL-05 E5 and A2: where the tools need the room, the toggle is a small picture of a card that keeps its words for the
// tooltip and for the screen reader, and the window keeps fitting 1280 px (#38: Linux's wider letters).
void PictureToolbarTest::aCrowdedRowHasTheToggleSmall() {
    App app;
    app.window.resize(2200, 1000); // 17 tools with their cards (the common ones and 3D print's, #243) need more than 1800 px for the toggle's words
    settleLayout();
    auto *toggle = app.find<PictureToggle>(u"SCR-SHELL-05.E5"_s);
    QVERIFY(toggle && toggle->isVisible());
    QVERIFY(!toggle->isCompact());
    const int wide = toggle->width();
    app.find<QAction>(u"showAllTools"_s)->trigger();
    settleLayout();
    QVERIFY(toggle->isCompact());
    QVERIFY(toggle->isVisible());
    QVERIFY2(toggle->width() >= scaled(24) && toggle->height() >= scaled(24), qPrintable(u"%1 x %2"_s.arg(toggle->width()).arg(toggle->height())));
    QVERIFY(toggle->width() < wide);
    QCOMPARE(toggle->text(), u"Hide tool pictures"_s);
    QCOMPARE(toggle->accessibleName(), u"Hide tool pictures"_s);
    QVERIFY2(toggle->toolTip().startsWith(u"Hide tool pictures: "_s), qPrintable(toggle->toolTip()));
    QVERIFY(app.window.minimumSizeHint().width() <= 1280);
    toggle->click();
    settleLayout();
    QVERIFY(app.compact());
    QCOMPARE(toggle->text(), u"Show tool pictures"_s);
    app.find<QAction>(u"showAllTools"_s)->trigger();
    settleLayout();
    QVERIFY(!toggle->isCompact());
    QCOMPARE(toggle->toolTip(), u"Show a picture and a few words for each tool"_s);
}

// R-TYPE-012 TC-1, C1 and C6: the words and pictures of every tool come from one entry, and are the same where they show.
void PictureToolbarTest::completeAndFromOneSource() {
    App app;
    auto &tools = app.window.tools();
    QList<std::pair<QString, ToolWords>> all;
    for (const auto &[group, ids] : tools.groups())
        for (const auto &id : ids)
            all << std::pair{id, wordsOf(id)};
    QVERIFY(all.size() >= 30);
    // The 31 tools whose picture is not drawn yet; they show the first letter of their name. A tool that is added must come with one,
    // and these lose their place here as they get theirs.
    const QStringList waiting{u"arrange"_s,       u"board"_s,          u"casting_states"_s, u"chamfer"_s,        u"colour"_s,
                              u"combine"_s,       u"cut_from_stock"_s, u"design_check"_s,   u"drive"_s,          u"enclosure"_s,
                              u"exploded_view"_s, u"hole_wizard"_s,    u"job_setup"_s,      u"joinery"_s,        u"joints"_s,
                              u"links"_s,         u"measure"_s,        u"orient"_s,         u"parameters"_s,     u"pattern_making"_s, u"place_part"_s,
                              u"pocket"_s,        u"post"_s,           u"route"_s,          u"shell"_s,
                              u"simulate"_s,      u"split"_s,          u"text"_s,           u"thread"_s,         u"tolerance"_s,
                              u"toolpaths"_s};
    QStringList expected;
    for (const auto &[id, words] : std::as_const(all))
        if (waiting.contains(id))
            expected << u"%1: no picture"_s.arg(id);
    QCOMPARE(wordProblems(all), expected);

    // The card on the bar, its name for screen readers and the icon of the menus have the words and the picture of the entry.
    for (const auto &id : {u"sketch"_s, u"extrude"_s, u"edges"_s, u"hole"_s, u"pattern"_s}) {
        const auto words = wordsOf(id);
        QVERIFY(!words.picture.isEmpty());
        auto *button = app.button(id);
        QVERIFY2(button, qPrintable(id));
        QCOMPARE(button->picture(), words.picture);
        QCOMPARE(button->brief(), words.brief);
        QVERIFY(button->accessibleDescription().startsWith(words.brief));
        const auto icon = tools.action(id)->icon().pixmap(QSize(56, 40), 1.0).toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        QCOMPARE(icon, drawn(words.picture, QSize(56, 40)));
    }
    // The hover card.
    app.settings.setShowsPictures(false);
    settleLayout();
    auto *fillet = app.button(u"edges"_s);
    App::enter(fillet);
    QTRY_VERIFY(app.strip()->hoverCard() && app.strip()->hoverCard()->isVisible());
    QCOMPARE(app.strip()->hoverCard()->property("picture").toString(), wordsOf(u"edges"_s).picture);

    // C6: no picture of a tool is an image of the app's resources, where a picture of the tutorial would be: they are drawn.
    QSet<QByteArray> files;
    for (QDirIterator it(u":/"_s, QDirIterator::Subdirectories); it.hasNext();) {
        QFile file(it.next());
        if (it.fileInfo().isFile() && file.open(QIODevice::ReadOnly))
            files << QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha256);
    }
    for (const auto &[id, words] : std::as_const(all)) {
        if (words.picture.isEmpty())
            continue;
        const auto image = drawn(words.picture, QSize(56, 40));
        const QByteArray bytes(reinterpret_cast<const char *>(image.constBits()), image.sizeInBytes());
        QVERIFY(!files.contains(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256)));
    }
}

// R-TYPE-012 TC-1, C4: a register with a tool without a picture and one with a description of seven words fails, naming both.
void PictureToolbarTest::aCopyWithMistakesFails() {
    auto sketch = wordsOf(u"sketch"_s), extrude = wordsOf(u"extrude"_s), hole = wordsOf(u"hole"_s);
    QVERIFY(wordProblems({{u"sketch"_s, sketch}, {u"extrude"_s, extrude}, {u"hole"_s, hole}}).isEmpty());
    extrude.picture.clear();
    hole.brief = u"Drill a round hole into a face"_s;
    QCOMPARE(wordProblems({{u"sketch"_s, sketch}, {u"extrude"_s, extrude}, {u"hole"_s, hole}}),
             QStringList({u"extrude: no picture"_s, u"hole: a description of 7 words, not 3 to 5"_s}));
    sketch.brief = u"Draw"_s;
    QCOMPARE(wordProblems({{u"sketch"_s, sketch}}), QStringList({u"sketch: a description of 1 word, not 3 to 5"_s}));
}

void PictureToolbarTest::sharpAndReadable_data() {
    QTest::addColumn<Theme>("theme");
    QTest::newRow("light") << Theme::Light;
    QTest::newRow("dark") << Theme::Dark;
    QTest::newRow("high contrast") << Theme::HighContrast;
}

// R-TYPE-012 TC-3, C5: drawn for the pixels of the screen at 100 % and 200 % (the second run), with outlines of 3:1 on their ground.
void PictureToolbarTest::sharpAndReadable() {
    QFETCH(Theme, theme);
    useTheme(theme);
    App app;
    for (const auto &id : {u"sketch"_s, u"extrude"_s, u"edges"_s, u"hole"_s, u"pattern"_s}) {
        auto *button = app.button(id);
        QVERIFY(button && button->isCard());
        const auto place = button->pictureRect();
        QCOMPARE(place.size(), scaled(QSize(56, 40)));
        const auto image = button->grab(place).toImage();
        QCOMPARE(image.size(), place.size() * button->devicePixelRatio()); // drawn at that size, not scaled up from fewer pixels
        const QColor ground = image.pixelColor(1, 1);
        QColor darkest = ground;
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (const auto pixel = image.pixelColor(x, y); pixel.lightnessF() < darkest.lightnessF())
                    darkest = pixel;
        QVERIFY2(contrast(darkest, ground) >= 3.0, qPrintable(u"%1: %2 on %3"_s.arg(id, darkest.name(), ground.name())));
    }
    useTheme(Theme::Light);
}

QTEST_MAIN(PictureToolbarTest)
#include "picture_toolbar_test.moc"
