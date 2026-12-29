#include "mate_panel.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QEvent>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <optional>
#include <utility>

namespace {

using namespace Qt::StringLiterals;
using namespace operation_panel;

struct Type {
    QLatin1StringView type, picture;
    const char *name, *line;
    std::array<QLatin1StringView, 3> ways; ///< What it leaves free.
};
// In the order of the design.
constexpr Type TYPES[] = {
    {"fastened"_L1, "mate-fastened"_L1, QT_TRANSLATE_NOOP("MatePanel", "Fixed"), QT_TRANSLATE_NOOP("MatePanel", "holds the part still"), {}},
    {"slider"_L1, "mate-slider"_L1, QT_TRANSLATE_NOOP("MatePanel", "Slider"), QT_TRANSLATE_NOOP("MatePanel", "moves along one line, like a drawer"), {"travel"_L1}},
    {"revolute"_L1, "mate-revolute"_L1, QT_TRANSLATE_NOOP("MatePanel", "Revolute"), QT_TRANSLATE_NOOP("MatePanel", "turns around one axis, like a hinge"), {"turn"_L1}},
    {"cylindrical"_L1, "mate-cylindrical"_L1, QT_TRANSLATE_NOOP("MatePanel", "Cylindrical"), QT_TRANSLATE_NOOP("MatePanel", "slides and turns on one axis"), {"travel"_L1, "turn"_L1}},
    {"planar"_L1, "mate-planar"_L1, QT_TRANSLATE_NOOP("MatePanel", "Planar"), QT_TRANSLATE_NOOP("MatePanel", "moves across a flat face"), {"x"_L1, "y"_L1, "turn"_L1}},
    {"ball"_L1, "mate-ball"_L1, QT_TRANSLATE_NOOP("MatePanel", "Ball"), QT_TRANSLATE_NOOP("MatePanel", "turns any way about a point"), {"tilt_x"_L1, "tilt_y"_L1, "turn"_L1}},
};

const Type *typeOf(const QString &name) {
    const auto *found = std::ranges::find(TYPES, name, [](const Type &type) { return QString(type.type); });
    return found == std::end(TYPES) ? nullptr : found;
}

} // namespace

MatePanel::MatePanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_types(new QButtonGroup(this)), m_together(new QCheckBox(tr("Bring them together"))),
      m_reverse(new QCheckBox(tr("Other way round"))), m_limits(headingOf(tr("Limits"))), m_same(new QPushButton(tr("Same as first"))),
      m_others(new WrappedLabel), m_conflict(new QWidget), m_remove(new QPushButton(tr("Remove this joint"))), m_change(new QPushButton),
      m_problem(new QLabel) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_form->addRow(headingOf(tr("Joint")));
    m_form->addRow(types());
    m_pickButtons = {new QPushButton, new QPushButton};
    addPart(m_parts, *m_form, tr("Moving part"), m_pickButtons[Moving], pickRow(Moving, tr("Moving part")), "DLG-ASM-01.E2"_L1);
    addPart(m_parts, *m_form, tr("Moves on"), m_pickButtons[Still], pickRow(Still, tr("Moves on")), "DLG-ASM-01.E3"_L1);
    m_together->setToolTip(tr("Moves the part so that what you picked on both lies together; without it the part stays where it is"));
    m_reverse->setToolTip(tr("Turns the part round, so that it meets the other from the opposite side"));
    connect(m_together, &QCheckBox::clicked, this, [this] { m_choseTogether = true; });
    m_together->setObjectName(u"mateTogether"_s);
    auto *meet = new QWidget;
    auto *boxes = new QVBoxLayout(meet);
    boxes->setContentsMargins(0, 0, 0, 0);
    for (auto *box : {m_together, m_reverse}) {
        box->installEventFilter(this);
        connect(box, &QCheckBox::toggled, this, &MatePanel::changed);
        boxes->addWidget(box);
    }
    nameScreenPart(*meet, "DLG-ASM-01.E7"_L1, tr("How they meet"));
    m_parts.append({meet, "DLG-ASM-01.E7"_L1});
    m_form->addRow(meet);

    auto *limits = new QWidget;
    auto *rows = formOf(*limits);
    rows->addRow(m_limits);
    for (const auto &name : {"travel"_L1, "x"_L1, "y"_L1, "tilt_x"_L1, "tilt_y"_L1, "turn"_L1}) {
        m_ways << wayRow(name);
        rows->addRow(m_ways.last().box);
    }
    nameScreenPart(*limits, "DLG-ASM-01.E4"_L1, tr("Limits"));
    m_parts.append({limits, "DLG-ASM-01.E4"_L1});
    m_form->addRow(limits);

    m_same->setToolTip(tr("Makes this joint, and one with the same type and limits for each of the other chosen parts, on its own faces"));
    connect(m_same, &QPushButton::clicked, this, &MatePanel::sameWanted);
    m_parts.append({m_same, "DLG-ASM-01.E5"_L1});
    m_form->addRow(m_others);
    m_form->addRow(m_same);

    showsWordsFrom(*m_problem, WordsFrom::core); // why the parts cannot be joined
    m_problem->setWordWrap(true);
    m_problem->setObjectName(u"mateProblem"_s);
    m_form->addRow(m_problem);
    auto *help = new QVBoxLayout(m_conflict);
    help->setContentsMargins(0, 0, 0, 0);
    help->addWidget(m_remove);
    help->addWidget(m_change);
    connect(m_remove, &QPushButton::clicked, this, &MatePanel::removeWanted);
    connect(m_change, &QPushButton::clicked, this, &MatePanel::changeWanted);
    nameScreenPart(*m_conflict, "DLG-ASM-01.E6"_L1, tr("Joints that contradict each other"));
    m_parts.append({m_conflict, "DLG-ASM-01.E6"_L1});
    m_form->addRow(m_conflict);

    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, "mate"_L1);
    attachStatus(*this, *m_form, *m_problem, nullptr, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &MatePanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &MatePanel::cancelled);
    reset();
    nameParts(false);
}

/** E1: a row for each type; its line is read with it (A1). */
QWidget *MatePanel::types() {
    auto *all = new QWidget;
    auto *rows = new QVBoxLayout(all);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 2);
    for (std::size_t i = 0; i < std::size(TYPES); ++i) {
        const auto &type = TYPES[i];
        auto *button = pictureChoice(tr(type.name), type.picture, {44, 32});
        button->setText(tr(type.name) + u'\n' + tr(type.line));
        button->setAccessibleDescription(tr(type.line));
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        m_types->addButton(button, int(i));
        rows->addWidget(button);
    }
    nameScreenPart(*all, "DLG-ASM-01.E1"_L1, tr("Type of joint"));
    m_parts.append({all, "DLG-ASM-01.E1"_L1});
    connect(m_types, &QButtonGroup::idClicked, this, [this] {
        showRows();
        changed();
    });
    return all;
}

/** What was picked for an end, on a button that has the next click in the view pick it anew. */
QWidget *MatePanel::pickRow(End end, const QString &spoken) {
    auto *button = m_pickButtons[end];
    button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // a long name never makes the panel wider
    button->setProperty("spoken", spoken);
    connect(button, &QPushButton::clicked, this, [this, end] {
        m_next = end;
        showPicks();
    });
    return rowOf(button);
}

MatePanel::Way MatePanel::wayRow(const QString &name) {
    Way way{.name = name, .box = new QWidget, .heading = new QLabel(MateList::wayName(name))};
    auto *form = formOf(*way.box);
    form->addRow(way.heading);
    const bool isLength = name == "travel"_L1 || name == "x"_L1 || name == "y"_L1;
    const auto add = [&](const QString &label) {
        auto *field = new ValueField(m_project, isLength ? u"length"_s : u"angle"_s);
        field->setLabel(label);
        field->setAsking(false);
        field->setMayBeEmpty(true);
        field->line()->setAccessibleName(tr("%1: %2").arg(way.heading->text(), label));
        field->line()->setPlaceholderText(tr("No limit"));
        field->setToolTip(tr("A number, a formula or a parameter, also one of a joined part such as slide.travel; empty for no limit"));
        connect(field, &ValueField::entered, this, &MatePanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, &MatePanel::changed);
        connect(field, &ValueField::formulaChanged, this, &MatePanel::changed);
        auto *words = new QLabel(label);
        words->setBuddy(field->line());
        form->addRow(words, field);
        return field;
    };
    way.lowest = add(tr("Lowest"));
    way.highest = add(tr("Highest"));
    return way;
}

void MatePanel::changed() {
    if (m_filling)
        return;
    m_isChanged = true;
    emit edited();
}

void MatePanel::reset() {
    m_filling = true;
    m_picks = {};
    m_next = Moving;
    m_choseTogether = false;
    m_together->setChecked(false);
    m_reverse->setChecked(false);
    for (const auto &way : std::as_const(m_ways))
        for (auto *field : {way.lowest, way.highest})
            field->setFormula({});
    row(u"slider"_s)->setChecked(true);
    setOthers({});
    setConflict({});
    refuse({});
    showRows();
    showPicks();
    m_filling = false;
    m_isChanged = false;
}

void MatePanel::load(const MateList::Mate &mate, const QString &moving, const QString &still) {
    reset();
    m_filling = true;
    if (auto *button = row(mate.type))
        button->setChecked(true);
    m_picks[Moving] = Pick{.pick = mate.moving.pick, .words = moving, .sort = {}};
    m_picks[Still] = Pick{.pick = mate.still.pick, .words = still, .sort = {}};
    const auto text = [&](const MateList::Freedom &freedom, const std::optional<MateList::Limit> &limit) {
        return !limit ? QString() : !limit->formula.isEmpty() ? limit->formula : MateList::shown(freedom, limit->value, m_project);
    };
    for (const auto &freedom : mate.freedoms)
        for (const auto &way : std::as_const(m_ways))
            if (way.name == freedom.name) {
                way.lowest->setFormula(text(freedom, freedom.lowest));
                way.highest->setFormula(text(freedom, freedom.highest));
            }
    showRows();
    showPicks();
    m_filling = false;
}

QToolButton *MatePanel::row(const QString &type) const {
    const auto *found = typeOf(type);
    return found ? qobject_cast<QToolButton *>(m_types->button(int(found - TYPES))) : nullptr;
}

QString MatePanel::nameOf(const QString &type) {
    const auto *found = typeOf(type);
    return found ? tr(found->name) : type;
}

QString MatePanel::type() const { return TYPES[std::max(m_types->checkedId(), 0)].type; }

void MatePanel::choose(const QString &type) {
    if (auto *button = row(type))
        button->click();
}

ValueField *MatePanel::limit(const QString &way, bool isHighest) const {
    for (const auto &one : m_ways)
        if (one.name == way)
            return isHighest ? one.highest : one.lowest;
    return nullptr;
}

/** Only what the type leaves free has limits; the names of the ways show when there is more than one. */
void MatePanel::showRows() {
    const auto &free = typeOf(type())->ways;
    const auto isFree = [&](const QString &name) { return std::ranges::any_of(free, [&](const auto &one) { return !one.isEmpty() && name == one; }); };
    for (const auto &way : std::as_const(m_ways)) {
        way.box->setVisible(isFree(way.name));
        way.heading->setVisible(!free[1].isEmpty());
    }
    m_limits->setVisible(!free[0].isEmpty());
}

void MatePanel::showPicks() {
    for (const auto end : {Moving, Still}) {
        auto *button = m_pickButtons[end];
        const bool isNext = m_next == end;
        const auto words = m_picks[end] ? m_picks[end]->words : isNext ? tr("Click it in the view") : tr("Nothing yet");
        button->setText(button->fontMetrics().elidedText(words, Qt::ElideRight, scaled(170)));
        button->setToolTip(tr("%1. Click here to pick another in the view").arg(words));
        button->setAccessibleName(tr("%1: %2").arg(button->property("spoken").toString(), words));
        button->setDefault(false);
        button->setDown(isNext && !(m_picks[Moving] && m_picks[Still]));
    }
}

void MatePanel::setPick(End end, const std::optional<Pick> &pick) {
    m_picks[end] = pick;
    m_next = !m_picks[Moving] ? Moving : Still;
    if (!m_choseTogether) { // lines go on lines and faces on faces by themselves; a slider also stands beside its rail
        const QSignalBlocker quiet(m_together);
        const auto &moving = m_picks[Moving], &still = m_picks[Still];
        m_together->setChecked(moving && still && !moving->sort.isEmpty() && moving->sort != "whole"_L1 && moving->sort == still->sort);
    }
    showPicks();
    changed();
}

void MatePanel::setOthers(const QStringList &names) {
    m_others->showText(names.isEmpty() ? QString() : tr("Also chosen: %1").arg(names.join(u", "_s)));
    m_form->setRowVisible(m_others, !names.isEmpty());
    m_form->setRowVisible(m_same, !names.isEmpty());
}

void MatePanel::setConflict(const QString &other) {
    m_change->setText(tr("Change %1").arg(other));
    m_form->setRowVisible(m_conflict, !other.isEmpty());
}

bool MatePanel::read() {
    for (const auto &way : std::as_const(m_ways))
        for (auto *field : {way.lowest, way.highest})
            if (!way.box->isHidden() && field->isEdited() && !field->enter()) {
                field->line()->setFocus();
                return false;
            }
    return true;
}

QJsonObject MatePanel::arguments() const {
    QJsonObject args{{"type"_L1, type()}};
    if (m_picks[Still])
        args.insert("still"_L1, m_picks[Still]->pick);
    if (m_picks[Moving])
        args.insert("moving"_L1, m_picks[Moving]->pick);
    if (m_together->isChecked())
        args.insert("align"_L1, true);
    if (m_reverse->isChecked())
        args.insert("reverse"_L1, true);
    QJsonObject limits;
    const auto value = [](const ValueField &field) {
        const auto text = field.liveFormula();
        return text.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(text);
    };
    for (const auto &way : m_ways)
        if (!way.box->isHidden())
            limits.insert(way.name, QJsonObject{{"lowest"_L1, value(*way.lowest)}, {"highest"_L1, value(*way.highest)}});
    if (!limits.isEmpty())
        args.insert("limits"_L1, limits);
    return args;
}

void MatePanel::enter() { row(type())->setFocus(Qt::OtherFocusReason); }

void MatePanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter makes the joint, in a box as in a field. */
bool MatePanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
