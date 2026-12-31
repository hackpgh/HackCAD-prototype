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

QList<CutKind> cutKinds() {
    return {{u"face"_s, Words::tr("Face"), Words::tr("Makes the top of the blank flat"), {}},
            {u"pocket"_s, Words::tr("Pocket"), Words::tr("Clears a closed shape down to a flat floor"), {u"narrowest"_s, u"corner"_s}},
            {u"contour"_s, Words::tr("Contour"), Words::tr("Cuts around a shape to free it from the blank"), {u"narrowest"_s, u"corner"_s}},
            {u"drill"_s, Words::tr("Drill"), Words::tr("Makes a hole as wide as the drill"), {u"hole"_s}},
            {u"bore"_s, Words::tr("Bore"), Words::tr("Widens a hole to an exact size by circling inside it"), {u"hole"_s}},
            {u"countersink"_s, Words::tr("Countersink"), Words::tr("Makes the cone that a screw head sinks into"), {u"angle"_s, u"head"_s, u"hole"_s}},
            {u"tap"_s, Words::tr("Tap"), Words::tr("Cuts a thread into a drilled hole"), {u"hole"_s}},
            {u"engrave"_s, Words::tr("Engrave"), Words::tr("Follows thin lines at one depth"), {u"line"_s}},
            {u"v_carve"_s, Words::tr("V-carve"), Words::tr("Cuts letters and shapes with a V, deeper where they are wider"), {u"angle"_s}},
            {u"relief_rough"_s, Words::tr("Relief, rough"), Words::tr("Clears most of the material above a carved surface"), {}},
            {u"relief_finish"_s, Words::tr("Relief, finish"), Words::tr("Follows a carved surface closely"), {u"corner"_s}}};
}

const CutKind *cutKind(const QString &type) {
    static const auto kinds = cutKinds();
    const auto found = std::ranges::find(kinds, type, &CutKind::id);
    return found == kinds.end() ? nullptr : &*found;
}
