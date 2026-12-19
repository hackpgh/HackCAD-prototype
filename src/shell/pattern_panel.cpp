#include "pattern_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "parameters.h"
#include "screen_part.h"
#include "step_edit.h"
#include "theme.h"
#include "value_field.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QStandardItemModel>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

/** A direction along an axis of the project, as the command takes it. */
QJsonArray axisVector(const QString &axis) {
    return QJsonArray{axis == u"x"_s ? 1.0 : 0.0, axis == u"y"_s ? 1.0 : 0.0, axis == u"z"_s ? 1.0 : 0.0};
}

/** Fills a list with the three axes, `x` first. */
void fillAxes(QComboBox &box, const QString &name) {
    box.addItem(u"X"_s, u"x"_s);
    box.addItem(u"Y"_s, u"y"_s);
    box.addItem(u"Z"_s, u"z"_s);
    box.setAccessibleName(name);
}

/** A whole number that a count field holds now; -1 when it is a formula. */
int countIn(const ValueField &field) {
    bool ok = false;
    const int count = field.liveFormula().trimmed().toInt(&ok);
    return ok ? count : -1;
}

} // namespace

PatternPanel::PatternPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_items(new QLabel), m_others(new QLabel), m_face(new QLabel), m_total(new QLabel), m_problem(new QLabel),
      m_warning(new QLabel), m_kind(new QComboBox), m_axis(new QComboBox), m_plane(new QComboBox), m_operation(new QComboBox),
      m_second(new QCheckBox(tr("Direction 2"))), m_merge(new QCheckBox(tr("Merge into one body"))),
      m_linked(new QCheckBox(tr("Keep linked"))), m_keep(new QCheckBox(tr("Keep the other bodies"))), m_secondBox(new QGroupBox),
      m_circleCount(new ValueField(project, u"number"_s)), m_slot(new ValueField(project, u"length"_s)), m_angle(new QDoubleSpinBox),
      m_offset(new QDoubleSpinBox), m_fields(new QWidget) {
    for (auto &direction : m_directions)
        direction = {.way = new QComboBox,
                     .count = new ValueField(project, u"number"_s),
                     .spacing = new ValueField(project, u"length"_s),
                     .fit = new QCheckBox(tr("Fit evenly")),
                     .spacingName = nullptr,
                     .spacingRow = nullptr};
    auto *layout = panelLayout(*this);
    auto *form = formOf(*m_fields);
    const auto add = [&](const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
        return addPart(m_parts, *form, label, field, row, clause);
    };
    const auto edits = [this] {
        if (!m_filling) {
            showTotal();
            emit edited();
        }
    };
    const auto typing = [this, edits](ValueField *field) {
        connect(field, &ValueField::entered, this, &PatternPanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, edits);
    };

    // E1: what is repeated or mirrored; of Combine, body A.
    auto *clear = crossOf(tr("Take what is picked away"));
    m_items->setWordWrap(true);
    m_itemsRow = add(tr("Items"), m_items, rowOf(m_items, clear), QLatin1StringView("SCR-MODEL-11.E1"));
    connect(clear, &QToolButton::clicked, this, &PatternPanel::clearWanted);

    // E2: the kind; Along path waits for a path to be picked in the view.
    m_kind->addItem(tr("Linear"), u"linear"_s);
    m_kind->addItem(tr("Circular"), u"circular"_s);
    m_kind->addItem(tr("Along path"), u"path"_s);
    if (auto *items = qobject_cast<QStandardItemModel *>(m_kind->model())) {
        items->item(2)->setEnabled(false);
        items->item(2)->setToolTip(tr("Along path comes in a later version; the API can do it already"));
    }
    m_kind->setAccessibleName(tr("Kind"));
    m_kind->installEventFilter(this);
    m_kindRow = add(tr("Kind"), m_kind, rowOf(m_kind), QLatin1StringView("SCR-MODEL-11.E2"));
    connect(m_kind, &QComboBox::currentIndexChanged, this, [this, edits] {
        showTool();
        edits();
    });

    // E3 and E6: two directions, each with its count and its spacing or Fit evenly; the second one is off until ticked.
    m_linear = new QWidget;
    auto *linear = new QVBoxLayout(m_linear);
    linear->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*linear, 6);
    linear->addWidget(directionBox(m_directions[0], 1));
    linear->addWidget(m_second);
    m_secondBox->setFlat(true);
    auto *secondLayout = new QVBoxLayout(m_secondBox);
    secondLayout->setContentsMargins(0, 0, 0, 0);
    secondLayout->addWidget(directionBox(m_directions[1], 2));
    linear->addWidget(m_secondBox);
    nameScreenPart(*m_linear, QLatin1StringView("SCR-MODEL-11.E3"), tr("Directions"));
    m_parts.append({m_linear, QLatin1StringView("SCR-MODEL-11.E3")});
    nameScreenPart(*m_directions[0].spacingRow, QLatin1StringView("SCR-MODEL-11.E6"), tr("Spacing"));
    m_parts.append({m_directions[0].spacingRow, QLatin1StringView("SCR-MODEL-11.E6")});
    form->addRow(m_linear);
    connect(m_second, &QCheckBox::toggled, this, [this, edits](bool on) {
        m_secondBox->setVisible(on);
        edits();
    });
    for (auto &direction : m_directions) {
        typing(direction.count);
        typing(direction.spacing);
        direction.way->installEventFilter(this);
        connect(direction.way, &QComboBox::currentIndexChanged, this, edits);
        connect(direction.fit, &QCheckBox::toggled, this, [edits, &direction](bool on) {
            direction.spacingName->setText(on ? tr("Over") : tr("Spacing"));
            direction.spacing->setLabel(on ? tr("length to fit the copies into") : tr("spacing"));
            edits();
        });
    }

    // E4: around an axis through the origin, evenly over the angle.
    m_circular = new QWidget;
    auto *circular = formOf(*m_circular);
    fillAxes(*m_axis, tr("Axis"));
    m_axis->setCurrentIndex(2);
    m_axis->installEventFilter(this);
    m_circleCount->setLabel(tr("count"));
    m_circleCount->line()->setAccessibleName(tr("Count"));
    m_angle->setRange(1, 360);
    m_angle->setSuffix(u"°"_s);
    m_angle->setAccessibleName(tr("Angle"));
    m_angle->setToolTip(tr("360° spaces the copies evenly around; less puts the last one at the end of the angle"));
    m_angle->installEventFilter(this);
    circular->addRow(tr("Axis"), m_axis);
    circular->addRow(tr("Count"), m_circleCount);
    circular->addRow(tr("Angle"), m_angle);
    nameScreenPart(*m_circular, QLatin1StringView("SCR-MODEL-11.E4"), tr("Circular"));
    m_parts.append({m_circular, QLatin1StringView("SCR-MODEL-11.E4")});
    form->addRow(m_circular);
    typing(m_circleCount);
    connect(m_axis, &QComboBox::currentIndexChanged, this, edits);
    connect(m_angle, &QDoubleSpinBox::valueChanged, this, edits);

    // E7 and A1.
    m_merge->setToolTip(tr("Copies that touch the body become one body with it"));
    m_mergeRow = rowOf(m_merge);
    nameScreenPart(*m_mergeRow, QLatin1StringView("SCR-MODEL-11.E7"), m_merge->text());
    m_parts.append({m_mergeRow, QLatin1StringView("SCR-MODEL-11.E7")});
    form->addRow(m_mergeRow);
    connect(m_merge, &QCheckBox::toggled, this, edits);
    m_total->setObjectName(u"patternTotal"_s);
    form->addRow(m_total);

    // E8: a plane of the project at an offset, the middle of the body across an axis, or a flat face that is clicked.
    m_plane->addItem(tr("Right plane"), u"right"_s);
    m_plane->addItem(tr("Front plane"), u"front"_s);
    m_plane->addItem(tr("Top plane"), u"top"_s);
    m_plane->addItem(tr("Mid-plane across X"), u"mid-x"_s);
    m_plane->addItem(tr("Mid-plane across Y"), u"mid-y"_s);
    m_plane->addItem(tr("Mid-plane across Z"), u"mid-z"_s);
    m_plane->addItem(tr("A flat face"), u"face"_s);
    m_plane->setAccessibleName(tr("Mirror plane"));
    m_plane->installEventFilter(this);
    m_offset->setRange(-100000, 100000);
    m_offset->setDecimals(2);
    m_offset->setSuffix(u" mm"_s);
    m_offset->setAccessibleName(tr("Offset of the plane"));
    m_offset->setToolTip(tr("How far the plane is moved from the plane of the project"));
    m_offset->installEventFilter(this);
    m_face->setWordWrap(true);
    auto *plane = new QWidget;
    auto *planeLayout = new QVBoxLayout(plane);
    planeLayout->setContentsMargins(0, 0, 0, 0);
    planeLayout->addWidget(rowOf(m_plane, m_offset));
    planeLayout->addWidget(m_face);
    m_planeRow = add(tr("Mirror plane"), m_plane, plane, QLatin1StringView("SCR-MODEL-11.E8"));
    connect(m_plane, &QComboBox::currentIndexChanged, this, [this, edits] {
        showTool();
        edits();
    });
    connect(m_offset, &QDoubleSpinBox::valueChanged, this, edits);

    // E9.
    m_linked->setToolTip(tr("On, the copy follows the original; off, it keeps the shape it has now as a body of its own"));
    m_linkedRow = rowOf(m_linked);
    nameScreenPart(*m_linkedRow, QLatin1StringView("SCR-MODEL-11.E9"), m_linked->text());
    m_parts.append({m_linkedRow, QLatin1StringView("SCR-MODEL-11.E9")});
    form->addRow(m_linkedRow);

    // E10: body A is the row of E1; here the others, how, and whether they stay.
    m_combine = new QWidget;
    auto *combine = formOf(*m_combine);
    m_operation->addItem(tr("Join"), u"join"_s);
    m_operation->addItem(tr("Cut"), u"cut"_s);
    m_operation->addItem(tr("Intersect"), u"intersect"_s);
    m_operation->setAccessibleName(tr("Operation"));
    m_operation->installEventFilter(this);
    m_others->setWordWrap(true);
    m_keep->setToolTip(tr("Off, the other bodies become part of the first one"));
    combine->addRow(tr("Body"), new QLabel(tr("The first body clicked")));
    combine->addRow(tr("Other bodies"), m_others);
    combine->addRow(tr("Operation"), m_operation);
    combine->addRow(m_keep);
    nameScreenPart(*m_combine, QLatin1StringView("SCR-MODEL-11.E10"), tr("Combine"));
    m_parts.append({m_combine, QLatin1StringView("SCR-MODEL-11.E10")});
    form->addRow(m_combine);
    connect(m_operation, &QComboBox::currentIndexChanged, this, edits);
    connect(m_keep, &QCheckBox::toggled, this, edits);

    // The slot of an idler end (E11 asks for it).
    m_slot->setLabel(tr("slot length"));
    m_slot->line()->setAccessibleName(tr("Slot length"));
    m_slot->setToolTip(tr("Between the centres of the slot's ends, along the belt"));
    m_slotRow = rowOf(m_slot);
    auto *slotName = new QLabel(tr("Slot length"));
    slotName->setBuddy(m_slot->line());
    form->addRow(slotName, m_slotRow);
    typing(m_slot);

    for (auto *label : {m_problem, m_warning}) {
        label->setWordWrap(true);
        form->addRow(label);
    }
    m_problem->setObjectName(u"patternProblem"_s);
    m_warning->setObjectName(u"patternWarning"_s);

    addScrolled(*layout, m_fields);
    const auto buttons = addOkCancel(*layout, QLatin1StringView("pattern"));
    m_ok = buttons.ok;
    connect(buttons.ok, &QPushButton::clicked, this, &PatternPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &PatternPanel::cancelled);
    reset(Tool::Pattern);
    nameParts(false);
}

/** A box of one direction: which way, how many and how far apart. */
QWidget *PatternPanel::directionBox(Direction &direction, int number) {
    auto *box = new QGroupBox(tr("Direction %1").arg(number));
    auto *form = formOf(*box);
    fillAxes(*direction.way, tr("Direction %1").arg(number));
    direction.count->setLabel(tr("count in direction %1").arg(number));
    direction.count->line()->setAccessibleName(tr("Count in direction %1").arg(number));
    direction.count->setToolTip(tr("How many, the original included"));
    direction.spacing->line()->setAccessibleName(tr("Spacing in direction %1").arg(number));
    direction.fit->setToolTip(tr("Spread the copies evenly over a length from the origin, instead of a spacing"));
    direction.spacingName = new QLabel(tr("Spacing"));
    direction.spacingName->setBuddy(direction.spacing->line());
    direction.spacingRow = rowOf(direction.spacing, direction.fit);
    form->addRow(tr("Along"), direction.way);
    form->addRow(tr("Count"), direction.count);
    form->addRow(direction.spacingName, direction.spacingRow);
    return box;
}

QFormLayout &PatternPanel::form() const { return *static_cast<QFormLayout *>(m_fields->layout()); }

void PatternPanel::reset(Tool tool) {
    m_filling = true;
    m_tool = tool;
    m_kind->setCurrentIndex(0);
    for (int i = 0; i < 2; ++i) {
        m_directions[i].way->setCurrentIndex(i);
        m_directions[i].count->setFormula(i == 0 ? u"3"_s : u"2"_s);
        m_directions[i].spacing->setFormula(u"20"_s);
        m_directions[i].fit->setChecked(false);
    }
    m_second->setChecked(false);
    m_secondBox->setVisible(false);
    m_circleCount->setFormula(u"6"_s);
    m_angle->setValue(360);
    m_merge->setChecked(false);
    m_plane->setCurrentIndex(0);
    m_offset->setValue(0);
    m_linked->setChecked(true); // E9: on by default
    m_operation->setCurrentIndex(0);
    m_keep->setChecked(false);
    m_slot->setFormula(u"10"_s);
    m_items->clear();
    m_others->clear();
    m_face->clear();
    m_filling = false;
    showItems({});
    showOthers({});
    showFace({});
    showTool();
    showTotal();
    refuse({});
    warn({});
    setAcceptable(true);
}

/** Shows the fields of the tool, and of the kind of pattern or plane. */
void PatternPanel::showTool() {
    const bool pattern = m_tool == Tool::Pattern, mirror = m_tool == Tool::Mirror;
    auto &rows = form();
    rows.setRowVisible(m_itemsRow, m_tool != Tool::Idler);
    rows.setRowVisible(m_kindRow, pattern);
    rows.setRowVisible(m_linear, pattern && kind() == u"linear"_s);
    rows.setRowVisible(m_circular, pattern && kind() == u"circular"_s);
    rows.setRowVisible(m_mergeRow, pattern || mirror);
    rows.setRowVisible(m_total, pattern);
    rows.setRowVisible(m_planeRow, mirror);
    rows.setRowVisible(m_linkedRow, mirror);
    rows.setRowVisible(m_combine, m_tool == Tool::Combine);
    rows.setRowVisible(m_slotRow, m_tool == Tool::Idler);
    m_offset->setVisible(plane() == u"right"_s || plane() == u"front"_s || plane() == u"top"_s);
    m_face->setVisible(plane() == u"face"_s);
    if (auto *name = qobject_cast<QLabel *>(rows.labelForField(m_itemsRow)))
        name->setText(m_tool == Tool::Combine ? tr("Body") : tr("Items"));
}

void PatternPanel::showItems(const QString &words) {
    m_items->setText(words.isEmpty() ? (m_tool == Tool::Combine ? tr("Click the body that is kept") : tr("Click a body")) : words);
}

void PatternPanel::showOthers(const QString &words) { m_others->setText(words.isEmpty() ? tr("Click the other bodies") : words); }

void PatternPanel::showFace(const QString &words) { m_face->setText(words.isEmpty() ? tr("Click a flat face") : words); }

namespace {

/** The axis of a direction of a step: `x`, `y` or `z`, by its largest part. */
QString axisOf(const QJsonValue &direction) {
    const auto parts = direction.toArray();
    int largest = 0;
    for (int i = 1; i < 3; ++i)
        if (std::abs(parts[i].toDouble()) > std::abs(parts[largest].toDouble()))
            largest = i;
    return QStringList{u"x"_s, u"y"_s, u"z"_s}[largest];
}

/** A count of a step as it is shown: its formula, else the number. */
QString countText(const QJsonObject &settings, const QJsonObject &formulas, const QString &key) {
    const auto formula = formulas[key].toObject()[QLatin1String("formula")].toString();
    return formula.isEmpty() ? QString::number(settings[key].toInt()) : formula;
}

} // namespace

bool PatternPanel::load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas) {
    const auto text = [&](const QString &key) { return settingText(project, settings, formulas, key); };
    const auto pick = [](QComboBox &box, const QString &data) { box.setCurrentIndex(std::max(0, box.findData(data))); };
    m_filling = true;
    bool shown = true;
    switch (m_tool) {
    case Tool::Pattern:
        shown = settings[QLatin1String("items")].toString() == u"body"_s;
        setKind(settings[QLatin1String("kind")].toString());
        if (kind() == u"circular"_s) {
            pick(*m_axis, axisOf(settings[QLatin1String("axis")][QLatin1String("direction")]));
            m_circleCount->setFormula(countText(settings, formulas, u"count"_s));
            m_angle->setValue(settings[QLatin1String("angle")].toDouble(360));
        } else {
            m_second->setChecked(settings.contains(u"direction2"_s));
            for (int i = 0; i < 2; ++i) {
                const auto n = QString::number(i + 1);
                if (!settings.contains(u"direction"_s + n))
                    continue;
                auto &direction = m_directions[i];
                pick(*direction.way, axisOf(settings[u"direction"_s + n]));
                direction.count->setFormula(countText(settings, formulas, u"count"_s + n));
                direction.fit->setChecked(settings[u"fit"_s + n].toBool());
                direction.spacing->setFormula(text((direction.fit->isChecked() ? u"length"_s : u"spacing"_s) + n));
            }
        }
        m_merge->setChecked(settings[QLatin1String("merge")].toBool());
        break;
    case Tool::Mirror:
        shown = settings[QLatin1String("frozen")].toString().isEmpty(); // an unlinked mirror keeps a shape of its own (R-FEAT-019 C5)
        if (settings.contains(u"midPlane"_s))
            pick(*m_plane, u"mid-"_s + settings[QLatin1String("midPlane")][QLatin1String("axis")].toString());
        else if (settings.contains(u"face"_s))
            pick(*m_plane, u"face"_s);
        else
            pick(*m_plane, settings[QLatin1String("plane")][QLatin1String("plane")].toString());
        m_offset->setValue(settings[QLatin1String("plane")][QLatin1String("offset")].toDouble());
        m_merge->setChecked(settings[QLatin1String("merge")].toBool());
        break;
    case Tool::Combine:
        pick(*m_operation, settings[QLatin1String("operation")].toString(u"join"_s));
        m_keep->setChecked(settings[QLatin1String("keep")].toBool());
        break;
    case Tool::Idler: shown = false; break;
    }
    m_filling = false;
    m_secondBox->setVisible(m_second->isChecked());
    showTool();
    showTotal();
    return shown;
}

QString PatternPanel::kind() const { return m_kind->currentData().toString(); }

void PatternPanel::setKind(const QString &kind) { m_kind->setCurrentIndex(std::max(0, m_kind->findData(kind))); }

QString PatternPanel::plane() const { return m_plane->currentData().toString(); }

bool PatternPanel::keepLinked() const { return m_linked->isChecked(); }

ValueField &PatternPanel::count(int direction) const { return *m_directions[direction == 2 ? 1 : 0].count; }

ValueField &PatternPanel::spacing(int direction) const { return *m_directions[direction == 2 ? 1 : 0].spacing; }

QCheckBox &PatternPanel::fit(int direction) const { return *m_directions[direction == 2 ? 1 : 0].fit; }

/** There are no translations, so "%n copies" would say "1 copies" (S2). */
static QString copies(int count) {
    return count == 1 ? PatternPanel::tr("1 copy") : PatternPanel::tr("%n copies", nullptr, count);
}

QString PatternPanel::total() const {
    if (kind() == u"circular"_s) {
        const int count = countIn(*m_circleCount);
        return count < 0 ? QString() : copies(count);
    }
    const int one = countIn(*m_directions[0].count);
    const int two = m_second->isChecked() ? countIn(*m_directions[1].count) : 1;
    if (one < 0 || two < 0)
        return {};
    if (!m_second->isChecked())
        return copies(one);
    return tr("%1 by %2, %3").arg(one).arg(two).arg(copies(one * two)); // A1
}

/** Says how many there will be (A1); a count of 0 takes the original away too (S1). */
void PatternPanel::showTotal() {
    auto words = total();
    if (words.isEmpty())
        words = tr("The counts come from parameters");
    else if (words.startsWith(u"0 "_s) || words.contains(u" 0 copies"_s))
        words += tr(": the original goes too");
    m_total->setText(words);
    m_total->setAccessibleName(words);
}

bool PatternPanel::read() {
    QList<ValueField *> fields{m_slot, m_circleCount};
    for (const auto &direction : m_directions)
        fields << direction.count << direction.spacing;
    for (auto *field : std::as_const(fields))
        if (field->isVisibleTo(this) && field->isEdited() && !field->enter()) {
            field->line()->setFocus();
            return false;
        }
    return true;
}

QJsonObject PatternPanel::arguments() const {
    QJsonObject args;
    QList<NewParameter> create;
    const auto put = [&](const QString &name, const ValueField &field) {
        args.insert(name, field.liveFormula());
        create.append(field.create());
    };
    switch (m_tool) {
    case Tool::Pattern:
        args.insert(u"kind"_s, kind());
        if (kind() == u"circular"_s) {
            args.insert(u"axis"_s, QJsonObject{{u"origin"_s, QJsonArray{0, 0, 0}},
                                                {u"direction"_s, axisVector(m_axis->currentData().toString())}});
            put(u"count"_s, *m_circleCount);
            args.insert(u"angle"_s, m_angle->value());
        } else {
            for (int i = 0; i < (m_second->isChecked() ? 2 : 1); ++i) {
                const auto n = QString::number(i + 1);
                const auto &direction = m_directions[i];
                args.insert(u"direction"_s + n, axisVector(direction.way->currentData().toString()));
                put(u"count"_s + n, *direction.count);
                if (direction.fit->isChecked()) {
                    args.insert(u"fit"_s + n, true);
                    put(u"length"_s + n, *direction.spacing);
                } else {
                    put(u"spacing"_s + n, *direction.spacing);
                }
            }
        }
        if (m_merge->isChecked())
            args.insert(u"merge"_s, true);
        break;
    case Tool::Mirror:
        if (plane().startsWith(u"mid-"_s))
            args.insert(u"midPlane"_s, QJsonObject{{u"axis"_s, plane().mid(4)}}); // the body is the one picked
        else if (plane() != u"face"_s)
            args.insert(u"plane"_s, QJsonObject{{u"plane"_s, plane()}, {u"offset"_s, m_offset->value()}});
        if (m_merge->isChecked())
            args.insert(u"merge"_s, true);
        break;
    case Tool::Combine:
        args.insert(u"operation"_s, m_operation->currentData().toString());
        if (m_keep->isChecked())
            args.insert(u"keep"_s, true);
        break;
    case Tool::Idler: put(u"length"_s, *m_slot); break;
    }
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

void PatternPanel::refuse(const QString &reason) { showProblem(*m_problem, *this, form(), reason); }

QString PatternPanel::problem() const { return m_problem->text(); }

void PatternPanel::warn(const QString &words) {
    m_warning->setText(words);
    auto colours = m_warning->palette();
    colours.setColor(QPalette::WindowText, checkColour(palette()));
    m_warning->setPalette(colours);
    form().setRowVisible(m_warning, !words.isEmpty());
}

QString PatternPanel::warning() const { return m_warning->text(); }

void PatternPanel::setAcceptable(bool acceptable) { m_ok->setEnabled(acceptable); }

bool PatternPanel::isAcceptable() const { return m_ok->isEnabled(); }

void PatternPanel::enter() {
    switch (m_tool) {
    case Tool::Pattern: (kind() == u"circular"_s ? m_circleCount : m_directions[0].count)->enter(false); break;
    case Tool::Mirror: m_plane->setFocus(Qt::OtherFocusReason); return;
    case Tool::Combine: m_operation->setFocus(Qt::OtherFocusReason); return;
    case Tool::Idler: break;
    }
    auto *line = (m_tool == Tool::Idler ? m_slot : kind() == u"circular"_s ? m_circleCount : m_directions[0].count)->line();
    line->setFocus(Qt::OtherFocusReason);
    line->selectAll();
}

void PatternPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter adds the step, in a list as in a field. */
bool PatternPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
