#include "assembly_properties.h"

#include "assembly_work.h"
#include "interface_scale.h"
#include "length_field.h"
#include "name_field.h"
#include "project.h"
#include "screen_part.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QJsonObject>
#include <QLabel>
#include <QSignalBlocker>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr double DEGREE = std::numbers::pi / 180;

/** Sine and cosine of an angle, exact for quarter turns, so that a part turned by 90 degrees stays square. */
std::pair<double, double> sineCosine(double degrees) {
    const double quarters = degrees / 90;
    if (quarters == std::round(quarters)) {
        const int quarter = ((int(quarters) % 4) + 4) % 4;
        return {quarter == 1 ? 1 : quarter == 3 ? -1 : 0, quarter == 0 ? 1 : quarter == 2 ? -1 : 0};
    }
    return {std::sin(degrees * DEGREE), std::cos(degrees * DEGREE)};
}

} // namespace

std::array<double, 3> anglesOf(const render::Placement &at) {
    const auto &r = at.turn;
    const auto clean = [](double radians) { return std::round(radians / DEGREE * 1e7) / 1e7 + 0.0; };
    const double y = std::asin(std::clamp(-r[6], -1.0, 1.0));
    if (std::abs(r[6]) > 1 - 1e-12) // X and Z turn about the same line then: Z has it all
        return {0, clean(y), clean(std::atan2(-r[1], r[4]))};
    return {clean(std::atan2(r[7], r[8])), clean(y), clean(std::atan2(r[3], r[0]))};
}

render::Placement turnedBy(const render::Placement &at, const std::array<double, 3> &angles) {
    const auto [sx, cx] = sineCosine(angles[0]);
    const auto [sy, cy] = sineCosine(angles[1]);
    const auto [sz, cz] = sineCosine(angles[2]);
    auto made = at;
    made.turn = {cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx, //
                 sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx, //
                 -sy,     cy * sx,                cy * cx};
    return made;
}

AssemblyProperties::AssemblyProperties(Project &project, AssemblyWork &work, QWidget *parent)
    : QWidget(parent), m_project(project), m_work(work), m_source(new QLabel), m_why(new QLabel), m_mode(new QComboBox), m_other(new QComboBox),
      m_shown(new QCheckBox(tr("Show in the view"))), m_still(new QCheckBox(tr("Stays still"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-ASM-01.E9"), tr("Placed part"));
    auto *form = new QFormLayout(this);
    setScaledMargins(*form, 0);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_name = new NameField([this](const QString &name) { return set(u"name"_s, name) ? QString() : m_project.problem(); });
    form->addRow(m_name);
    m_source->setObjectName(u"assembly-source"_s);
    m_source->setWordWrap(true);
    form->addRow(tr("Made from"), m_source);
    m_why->setObjectName(u"assembly-missing"_s);
    m_why->setWordWrap(true);
    form->addRow(m_why);
    m_other->setObjectName(u"assembly-other-part"_s);
    m_other->setAccessibleName(tr("Use another part"));
    form->addRow(tr("Use another part"), m_other);
    const std::array axes{u"X"_s, u"Y"_s, u"Z"_s};
    for (std::size_t axis = 0; axis < 3; ++axis) {
        auto *field = m_position[axis] = new LengthField(project);
        field->setObjectName(u"assembly-position-"_s + axes[axis].toLower());
        const auto label = tr("Position %1").arg(axes[axis]);
        field->setAccessibleName(label);
        form->addRow(label, field);
        connect(field, &LengthField::lengthChanged, this, [this, axis](double length) {
            auto at = m_at;
            (axis == 0 ? at.shift.x : axis == 1 ? at.shift.y : at.shift.z) = length;
            place(at);
        });
    }
    for (std::size_t axis = 0; axis < 3; ++axis) {
        auto *field = m_turn[axis] = new QDoubleSpinBox;
        field->setObjectName(u"assembly-turn-"_s + axes[axis].toLower());
        const auto label = tr("Turn about %1").arg(axes[axis]);
        field->setAccessibleName(label);
        field->setRange(-360, 360);
        field->setDecimals(3);
        field->setSingleStep(15);
        field->setSuffix(u"°"_s);
        field->setKeyboardTracking(false);
        form->addRow(label, field);
        connect(field, &QDoubleSpinBox::valueChanged, this, [this, axis](double angle) {
            if (m_isShowing)
                return;
            m_angles[axis] = angle;
            place(turnedBy(m_at, m_angles));
        });
    }
    m_mode->setObjectName(u"assembly-mode"_s);
    m_mode->setAccessibleName(tr("Placed as"));
    m_mode->addItem(tr("Part"), u"part"_s);
    m_mode->addItem(tr("Reference"), u"reference"_s);
    m_mode->setToolTip(tr("A reference only shows where something is: it is not in parts lists and exports."));
    form->addRow(tr("Placed as"), m_mode);
    m_shown->setObjectName(u"assembly-shown"_s);
    form->addRow(m_shown);
    m_still->setObjectName(u"assembly-still"_s);
    form->addRow(m_still);
    connect(m_mode, &QComboBox::activated, this, [this] { set(u"mode"_s, m_mode->currentData().toString()); });
    connect(m_other, &QComboBox::activated, this, [this](int row) {
        if (row > 0)
            set(u"part"_s, m_other->currentData().toString());
    });
    connect(m_shown, &QCheckBox::clicked, this, [this](bool isShown) { set(u"hidden"_s, !isShown); });
    connect(m_still, &QCheckBox::clicked, this, [this] { set(u"grounded"_s, true); });
    connect(&work, &AssemblyWork::listChanged, this, &AssemblyProperties::refresh);
    connect(&work, &AssemblyWork::choiceChanged, this, &AssemblyProperties::refresh);
    refresh();
}

bool AssemblyProperties::set(const QString &key, const QJsonValue &value) {
    return m_work.run(u"set_instance"_s, {{u"instance"_s, AssemblyList::lastOf(m_path)}, {key, value}});
}

void AssemblyProperties::place(const render::Placement &at) {
    if (!set(u"at"_s, numbersOf(at)))
        refresh();
}

/** For a part whose source is gone: why, and the parts that could stand there instead (SCR-ASM-01 S3). */
void AssemblyProperties::showMissing(const QString &why) {
    auto &form = static_cast<QFormLayout &>(*layout());
    form.setRowVisible(m_why, !why.isEmpty());
    form.setRowVisible(m_other, !why.isEmpty());
    if (why.isEmpty())
        return;
    m_why->setText(why);
    m_other->clear();
    m_other->addItem(tr("Choose…"));
    for (const auto &one : m_work.list().sources)
        m_other->addItem(one.name, one.part);
}

void AssemblyProperties::setCovered(bool isCovered) {
    if (std::exchange(m_isCovered, isCovered) != isCovered)
        refresh();
}

void AssemblyProperties::refresh() {
    const auto path = m_work.isShown() && !m_isCovered && m_work.chosen().size() == 1 ? m_work.chosen().first() : QString();
    const auto *one = path.isEmpty() ? nullptr : m_work.list().instance(path);
    setVisible(one);
    const bool isAnother = std::exchange(m_path, path) != path;
    if (!one)
        return;
    m_isShowing = true;
    m_name->showName(one->name, isAnother);
    const auto *source = m_work.list().source(one->source);
    m_source->setText(one->isGroup() ? m_work.list().groups.value(one->source).name : source ? source->name : tr("Missing"));
    showMissing(one->missing);
    m_at = one->at;
    m_position[0]->setLength(m_at.shift.x);
    m_position[1]->setLength(m_at.shift.y);
    m_position[2]->setLength(m_at.shift.z);
    // What was typed stays while it makes this turn: the same turn has other angles too.
    const auto kept = turnedBy(m_at, m_angles);
    if (isAnother || !std::ranges::equal(kept.turn, m_at.turn, [](double a, double b) { return std::abs(a - b) < 1e-9; }))
        m_angles = anglesOf(m_at);
    for (std::size_t axis = 0; axis < 3; ++axis)
        m_turn[axis]->setValue(m_angles[axis]);
    const int mode = m_mode->findData(one->mode);
    m_mode->setCurrentIndex(mode < 0 ? 0 : mode);
    m_shown->setChecked(!one->hidden);
    m_still->setChecked(one->still);
    m_still->setEnabled(!one->still); // one part always does: another takes its place
    m_still->setToolTip(one->still ? tr("Joints leave this part where it is and move the others. To let it move, choose Stays still on another part.")
                                   : tr("Joints leave this part where it is and move the others."));
    m_isShowing = false;
}
