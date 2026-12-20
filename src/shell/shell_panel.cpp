#include "shell_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "parameters.h"
#include "section_view.h"
#include "step_edit.h"
#include "theme.h"
#include "value_field.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

/** The pull directions of E8: the origin planes, whose normal it is, and a picked face. */
constexpr auto FACE = QLatin1StringView("face");

/** "1 face", "3 faces", or what to do while there is none. */
QString countOf(qsizetype count, const QString &none) {
    if (count == 0)
        return none;
    return count == 1 ? ShellPanel::tr("1 face") : ShellPanel::tr("%1 faces").arg(count);
}

} // namespace

ShellPanel::ShellPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_wall(new ValueField(project, u"length"_s)), m_gap(new ValueField(project, u"length"_s)),
      m_liner(new ValueField(project, u"length"_s)), m_side(new QComboBox), m_layers(new QComboBox), m_pull(new QComboBox),
      m_ribs(new QSpinBox), m_angle(new QDoubleSpinBox), m_flip(new QToolButton), m_openCount(new QLabel), m_leanCount(new QLabel),
      m_sizes(new QLabel), m_problem(new QLabel), m_warning(new QLabel), m_section(new SectionView(project)), m_shellFields(new QWidget),
      m_draftFields(new QWidget) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_endForm = formOf(*fields);
    m_shellForm = formOf(*m_shellFields);
    m_draftForm = formOf(*m_draftFields);
    m_endForm->addRow(m_shellFields);
    m_endForm->addRow(m_draftFields);
    const auto edits = [this] { changed(); };
    const auto lengthRow = [&](ValueField *field, const QString &label, const QString &words, QLatin1StringView clause) {
        field->setLabel(words);
        field->line()->setAccessibleName(label);
        connect(field, &ValueField::entered, this, &ShellPanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, edits);
        if (!clause.isEmpty())
            return addPart(m_parts, *m_shellForm, label, field->line(), rowOf(field), clause);
        auto *row = rowOf(field);
        auto *name = new QLabel(label);
        name->setBuddy(field->line());
        m_shellForm->addRow(name, row);
        return row;
    };
    const auto combo = [&](QComboBox *box, const QString &name) {
        box->setAccessibleName(name);
        box->installEventFilter(this);
        connect(box, &QComboBox::currentIndexChanged, this, edits);
    };

    // Shell. E1: the wall, which takes =name; E2: the faces to leave open.
    lengthRow(m_wall, tr("Wall"), tr("wall"), QLatin1StringView("SCR-MODEL-07.E1"));
    m_wall->setToolTip(tr("How thick the wall is, at right angles to each face"));
    auto *clearOpen = crossOf(tr("Close all faces again"));
    m_openCount->setWordWrap(true);
    addPart(m_parts, *m_shellForm, tr("Open"), m_openCount, rowOf(m_openCount, clearOpen), QLatin1StringView("SCR-MODEL-07.E2"));
    connect(clearOpen, &QToolButton::clicked, this, &ShellPanel::clearWanted);

    // E3: the side; E4: one layer, or an outer wall, a gap and a liner, held by ribs.
    m_side->addItem(tr("Inside"), u"inside"_s);
    m_side->addItem(tr("Outside"), u"outside"_s);
    m_side->setToolTip(tr("Inside keeps the outer size; Outside keeps the inner one"));
    combo(m_side, tr("Side"));
    addPart(m_parts, *m_shellForm, tr("Side"), m_side, rowOf(m_side), QLatin1StringView("SCR-MODEL-07.E3"));
    m_layers->addItem(tr("1"), 1);
    m_layers->addItem(tr("2: outer + liner"), 2);
    m_layers->setToolTip(tr("Two layers make a double wall with air between, which keeps heat or cold in"));
    combo(m_layers, tr("Layers"));
    addPart(m_parts, *m_shellForm, tr("Layers"), m_layers, rowOf(m_layers), QLatin1StringView("SCR-MODEL-07.E4"));
    connect(m_layers, &QComboBox::currentIndexChanged, this, [this] { showLayers(); });
    m_gapRow = lengthRow(m_gap, tr("Gap"), tr("gap"), {});
    m_linerRow = lengthRow(m_liner, tr("Liner"), tr("liner"), {});
    m_ribs->setRange(0, 12);
    m_ribs->setAccessibleName(tr("Ribs"));
    m_ribs->setToolTip(tr("Ribs join the liner to the wall; with none they are two pieces"));
    m_ribs->installEventFilter(this);
    m_ribsRow = rowOf(m_ribs);
    auto *ribsName = new QLabel(tr("Ribs"));
    ribsName->setBuddy(m_ribs);
    m_shellForm->addRow(ribsName, m_ribsRow);
    connect(m_ribs, &QSpinBox::valueChanged, this, edits);

    // E5: the section through the middle, with the sizes as text under it (A1).
    auto *cut = new QWidget;
    auto *cutLayout = new QVBoxLayout(cut);
    cutLayout->setContentsMargins(0, 0, 0, 0);
    cutLayout->addWidget(m_section);
    cutLayout->addWidget(m_sizes);
    m_sizes->setWordWrap(true);
    m_sizes->setObjectName(u"shellSizes"_s);
    m_section->setObjectName(u"shellSection"_s);
    m_parts.append({cut, QLatin1StringView("SCR-MODEL-07.E5")});
    m_shellForm->addRow(cut);

    // Draft. E6: the faces that lean; E7: the angle; E8: the pull direction and the button that turns it round.
    auto *clearLean = crossOf(tr("Take the faces away"));
    m_leanCount->setWordWrap(true);
    addPart(m_parts, *m_draftForm, tr("Faces"), m_leanCount, rowOf(m_leanCount, clearLean), QLatin1StringView("SCR-MODEL-07.E6"));
    connect(clearLean, &QToolButton::clicked, this, &ShellPanel::clearWanted);
    m_angle->setRange(0.1, 45);
    m_angle->setDecimals(1);
    m_angle->setSingleStep(0.5);
    m_angle->setSuffix(u"°"_s);
    m_angle->setAccessibleName(tr("Draft angle in degrees"));
    m_angle->setToolTip(tr("1° to 3° lets a part come out of a mould"));
    m_angle->installEventFilter(this);
    addPart(m_parts, *m_draftForm, tr("Angle"), m_angle, rowOf(m_angle), QLatin1StringView("SCR-MODEL-07.E7"));
    connect(m_angle, &QDoubleSpinBox::valueChanged, this, edits);
    m_pull->addItem(tr("Top plane"), u"top"_s);
    m_pull->addItem(tr("Front plane"), u"front"_s);
    m_pull->addItem(tr("Right plane"), u"right"_s);
    m_pull->addItem(tr("A face…"), QString(FACE));
    m_pull->setToolTip(tr("The way the mould comes off; the faces get smaller that way"));
    combo(m_pull, tr("Pull direction"));
    connect(m_pull, &QComboBox::currentIndexChanged, this, [this] { showPull(); });
    m_flip->setText(tr("Flip"));
    m_flip->setCheckable(true);
    m_flip->setToolTip(tr("Turn the pull direction round, as a click on the arrow does"));
    m_flip->setAccessibleName(tr("Flip the pull direction"));
    connect(m_flip, &QToolButton::clicked, this, &ShellPanel::flip);
    addPart(m_parts, *m_draftForm, tr("Pull"), m_pull, rowOf(m_pull, m_flip), QLatin1StringView("SCR-MODEL-07.E8"));

    for (auto *label : {m_problem, m_warning}) {
        label->setWordWrap(true);
        m_endForm->addRow(label);
    }
    m_problem->setObjectName(u"shellProblem"_s);
    m_warning->setObjectName(u"shellWarning"_s);

    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, QLatin1StringView("shell"));
    m_ok = buttons.ok;
    connect(buttons.ok, &QPushButton::clicked, this, &ShellPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &ShellPanel::cancelled);
    reset();
    nameParts(false);
}

void ShellPanel::changed() {
    showSizes();
    if (!m_filling)
        emit edited();
}

void ShellPanel::reset() {
    m_filling = true;
    m_wall->setFormula(u"2"_s);
    m_gap->setFormula(u"1.5"_s);
    m_liner->setFormula(u"1.2"_s);
    m_side->setCurrentIndex(0);
    m_layers->setCurrentIndex(0);
    m_ribs->setValue(4);
    m_angle->setValue(2);
    m_pull->setCurrentIndex(0);
    m_flipped = false;
    m_open.clear();
    m_leaning.clear();
    m_pullFace = {};
    showLayers();
    showFaces();
    showPull();
    m_section->cut(nullptr, {}, nullptr, {});
    m_filling = false;
    showSizes();
    refuse({});
    warn({});
    setAcceptable(true);
}

void ShellPanel::setDraft(bool draft) {
    m_draft = draft;
    m_shellFields->setVisible(!draft);
    m_draftFields->setVisible(draft);
    m_endForm->setRowVisible(m_shellFields, !draft);
    m_endForm->setRowVisible(m_draftFields, draft);
}

void ShellPanel::load(const Project &project, bool draft, const QJsonObject &settings, const QJsonObject &formulas) {
    const auto text = [&](const char *key) { return settingText(project, settings, formulas, QLatin1String(key)); };
    const auto faces = [](const QJsonValue &names) {
        QList<PickedFace> list;
        for (const auto &name : names.toArray())
            list.append({.name = name.toObject(), .number = 0});
        return list;
    };
    reset();
    setDraft(draft);
    m_filling = true;
    if (draft) {
        m_leaning = faces(settings[QLatin1String("faces")]);
        m_angle->setValue(settings[QLatin1String("angle")].toDouble(2));
        m_flipped = settings[QLatin1String("flip")].toBool();
        if (settings.contains(u"pull"_s)) {
            m_pullFace = {.name = settings[QLatin1String("pull")].toObject(), .number = 0};
            m_pull->setCurrentIndex(m_pull->findData(QString(FACE)));
        } else {
            m_pull->setCurrentIndex(std::max(0, m_pull->findData(settings[QLatin1String("plane")].toString(u"top"_s))));
        }
    } else {
        m_open = faces(settings[QLatin1String("faces")]);
        m_wall->setFormula(text("wall"));
        m_side->setCurrentIndex(std::max(0, m_side->findData(settings[QLatin1String("side")].toString(u"inside"_s))));
        m_layers->setCurrentIndex(settings[QLatin1String("layers")].toInt(1) == 2 ? 1 : 0);
        if (settings.contains(u"gap"_s))
            m_gap->setFormula(text("gap"));
        if (settings.contains(u"liner"_s))
            m_liner->setFormula(text("liner"));
        m_ribs->setValue(settings[QLatin1String("ribs")].toInt(4));
    }
    showLayers();
    showFaces();
    showPull();
    m_filling = false;
}

void ShellPanel::toggleFace(const PickedFace &face) {
    auto &faces = m_draft ? m_leaning : m_open;
    const auto same = std::find_if(faces.begin(), faces.end(), [&](const PickedFace &one) { return one.name == face.name; });
    if (same != faces.end())
        faces.erase(same);
    else
        faces.append(face);
    showFaces();
    changed();
}

void ShellPanel::clearFaces() {
    (m_draft ? m_leaning : m_open).clear();
    showFaces();
    changed();
}

void ShellPanel::showFaces() {
    m_openCount->setText(countOf(m_open.size(), tr("None: a closed hollow")));
    m_leanCount->setText(countOf(m_leaning.size(), tr("Click the faces to lean")));
}

/** Gap, liner and ribs only for two layers, which go only inwards (R-FEAT-014 C1). */
void ShellPanel::showLayers() {
    const bool two = m_layers->currentData().toInt() == 2;
    for (auto *row : {m_gapRow, m_linerRow, m_ribsRow})
        m_shellForm->setRowVisible(row, two);
    if (two)
        m_side->setCurrentIndex(0);
    m_side->setEnabled(!two);
    changed();
}

QString ShellPanel::pull() const { return m_pull->currentData().toString(); }

bool ShellPanel::picksPull() const { return pull() == FACE && m_pullFace.name.isEmpty(); }

void ShellPanel::setPullFace(const PickedFace &face) {
    m_pullFace = face;
    showPull();
    changed();
}

void ShellPanel::flip() {
    m_flipped = !m_flipped;
    showPull();
    changed();
}

void ShellPanel::showPull() {
    if (pull() != FACE)
        m_pullFace = {};
    m_pull->setItemText(m_pull->findData(QString(FACE)), m_pullFace.name.isEmpty() ? tr("A face…") : tr("Picked face"));
    m_flip->setChecked(m_flipped);
    changed();
}

void ShellPanel::showSizes() {
    if (m_draft || !m_sizes)
        return;
    QStringList sizes = m_section->callouts();
    if (m_layers->currentData().toInt() == 2 && !sizes.isEmpty())
        sizes.append(m_ribs->value() == 1 ? tr("1 rib") : tr("%1 ribs").arg(m_ribs->value()));
    m_sizes->setText(sizes.join(u" · "_s));
}

void ShellPanel::cut(const render::Body *before, const render::Body *made) {
    const QStringList names = m_layers->currentData().toInt() == 2 ? QStringList{tr("Wall"), tr("Gap"), tr("Liner")} : QStringList{tr("Wall")};
    std::vector<std::uint32_t> opened;
    for (const auto &face : m_open)
        opened.push_back(face.number);
    m_section->cut(before, opened, made, names);
    showSizes();
}

QString ShellPanel::sizesText() const { return m_sizes->text(); }

bool ShellPanel::read() {
    for (auto *field : {m_wall, m_gap, m_liner})
        if (field->isVisibleTo(this) && field->isEdited() && !field->enter()) {
            field->line()->setFocus();
            return false;
        }
    return true;
}

QJsonObject ShellPanel::arguments() const {
    QJsonObject args;
    QList<NewParameter> create;
    const auto put = [&](const char *name, const ValueField &field) {
        args.insert(QLatin1String(name), field.liveFormula());
        create.append(field.create());
    };
    QJsonArray names;
    for (const auto &face : faces())
        names.append(face.name);
    if (m_draft) {
        args.insert(u"faces"_s, names);
        args.insert(u"angle"_s, m_angle->value());
        if (pull() == FACE)
            args.insert(u"pull"_s, m_pullFace.name);
        else
            args.insert(u"plane"_s, pull());
        if (m_flipped)
            args.insert(u"flip"_s, true);
        return args;
    }
    if (!names.isEmpty())
        args.insert(u"faces"_s, names);
    put("wall", *m_wall);
    if (m_side->currentData().toString() != u"inside"_s)
        args.insert(u"side"_s, m_side->currentData().toString());
    if (m_layers->currentData().toInt() == 2) {
        args.insert(u"layers"_s, 2);
        put("gap", *m_gap);
        put("liner", *m_liner);
        args.insert(u"ribs"_s, m_ribs->value());
    }
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

void ShellPanel::refuse(const QString &reason) { showProblem(*m_problem, *this, *m_endForm, reason); }

QString ShellPanel::problem() const { return m_problem->text(); }

void ShellPanel::warn(const QString &words) {
    m_warning->setText(words);
    QPalette palette = m_warning->palette();
    palette.setColor(QPalette::WindowText, checkColour(this->palette()));
    m_warning->setPalette(palette);
    m_endForm->setRowVisible(m_warning, !words.isEmpty());
}

QString ShellPanel::warning() const { return m_warning->text(); }

void ShellPanel::setAcceptable(bool acceptable) { m_ok->setEnabled(acceptable); }

bool ShellPanel::isAcceptable() const { return m_ok->isEnabled(); }

void ShellPanel::enter() {
    if (m_draft) {
        m_angle->setFocus(Qt::OtherFocusReason);
        m_angle->selectAll();
        return;
    }
    m_wall->line()->setFocus(Qt::OtherFocusReason);
    m_wall->line()->selectAll();
}

void ShellPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter adds the step, in a list as in a field. */
bool ShellPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
