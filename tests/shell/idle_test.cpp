// A window that nobody touches rests: once it has settled, no part of it is painted, laid out or told of other colours, letters or
// styles again (#303). A widget that answers such an event by causing the next one keeps a processor core busy without anybody seeing
// it. The test counts events and measures no processor time, and looks at every screen of tests/shell/screens in every state, as it
// opens and after another theme and another scale. A new screen is covered without a change here.
#include "graphics.h"
#include "interface_scale.h"
#include "screen_states.h"
#include "shard.h"
#include "theme.h"
#include "waiting.h"

#include <QAbstractButton>
#include <QApplication>
#include <QElapsedTimer>
#include <QEvent>
#include <QHash>
#include <QLabel>
#include <QMetaEnum>
#include <QPalette>
#include <QStringList>
#include <QWidget>
#include <QtTest>

#include <algorithm>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

/** Counts what the app does to its parts, by the part and the event. */
class Watch : public QObject {
public:
    Watch() { qApp->installEventFilter(this); }

    int count(const QObject *part, QEvent::Type type) const { return m_counts.value({part, type}).times; }
    void forget() { m_counts.clear(); }

    /** Whether nothing happens for a while, within some seconds: a slow machine only takes longer to settle. */
    bool comesToRest() {
        for (QElapsedTimer time = begun(); time.elapsed() < 10000;) {
            forget();
            QTest::qWait(200);
            if (m_counts.isEmpty())
                return true;
        }
        return false;
    }
    /** What happened most often since the last forget(), for the message of a test that failed. */
    QString busiest() const {
        auto all = m_counts.values();
        std::sort(all.begin(), all.end(), [](const Count &a, const Count &b) { return a.times > b.times; });
        QStringList lines;
        for (const auto &one : std::as_const(all).first(std::min<qsizetype>(all.size(), 8)))
            lines << u"%1 times %2"_s.arg(one.times).arg(one.what);
        return u"in 200 ms:\n   "_s + lines.join(u"\n   "_s);
    }

protected:
    bool eventFilter(QObject *part, QEvent *event) override {
        switch (event->type()) {
        case QEvent::PaletteChange:
        case QEvent::FontChange:
        case QEvent::StyleChange:
        case QEvent::Paint:
        case QEvent::UpdateRequest:
        case QEvent::LayoutRequest:
        case QEvent::Resize:
        case QEvent::Move:
        case QEvent::MetaCall: { // a call that waits its turn, as one through Qt::QueuedConnection
            auto &one = m_counts[{part, event->type()}];
            if (one.times++ == 0) // the part may be gone when somebody asks
                one.what = QString::fromLatin1(QMetaEnum::fromType<QEvent::Type>().valueToKey(event->type())) + u" of "_s
                           + QLatin1StringView(part->metaObject()->className()) + u" \""_s + part->objectName() + u'"';
            break;
        }
        default: break;
        }
        return false;
    }

private:
    struct Count {
        int times = 0;
        QString what;
    };
    static QElapsedTimer begun() {
        QElapsedTimer time;
        time.start();
        return time;
    }
    QHash<std::pair<const QObject *, QEvent::Type>, Count> m_counts;
};

/** A screen as pictureOf() shows it, with what stands over it. */
Opened shown(const QString &screen, const QString &state) {
    auto opened = openScreen(screen, state);
    if (opened.window)
        pictureOf(opened);
    return opened;
}

QList<QWidget *> rowsOf(const Opened &opened) {
    auto rows = opened.window->findChildren<QWidget *>(u"rule"_s);
    rows.removeIf([](const QWidget *row) { return !row->isVisible(); });
    return rows;
}

/** The colours and the letters of the rows in the list of rules. */
QStringList looksOf(const Opened &opened) {
    QStringList looks;
    for (const auto *row : rowsOf(opened)) {
        const auto *text = row->findChild<QLabel *>(u"ruleText"_s);
        const auto *bin = row->findChild<QAbstractButton *>(u"removeRule"_s);
        looks << u"%1: %2 on %3, buttons %4 on %5, letters %6"_s.arg(text->text(), text->palette().color(text->foregroundRole()).name(),
                                                                    row->palette().color(row->backgroundRole()).name(),
                                                                    bin->palette().color(QPalette::ButtonText).name(),
                                                                    bin->palette().color(QPalette::Button).name())
                     .arg(text->font().pointSizeF());
    }
    return looks;
}

} // namespace

class IdleTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QApplication::setCursorFlashTime(0); } // the cursor in a field blinks, and that is all right
    void init() {
        setInterfaceScale(100);
        useTheme(Theme::Light);
    }
    void cleanupTestCase() { init(); }

    void everyScreen_data();
    void everyScreen();
    void theRulesFollowTheAppearance();
};

void IdleTest::everyScreen_data() {
    QTest::addColumn<QString>("screen");
    QTest::addColumn<QString>("state");
    Shard shard;
    for (const auto &setup : registeredScreens()) // in one order in every run of this program
        for (const auto &state : QStringList{QString()} + setup.states)
            if (shard.takes(setup.needsGraphics))
                QTest::newRow(qPrintable(setup.id + u' ' + state)) << setup.id << state;
    if (shard.takesNone())
        QTest::newRow(Shard::NOT_HERE) << QString() << QString();
}

void IdleTest::everyScreen() {
    QFETCH(const QString, screen);
    QFETCH(const QString, state);
    if (screen.isEmpty())
        QSKIP(Shard::NOT_HERE);
    if (const auto missing = needsGraphics(screen) ? missingGraphics() : QString(); !missing.isEmpty()) {
        QVERIFY2(!graphicsRequired(), qPrintable(missing));
        QSKIP(qPrintable(missing));
    }
    const auto opened = shown(screen, state);
    QVERIFY(opened.window);
    Watch watch;
    QVERIFY2(watch.comesToRest(), qPrintable(u"Opened, "_s + watch.busiest()));
    useTheme(Theme::Dark);
    setInterfaceScale(125);
    QVERIFY2(watch.comesToRest(), qPrintable(u"In another theme and at 125 %, "_s + watch.busiest()));
}

// The rows have colours of their own, which they take again from each theme: once, and then the list rests (SCR-SKETCH-02).
void IdleTest::theRulesFollowTheAppearance() {
    if (const auto missing = missingGraphics(); !missing.isEmpty()) {
        QVERIFY2(!graphicsRequired(), qPrintable(missing));
        QSKIP(qPrintable(missing));
    }
    const auto opened = shown(u"SCR-SKETCH-02"_s, u"rules that disagree"_s); // some in red
    QVERIFY(opened.window);
    const auto rows = rowsOf(opened);
    QVERIFY(rows.size() > 5);
    Watch watch;
    QVERIFY2(watch.comesToRest(), qPrintable(watch.busiest()));
    auto before = looksOf(opened);
    const auto isAsOpenedSo = [&] { // and not as before
        const auto now = looksOf(opened), fresh = looksOf(shown(u"SCR-SKETCH-02"_s, u"rules that disagree"_s));
        QCOMPARE(now, fresh);
        QVERIFY(now != std::exchange(before, now));
    };
    for (const auto theme : {Theme::Dark, Theme::HighContrast, Theme::Light}) {
        watch.forget();
        useTheme(theme);
        settleLayout();
        for (const auto *row : rows) // told by the window, and by itself when it marks itself once for that
            QCOMPARE(watch.count(row, QEvent::PaletteChange), 2);
        QVERIFY2(watch.comesToRest(), qPrintable(watch.busiest()));
        isAsOpenedSo();
        if (QTest::currentTestFailed())
            return;
    }
    setInterfaceScale(150);
    QVERIFY2(watch.comesToRest(), qPrintable(watch.busiest()));
    isAsOpenedSo();
}

QTEST_MAIN(IdleTest)
#include "idle_test.moc"
