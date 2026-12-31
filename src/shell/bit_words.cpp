#include "bit_words.h"

#include <algorithm>

#include <QCoreApplication>

using namespace Qt::StringLiterals;

namespace {

struct Words {
    Q_DECLARE_TR_FUNCTIONS(BitWords)
};

} // namespace

QList<BitWord> bitTypes() {
    return {{u"flat"_s, Words::tr("Flat")},           {u"ball"_s, Words::tr("Ball")},   {u"bull_nose"_s, Words::tr("Bull nose")},
            {u"v_bit"_s, Words::tr("V-bit")},         {u"tapered_ball"_s, Words::tr("Tapered ball")}, {u"drill"_s, Words::tr("Drill")},
            {u"countersink"_s, Words::tr("Countersink")}, {u"surfacing"_s, Words::tr("Surfacing")}, {u"tap"_s, Words::tr("Tap")}};
}

QList<BitWord> bitFlutes() {
    return {{QString(), Words::tr("Not known")}, {u"upcut"_s, Words::tr("Upcut")}, {u"downcut"_s, Words::tr("Downcut")},
            {u"compression"_s, Words::tr("Compression")}, {u"straight"_s, Words::tr("Straight")}};
}

QList<BitWord> cutMaterials() {
    return {{u"softwood"_s, Words::tr("Softwood")}, {u"hardwood"_s, Words::tr("Hardwood")}, {u"plywood"_s, Words::tr("Plywood")}, {u"mdf"_s, Words::tr("MDF")},
            {u"acrylic"_s, Words::tr("Acrylic")}, {u"hdpe"_s, Words::tr("HDPE")}, {u"polycarbonate"_s, Words::tr("Polycarbonate")},
            {u"aluminium"_s, Words::tr("Aluminium")}, {u"brass"_s, Words::tr("Brass")}, {u"steel"_s, Words::tr("Steel")},
            {u"circuit_board"_s, Words::tr("Circuit board")}};
}

// trace: R-CAM-016.C1, R-CAM-016.C3, R-CAM-016.C4
QList<CutKind> cutKinds() {
    const auto hole = Words::tr("the round wall of a hole");
    return {{u"face"_s, Words::tr("Face"), Words::tr("Makes the top of the blank flat"), Words::tr("the flat top of the part"), {}},
            {u"pocket"_s, Words::tr("Pocket"), Words::tr("Clears a closed shape down to a flat floor"), Words::tr("the floor of a pocket"), {u"narrowest"_s, u"corner"_s}},
            {u"contour"_s, Words::tr("Contour"), Words::tr("Cuts around a shape to free it from the blank"), Words::tr("a wall of the outline or of an opening"), {u"narrowest"_s, u"corner"_s}},
            {u"spot"_s, Words::tr("Spot"), Words::tr("Marks the middle of a hole, so that the drill does not wander"), hole, {u"hole"_s}},
            {u"drill"_s, Words::tr("Drill"), Words::tr("Makes a hole as wide as the drill"), hole, {u"hole"_s}},
            {u"peck_drill"_s, Words::tr("Peck drill"), Words::tr("Drills a deep hole in short steps and comes up each time to clear the chips"), hole, {u"hole"_s}},
            {u"bore"_s, Words::tr("Bore"), Words::tr("Widens a hole to an exact size by circling inside it"), hole, {u"hole"_s}},
            {u"tap"_s, Words::tr("Tap"), Words::tr("Cuts a thread into a drilled hole"), hole, {u"hole"_s}},
            {u"countersink"_s, Words::tr("Countersink"), Words::tr("Makes the cone that a screw head sinks into"), Words::tr("the cone at the top of a hole"), {u"angle"_s, u"head"_s, u"hole"_s}},
            {u"engrave"_s, Words::tr("Engrave"), Words::tr("Follows thin lines at one depth"), Words::tr("the floor of an engraved line"), {u"line"_s}},
            {u"v_carve"_s, Words::tr("V-carve"), Words::tr("Cuts letters and shapes with a V, deeper where they are wider"), Words::tr("the floor of a letter or a shape"), {u"angle"_s}},
            {u"relief_rough"_s, Words::tr("Relief, rough"), Words::tr("Clears most of the material above a carved surface"), {}, {}},
            {u"relief_finish"_s, Words::tr("Relief, finish"), Words::tr("Follows a carved surface closely"), {}, {u"corner"_s}},
            {u"pin_holes"_s, Words::tr("Pin holes"), Words::tr("Drills holes for the pins that hold the board in place when it is turned over"), {}, {}, true},
            {u"isolation"_s, Words::tr("Isolation"), Words::tr("Cuts a groove around each copper line, so that the lines do not touch"), {}, {}, true},
            {u"outline"_s, Words::tr("Outline"), Words::tr("Cuts the finished circuit board out of its blank"), {}, {}, true}};
}

const CutKind *cutKind(const QString &type) {
    static const auto kinds = cutKinds();
    const auto found = std::ranges::find(kinds, type, &CutKind::id);
    return found == kinds.end() ? nullptr : &*found;
}
