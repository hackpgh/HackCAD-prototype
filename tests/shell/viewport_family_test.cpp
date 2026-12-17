// A family of sketch tools that SketchMode has never heard of works as the four that it has (A-UI-1): it is added to the list in
// SketchHelpers, and SketchMode switches it on and off, asks it for the tool, the hint, Esc and Enter, and gives it the sketch.
#include "drawn_fixture.h"
#include "sketch_helpers.h"
#include "sketch_tool.h"

#include <QObject>
#include <QString>
#include <QStringList>

#include <optional>

using namespace Qt::StringLiterals;

namespace {

// The tool Stamp, which begins with what is selected and hides the others while it is on; it writes down what it was asked.
class StampFamily : public QObject, public SketchTool {
    Q_OBJECT
public:
    explicit StampFamily(QObject *parent) : QObject(parent) {}

    bool has(const QString &tool) const override { return tool == "stamp"_L1; }
    QString active() const override { return m_on ? u"stamp"_s : QString(); }
    void use(const QString &, const SketchSelected &selected) override {
        given = selected;
        switchTo(true);
    }
    void switchOff() override { switchTo(false); }
    bool escape() override {
        asked << u"esc"_s;
        return switchTo(false);
    }
    bool enter() override {
        asked << u"enter"_s;
        return m_on;
    }
    bool hasBegun() const override { return false; }
    QString hint() const override { return u"Click where the stamp goes"_s; }
    void setSketch(const std::optional<SketchState> &sketch) override { sketches << (sketch ? sketch->id : u"none"_s); }
    bool takesSelection() const override { return true; }
    bool isOnTop() const override { return true; }

    SketchSelected given;
    QStringList asked;
    QStringList sketches;

signals:
    void changed();
    void said(const QString &note);

private:
    // False when it was so already.
    bool switchTo(bool on) {
        if (on == m_on)
            return false;
        m_on = on;
        emit changed();
        return true;
    }

    bool m_on = false;
};

} // namespace

class ViewportFamilyTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void aNewFamilyNeedsNoChangeInTheMode();
};

VIEWPORT_INIT_TEST_CASE(ViewportFamilyTest)

void ViewportFamilyTest::aNewFamilyNeedsNoChangeInTheMode() {
    Drawn on;
    on.have("line", "[0,0],[20,0]", "");
    auto *helpers = on.mode().findChild<SketchHelpers *>();
    QVERIFY(helpers);
    auto *stamp = new StampFamily(helpers);
    helpers->add(*stamp);
    QCOMPARE(helpers->familyOf(u"stamp"_s), stamp);
    // On with what is selected, which the sketch lets go of; the tool that draws goes off, and is hidden below it.
    const auto line = on.shapes(u"line"_s)[0]["id"_L1].toString();
    helpers->picks.selectAll({line});
    QVERIFY(!on.mode().picks().items().isEmpty());
    on.mode().useTool(u"stamp"_s);
    QCOMPARE(on.mode().tool(), u"stamp"_s);
    QCOMPARE(stamp->given.shapes, QStringList{line});
    QVERIFY(on.mode().picks().items().isEmpty());
    QCOMPARE(on.mode().hint(), u"Click where the stamp goes"_s);
    QVERIFY(stamp->isShown());
    QVERIFY(!on.mode().drawing().isShown());
    // Esc goes to the families in turn; Stamp takes it, and the sketch stays open.
    on.press(Qt::Key_Escape);
    QVERIFY(on.mode().tool().isEmpty());
    QVERIFY(on.mode().sketch());
    QVERIFY(stamp->asked.contains(u"esc"_s));
    QVERIFY(on.mode().drawing().isShown());
    // A tool of another family switches it off, and it switches that one off.
    on.mode().useTool(u"circle"_s);
    on.mode().useTool(u"stamp"_s);
    QVERIFY(on.mode().drawing().active().isEmpty());
    on.mode().useTool(u"circle"_s);
    QVERIFY(stamp->active().isEmpty());
    QCOMPARE(on.mode().tool(), u"circle"_s);
    // Enter asks it in turn, and finishes the sketch when nobody takes it.
    on.mode().useTool({});
    stamp->asked.clear();
    on.press(Qt::Key_Return);
    QCOMPARE(stamp->asked, QStringList{u"enter"_s});
    QVERIFY(!on.mode().sketch());
    QCOMPARE(stamp->sketches.last(), u"none"_s);
    QVERIFY(!stamp->isShown());
    // It has the sketch that is opened.
    on.mode().open(u"sketch-1"_s);
    QCOMPARE(stamp->sketches.last(), u"sketch-1"_s);
    QVERIFY(stamp->isShown());
}

QTEST_MAIN(ViewportFamilyTest)
#include "viewport_family_test.moc"
