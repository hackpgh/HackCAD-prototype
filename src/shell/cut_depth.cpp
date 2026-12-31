#include "cut_depth.h"

#include "cards.h"
#include "focus_tip.h"
#include "length_field.h"
#include "operation_panel_parts.h"

#include <QFormLayout>
#include <QLabel>
#include <QStringList>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

constexpr double SAME = 0.001; ///< Less is no difference, in mm.

/** The depth of these follows from their width and the angle of the bit. */
bool followsFromWidth(const QString &type) { return type == "countersink"_L1 || type == "engrave"_L1; }

std::optional<double> lengthIn(const QJsonObject &object, QLatin1StringView name) {
    const auto value = object[name];
    return value.isDouble() ? std::optional(value.toDouble()) : std::nullopt;
}

} // namespace

CutDepth::CutDepth(Project &project, QObject &panel) : QObject(&panel), m_project(project), m_field(new LengthField(project)), m_from(quietLabel({}, true)) {
    m_field->setObjectName(u"cutDepth"_s);
    m_field->setAccessibleName(tr("Depth from the top of the blank"));
    m_field->showExactly();
    showsTipOnFocus(*m_field);
    m_from->setObjectName(u"cutDepthFrom"_s);
    m_from->setWordWrap(true);
    connect(m_field, &LengthField::lengthChanged, this, [this](double length) {
        m_typed = length > 0 ? std::optional(length) : std::nullopt;
        if (!m_typed)
            m_kept.reset(); // an empty field takes the depth of the model again
        emit edited();
    });
}

// trace: SCR-CAM-02.E2, R-CAM-040.C2
void CutDepth::addRow(QFormLayout &form) {
    operation_panel::addNamedRow(form, tr("Depth"), m_field, operation_panel::rowOf(m_field), "SCR-CAM-02.E2"_L1);
    form.addRow(m_from);
}

void CutDepth::showType(const QString &type) {
    m_type = type;
    m_field->setReadOnly(followsFromWidth(type));
    m_field->explain(type == "countersink"_L1 ? tr("How deep the bit goes, from the top of the blank. It follows from the screw head and the angle of the bit.")
                     : type == "engrave"_L1   ? tr("How deep the bit goes, from the top of the blank. It follows from the width of the lines and the angle of the bit.")
                                              : tr("How deep the cut goes in all, from the top of the blank as it lies on the machine."));
}

void CutDepth::start(const QJsonObject &settings) {
    m_kept = lengthIn(settings, "depth"_L1);
    m_typed.reset();
    m_field->clear();
    m_from->setText(words({}));
}

// trace: R-CAM-040.C1
void CutDepth::show(const QJsonObject &choice) {
    const auto depth = choice["depth"_L1].toObject();
    m_from->setText(words(depth));
    if (m_field->hasFocus() && m_field->isModified())
        return; // somebody is typing
    if (const auto shown = lengthIn(depth, "shown"_L1))
        m_field->setLength(*shown);
    else if (m_typed)
        m_field->setLength(*m_typed);
    else
        m_field->clear();
}

void CutDepth::reset() {
    m_kept.reset();
    m_typed.reset();
}

void CutDepth::read() { m_field->read(); }

void CutDepth::addTo(QJsonObject &args) const {
    if (m_kept) {
        auto settings = args["settings"_L1].toObject();
        settings.insert(u"depth"_s, *m_kept);
        args.insert(u"settings"_s, settings);
    }
    if (m_typed && !followsFromWidth(m_type)) // typed for another kind of cut
        args.insert(u"depthFromBlank"_s, *m_typed);
}

/** Where the number counts from, and what a member finds with calipers once the blank is down to the top of the part. */
// trace: R-CAM-040.C2
QString CutDepth::words(const QJsonObject &depth) const {
    const auto length = [this](double mm) { return exactLength(m_project, mm); };
    QStringList lines{tr("Counted from the top of the blank as it lies on the machine.")};
    const auto below = lengthIn(depth, "partBelow"_L1), shown = lengthIn(depth, "shown"_L1), under = lengthIn(depth, "under"_L1);
    if (!below) {
        if (m_kept)
            lines << tr("The part cannot be built now. The depth that was typed is %1 into the part.").arg(length(*m_kept));
        return lines.join(u' ');
    }
    if (*below > SAME && shown) {
        const double into = *shown - *below;
        lines << (into > SAME    ? tr("The part begins %1 lower, so this is %2 into the part.").arg(length(*below), length(into))
                  : into < -SAME ? tr("The part begins %1 lower, so %2 above it stays.").arg(length(*below), length(-into))
                                 : tr("This is where the part begins."));
    } else if (*below > SAME)
        lines << tr("The part begins %1 lower.").arg(length(*below));
    if (m_type == "v_carve"_L1)
        lines << tr("Where the shape is narrow, the bit does not go so deep.");
    if (under)
        lines << tr("The bit goes %1 out below the blank.").arg(length(*under));
    if (const auto first = depth["first"_L1].toString(); !first.isEmpty())
        lines << first;
    return lines.join(u' ');
}
