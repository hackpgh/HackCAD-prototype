// The table top with a pocket and both bits on the Shapeoko, ready to simulate, for the tests of the simulation and of the files.
#pragma once

#include "cam_milling.h"
#include "simulation_bar.h"
#include "simulation_desk.h"
#include "simulation_panel.h"

#include <cmath>

namespace cam_simulating {

using namespace Qt::StringLiterals;
using cam_milling::Milling;
using joinery_table::INCH;
using joinery_table::run;

/** A clamp of 1 x 1 in that is higher than the table top, with its corner at a place in inches. */
inline QJsonObject clampAt(double x, double y) {
    return {{u"x"_s, x * INCH}, {u"y"_s, y * INCH}, {u"width"_s, INCH}, {u"depth"_s, INCH}, {u"height"_s, 1.2 * INCH}};
}

/** The table top with a pocket, both cuts with their bits, and nothing moving by itself. */
struct Simulating : Milling {
    Simulating() {
        [&] {
            view().setWantsNoMotion([] { return true; });
            takeBit(u"pocket"_s);
            takeBit(u"contour"_s);
        }();
    }
    SimulationDesk &desk() const { return mode().simulation(); }
    SimulationPlayer &player() const { return desk().player(); }
    SimulationPanel &found() const { return desk().panel(); }
    SimulationScrubber &scrubber() const { return desk().bar().scrubber(); }
    void hold(const QJsonArray &clamps) const {
        const QJsonObject workholding{{u"kind"_s, u"clamps"_s}, {u"clamps"_s, clamps}};
        QVERIFY2(run(project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"workholding"_s, workholding}}), qPrintable(project.problem()));
        QVERIFY(ready());
    }
    void start() const {
        QTest::mouseClick(&button(u"cam-simulate"_s), Qt::LeftButton);
        QVERIFY(found().isVisible());
    }
    bool finish() const { return QTest::qWaitFor([this] { return !desk().run().isRunning(); }, 120000) && ready(); }
    void simulate() const {
        start();
        QVERIFY(finish());
        QVERIFY2(desk().run().result().isComplete, qPrintable(desk().run().reason()));
    }
    const SimulatedJob &result() const { return desk().run().result(); }
    QString all() const {
        QStringList texts;
        for (const auto &one : result().findings)
            texts << one.kind + u" · "_s + result().placeOf(one) + u" · "_s + one.text;
        return texts.join(u'\n');
    }
    bool moves(int key, double from, double to) const {
        QTest::keyClick(&scrubber(), Qt::Key(key));
        const double now = player().moment().seconds;
        if (std::abs(now - to) < 0.01)
            return true;
        qWarning() << "from" << from << "to" << now << "instead of" << to;
        return false;
    }
};

} // namespace cam_simulating
