#include "sketch_rule_kinds.h"

#include <QCoreApplication>

#include <algorithm>

namespace {

/** Makes the list; a class so that its words are in the context RuleKind for the translators' tools as well. */
class RuleWords {
    Q_DECLARE_TR_FUNCTIONS(RuleKind)
public:
    static QList<RuleKind> all();
};

QList<RuleKind> RuleWords::all() {
    const auto id = [](const char *text) { return QString::fromLatin1(text); };
    const auto shift = [](Qt::Key key) { return QKeySequence(Qt::SHIFT | key); };
    return {
        {id("coincident"), tr("Coincident"), tr("Joins them"), tr("2 points, or a point and a line"), shift(Qt::Key_C)},
        {id("horizontal"), tr("Horizontal"), tr("Makes it level"), tr("a line, or 2 points"), shift(Qt::Key_H)},
        {id("vertical"), tr("Vertical"), tr("Makes it upright"), tr("a line, or 2 points"), shift(Qt::Key_V)},
        {id("parallel"), tr("Parallel"), tr("Keeps them pointing the same way"), tr("2 lines"), shift(Qt::Key_P)},
        {id("perpendicular"), tr("Perpendicular"), tr("Keeps them at 90°"), tr("2 lines"), shift(Qt::Key_L)},
        {id("tangent"), tr("Tangent"), tr("Makes them meet smoothly, with no corner"), tr("a line and an arc or circle, or 2 arcs or circles"), shift(Qt::Key_T)},
        {id("equal"), tr("Equal"), tr("Same length or same radius"), tr("2 or more lines, or 2 or more arcs or circles"), shift(Qt::Key_E)},
        {id("symmetric"), tr("Symmetric"), tr("Mirror images either side of the line"), tr("2 points or items, then a line"), shift(Qt::Key_S)},
        {id("midpoint"), tr("Midpoint"), tr("Puts the point halfway along"), tr("a point and a line"), shift(Qt::Key_M)},
        {id("concentric"), tr("Concentric"), tr("Same centre"), tr("2 arcs or circles"), shift(Qt::Key_O)},
        {id("collinear"), tr("Collinear"), tr("On the same infinite line"), tr("2 lines"), {}},
        {id("on"), tr("On curve"), tr("Keeps the point on it, free to slide along"), tr("a point and a curve"), {}},
        {id("lock"), tr("Lock"), tr("Fixes it where it is"), tr("a point, or the whole sketch"), shift(Qt::Key_K)},
        {id("construction"), tr("Construction"), tr("Turns it into a dashed helper line"), tr("a shape"), shift(Qt::Key_X)},
    };
}

} // namespace

const QList<RuleKind> &ruleKinds() {
    static const QList<RuleKind> all = RuleWords::all();
    return all;
}

const RuleKind &ruleKind(const QString &id) {
    static const RuleKind none;
    const auto &all = ruleKinds();
    const auto found = std::find_if(all.begin(), all.end(), [&](const RuleKind &kind) { return kind.id == id; });
    return found == all.end() ? none : *found;
}
