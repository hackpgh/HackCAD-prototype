// The status bar, SCR-SHELL-04: R-APP-011 TC-1 and TC-3. recovery_test has its save state.
#include "model.h"
#include "status_bar.h"

#include <QFrame>
#include <QLabel>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

namespace {

using Qt::StringLiterals::operator""_s;

} // namespace

class StatusBarTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void countsWhatIsSelected();
    void aSketchIsNoBody();
    void measuresInTheUnitsOfTheProject();
    void theStepOfTheGrid();
    void theTimeOfARebuild();
    void longMessagesAreShortened();
    void linesOnlyBetweenWhatIsThere();

private:
    QString text(const QString &part) const { return m_bar->findChild<QLabel *>(u"SCR-SHELL-04."_s + part)->text(); }
    std::unique_ptr<Selection> m_selection;
    std::unique_ptr<Project> m_project;
    std::unique_ptr<StatusBar> m_bar;
};

void StatusBarTest::init() {
    m_bar.reset();
    m_project = std::make_unique<Project>();
    m_selection = std::make_unique<Selection>();
    m_bar = std::make_unique<StatusBar>(*m_project, m_selection.get());
    QVERIFY(m_project->create(u"print3d"_s));
    for (int part = 1; part <= 3; ++part)
        QVERIFY(addBlock(*m_project, part));
}

// TC-1
void StatusBarTest::countsWhatIsSelected() {
    QCOMPARE(text(u"E3"_s), QString());
    const auto top = faceOf(*m_project, "extrude-1", 1600), bottom = faceOf(*m_project, "extrude-1", 1600, 1);
    const auto edge = edgeOf(*m_project, "extrude-1", 40);
    m_selection->set({top});
    QCOMPARE(text(u"E3"_s), u"1 face · 1,600 mm²"_s);
    m_selection->set({top, bottom});
    QCOMPARE(text(u"E3"_s), u"2 faces · 3,200 mm²"_s);
    m_selection->set({{"extrude-1", render::Kind::body, 0}, {"extrude-2", render::Kind::body, 0}});
    QCOMPARE(text(u"E3"_s), u"2 bodies"_s);
    m_selection->toggle({{"extrude-3", render::Kind::body, 0}});
    QCOMPARE(text(u"E3"_s), u"3 bodies"_s);
    m_selection->set({edge});
    QCOMPARE(text(u"E3"_s), u"1 edge · 40 mm"_s);
    m_selection->set({edge, top, {"extrude-1", render::Kind::vertex, 0}});
    QCOMPARE(text(u"E3"_s), u"1 face, 1 edge, 1 corner"_s);
    m_selection->clear();
    QCOMPARE(text(u"E3"_s), QString());
}

// TC-5 (#252): a selected sketch is held as an item of kind body, but it is not a solid; the summary counts solid bodies only, and says
// nothing where nothing else is selected (SCR-SHELL-04.E3).
void StatusBarTest::aSketchIsNoBody() {
    QVERIFY2(runCommand(*m_project, "add_sketch", R"({"part":"part-1","constraints":[],"attachment":{"plane":"top"},"entities":[
        {"id":"circle-1","kind":"circle","center":[0,0],"radius":15}]})"), qPrintable(m_project->problem()));
    const auto sketch = m_project->parts().front().features.back().id.toStdString();
    QVERIFY(!m_project->bodies().contains(QString::fromStdString(sketch)));
    m_selection->set({{sketch, render::Kind::body, 0}});
    QCOMPARE(text(u"E3"_s), QString());
    QVERIFY(!m_bar->findChild<QLabel *>(u"SCR-SHELL-04.E3"_s)->isVisibleTo(m_bar.get()));
    m_selection->toggle({{"extrude-1", render::Kind::body, 0}});
    QCOMPARE(text(u"E3"_s), u"1 body"_s);
    m_selection->set({{sketch, render::Kind::body, 0}, faceOf(*m_project, "extrude-1", 1600)});
    QCOMPARE(text(u"E3"_s), u"1 face · 1,600 mm²"_s);
}

void StatusBarTest::measuresInTheUnitsOfTheProject() {
    m_selection->set({faceOf(*m_project, "extrude-1", 1600)});
    QVERIFY(runCommand(*m_project, "set_units", R"({"units":"in_decimals"})"));
    QCOMPARE(text(u"E3"_s), u"1 face · 2.48 in²"_s);
    QVERIFY(runCommand(*m_project, "set_units", R"({"units":"mm"})"));
    QVERIFY(runCommand(*m_project, "edit_extrude", R"({"feature":"extrude-1","width":50})"));
    QCOMPARE(text(u"E3"_s).startsWith(u"1 face · "_s), true);
    QVERIFY(text(u"E3"_s) != u"1 face · 2.48 in²"_s);
}

// The step of the grid in the 3D view beside the units, while there is one (R-VIEW-016 C6, SCR-SHELL-04.E2).
void StatusBarTest::theStepOfTheGrid() {
    const auto units = [this] { return m_bar->findChild<QToolButton *>(u"SCR-SHELL-04.E2"_s)->text(); };
    QCOMPARE(units(), u"mm · 0.01"_s);
    m_bar->setGridStep(u"10 mm"_s);
    QCOMPARE(units(), u"mm · 0.01 · grid 10 mm"_s);
    QVERIFY(runCommand(*m_project, "set_units", R"({"units":"in_fractions"})"));
    m_bar->setGridStep(u"1 in"_s);
    QCOMPARE(units(), u"in · 1/32 · grid 1 in"_s);
    m_bar->setGridStep({});
    QCOMPARE(units(), u"in · 1/32"_s);
}

// TC-3, second half. The clock is the timer of the status bar, which the test lets run out.
void StatusBarTest::theTimeOfARebuild() {
    auto *timer = m_bar->findChild<QTimer *>(u"rebuiltTimer"_s);
    QVERIFY(timer);
    QCOMPARE(timer->interval(), 5000);
    const auto message = u"2 things free: height, position"_s;
    m_bar->setMessage(message);
    timer->stop();
    emit m_project->rebuilt(400);
    QCOMPARE(text(u"E4"_s), message + u" · Rebuilt in 0.4 s"_s);
    QVERIFY(timer->isActive());
    m_bar->setMessage({});
    QCOMPARE(text(u"E4"_s), u"Rebuilt in 0.4 s"_s);
    m_bar->setMessage(message);
    timer->setInterval(1);
    QTRY_COMPARE(text(u"E4"_s), message);
    emit m_project->rebuilt(3);
    QCOMPARE(text(u"E4"_s), message + u" · Rebuilt in under 0.1 s"_s);
    QVERIFY(m_project->create(u"print3d"_s)); // another project says nothing about the one before
    QCOMPARE(text(u"E4"_s), message);
}

// S3: the message gives way first, and its tooltip has all of it.
void StatusBarTest::longMessagesAreShortened() {
    const auto message = u"2 things free: height, position, and then a great many more that nobody could ever read in one line"_s;
    QVERIFY(m_project->create(u"print3d"_s)); // so that no time of a rebuild is in the way
    QVERIFY(addBlock(*m_project, 1));
    m_bar->findChild<QTimer *>(u"rebuiltTimer"_s)->setInterval(1);
    m_bar->setMessage(message);
    emit m_project->rebuilt(1);
    QTRY_COMPARE(text(u"E4"_s), message);
    m_selection->set({faceOf(*m_project, "extrude-1", 1600)});
    m_bar->resize(560, 24);
    m_bar->show();
    QApplication::processEvents();
    const auto *shown = m_bar->findChild<QLabel *>(u"SCR-SHELL-04.E4"_s), *selected = m_bar->findChild<QLabel *>(u"SCR-SHELL-04.E3"_s);
    QVERIFY(shown->geometry().right() <= m_bar->width());
    QVERIFY(selected->width() >= selected->fontMetrics().horizontalAdvance(selected->text()));
    QCOMPARE(shown->toolTip(), message);
    m_bar->setMessage(u"Short"_s);
    QCOMPARE(shown->toolTip(), QString());
    m_bar->setMessage(message);
    QCOMPARE(shown->toolTip(), message);
    m_bar->resize(1600, 24);
    QApplication::processEvents();
    QCOMPARE(shown->toolTip(), QString());
}

void StatusBarTest::linesOnlyBetweenWhatIsThere() {
    QVERIFY(m_project->create(u"print3d"_s));
    QVERIFY(addBlock(*m_project, 1));
    m_bar->findChild<QTimer *>(u"rebuiltTimer"_s)->setInterval(1);
    emit m_project->rebuilt(1);
    QTRY_COMPARE(text(u"E4"_s), QString());
    m_bar->resize(1000, 24);
    m_bar->show();
    const auto lines = [&] {
        int count = 0;
        for (const auto *frame : m_bar->findChildren<QFrame *>())
            count += frame->frameShape() == QFrame::VLine && frame->isVisible();
        return count;
    };
    QCOMPARE(lines(), 1); // between the save state and the units
    m_bar->setMessage(u"1 thing free: height"_s);
    QCOMPARE(lines(), 2);
    m_selection->set({faceOf(*m_project, "extrude-1", 1600)});
    QCOMPARE(lines(), 3);
    m_bar->setMessage({});
    QCOMPARE(lines(), 2);
    m_selection->clear();
    QCOMPARE(lines(), 1);
}

QTEST_MAIN(StatusBarTest)
#include "status_bar_test.moc"
