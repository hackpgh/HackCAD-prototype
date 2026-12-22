// The keys that start tools (R-APP-025 C4, TC-2): a letter typed into a field is text and starts nothing, the same letter in the 3D
// view starts its tool, and no key starts two tools.
#include "parameters_panel.h"
#include "tool_words.h"
#include "viewport_fixture.h"

#include <QLineEdit>
#include <QPushButton>
#include <QWidget>

using namespace Qt::StringLiterals;

class KeyMapTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void oneToolForEachKey();
    void aCopyWithTwoOnOneKeyFails();
    void lettersInAFieldAreText();
};

VIEWPORT_INIT_TEST_CASE(KeyMapTest)

namespace {

QList<std::pair<QString, ToolWords>> everyTool() {
    QList<std::pair<QString, ToolWords>> all;
    for (const auto &id : toolsWithWords())
        all.append({id, wordsOf(id)});
    return all;
}

} // namespace

void KeyMapTest::oneToolForEachKey() {
    const auto all = everyTool();
    QVERIFY(all.size() > 20);
    QVERIFY2(keyClashes(all).isEmpty(), qPrintable(keyClashes(all).join(u'\n')));
}

// The check refuses a register where Fillet and Chamfer are both on F, and names both.
void KeyMapTest::aCopyWithTwoOnOneKeyFails() {
    auto all = everyTool();
    for (auto &[id, words] : all)
        if (id == u"chamfer"_s)
            words.key = QKeySequence(Qt::Key_F);
    QCOMPARE(keyClashes(all), QStringList{u"F: edges, chamfer"_s});
}

// "sefh" typed into the name of a new parameter is its name, and no tool starts; S in the 3D view then starts Sketch.
void KeyMapTest::lettersInAFieldAreText() {
    Opened on("");
    QVERIFY(QTest::qWaitForWindowActive(&on.window));
    on.window.selection().clear();
    auto *panel = on.window.findChild<ParametersPanel *>();
    QVERIFY(panel);
    on.window.tools().start(u"parameters"_s);
    QVERIFY(panel->isVisible());
    panel->findChild<QPushButton *>(u"SCR-PARAM-01.E1"_s)->click();
    QCoreApplication::processEvents();
    auto *name = qobject_cast<QLineEdit *>(QApplication::focusWidget());
    QVERIFY2(name && name->objectName() == u"SCR-PARAM-01.E2"_s,
             qPrintable(QApplication::focusWidget() ? QApplication::focusWidget()->objectName() : u"nothing"_s));
    name->clear();
    QTest::keyClicks(name, u"sefh"_s);
    QCoreApplication::processEvents();
    QCOMPARE(name->text(), u"sefh"_s);
    QCOMPARE(on.window.tools().active(), u"parameters"_s); // the panel stays, and no tool of S, E, F or H took its place
    QTest::keyClick(name, Qt::Key_Escape);
    panel->findChild<QPushButton *>(u"SCR-PARAM-01.E9"_s)->click();
    QCoreApplication::processEvents();
    QVERIFY(on.window.tools().active().isEmpty());
    on.view.setFocus();
    QTest::keyClick(&on.view, Qt::Key_S);
    QCOMPARE(on.window.tools().active(), u"sketch"_s);
}

QTEST_MAIN(KeyMapTest)
#include "key_map_test.moc"
