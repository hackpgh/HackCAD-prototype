#include "hole_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "parameters.h"
#include "pictures.h"
#include "screen_part.h"
#include "step_edit.h"
#include "theme.h"
#include "value_field.h"
#include "translations.h"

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

/** The types of E1: as add_hole names them, and their picture. */
struct Type {
    QLatin1StringView kind, picture;
    const char *words;
};
constexpr std::array<Type, 6> TYPES{{
    {.kind = QLatin1StringView("simple"), .picture = QLatin1StringView("hole-simple"), .words = QT_TRANSLATE_NOOP("HolePanel", "Simple")},
    {.kind = QLatin1StringView("counterbore"), .picture = QLatin1StringView("hole-bore"), .words = QT_TRANSLATE_NOOP("HolePanel", "Counterbore")},
    {.kind = QLatin1StringView("countersink"), .picture = QLatin1StringView("hole-sink"), .words = QT_TRANSLATE_NOOP("HolePanel", "Countersink")},
    {.kind = QLatin1StringView("tapped"), .picture = QLatin1StringView("hole-tapped"), .words = QT_TRANSLATE_NOOP("HolePanel", "Tapped")},
    {.kind = QLatin1StringView("insert"), .picture = QLatin1StringView("hole-insert"), .words = QT_TRANSLATE_NOOP("HolePanel", "Heat-set insert")},
    {.kind = QLatin1StringView("slot"), .picture = QLatin1StringView("hole-slot"), .words = QT_TRANSLATE_NOOP("HolePanel", "Slot")},
}};

constexpr auto CUSTOM = QLatin1StringView("custom");

/** A length of the library as a formula of the field: in mm, whatever the unit of the project. */
QString millimetres(double value) { return QString::number(value) + u" mm"_s; }

/** The screw of a size: "insert-M3" is for an M3 screw. */
QString screwOf(const QString &id) { return id.startsWith(u"insert-"_s) ? id.mid(7) : id; }

QDoubleSpinBox *spinBox(double low, double high, const QString &suffix, const QString &name) {
    auto *box = new QDoubleSpinBox;
    box->setRange(low, high);
    box->setDecimals(2);
    box->setSuffix(suffix);
    box->setAccessibleName(name);
    return box;
}

} // namespace

HolePanel::HolePanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_kinds(new QButtonGroup(this)), m_size(new QComboBox), m_depthWay(new QComboBox), m_thread(new QComboBox),
      m_pattern(new QComboBox),
      m_diameter(new ValueField(project, u"length"_s)), m_head(new ValueField(project, u"length"_s)),
      m_headDepth(new ValueField(project, u"length"_s)), m_depth(new ValueField(project, u"length"_s)),
      m_length(new ValueField(project, u"length"_s)), m_x(spinBox(-100000, 100000, u" mm"_s, tr("Position X"))),
      m_y(spinBox(-100000, 100000, u" mm"_s, tr("Position Y"))), m_direction(spinBox(-360, 360, u"°"_s, tr("Direction in degrees"))),
      m_count(new QLabel), m_problem(new QLabel), m_warning(new QLabel), m_fields(new QWidget) {
    auto *layout = panelLayout(*this);
    auto *form = formOf(*m_fields);
    const auto add = [&](const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
        return addPart(m_parts, *form, label, field, row, clause);
    };
    const auto edits = [this] {
        if (!m_filling)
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
        button->setIcon(pictureIcon(TYPES[i].picture));
        whenScaled(*button, [button] { button->setIconSize(scaled(QSize(36, 24))); });
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setProperty("kind", QString(TYPES[i].kind));
        m_kinds->addButton(button, int(i));
        grid->addWidget(button, int(i / 2), int(i % 2));
    }
    m_kinds->setExclusive(true);
    nameScreenPart(*types, QLatin1StringView("SCR-MODEL-08.E1"), tr("Type"));
    m_parts.append({types, QLatin1StringView("SCR-MODEL-08.E1")});
    form->addRow(types);
    connect(m_kinds, &QButtonGroup::idClicked, this, [this] {
        showKind();
        emit edited();
    });

    // E2: the screw or insert, searched by typing (A1); Custom frees the sizes.
    m_size->setEditable(true);
    m_size->setInsertPolicy(QComboBox::NoInsert);
    m_size->setAccessibleName(tr("Screw or insert"));
    m_size->setToolTip(tr("Type to search, as M3; Custom lets you type the sizes"));
    m_size->completer()->setFilterMode(Qt::MatchContains);
    m_size->completer()->setCompletionMode(QCompleter::PopupCompletion);
    add(tr("Screw"), m_size, rowOf(m_size), QLatin1StringView("SCR-MODEL-08.E2"));
    connect(m_size, &QComboBox::currentIndexChanged, this, [this, edits] {
        showSize();
        edits();
    });

    // E3: the sizes, from the library unless the size is Custom.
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
    m_depthRow = add(tr("Depth"), m_depthWay, depth, QLatin1StringView("SCR-MODEL-08.E4"));
    connect(m_depthWay, &QComboBox::currentIndexChanged, this, [this, edits] {
        m_depth->setVisible(m_depthWay->currentData().toString() == u"depth"_s);
        edits();
    });
    connect(m_depth, &ValueField::entered, this, &HolePanel::accepted);
    connect(m_depth->line(), &QLineEdit::textEdited, this, edits);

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
    mayBeNarrow(*m_pattern);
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

void HolePanel::offerPatterns(const QList<LibraryParts::Part> &bases) {
    const auto chosen = m_pattern->currentData().toString();
    const bool filling = std::exchange(m_filling, true);
    m_bases = bases;
    m_pattern->clear();
    m_pattern->addItem(tr("None"), QString());
    for (const auto &base : bases)
        m_pattern->addItem(base.name, base.id);
    m_pattern->setCurrentIndex(std::max(0, m_pattern->findData(chosen)));
    static_cast<QFormLayout *>(m_fields->layout())->setRowVisible(m_patternRow, !bases.isEmpty());
    m_filling = filling;
    showPositions();
}

QList<QPointF> HolePanel::holes() const {
    const auto found = std::ranges::find(m_bases, m_pattern->currentData().toString(), &LibraryParts::Part::id);
    return found == m_bases.end() ? QList<QPointF>() : found->holes;
}

/** Sets the size to the screw of the base that was chosen, straight through, for a hole that a screw goes through. */
void HolePanel::takePattern() {
    const auto base = std::ranges::find(m_bases, m_pattern->currentData().toString(), &LibraryParts::Part::id);
    if (base != m_bases.end()) {
        const bool filling = std::exchange(m_filling, true);
        const auto type = kind();
        setKind(type == u"counterbore"_s || type == u"countersink"_s ? type : u"simple"_s);
        const auto screw = base->screw.section(u'-', 0, 0);
        const bool listed = !screw.isEmpty() && m_size->findData(screw) >= 0;
        setSize(listed ? screw : QString(CUSTOM));
        if (!listed && base->hole > 0)
            m_diameter->setFormula(millimetres(base->hole));
        m_depthWay->setCurrentIndex(m_depthWay->findData(u"through"_s));
        m_filling = filling;
    }
    showPositions();
}

void HolePanel::setSizes(const QJsonArray &sizes) {
    m_sizes = sizes;
    listSizes();
}

void HolePanel::reset() {
    m_filling = true;
    m_kinds->button(0)->setChecked(true);
    m_thread->setCurrentIndex(0);
    m_length->setFormula(u"5"_s);
    m_direction->setValue(0);
    m_depth->setFormula(u"10"_s);
    m_pattern->setCurrentIndex(0);
    m_places.clear();
    m_filling = false;
    showKind();
    setSize(u"M3"_s);
    showPositions();
    refuse({});
    warn({});
    setAcceptable(true);
}

void HolePanel::load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas) {
    const auto text = [&](const char *key) { return settingText(project, settings, formulas, QLatin1String(key)); };
    m_filling = true;
    m_depthWay->clear(); // the way of the step, not the one of a new hole
    if (settings[QLatin1String("through")].toBool())
        m_depthWay->addItem(QString(), u"through"_s);
    else if (settings.contains(u"depth"_s))
        m_depthWay->addItem(QString(), u"depth"_s);
    setKind(settings[QLatin1String("kind")].toString());
    setSize(settings[QLatin1String("size")].toString());
    m_filling = true;
    if (size() == CUSTOM) {
        m_diameter->setFormula(text("diameter"));
        if (settings.contains(u"head"_s))
            m_head->setFormula(text("head"));
        if (settings.contains(u"headDepth"_s))
            m_headDepth->setFormula(text("headDepth"));
    }
    if (settings.contains(u"depth"_s))
        m_depth->setFormula(text("depth"));
    m_thread->setCurrentIndex(std::max(0, m_thread->findData(settings[QLatin1String("thread")].toString(u"shown"_s))));
    if (settings.contains(u"length"_s))
        m_length->setFormula(text("length"));
    m_direction->setValue(settings[QLatin1String("angle")].toDouble());
    m_pattern->setCurrentIndex(0);
    m_places.clear();
    for (const auto &value : settings[QLatin1String("positions")].toArray()) {
        const auto place = value.toObject();
        m_places.append({.at = {place[QLatin1String("x")].toDouble(), place[QLatin1String("y")].toDouble()},
                         .follows = place.contains(QLatin1String("edge")) ? place : QJsonObject(),
                         .saved = true});
    }
    m_filling = false;
    showPositions();
}

QString HolePanel::kind() const {
    const auto *button = m_kinds->checkedButton();
    return button ? button->property("kind").toString() : u"simple"_s;
}

void HolePanel::setKind(const QString &kind) {
    for (auto *button : m_kinds->buttons())
        if (button->property("kind").toString() == kind)
            button->setChecked(true);
    showKind();
}

QString HolePanel::size() const { return m_size->currentData().toString(); }

void HolePanel::setSize(const QString &id) {
    if (const int found = m_size->findData(id); found >= 0)
        m_size->setCurrentIndex(found);
    showSize();
}

QJsonObject HolePanel::sizeOf(const QString &id) const {
    for (const auto &value : m_sizes)
        if (const auto size = value.toObject(); size[QLatin1String("id")].toString() == id)
            return size;
    return {};
}

/** Lists the inserts for a heat-set insert and the screws for the others, then Custom; the screw stays where it can (I2). */
void HolePanel::listSizes() {
    const QString screw = screwOf(size());
    const bool insert = kind() == u"insert"_s;
    const bool filling = std::exchange(m_filling, true);
    m_size->clear();
    for (const auto &value : std::as_const(m_sizes)) {
        const auto size = value.toObject();
        if (size[QLatin1String("insert")].toBool() == insert)
            m_size->addItem(size[QLatin1String("label")].toString(), size[QLatin1String("id")].toString());
    }
    m_size->addItem(tr("Custom"), QString(CUSTOM));
    const QString wanted = screw == CUSTOM || screw.isEmpty() ? screw : (insert ? u"insert-"_s + screw : screw);
    const int found = m_size->findData(wanted.isEmpty() ? u"M3"_s : wanted);
    m_size->setCurrentIndex(found >= 0 ? found : 0);
    m_filling = filling;
    showSize();
}

/** Fills the sizes of E3 from the library, or frees them for Custom (C7). */
void HolePanel::showSize() {
    const bool custom = size() == CUSTOM;
    for (auto *field : {m_diameter, m_head, m_headDepth})
        field->setEnabled(custom);
    if (custom)
        return; // what stood there is the start of the sizes of its own
    const auto library = sizeOf(size());
    if (library.isEmpty())
        return;
    const auto number = [&](const char *name) { return library[QLatin1String(name)].toDouble(); };
    const QString type = kind();
    const bool filling = std::exchange(m_filling, true);
    m_diameter->setFormula(millimetres(number(type == u"tapped"_s ? "tapDrill" : "clearance")));
    m_head->setFormula(millimetres(number(type == u"countersink"_s ? "flatHead" : "head")));
    m_headDepth->setFormula(millimetres(number("headDepth")));
    m_filling = filling;
}

/** Shows the rows the type has: the thread for Tapped, length and direction for a slot, Through for all but an insert. */
void HolePanel::showKind() {
    const QString type = kind();
    auto &form = *static_cast<QFormLayout *>(m_fields->layout());
    form.setRowVisible(m_threadRow, type == u"tapped"_s);
    form.setRowVisible(m_lengthRow, type == u"slot"_s);
    form.setRowVisible(m_directionRow, type == u"slot"_s);
    m_sizesForm->setRowVisible(m_head->parentWidget(), type == u"counterbore"_s || type == u"countersink"_s);
    m_sizesForm->setRowVisible(m_headDepth->parentWidget(), type == u"counterbore"_s);
    const QString way = m_depthWay->currentData().toString();
    const bool filling = std::exchange(m_filling, true);
    m_depthWay->clear();
    if (type == u"insert"_s)
        m_depthWay->addItem(tr("Insert length"), u"insert"_s);
    m_depthWay->addItem(tr("Through"), u"through"_s);
    m_depthWay->addItem(tr("Depth"), u"depth"_s);
    // Through for a simple hole (E4); a tapped hole goes to a depth, an insert as deep as it is long.
    QString wanted = way.isEmpty() ? u"through"_s : way;
    if (type == u"tapped"_s && way == u"through"_s)
        wanted = u"depth"_s;
    if (type == u"insert"_s)
        wanted = u"insert"_s;
    m_depthWay->setCurrentIndex(std::max(0, m_depthWay->findData(wanted)));
    m_depth->setVisible(m_depthWay->currentData().toString() == u"depth"_s);
    m_filling = filling;
    listSizes();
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
    if (size() == CUSTOM) {
        put("diameter", *m_diameter);
        if (type == u"counterbore"_s || type == u"countersink"_s)
            put("head", *m_head);
        if (type == u"counterbore"_s)
            put("headDepth", *m_headDepth);
    }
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
