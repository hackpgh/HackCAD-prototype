#include "edge_profile_panel.h"

#include "operation_panel_parts.h"
#include "parameters.h"
#include "step_edit.h"
#include "theme.h"
#include "value_field.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

/** The operations of E3 in the order of the buttons, Cut first. */
constexpr std::array OPERATIONS{QLatin1StringView("cut"), QLatin1StringView("join"), QLatin1StringView("new_body")};

} // namespace

EdgeProfilePanel::EdgeProfilePanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_profile(new QComboBox), m_fit(new QComboBox), m_operation(new QButtonGroup(this)),
      m_upsideDown(new QPushButton(tr("Upside down"))), m_otherSide(new QPushButton(tr("Other side"))),
      m_inset(new ValueField(project, u"length"_s)), m_edgeCount(new QLabel), m_problem(new QLabel), m_warning(new QLabel) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    const auto edits = [this] { changed(); };

    // E1: the sketch of the profile.
    m_profile->setAccessibleName(tr("Profile sketch"));
    m_profile->setPlaceholderText(tr("Pick a sketch"));
    m_profile->setToolTip(tr("A closed sketch: across the edge it runs into the face, up along the other face"));
    m_profile->installEventFilter(this);
    addPart(m_parts, *m_form, tr("Profile"), m_profile, rowOf(m_profile), QLatin1StringView("SCR-MODEL-12.E1"));
    connect(m_profile, &QComboBox::currentIndexChanged, this, edits);

    // E2: the edges, a tangent chain at a time, and the cross that takes them away.
    auto *clear = crossOf(tr("Take the edges away"));
    m_edgeCount->setWordWrap(true);
    addPart(m_parts, *m_form, tr("Edges"), m_edgeCount, rowOf(m_edgeCount, clear), QLatin1StringView("SCR-MODEL-12.E2"));
    connect(clear, &QToolButton::clicked, this, &EdgeProfilePanel::clearWanted);

    // E3: Cut, Join or New body, side by side as one choice.
    auto *operations = new QWidget;
    auto *row = new QHBoxLayout(operations);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    const std::array names{tr("Cut"), tr("Join"), tr("New body")};
    for (std::size_t i = 0; i < OPERATIONS.size(); ++i) {
        auto *button = new QToolButton;
        button->setText(names[i]);
        button->setCheckable(true);
        button->setAccessibleName(tr("Operation: %1").arg(names[i]));
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_operation->addButton(button, int(i));
        row->addWidget(button);
    }
    m_operation->setExclusive(true);
    m_operation->button(0)->setToolTip(tr("Takes the profile away from the body, as a router bit does"));
    m_operation->button(1)->setToolTip(tr("Adds the profile to the body, as a lip"));
    m_operation->button(2)->setToolTip(tr("Makes the profile a body of its own, as a foot that matches a lip"));
    addPart(m_parts, *m_form, tr("Operation"), m_operation->button(0), operations, QLatin1StringView("SCR-MODEL-12.E3"));
    connect(m_operation, &QButtonGroup::idClicked, this, edits);

    // E4: the fit, whose gap makes a cut larger and what goes in smaller.
    m_fit->addItem(tr("None"), u"none"_s);
    for (const auto &[fit, label] : {std::pair{"clearance", tr("Clearance · Falls in freely")}, std::pair{"running", tr("Running · Turns or slides")},
                                     std::pair{"slip", tr("Slip · Slides in by hand")}, std::pair{"press", tr("Press · Pressed in, holds")}})
        m_fit->addItem(label, QString::fromLatin1(fit));
    m_fit->setAccessibleName(tr("Fit"));
    m_fit->setToolTip(tr("The gap of the fit makes a cut larger and a lip smaller, so that the parts go together"));
    m_fit->installEventFilter(this);
    addPart(m_parts, *m_form, tr("Fit"), m_fit, rowOf(m_fit), QLatin1StringView("SCR-MODEL-12.E4"));
    connect(m_fit, &QComboBox::currentIndexChanged, this, edits);

    // E5: the profile turned over, with names (A1).
    auto *turns = new QWidget;
    auto *turnRow = new QHBoxLayout(turns);
    turnRow->setContentsMargins(0, 0, 0, 0);
    for (auto *button : {m_upsideDown, m_otherSide}) {
        button->setCheckable(true);
        button->setAutoDefault(false);
        turnRow->addWidget(button);
        connect(button, &QPushButton::toggled, this, edits);
    }
    turnRow->addStretch();
    m_upsideDown->setToolTip(tr("Turns the profile over, so that it points away from the other face"));
    m_otherSide->setToolTip(tr("Puts the profile on the outside of the face, rather than into it"));
    m_upsideDown->setAccessibleName(tr("Upside down"));
    m_otherSide->setAccessibleName(tr("Other side"));
    addPart(m_parts, *m_form, tr("Turn"), m_upsideDown, turns, QLatin1StringView("SCR-MODEL-12.E5"));

    // E6: the inset, which moves the profile away from the edge.
    m_inset->setLabel(tr("inset"));
    m_inset->line()->setAccessibleName(tr("Inset"));
    m_inset->setToolTip(tr("Moves the profile away from the edge; below 0 the other way"));
    connect(m_inset, &ValueField::entered, this, &EdgeProfilePanel::accepted);
    connect(m_inset->line(), &QLineEdit::textEdited, this, edits);
    addPart(m_parts, *m_form, tr("Inset"), m_inset->line(), rowOf(m_inset), QLatin1StringView("SCR-MODEL-12.E6"));

    for (auto *label : {m_problem, m_warning}) {
        label->setWordWrap(true);
        m_form->addRow(label);
    }
    m_problem->setObjectName(u"edgeProfileProblem"_s);
    m_warning->setObjectName(u"edgeProfileWarning"_s);

    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, QLatin1StringView("edgeProfile"));
    m_ok = buttons.ok;
    connect(buttons.ok, &QPushButton::clicked, this, &EdgeProfilePanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &EdgeProfilePanel::cancelled);
    reset();
    nameParts(false);
}

void EdgeProfilePanel::changed() {
    if (!m_filling)
        emit edited();
}

void EdgeProfilePanel::reset() {
    m_filling = true;
    m_profile->setCurrentIndex(-1);
    m_edges.clear();
    m_operation->button(0)->setChecked(true);
    m_fit->setCurrentIndex(0);
    m_upsideDown->setChecked(false);
    m_otherSide->setChecked(false);
    m_inset->setFormula(u"0"_s);
    showEdges();
    m_filling = false;
    refuse({});
    warn({});
    setAcceptable(true);
}

void EdgeProfilePanel::setSketches(const QList<std::pair<QString, QString>> &sketches) {
    const QString chosen = sketch();
    const bool filling = std::exchange(m_filling, true);
    m_profile->clear();
    for (const auto &[id, name] : sketches)
        m_profile->addItem(name, id);
    m_profile->setCurrentIndex(m_profile->findData(chosen));
    m_filling = filling;
    if (sketch() != chosen)
        changed();
}

void EdgeProfilePanel::load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas) {
    reset();
    m_filling = true;
    setSketch(settings[QLatin1String("sketch")].toString());
    for (const auto &name : settings[QLatin1String("edges")].toArray())
        m_edges.append({.name = name.toObject(), .number = 0});
    setOperation(settings[QLatin1String("operation")].toString(u"new_body"_s));
    setFit(settings[QLatin1String("fit")].toString(u"none"_s));
    m_upsideDown->setChecked(settings[QLatin1String("upsideDown")].toBool());
    m_otherSide->setChecked(settings[QLatin1String("otherSide")].toBool());
    if (settings.contains(u"inset"_s))
        m_inset->setFormula(settingText(project, settings, formulas, u"inset"_s));
    showEdges();
    m_filling = false;
}

QString EdgeProfilePanel::sketch() const { return m_profile->currentData().toString(); }

void EdgeProfilePanel::setSketch(const QString &sketch) {
    const int at = m_profile->findData(sketch);
    if (at < 0 && !sketch.isEmpty()) { // a sketch of a step opened again that the list does not have yet
        m_profile->addItem(sketch, sketch);
        m_profile->setCurrentIndex(m_profile->count() - 1);
        return;
    }
    m_profile->setCurrentIndex(at);
}

void EdgeProfilePanel::addEdges(const QList<PickedEdge> &edges) {
    for (const auto &edge : edges)
        if (std::none_of(m_edges.begin(), m_edges.end(), [&](const PickedEdge &one) { return one.name == edge.name; }))
            m_edges.append(edge);
    showEdges();
    changed();
}

void EdgeProfilePanel::removeEdges(const QList<PickedEdge> &edges) {
    m_edges.removeIf([&](const PickedEdge &one) {
        return std::any_of(edges.begin(), edges.end(), [&](const PickedEdge &edge) { return edge.name == one.name; });
    });
    showEdges();
    changed();
}

bool EdgeProfilePanel::hasEdge(std::uint32_t number) const {
    return number != 0 && std::any_of(m_edges.begin(), m_edges.end(), [&](const PickedEdge &one) { return one.number == number; });
}

void EdgeProfilePanel::clearEdges() {
    m_edges.clear();
    showEdges();
    changed();
}

QString EdgeProfilePanel::edgeText() const { return m_edgeCount->text(); }

void EdgeProfilePanel::showEdges() {
    const auto count = m_edges.size();
    m_edgeCount->setText(count == 0 ? tr("Click the edges to run along") : count == 1 ? tr("1 edge") : tr("%1 edges").arg(count));
}

QString EdgeProfilePanel::operation() const {
    const int id = m_operation->checkedId();
    return id < 0 ? u"cut"_s : QString(OPERATIONS[std::size_t(id)]);
}

void EdgeProfilePanel::setOperation(const QString &operation) {
    for (std::size_t i = 0; i < OPERATIONS.size(); ++i)
        if (OPERATIONS[i] == operation)
            m_operation->button(int(i))->setChecked(true);
    changed();
}

QAbstractButton &EdgeProfilePanel::operationButton(const QString &operation) const {
    for (std::size_t i = 0; i < OPERATIONS.size(); ++i)
        if (OPERATIONS[i] == operation)
            return *m_operation->button(int(i));
    return *m_operation->button(0);
}

QString EdgeProfilePanel::fit() const { return m_fit->currentData().toString(); }

void EdgeProfilePanel::setFit(const QString &fit) { m_fit->setCurrentIndex(std::max(0, m_fit->findData(fit))); }

bool EdgeProfilePanel::isUpsideDown() const { return m_upsideDown->isChecked(); }

bool EdgeProfilePanel::isOtherSide() const { return m_otherSide->isChecked(); }

bool EdgeProfilePanel::read() {
    if (m_inset->isEdited() && !m_inset->enter()) {
        m_inset->line()->setFocus();
        return false;
    }
    return true;
}

QJsonObject EdgeProfilePanel::arguments() const {
    QJsonArray names;
    for (const auto &edge : m_edges)
        names.append(edge.name);
    QJsonObject args{{u"sketch"_s, sketch()}, {u"edges"_s, names}, {u"operation"_s, operation()}};
    if (fit() != u"none"_s)
        args.insert(u"fit"_s, fit());
    if (isUpsideDown())
        args.insert(u"upsideDown"_s, true);
    if (isOtherSide())
        args.insert(u"otherSide"_s, true);
    const QString inset = m_inset->liveFormula();
    if (!inset.isEmpty() && inset != u"0"_s)
        args.insert(u"inset"_s, inset);
    if (!m_inset->create().isEmpty())
        args.insert(u"create"_s, createArgument(m_inset->create()));
    return args;
}

void EdgeProfilePanel::refuse(const QString &reason) { showProblem(*m_problem, *this, *m_form, reason); }

QString EdgeProfilePanel::problem() const { return m_problem->text(); }

void EdgeProfilePanel::warn(const QString &words) {
    m_warning->setText(words);
    QPalette palette = m_warning->palette();
    palette.setColor(QPalette::WindowText, checkColour(this->palette()));
    m_warning->setPalette(palette);
    m_form->setRowVisible(m_warning, !words.isEmpty());
}

QString EdgeProfilePanel::warning() const { return m_warning->text(); }

void EdgeProfilePanel::setAcceptable(bool acceptable) { m_ok->setEnabled(acceptable); }

bool EdgeProfilePanel::isAcceptable() const { return m_ok->isEnabled(); }

void EdgeProfilePanel::enter() {
    if (sketch().isEmpty()) {
        m_profile->setFocus(Qt::OtherFocusReason);
        return;
    }
    m_inset->line()->setFocus(Qt::OtherFocusReason);
    m_inset->line()->selectAll();
}

void EdgeProfilePanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter adds the step, in a list as in a field. */
bool EdgeProfilePanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
