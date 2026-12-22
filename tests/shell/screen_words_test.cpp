// What every built screen says, in a test language that marks every text (R-APP-027 V1, TC-1), and what it tells a screen reader
// (R-APP-025 C5, TC-3): each screen of built.json is opened once in each of its states, with the marks on.
#include "graphics.h"
#include "screen_states.h"
#include "shard.h"
#include "waiting.h"
#include "words_on_screen.h"

#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QWidget>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

/** A screen as a screen reader and a reader of the marked language find it, with the windows that stand over it. */
QStringList problemsIn(const Opened &opened) {
    QList<QWidget *> windows{opened.window.get()};
    for (auto *over : opened.window->findChildren<QWidget *>())
        if (over->isWindow() && over->isVisible())
            windows << over;
    const auto names = namesIn(*opened.project);
    QStringList problems;
    for (const auto *window : windows)
        problems << unmarkedTexts(*window, names) << unnamedControls(*window);
    problems.removeDuplicates();
    return problems;
}

} // namespace

class ScreenWordsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QCoreApplication::installTranslator(&m_marks); }
    void cleanupTestCase() { QCoreApplication::removeTranslator(&m_marks); }

    void everyScreen_data() {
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

    // R-APP-027 V1 and TC-1, R-APP-025 TC-3: every text is marked and every control has a name. A value field says its unit in
    // its value; that is not checked here.
    void everyScreen() {
        QFETCH(const QString, screen);
        QFETCH(const QString, state);
        if (screen.isEmpty())
            QSKIP(Shard::NOT_HERE);
        if (const auto missing = needsGraphics(screen) ? missingGraphics() : QString(); !missing.isEmpty()) {
            QVERIFY2(!graphicsRequired(), qPrintable(missing));
            QSKIP(qPrintable(missing));
        }
        const auto opened = openScreen(screen, state);
        QVERIFY(opened.window);
        QVERIFY(!pictureOf(opened).isNull()); // with what stands over it
        settleLayout();
        const auto problems = problemsIn(opened);
        QVERIFY2(problems.isEmpty(), qPrintable(u"\n   "_s + problems.join(u"\n   "_s)));
    }

    // The check itself: it finds a text that is not marked and a control without a name, and lets numbers and units be.
    void theCheckFindsWhatIsMissing() {
        QWidget window;
        auto *fixed = new QLabel(u"Fixed in the code"_s, &window);
        fixed->setObjectName(u"fixed"_s);
        (new QLabel(tr("Translated"), &window))->move(0, 30);
        (new QLabel(u"12.5 mm"_s, &window))->move(0, 60);
        (new QLabel(u"Extrude 1"_s, &window))->move(0, 90); // a name in the project
        auto *button = new QPushButton(&window);
        button->setObjectName(u"nameless"_s);
        button->move(0, 120);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(unmarkedTexts(window, {u"Extrude 1"_s}), QStringList{u"QLabel \"fixed\": Fixed in the code"_s});
        QCOMPARE(unnamedControls(window), QStringList{u"QPushButton \"nameless\" has no name"_s});
    }

private:
    MarkingTranslator m_marks;
};

QTEST_MAIN(ScreenWordsTest)
#include "screen_words_test.moc"
