// The lines of woodworking in Properties (SCR-WOOD-01, SCR-WOOD-03, DLG-WOOD-01): the order in which they stand under the name of the
// part and how the two lines of one label are set up; and what a click in the empty view does while the tool Fit is active.
#include "app_window.h"
#include "fit_mode.h"
#include "name_field.h"
#include "selection.h"
#include "tool_register.h"

#include <QBoxLayout>
#include <QLabel>
#include <QtTest>

namespace {

/** The layout among `layout` and the ones in it that holds `widget`. */
const QLayout *holder(const QLayout *layout, const QWidget *widget) {
    for (int i = 0; layout && i < layout->count(); ++i) {
        if (layout->itemAt(i)->widget() == widget)
            return layout;
        if (const auto *found = holder(layout->itemAt(i)->layout(), widget))
            return found;
    }
    return nullptr;
}

} // namespace

class PropertiesLinesTest : public QObject {
    Q_OBJECT
private slots:
    void theWoodworkingLinesStandInTheirOrder();
    void theTwoLinesOfALabelAreSetUpAlike();
    void aClickInTheEmptyViewKeepsThePartThatGoesIn();
};

void PropertiesLinesTest::theWoodworkingLinesStandInTheirOrder() {
    const AppWindow app{{}, u"woodworking"_s};
    const auto *process = app.find(u"processOfBody"_s);
    QVERIFY(process && process->parentWidget());
    const auto *properties = holder(process->parentWidget()->layout(), process);
    QVERIFY(properties);
    const int first = properties->indexOf(process);
    QVERIFY(first > 0);
    QVERIFY(qobject_cast<const NameField *>(properties->itemAt(first - 1)->widget())); // the panel of a tutorial may stand above it
    const QStringList under{u"SCR-WOOD-03.E5"_s, u"fitNotice"_s, u"stockOfBody"_s, u"DLG-WOOD-01.E3"_s};
    for (int i = 0; i < under.size(); ++i) {
        const auto *item = properties->itemAt(first + 1 + i);
        QVERIFY(item && item->widget());
        QCOMPARE(item->widget()->objectName(), under[i]);
    }
}

void PropertiesLinesTest::theTwoLinesOfALabelAreSetUpAlike() {
    const AppWindow app{{}, u"woodworking"_s};
    const auto *joints = app.find<QLabel>(u"SCR-WOOD-03.E5"_s);
    const auto *stock = app.find<QLabel>(u"stockOfBody"_s);
    QVERIFY(joints && stock);
    QCOMPARE(joints->accessibleName(), u"Joints made"_s);
    QCOMPARE(stock->accessibleName(), u"Stock, finished size and grain"_s);
    for (const auto *line : {joints, stock}) {
        QVERIFY(line->wordWrap());
        QVERIFY(line->isHidden());
        const auto margins = line->contentsMargins();
        QVERIFY(margins.left() > 0);
        QCOMPARE(margins.right(), margins.left());
        QCOMPARE(margins.top(), 0);
        QCOMPARE(margins.bottom(), margins.left() / 2);
    }
    QCOMPARE(joints->textInteractionFlags(), Qt::TextInteractionFlags(Qt::LinksAccessibleByMouse));
    QCOMPARE(stock->textInteractionFlags(), Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
}

void PropertiesLinesTest::aClickInTheEmptyViewKeepsThePartThatGoesIn() {
    AppWindow app;
    auto *fit = app.window.findChild<FitMode *>();
    QVERIFY(fit);
    QVERIFY(!fit->click({5, 5})); // the tool is off
    app.window.selection().set({{.body = "pin", .kind = render::Kind::body, .number = 0}});
    app.window.tools().start(u"fits"_s);
    QCOMPARE(app.window.tools().active(), u"fits"_s);
    QCOMPARE(fit->body(), u"pin"_s);
    QVERIFY(fit->click({5, 5}));
    QCOMPARE(fit->body(), u"pin"_s);
}

QTEST_MAIN(PropertiesLinesTest)
#include "properties_lines_test.moc"
