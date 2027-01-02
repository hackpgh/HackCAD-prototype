#include "split_panel.h"

#include "operation_panel_parts.h"
#include "parameters.h"
#include "step_edit.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

constexpr auto FACE = QLatin1StringView("face");
constexpr auto BODIES = QLatin1StringView("bodies"); ///< In the list of splits: a lip between two bodies clicked (R-FEAT-034)

/** How many of each joint a new split has (SCR-MODEL-10 E4): 3 pins, 2 dovetails, 2 bosses. */
int countFor(const QString &join) { return join == u"pins"_s ? 3 : 2; }

} // namespace

SplitPanel::SplitPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_offset(new ValueField(project, u"length"_s)), m_wall(new ValueField(project, u"length"_s)),
      m_height(new ValueField(project, u"length"_s)), m_kind(new QComboBox), m_plane(new QComboBox), m_join(new QComboBox),
      m_screw(new QComboBox), m_lipOn(new QComboBox), m_split(new QComboBox), m_count(new QSpinBox), m_clearance(new QDoubleSpinBox),
      m_problem(new QLabel), m_lipBodies(new QLineEdit) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    const auto edits = [this] { changed(); };
    const auto named = [&](const QString &label, QWidget *field, QWidget *row, const char *clause) {
        if (clause)
            return addPart(m_parts, *m_form, label, field, row, QLatin1StringView(clause));
        auto *name = new QLabel(label);
        name->setBuddy(field);
        m_form->addRow(name, row);
        return row;
    };
    const auto combo = [&](QComboBox *box, const QString &name) {
        box->setAccessibleName(name);
        // A name that is wider than the panel ends in "…" and does not make the panel wider than the window (wide letters).
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        box->setMinimumContentsLength(8);
        box->installEventFilter(this);
        connect(box, &QComboBox::currentIndexChanged, this, edits);
    };
    const auto length = [&](ValueField *field, const QString &label, const QString &words, const char *clause) {
        field->setLabel(words);
        field->line()->setAccessibleName(label);
        connect(field, &ValueField::entered, this, &SplitPanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, edits);
        return named(label, field->line(), rowOf(field), clause);
    };

    // I1: one tool on the toolbar makes all three.
    m_kind->addItem(tr("Split a body"), u"split"_s);
    m_kind->addItem(tr("Two-part enclosure"), u"enclosure"_s);
    m_kind->addItem(tr("Lip on a split"), u"lip"_s);
    m_kind->setToolTip(tr("A two-part enclosure hollows the body, splits it at a height and adds a lip, as one step in the history"));
    combo(m_kind, tr("Make"));
    m_kind->setObjectName(u"splitMake"_s); // I1 is an interaction, no part the screen check knows
    named(tr("Make"), m_kind, rowOf(m_kind), nullptr);
    connect(m_kind, &QComboBox::currentIndexChanged, this, [this] {
        // Who was typing into a field the other kind does not have types on in its first field, not in whatever comes next.
        bool typing = false;
        for (const auto *field : {m_offset, m_wall, m_height})
            typing = typing || field->line()->hasFocus();
        showRows();
        if (typing)
            enter();
    });

    // E2: the plane or a flat face, and how far from it.
    m_plane->addItem(tr("Right plane"), u"right"_s);
    m_plane->addItem(tr("Front plane"), u"front"_s);
    m_plane->addItem(tr("Top plane"), u"top"_s);
    m_plane->addItem(tr("A flat face…"), QString(FACE));
    m_plane->setToolTip(tr("Where the body is cut; the offset moves the cut along the plane's normal"));
    combo(m_plane, tr("Split at"));
    m_planeRow = named(tr("Split at"), m_plane, rowOf(m_plane), "SCR-MODEL-10.E2");
    m_offsetRow = length(m_offset, tr("Offset"), tr("offset"), nullptr);
    m_offsetRow->setObjectName(u"splitOffset"_s); // no clause of its own; the steps of the tool name it
    m_offset->setToolTip(tr("How far the cut is from the plane or the face"));

    // E3, E4: what holds the halves together, how many, and the screw.
    m_join->addItem(tr("None"), QString());
    m_join->addItem(tr("Alignment pins"), u"pins"_s);
    m_join->addItem(tr("Dovetails"), u"dovetails"_s);
    m_join->addItem(tr("Screw bosses"), u"bosses"_s);
    combo(m_join, tr("Join with"));
    m_joinRow = named(tr("Join with"), m_join, rowOf(m_join), "SCR-MODEL-10.E3");
    connect(m_join, &QComboBox::currentIndexChanged, this, [this] {
        if (!m_filling)
            m_count->setValue(countFor(m_join->currentData().toString()));
        showRows();
    });
    m_count->setRange(1, 12);
    m_count->setAccessibleName(tr("How many"));
    m_count->installEventFilter(this);
    connect(m_count, &QSpinBox::valueChanged, this, edits);
    m_countRow = named(tr("How many"), m_count, rowOf(m_count), "SCR-MODEL-10.E4");
    for (const auto *size : {"M2", "M2.5", "M3", "M4"})
        m_screw->addItem(QString::fromLatin1(size), QString::fromLatin1(size));
    combo(m_screw, tr("Screw"));
    m_screwRow = named(tr("Screw"), m_screw, rowOf(m_screw), nullptr);

    // E6, E7: the wall of the enclosure and the height of its split; E9: the split a lip goes on; E8: the half with the lip.
    m_wallRow = length(m_wall, tr("Wall"), tr("wall"), "SCR-MODEL-10.E6");
    m_heightRow = length(m_height, tr("Split at height"), tr("height"), "SCR-MODEL-10.E7");
    combo(m_split, tr("Split"));
    m_splitRow = named(tr("Split"), m_split, rowOf(m_split), "SCR-MODEL-10.E9");
    m_split->setToolTip(tr("The split whose halves get the lip and the groove, or two bodies that are already apart"));
    connect(m_split, &QComboBox::currentIndexChanged, this, [this] {
        if (!m_filling)
            showRows();
    });
    m_lipBodies->setReadOnly(true);
    m_lipBodies->setAccessibleName(tr("Bodies"));
    m_lipBodiesRow = named(tr("Bodies"), m_lipBodies, rowOf(m_lipBodies), nullptr);
    m_lipOn->addItem(tr("Back half"), u"back"_s);
    m_lipOn->addItem(tr("Front half"), u"front"_s);
    m_lipOn->setToolTip(tr("The other half gets the groove"));
    combo(m_lipOn, tr("Lip on"));
    m_lipOnRow = named(tr("Lip on"), m_lipOn, rowOf(m_lipOn), "SCR-MODEL-10.E8");

    // E5: the clearance, the printer's slip fit unless one is set.
    m_clearance->setRange(0, 2);
    m_clearance->setDecimals(2);
    m_clearance->setSingleStep(0.05);
    m_clearance->setSuffix(u" mm"_s);
    m_clearance->setSpecialValueText(tr("Slip fit of the printer"));
    m_clearance->setAccessibleName(tr("Clearance"));
    m_clearance->setToolTip(tr("The gap on each side of a pin, a dovetail or the lip"));
    m_clearance->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // its words may not make the panel wider than the window
    m_clearance->installEventFilter(this);
    connect(m_clearance, &QDoubleSpinBox::valueChanged, this, edits);
    named(tr("Clearance"), m_clearance, rowOf(m_clearance), "SCR-MODEL-10.E5");
    auto *why = new WrappedLabel;
    why->setObjectName(u"splitClearanceWhy"_s);
    why->setText(tr("Why: printed halves need a small gap, or they do not go together"));
    why->setForegroundRole(QPalette::PlaceholderText);
    m_whyRow = rowOf(why);
    m_form->addRow(QString(), m_whyRow);

    m_problem->setWordWrap(true);
    m_problem->setObjectName(u"splitProblem"_s);
    m_form->addRow(m_problem);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, QLatin1StringView("split"));
    m_ok = buttons.ok;
    attachStatus(*this, *m_form, *m_problem, nullptr, *m_ok);
    connect(buttons.ok, &QPushButton::clicked, this, &SplitPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &SplitPanel::cancelled);
    reset();
    nameParts(false);
}

void SplitPanel::changed() {
    if (!m_filling)
        emit edited();
}

QString SplitPanel::kind() const { return m_kind->currentData().toString(); }

void SplitPanel::setKind(const QString &kind) { m_kind->setCurrentIndex(std::max(0, m_kind->findData(kind))); }

void SplitPanel::reset() {
    m_filling = true;
    m_kind->setCurrentIndex(0);
    m_plane->setCurrentIndex(0);
    m_offset->setFormula(u"0"_s);
    m_join->setCurrentIndex(1);
    m_count->setValue(3);
    m_screw->setCurrentIndex(0);
    m_wall->setFormula(u"2"_s);
    m_height->setFormula(u"10"_s);
    m_lipOn->setCurrentIndex(0);
    m_clearance->setValue(0);
    m_face = {};
    m_middle = {u"0"_s, u"10"_s};
    m_filling = false;
    showRows();
    refuse({});
    setAcceptable(true);
}

void SplitPanel::load(const Project &project, const QString &type, const QJsonObject &settings, const QJsonObject &formulas) {
    const auto text = [&](const char *key) { return settingText(project, settings, formulas, QLatin1String(key)); };
    reset();
    m_filling = true;
    m_kind->setCurrentIndex(m_kind->findData(type == u"lip"_s ? u"lip"_s : u"split"_s));
    m_clearance->setValue(settings[QLatin1String("clearance")].toDouble(0));
    if (type == u"lip"_s) {
        m_wall->setFormula(text("wall"));
        m_lipOn->setCurrentIndex(std::max(0, m_lipOn->findData(settings[QLatin1String("on")].toString(u"back"_s))));
        m_split->clear();
        if (settings.contains(u"lip"_s))
            m_split->addItem(tr("Two bodies you click"), QString(BODIES));
        else
            m_split->addItem(settings[QLatin1String("split")].toString(), settings[QLatin1String("split")].toString());
    } else {
        if (settings.contains(u"face"_s)) {
            m_face = settings[QLatin1String("face")].toObject();
            m_plane->setCurrentIndex(m_plane->findData(QString(FACE)));
        } else {
            m_plane->setCurrentIndex(std::max(0, m_plane->findData(settings[QLatin1String("plane")].toString(u"right"_s))));
        }
        m_offset->setFormula(settings.contains(u"offset"_s) ? text("offset") : u"0"_s);
        m_join->setCurrentIndex(0);
        for (const auto *join : {"pins", "dovetails", "bosses"})
            if (const int count = settings[QLatin1String(join)].toInt(0); count > 0) {
                m_join->setCurrentIndex(m_join->findData(QString::fromLatin1(join)));
                m_count->setValue(count);
            }
        m_screw->setCurrentIndex(std::max(0, m_screw->findData(settings[QLatin1String("screw")].toString(u"M2"_s))));
    }
    m_middle = {m_offset->formula(), m_height->formula()}; // what the step has stays
    m_filling = false;
    showRows();
}

void SplitPanel::setSplits(const QList<Project::Feature> &splits) {
    // Two bodies are kept only when they were chosen over a split: with no split, they were all there was.
    const auto chosen = m_split->count() > 1 ? m_split->currentData().toString() : QString();
    m_filling = true;
    m_split->clear();
    for (const auto &split : splits)
        m_split->addItem(split.name, split.id);
    m_split->addItem(tr("Two bodies you click"), QString(BODIES));
    m_split->setCurrentIndex(std::max(0, m_split->findData(chosen)));
    m_filling = false;
    showRows();
}

bool SplitPanel::betweenBodies() const { return kind() == u"lip"_s && m_split->currentData().toString() == BODIES; }

void SplitPanel::setLipBodies(const QString &lip, const QString &groove) {
    m_lipBodies->setText(lip.isEmpty() ? QString() : groove.isEmpty() ? tr("Lip on %1").arg(lip) : tr("Lip on %1 · groove in %2").arg(lip, groove));
    m_lipBodies->setPlaceholderText(tr("Click the body with the lip, then the other"));
    changed();
}

void SplitPanel::setMiddle(const QString &offset, const QString &height) {
    m_filling = true;
    const auto untouched = [](const ValueField &field, const QString &middle) {
        return field.formula() == middle && !field.line()->isModified();
    };
    if (untouched(*m_offset, m_middle.first))
        m_offset->setFormula(offset);
    if (untouched(*m_height, m_middle.second))
        m_height->setFormula(height);
    m_middle = {offset, height};
    m_filling = false;
}

QString SplitPanel::plane() const { return m_plane->currentData().toString(); }

bool SplitPanel::picksFace() const { return kind() == u"split"_s && plane() == FACE && m_face.isEmpty(); }

void SplitPanel::setFace(const QJsonObject &face) {
    m_face = face;
    showRows();
    changed();
}

/** The rows of the kind; the count only with a joint, the screw only with bosses. */
void SplitPanel::showRows() {
    const auto made = kind();
    const bool split = made == u"split"_s, lip = made == u"lip"_s, enclosure = made == u"enclosure"_s;
    const auto join = m_join->currentData().toString();
    m_form->setRowVisible(m_planeRow, split);
    m_form->setRowVisible(m_offsetRow, split);
    m_form->setRowVisible(m_joinRow, split);
    m_form->setRowVisible(m_countRow, split && !join.isEmpty());
    m_form->setRowVisible(m_screwRow, split && join == u"bosses"_s);
    const bool bodies = betweenBodies(); // the wall is measured, and the body clicked first has the lip (R-FEAT-034 C1, C2)
    m_form->setRowVisible(m_wallRow, !split && !bodies);
    m_form->setRowVisible(m_heightRow, enclosure);
    m_form->setRowVisible(m_splitRow, lip);
    m_form->setRowVisible(m_lipOnRow, !split && !bodies);
    m_form->setRowVisible(m_lipBodiesRow, bodies);
    if (plane() != FACE)
        m_face = {};
    m_plane->setItemText(m_plane->findData(QString(FACE)), m_face.isEmpty() ? tr("A flat face…") : tr("Picked face"));
    changed();
}

bool SplitPanel::read() {
    for (auto *field : {m_offset, m_wall, m_height})
        if (field->isVisibleTo(this) && field->isEdited() && !field->enter()) {
            field->line()->setFocus();
            return false;
        }
    return true;
}

QString SplitPanel::commandType() const { return u"add_"_s + kind(); }

QJsonObject SplitPanel::arguments() const {
    QJsonObject args;
    QList<NewParameter> create;
    const auto put = [&](const char *name, const ValueField &field) {
        args.insert(QLatin1String(name), field.liveFormula());
        create.append(field.create());
    };
    const auto made = kind();
    if (m_clearance->value() > 0)
        args.insert(u"clearance"_s, m_clearance->value());
    if (made == u"split"_s) {
        if (plane() == FACE)
            args.insert(u"face"_s, m_face);
        else
            args.insert(u"plane"_s, plane());
        put("offset", *m_offset);
        if (const auto join = m_join->currentData().toString(); !join.isEmpty())
            args.insert(join, m_count->value());
        if (m_join->currentData().toString() == u"bosses"_s)
            args.insert(u"screw"_s, m_screw->currentData().toString());
    } else if (!betweenBodies()) { // between two bodies, whoever has the panel adds them
        put("wall", *m_wall);
        const auto on = m_lipOn->currentData().toString();
        if (made == u"enclosure"_s) {
            put("at", *m_height);
            if (on != u"back"_s)
                args.insert(u"lipOn"_s, on);
        } else {
            args.insert(u"split"_s, m_split->currentData().toString());
            args.insert(u"on"_s, on);
        }
    }
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

void SplitPanel::enter() {
    if (betweenBodies()) {
        m_clearance->setFocus(Qt::OtherFocusReason);
        return;
    }
    auto *field = kind() == u"split"_s ? m_offset : m_wall;
    field->line()->setFocus(Qt::OtherFocusReason);
    field->line()->selectAll();
}

void SplitPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter adds the step, in a list as in a field. */
bool SplitPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
