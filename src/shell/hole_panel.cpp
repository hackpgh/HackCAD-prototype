#include "hole_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "parameters.h"
#include "pictures.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "theme.h"
#include "value_field.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QCompleter>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QRadioButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtMath>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

/** The types of E1: as add_hole names them, and their picture; two to a row, the longer words on the right, so that both fit. */
struct Type {
    QLatin1StringView kind, picture;
    const char *words, *tip;
};
constexpr std::array<Type, 6> TYPES{{
    {.kind = QLatin1StringView("simple"), .picture = QLatin1StringView("hole-simple"), .words = QT_TRANSLATE_NOOP("HolePanel", "Simple"),
     .tip = QT_TRANSLATE_NOOP("HolePanel", "A clearance hole: the screw goes through it freely")},
    {.kind = QLatin1StringView("counterbore"), .picture = QLatin1StringView("hole-bore"), .words = QT_TRANSLATE_NOOP("HolePanel", "Counterbore"),
     .tip = QT_TRANSLATE_NOOP("HolePanel", "A round recess, so that the head of a socket head screw is level with the face")},
    {.kind = QLatin1StringView("tapped"), .picture = QLatin1StringView("hole-tapped"), .words = QT_TRANSLATE_NOOP("HolePanel", "Tapped"),
     .tip = QT_TRANSLATE_NOOP("HolePanel", "A hole drilled for a tap, which cuts the thread that a screw goes into")},
    {.kind = QLatin1StringView("countersink"), .picture = QLatin1StringView("hole-sink"), .words = QT_TRANSLATE_NOOP("HolePanel", "Countersink"),
     .tip = QT_TRANSLATE_NOOP("HolePanel", "A cone, so that the head of a flat head screw is level with the face")},
    {.kind = QLatin1StringView("slot"), .picture = QLatin1StringView("hole-slot"), .words = QT_TRANSLATE_NOOP("HolePanel", "Slot"),
     .tip = QT_TRANSLATE_NOOP("HolePanel", "A long hole, in which the screw can move")},
    {.kind = QLatin1StringView("insert"), .picture = QLatin1StringView("hole-insert"), .words = QT_TRANSLATE_NOOP("HolePanel", "Heat-set insert"),
     .tip = QT_TRANSLATE_NOOP("HolePanel", "A hole for a brass thread that is pressed in with a soldering iron")},
}};

QDoubleSpinBox *spinBox(double low, double high, const QString &suffix, const QString &name) {
    auto *box = new QDoubleSpinBox;
    box->setRange(low, high);
    box->setDecimals(2);
    box->setSuffix(suffix);
    box->setAccessibleName(name);
    whenScaled(*box, [box] { box->setMinimumWidth(scaled(70)); }); // not as wide as its longest number, for which no panel has room
    return box;
}

} // namespace

HolePanel::HolePanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_kinds(new QButtonGroup(this)), m_closeness(new QButtonGroup(this)), m_standard(new QComboBox),
      m_size(new QComboBox), m_depthWay(new QComboBox), m_thread(new QComboBox), m_pattern(new QComboBox),
      m_diameter(new ValueField(project, u"length"_s)), m_head(new ValueField(project, u"length"_s)),
      m_headDepth(new ValueField(project, u"length"_s)), m_depth(new ValueField(project, u"length"_s)),
      m_length(new ValueField(project, u"length"_s)), m_x(spinBox(-100000, 100000, u" mm"_s, tr("Position X"))),
      m_y(spinBox(-100000, 100000, u" mm"_s, tr("Position Y"))), m_direction(spinBox(-360, 360, u"°"_s, tr("Direction in degrees"))),
      m_count(new QLabel), m_problem(new QLabel), m_warning(new QLabel), m_result(new WrappedLabel), m_own(new WrappedLabel),
      m_makeThrough(new SentenceButton), m_fields(new QWidget) {
    auto *layout = panelLayout(*this);
    auto *form = formOf(*m_fields);
    const auto add = [&](const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
        return addPart(m_parts, *form, label, field, row, clause);
    };
    const auto edits = [this] {
        if (m_filling)
            return;
        showResult();
        emit edited();
    };

    // E1: the types, each with a picture of its section, two to a row.
    auto *types = new QWidget;
    auto *grid = new QGridLayout(types);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 4);
    for (std::size_t i = 0; i < TYPES.size(); ++i) {
        auto *button = new QToolButton;
        button->setCheckable(true);
        button->setAutoRaise(true);
        button->setText(tr(TYPES[i].words));
        button->setToolTip(tr(TYPES[i].tip));
        button->setIcon(pictureIcon(TYPES[i].picture));
        whenScaled(*button, [button] { button->setIconSize(scaled(QSize(28, 19))); });
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setProperty("kind", QString(TYPES[i].kind));
        m_kinds->addButton(button, int(i));
        grid->addWidget(button, int(i / 2), int(i % 2));
    }
    m_kinds->setExclusive(true);
    nameScreenPart(*types, QLatin1StringView("SCR-MACH-03.E1"), tr("Type"));
    m_parts.append({types, QLatin1StringView("SCR-MACH-03.E1")});
    auto *typeRow = rowOf(types);
    nameScreenPart(*typeRow, QLatin1StringView("SCR-MODEL-08.E1"), tr("Type"));
    m_parts.append({typeRow, QLatin1StringView("SCR-MODEL-08.E1")});
    form->addRow(typeRow);
    connect(m_kinds, &QButtonGroup::idClicked, this, [this] {
        showKind();
        emit edited();
    });

    for (auto *list : {m_standard, m_size, m_thread, m_pattern})
        mayBeNarrow(*list);

    // SCR-MACH-03 E2: the standard of the thread, which says which sizes there are (R-MACH-004 C1, C7).
    m_standard->addItem(tr("Metric"), u"metric"_s);
    m_standard->addItem(tr("UNC"), u"unc"_s);
    m_standard->addItem(tr("UNF"), u"unf"_s);
    m_standard->setAccessibleName(tr("Standard"));
    m_standard->setToolTip(tr("Metric screws are in mm. UNC are the usual inch screws, with a coarse thread; UNF have a fine one"));
    m_standard->installEventFilter(this);
    m_standardRow = add(tr("Standard"), m_standard, rowOf(m_standard), QLatin1StringView("SCR-MACH-03.E2"));
    connect(m_standard, &QComboBox::currentIndexChanged, this, [this, edits] {
        if (m_filling)
            return;
        takeStandard();
        edits();
    });

    // E2: the screw or insert, searched by typing (A1); Custom starts without one.
    m_size->setEditable(true);
    m_size->setInsertPolicy(QComboBox::NoInsert);
    m_size->setAccessibleName(tr("Screw or insert"));
    m_size->setToolTip(tr("Type to search, as M3 or 1/4-20; Custom is for a hole without a screw"));
    m_size->completer()->setFilterMode(Qt::MatchContains);
    m_size->completer()->setCompletionMode(QCompleter::PopupCompletion);
    auto *sizeOnly = rowOf(m_size);
    nameScreenPart(*sizeOnly, QLatin1StringView("SCR-MACH-03.E3"), tr("Screw"));
    m_parts.append({sizeOnly, QLatin1StringView("SCR-MACH-03.E3")});
    add(tr("Screw"), m_size, rowOf(sizeOnly), QLatin1StringView("SCR-MODEL-08.E2"));
    connect(m_size, &QComboBox::currentIndexChanged, this, [this, edits] {
        if (m_filling)
            return;
        showSize(true);
        edits();
    });
    connect(m_size->lineEdit(), &QLineEdit::editingFinished, this, &HolePanel::findTyped);

    // SCR-MACH-03 E6: how much room the screw has in the hole (R-MACH-005 C1).
    auto *closenesses = new QWidget;
    auto *closenessLayout = new QVBoxLayout(closenesses);
    setScaledMargins(*closenessLayout, 0);
    setScaledSpacing(*closenessLayout, 4);
    for (const auto &[id, tip] : {std::pair{u"close"_s, tr("Little room: the parts have to be made precisely")}, std::pair{u"normal"_s, tr("The usual choice")},
                                  std::pair{u"loose"_s, tr("Much room: for parts that are not made precisely")}}) {
        auto *button = new QRadioButton;
        button->setProperty("closeness", id);
        button->setProperty("tip", tip);
        button->installEventFilter(this);
        m_closeness->addButton(button);
        closenessLayout->addWidget(button);
        connect(button, &QRadioButton::toggled, this, [this, edits](bool on) {
            if (!on || m_filling)
                return;
            showSize();
            edits();
        });
    }
    m_closenessRow = add(tr("Closeness"), m_closeness->buttons().front(), closenesses, QLatin1StringView("SCR-MACH-03.E6"));

    // E3: the sizes, from the library until somebody types over them.
    const auto sizeRow = [&](ValueField *field, const QString &label, const QString &words) {
        field->setLabel(words);
        field->line()->setAccessibleName(label);
        auto *row = rowOf(field);
        auto *name = new QLabel(label);
        name->setBuddy(field->line());
        m_sizesForm->addRow(name, row);
        connect(field, &ValueField::entered, this, &HolePanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, edits);
        return row;
    };
    auto *sizes = new QWidget;
    m_sizesForm = formOf(*sizes);
    nameScreenPart(*sizes, QLatin1StringView("SCR-MODEL-08.E3"), tr("Sizes"));
    m_parts.append({sizes, QLatin1StringView("SCR-MODEL-08.E3")});
    form->addRow(sizes);
    sizeRow(m_diameter, tr("Diameter"), tr("diameter"));
    sizeRow(m_head, tr("Head"), tr("head"));
    sizeRow(m_headDepth, tr("Depth of head"), tr("depth of the head"));

    // SCR-MACH-03 S2: what is typed over the library, and the way back (UXR-MACH-001 C2).
    m_own->setObjectName(u"holeOwn"_s);
    m_own->keepAllLines();
    auto *back = new QPushButton(tr("Back to standard"));
    back->setObjectName(u"holeBack"_s);
    back->setAutoDefault(false);
    m_ownRow = new QWidget;
    auto *ownLayout = new QVBoxLayout(m_ownRow);
    setScaledMargins(*ownLayout, 0);
    setScaledSpacing(*ownLayout, 4);
    ownLayout->addWidget(m_own);
    ownLayout->addWidget(back, 0, Qt::AlignLeft);
    form->addRow(m_ownRow);
    connect(back, &QPushButton::clicked, this, [this, edits] {
        showSize();
        edits();
    });

    // E4: the depth, or through all.
    m_depthWay->setAccessibleName(tr("Depth"));
    m_depthWay->installEventFilter(this);
    m_depth->setLabel(tr("depth"));
    m_depth->line()->setAccessibleName(tr("Depth value"));
    auto *depth = new QWidget;
    auto *depthLayout = new QHBoxLayout(depth);
    depthLayout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*depthLayout, 6);
    depthLayout->addWidget(m_depthWay);
    depthLayout->addWidget(m_depth, 1);
    nameScreenPart(*depth, QLatin1StringView("SCR-MACH-03.E4"), tr("Depth"));
    m_parts.append({depth, QLatin1StringView("SCR-MACH-03.E4")});
    m_depthRow = add(tr("Depth"), m_depthWay, rowOf(depth), QLatin1StringView("SCR-MODEL-08.E4"));
    connect(m_depthWay, &QComboBox::currentIndexChanged, this, [this, edits] {
        m_depth->setVisible(m_depthWay->currentData().toString() == u"depth"_s);
        edits();
    });
    connect(m_depth, &ValueField::entered, this, &HolePanel::accepted);
    connect(m_depth->line(), &QLineEdit::textEdited, this, edits);

    // SCR-MACH-03 E5: what is drilled in the end (R-MACH-004 C2).
    m_result->keepAllLines();
    m_resultRow = add(tr("Result"), m_result, rowOf(m_result), QLatin1StringView("SCR-MACH-03.E5"));

    // E5: the positions; X and Y are those of the last one.
    auto *clear = crossOf(tr("Take the positions away"));
    auto *place = new QWidget;
    auto *placeLayout = new QHBoxLayout(place);
    placeLayout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*placeLayout, 6);
    placeLayout->addWidget(m_x, 1);
    placeLayout->addWidget(m_y, 1);
    m_xyRow = place;
    auto *positions = new QWidget;
    auto *positionsLayout = new QVBoxLayout(positions);
    positionsLayout->setContentsMargins(0, 0, 0, 0);
    positionsLayout->addWidget(rowOf(m_count, clear));
    positionsLayout->addWidget(place);
    m_count->setWordWrap(true);
    m_x->setToolTip(tr("From the origin of the project, seen on the face"));
    m_y->setToolTip(m_x->toolTip());
    add(tr("Position"), m_x, positions, QLatin1StringView("SCR-MODEL-08.E5"));
    connect(clear, &QToolButton::clicked, this, &HolePanel::clearWanted);
    for (auto *box : {m_x, m_y}) {
        box->installEventFilter(this);
        connect(box, &QDoubleSpinBox::valueChanged, this, [this, edits] {
            if (m_filling || m_places.isEmpty())
                return;
            moveLast();
            edits();
        });
    }

    // E8: the screw holes of a router base, about each place (R-LIB-016 C2).
    m_pattern->setAccessibleName(tr("Pattern of a router base"));
    m_pattern->setToolTip(tr("Puts the screw holes of your router about the round opening or the point you click"));
    m_pattern->installEventFilter(this);
    showsWordsFrom(*m_pattern, WordsFrom::data);
    m_patternRow = add(tr("Pattern"), m_pattern, rowOf(m_pattern), QLatin1StringView("SCR-MODEL-08.E8"));
    connect(m_pattern, &QComboBox::currentIndexChanged, this, [this, edits] {
        if (m_filling)
            return;
        takePattern();
        edits();
    });

    // E6: the thread of a tapped hole.
    m_thread->addItem(tr("Shown only"), u"shown"_s);
    m_thread->addItem(tr("Modelled"), u"modelled"_s);
    m_thread->setAccessibleName(tr("Thread"));
    m_thread->setToolTip(tr("Shown only marks the thread for drawings; Modelled cuts it, which needs a fine printer"));
    m_thread->installEventFilter(this);
    m_threadRow = add(tr("Thread"), m_thread, rowOf(m_thread), QLatin1StringView("SCR-MODEL-08.E6"));
    connect(m_thread, &QComboBox::currentIndexChanged, this, edits);

    // E7: the length and the direction of a slot.
    m_length->setLabel(tr("length"));
    m_length->line()->setAccessibleName(tr("Slot length, to each side"));
    m_length->setToolTip(tr("How far the screw may move to each side"));
    m_lengthRow = add(tr("Length ±"), m_length->line(), rowOf(m_length), QLatin1StringView("SCR-MODEL-08.E7"));
    connect(m_length, &ValueField::entered, this, &HolePanel::accepted);
    connect(m_length->line(), &QLineEdit::textEdited, this, edits);
    m_direction->installEventFilter(this);
    m_directionRow = rowOf(m_direction);
    auto *directionName = new QLabel(tr("Direction"));
    directionName->setBuddy(m_direction);
    form->addRow(directionName, m_directionRow);
    connect(m_direction, &QDoubleSpinBox::valueChanged, this, edits);

    for (auto *label : {m_problem, m_warning}) {
        label->setWordWrap(true);
        form->addRow(label);
    }
    m_makeThrough->setText(tr("Make it a through hole"));
    m_makeThrough->setObjectName(u"holeMakeThrough"_s);
    m_makeThrough->setAutoDefault(false);
    form->addRow(m_makeThrough);
    form->setRowVisible(m_makeThrough, false);
    connect(m_makeThrough, &QPushButton::clicked, this, [this] { m_depthWay->setCurrentIndex(m_depthWay->findData(u"through"_s)); });
    m_problem->setObjectName(u"holeProblem"_s);
    m_warning->setObjectName(u"holeWarning"_s);
    showsWordsFrom(*m_warning, WordsFrom::core);

    addScrolled(*layout, m_fields);
    const auto buttons = addOkCancel(*layout, QLatin1StringView("hole"));
    m_ok = buttons.ok;
    attachStatus(*this, *static_cast<QFormLayout *>(m_fields->layout()), *m_problem, m_warning, *m_ok);
    connect(buttons.ok, &QPushButton::clicked, this, &HolePanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &HolePanel::cancelled);
    offerPatterns({});
    reset();
    nameParts(false);
}

QList<QPointF> HolePanel::positions() const {
    QList<QPointF> all;
    for (const auto &place : m_places)
        all << place.at;
    return all;
}

QJsonArray HolePanel::places() const {
    const auto pattern = holes();
    QJsonArray all;
    for (const auto &place : m_places) {
        const auto put = [&](const QPointF &from) {
            if (place.follows.isEmpty())
                all.append(QJsonObject{{u"x"_s, place.at.x() + from.x()}, {u"y"_s, place.at.y() + from.y()}});
            else if (from.isNull())
                all.append(place.follows);
            else
                all.append(QJsonObject{{u"edge"_s, place.follows[QLatin1String("edge")]},
                                       {u"radius"_s, std::hypot(from.x(), from.y())},
                                       {u"angle"_s, qRadiansToDegrees(std::atan2(from.y(), from.x()))}});
        };
        if (pattern.isEmpty() || place.saved)
            put({});
        else
            std::ranges::for_each(pattern, put);
    }
    return all;
}

void HolePanel::addPosition(const QPointF &at, const QJsonObject &edge) {
    const auto follows = edge.isEmpty() ? QJsonObject() : QJsonObject{{u"edge"_s, edge}};
    if (!edge.isEmpty() && std::ranges::any_of(m_places, [&](const Place &place) { return !place.saved && place.follows == follows; }))
        return;
    m_places.append({.at = at, .follows = follows});
    showPositions();
    emit edited();
}

void HolePanel::clearPositions() {
    m_places.clear();
    showPositions();
    emit edited();
}

void HolePanel::showPositions() {
    const bool filling = std::exchange(m_filling, true);
    const bool follows = !m_places.isEmpty() && !m_places.last().follows.isEmpty();
    if (m_places.isEmpty()) {
        m_count->setText(tr("Click a face, a sketch point or a round edge"));
    } else {
        const auto count = places().size();
        const QString said = count == 1 ? tr("1 hole") : tr("%1 holes, one step").arg(count);
        m_count->setText(follows ? tr("%1 · follows the round edge").arg(said) : said);
        m_x->setValue(m_places.last().at.x());
        m_y->setValue(m_places.last().at.y());
    }
    m_xyRow->setEnabled(!m_places.isEmpty());
    m_xyRow->setVisible(!follows); // the edge says where it is
    m_filling = filling;
}

void HolePanel::moveLast() {
    if (m_places.last().follows.isEmpty())
        m_places.last().at = QPointF(m_x->value(), m_y->value());
}

bool HolePanel::read() {
    for (auto *field : {m_diameter, m_head, m_headDepth, m_depth, m_length})
        if (field->isVisibleTo(this) && field->isEnabled() && field->isEdited() && !field->enter()) {
            field->line()->setFocus();
            return false;
        }
    return true;
}

QJsonObject HolePanel::arguments() const {
    const QString type = kind();
    QJsonObject args{{u"kind"_s, type}, {u"size"_s, size()}};
    QList<NewParameter> create;
    const auto put = [&](const char *name, const ValueField &field) {
        args.insert(QLatin1String(name), field.liveFormula());
        create.append(field.create());
    };
    // The step keeps the screw; a size only of a custom hole or where somebody typed over the library.
    const bool custom = size() == CUSTOM;
    if (custom || isOwn(*m_diameter))
        put("diameter", *m_diameter);
    if ((type == u"counterbore"_s || type == u"countersink"_s) && (custom || isOwn(*m_head)))
        put("head", *m_head);
    if (type == u"counterbore"_s && (custom || isOwn(*m_headDepth)))
        put("headDepth", *m_headDepth);
    if (m_closenessRow->isVisibleTo(m_fields) && closeness() != u"normal"_s)
        args.insert(u"closeness"_s, closeness());
    const QString way = m_depthWay->currentData().toString();
    if (way == u"through"_s)
        args.insert(u"through"_s, true);
    else if (way == u"depth"_s)
        put("depth", *m_depth);
    if (type == u"tapped"_s && m_thread->currentData().toString() == u"modelled"_s)
        args.insert(u"thread"_s, u"modelled"_s);
    if (type == u"slot"_s) {
        put("length", *m_length);
        if (m_direction->value() != 0)
            args.insert(u"angle"_s, m_direction->value());
    }
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

void HolePanel::enter() {
    m_size->setFocus(Qt::OtherFocusReason);
    m_size->lineEdit()->selectAll();
}

void HolePanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

ValueField &HolePanel::sizeField(const QString &name) const {
    if (name == u"head"_s)
        return *m_head;
    if (name == u"headDepth"_s)
        return *m_headDepth;
    return *m_diameter;
}

/** Enter adds the step, in a list as in a field. */
bool HolePanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
