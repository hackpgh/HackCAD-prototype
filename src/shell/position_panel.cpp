#include "position_panel.h"

#include "choice_button.h"
#include "flow_layout.h"
#include "interface_scale.h"
#include "position_rows.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_glyphs.h"
#include "theme.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIconEngine>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int GLYPH = 18; ///< The square in which the sign of a rule is drawn.

/** The sign of a rule of a sketch, as it is there, in the ink of a button. */
class RuleIcon : public QIconEngine {
public:
    RuleIcon(QString rule, QWidget &on) : m_rule(std::move(rule)), m_on(on) {}

    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->translate(rect.topLeft());
        painter->scale(double(rect.width()) / GLYPH, double(rect.height()) / GLYPH);
        const auto ink = m_on.palette().color(mode == QIcon::Disabled ? QPalette::Disabled : QPalette::Active, QPalette::ButtonText);
        painter->setPen(QPen(ink, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        drawRule(*painter, m_rule);
        painter->restore();
    }
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override {
        QPixmap image(size);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        paint(&painter, QRect({}, size), mode, state);
        return image;
    }
    QIconEngine *clone() const override { return new RuleIcon(*this); }

private:
    QString m_rule;
    QWidget &m_on;
};

/** Which sign of the sketches stands for a kind. */
QString signOf(const QString &kind) {
    const QHash<QString, QString> signs{{u"centre"_s, u"midpoint"_s},   {u"concentric"_s, u"concentric"_s}, {u"align"_s, u"horizontal"_s}, {u"spacing"_s, u"equal"_s},
                                        {u"symmetric"_s, u"symmetric"_s}, {u"angle"_s, u"perpendicular"_s},   {u"lock"_s, u"lock"_s}};
    return signs.value(kind, u"distance"_s);
}

} // namespace

const QStringList &PositionPanel::kinds() {
    static const QStringList all{u"centre"_s, u"concentric"_s, u"distance"_s, u"align"_s, u"spacing"_s, u"symmetric"_s, u"angle"_s, u"lock"_s};
    return all;
}

QString PositionPanel::nameOf(const QString &kind) {
    const QHash<QString, QString> names{{u"centre"_s, tr("Centre on")},     {u"concentric"_s, tr("Concentric")}, {u"distance"_s, tr("Distance")},
                                        {u"align"_s, tr("Align")},          {u"spacing"_s, tr("Equal spacing")}, {u"symmetric"_s, tr("Symmetric")},
                                        {u"angle"_s, tr("Angle")},          {u"lock"_s, tr("Lock position")}};
    return names.value(kind);
}

QString PositionPanel::needOf(const QString &kind) {
    const QHash<QString, QString> needs{{u"centre"_s, tr("the part, then the part, face or opening to put it in the middle of")},
                                        {u"concentric"_s, tr("something round on the part, then something round on another one")},
                                        {u"distance"_s, tr("the part or an edge of it, then the part, face or edge to measure from")},
                                        {u"align"_s, tr("the part, then the one to line it up with")},
                                        {u"spacing"_s, tr("two parts or more that stand in a row")},
                                        {u"symmetric"_s, tr("the part, the one that it mirrors, then the part or edge in the middle")},
                                        {u"angle"_s, tr("the part or an edge of it, then what it is turned from")},
                                        {u"lock"_s, tr("one part")}};
    return needs.value(kind);
}

bool PositionPanel::hasValue(const QString &kind) { return kind == "distance"_L1 || kind == "spacing"_L1 || kind == "angle"_L1; }

PositionPanel::PositionPanel(Project &project, QWidget *parent)
    : AssemblyToolPanel(parent), m_title(headingOf(tr("Position"))), m_nothing(new QLabel(tr("Select a part to position"))), m_problem(new QLabel), m_warning(new QLabel),
      m_picks(new QWidget), m_list(new QWidget), m_pickRows(new QVBoxLayout(m_picks)), m_wayGroup(new QButtonGroup(this)), m_all(new QPushButton(tr("Show all"))),
      m_needs(new WrappedLabel), m_state(new WrappedLabel), m_length(new ValueField(project)), m_angle(new ValueField(project, u"angle"_s)), m_rows(new PositionRows),
      m_rules(headingOf(tr("Constraints"))) {
    auto *layout = panelLayout(*this);
    m_title->setObjectName(u"positionTitle"_s);
    m_title->setWordWrap(true);
    m_title->setTextFormat(Qt::PlainText);
    layout->addWidget(m_title);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);

    m_nothing->setObjectName(u"positionNothing"_s); // S1
    m_nothing->setWordWrap(true);
    m_form->addRow(m_nothing);
    m_pickRows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_pickRows, 2);
    m_form->addRow(m_picks);
    m_kinds = makeKinds();
    m_form->addRow(m_kinds);

    m_waysRow = makeWays();
    m_form->addRow(m_waysRow);
    m_length->setObjectName(u"positionLength"_s);
    m_angle->setObjectName(u"positionAngle"_s);
    for (auto *field : {m_length, m_angle}) {
        field->setAsking(false); // a new name is made in the table of parameters
        field->line()->installEventFilter(this);
        connect(field, &ValueField::formulaChanged, this, &PositionPanel::edited);
        connect(field->line(), &QLineEdit::textEdited, this, &PositionPanel::edited);
    }
    m_length->setLabel(tr("Distance"));
    m_angle->setLabel(tr("Angle"));
    m_value = new QWidget;
    m_values = formOf(*m_value);
    for (auto *field : {m_length, m_angle}) {
        auto *name = new QLabel(field == m_length ? tr("Distance") : tr("Angle"));
        name->setBuddy(field->line());
        m_values->addRow(name, field);
    }
    nameScreenPart(*m_value, "SCR-ASM-04.E2"_L1, tr("Value"));
    m_parts.append({m_value, "SCR-ASM-04.E2"_L1});
    m_form->addRow(m_value);

    auto *rows = new QVBoxLayout(m_list);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    rows->addWidget(m_rules);
    rows->addWidget(m_rows);
    nameScreenPart(*m_list, "SCR-ASM-04.E3"_L1, tr("Constraints"));
    m_parts.append({m_list, "SCR-ASM-04.E3"_L1});
    m_form->addRow(m_list);
    m_state->keepAllLines();
    nameScreenPart(*m_state, "SCR-ASM-04.E4"_L1, tr("State"));
    showsWordsFrom(*m_state, WordsFrom::core);
    m_parts.append({m_state, "SCR-ASM-04.E4"_L1});
    m_form->addRow(m_state);
    addScrolled(*layout, fields);

    m_foot = addFoot(*layout);
    m_problem->setObjectName(u"positionProblem"_s);
    m_warning->setObjectName(u"positionWarning"_s);
    for (auto *label : {m_problem, m_warning}) {
        showsWordsFrom(*label, WordsFrom::core);
        label->setWordWrap(true);
        m_foot->addRow(label);
    }
    const auto buttons = addOkCancel(*layout, "position"_L1);
    m_ok = buttons.ok;
    m_cancel = buttons.cancel;
    attachStatus(*this, *m_foot, *m_problem, m_warning, *m_ok);
    connect(m_ok, &QPushButton::clicked, this, &PositionPanel::accepted);
    connect(m_cancel, &QPushButton::clicked, this, [this] {
        if (m_now.kind.isEmpty())
            emit cancelled();
        else
            emit backWanted();
    });
    refuse({});
    warn({});
    show(PositionShown{});
    nameParts(false);
}

/** E1: a button for each kind, then what to select for those that do not fit. */
QWidget *PositionPanel::makeKinds() {
    auto *all = new QWidget;
    auto *lines = new QVBoxLayout(all);
    lines->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lines, 4);
    auto *buttons = new QWidget;
    auto *flow = new FlowLayout(buttons);
    for (const auto &kind : kinds()) {
        auto *button = m_buttons[kind] = new ChoiceButton(nameOf(kind));
        button->setObjectName(u"position-kind-"_s + kind);
        button->setCheckable(true);
        button->setAutoDefault(false);
        button->setIcon(QIcon(new RuleIcon(signOf(kind), *button)));
        button->setToolTip(tr("%1\nSelect %2", "the name of a rule, and what to select for it").arg(nameOf(kind), needOf(kind)));
        connect(button, &QPushButton::clicked, this, [this, kind] {
            showKinds(); // it stays down only while the rule is made
            emit kindWanted(kind);
        });
        flow->addWidget(button);
    }
    m_all->setObjectName(u"positionAll"_s);
    m_all->setCheckable(true);
    m_all->setAutoDefault(false);
    m_all->setToolTip(tr("Shows the other ones too, with what to select for them"));
    connect(m_all, &QPushButton::toggled, this, [this](bool isOn) {
        m_showsAll = isOn;
        showKinds();
    });
    flow->addWidget(m_all);
    lines->addWidget(buttons);
    m_needs->setObjectName(u"positionNeeds"_s);
    m_needs->keepAllLines();
    lines->addWidget(m_needs);
    nameScreenPart(*all, "SCR-ASM-04.E1"_L1, tr("Kinds of constraints"));
    m_parts.append({all, "SCR-ASM-04.E1"_L1});
    return all;
}

/** The direction in which a rule measures or lines up. */
QWidget *PositionPanel::makeWays() {
    auto *all = new QWidget;
    all->setObjectName(u"positionWays"_s);
    all->setAccessibleName(tr("Direction"));
    auto *flow = new FlowLayout(all);
    for (const auto &way : {u"x"_s, u"y"_s, u"straight"_s}) {
        auto *button = m_ways[way] = new ChoiceButton({});
        button->setObjectName(u"position-way-"_s + way);
        button->setCheckable(true);
        button->setAutoDefault(false);
        m_wayGroup->addButton(button);
        connect(button, &QPushButton::clicked, this, [this, way] { emit alongWanted(way); });
        flow->addWidget(button);
    }
    m_ways[u"straight"_s]->setText(tr("Straight"));
    m_ways[u"straight"_s]->setToolTip(tr("Measures the shortest way from one to the other"));
    return all;
}

void PositionPanel::enter() {
    for (const auto &kind : kinds())
        if (const auto *button = m_buttons[kind]; button->isEnabled() && !button->isHidden())
            return m_buttons[kind]->setFocus();
    m_all->setFocus();
}

ValueField *PositionPanel::field() const { return m_now.kind == "angle"_L1 ? m_angle : m_length; }

void PositionPanel::setFormula(const QString &formula, bool begun) {
    field()->setFormula(formula);
    if (!begun)
        return;
    field()->line()->setFocus();
    field()->line()->selectAll();
}

QString PositionPanel::liveFormula() const { return field()->line()->text().trimmed().isEmpty() ? QString() : field()->liveFormula(); }

bool PositionPanel::readValue() { return !hasValue(m_now.kind) || field()->enter(false); }

void PositionPanel::show(const PositionShown &shown) {
    const bool isOther = shown.picks != m_now.picks;
    m_now = shown;
    m_title->setText(shown.part.isEmpty() ? tr("Position") : tr("Position · %1", "the panel, and the part that it is about").arg(shown.part));
    m_form->setRowVisible(m_nothing, shown.picks.isEmpty());
    m_form->setRowVisible(m_picks, !shown.picks.isEmpty());
    if (isOther || m_pickRows->isEmpty())
        showPicks(shown.picks);
    showKinds();

    const bool isMade = !shown.kind.isEmpty();
    m_form->setRowVisible(m_waysRow, !shown.along.isEmpty());
    const bool isAlign = shown.kind == "align"_L1;
    m_ways[u"x"_s]->setText(isAlign ? tr("Level") : tr("Across"));
    m_ways[u"x"_s]->setToolTip(isAlign ? tr("Side by side, at the same height") : tr("Measures left and right only"));
    m_ways[u"y"_s]->setText(isAlign ? tr("One above the other") : tr("Up and down"));
    m_ways[u"y"_s]->setToolTip(isAlign ? tr("At the same place from left to right") : tr("Measures up and down only"));
    m_ways[u"straight"_s]->setHidden(isAlign);
    if (auto *button = m_ways.value(shown.along))
        button->setChecked(true);
    const bool isTurn = shown.kind == "angle"_L1;
    m_form->setRowVisible(m_value, isMade && hasValue(shown.kind));
    m_values->setRowVisible(m_length, !isTurn);
    m_values->setRowVisible(m_angle, isTurn);
    m_length->setMayBeEmpty(shown.kind == "spacing"_L1);
    m_length->line()->setPlaceholderText(shown.kind == "spacing"_L1 && shown.picks.size() > 2 ? tr("evenly spread") : QString());

    m_rows->show(shown.rules);
    m_form->setRowVisible(m_list, !shown.rules.isEmpty());
    m_form->setRowVisible(m_state, !shown.state.isEmpty());
    m_state->showText(shown.isPlaced ? tr("✓ %1", "a part is placed").arg(shown.state) : shown.state);
    m_state->setAccessibleName(shown.state);

    m_ok->setVisible(isMade);
    m_ok->setText(shown.isEdit ? tr("Change") : tr("Add"));
    m_cancel->setText(isMade ? tr("Cancel") : tr("Close"));
}

/** A row for each pick with a cross that drops it. */
void PositionPanel::showPicks(const QStringList &picks) {
    while (auto *item = m_pickRows->takeAt(0)) {
        if (auto *old = item->widget()) {
            old->hide();
            for (auto *child : old->findChildren<QWidget *>())
                child->setObjectName({});
            old->deleteLater();
        }
        delete item;
    }
    for (qsizetype i = 0; i < picks.size(); ++i) {
        auto *row = new QWidget;
        auto *beside = new QHBoxLayout(row);
        beside->setContentsMargins(0, 0, 0, 0);
        auto *words = new WrappedLabel;
        words->setObjectName(u"positionPick-"_s + QString::number(i));
        words->keepAllLines();
        showsWordsFrom(*words, WordsFrom::core);
        words->showText(picks[i]);
        beside->addWidget(words, 1);
        auto *cross = crossOf(tr("Take %1 away", "from what is picked").arg(picks[i]));
        cross->setObjectName(u"positionDrop-"_s + QString::number(i));
        connect(cross, &QToolButton::clicked, this, [this, i] { emit pickDropped(int(i)); });
        beside->addWidget(cross, 0, Qt::AlignTop);
        m_pickRows->addWidget(row);
    }
}

void PositionPanel::showKinds() {
    const bool isMade = !m_now.kind.isEmpty();
    QStringList needs;
    int missing = 0;
    for (const auto &kind : kinds()) {
        auto *button = m_buttons[kind];
        const bool fits = m_now.fitting.contains(kind);
        missing += !fits;
        button->setVisible(kind == m_now.kind || (!isMade && (fits || m_showsAll)));
        button->setEnabled(fits || kind == m_now.kind);
        button->setChecked(kind == m_now.kind);
        if (!fits)
            needs << tr("%1: select %2", "the name of a rule, and what to select for it").arg(nameOf(kind), needOf(kind));
    }
    m_all->setVisible(!isMade && missing > 0);
    m_needs->showText(!isMade && m_showsAll ? needs.join(QChar(QChar::LineSeparator)) : QString());
}

bool PositionPanel::eventFilter(QObject *watched, QEvent *event) {
    if (!isEnter(watched, event))
        return ToolPanel::eventFilter(watched, event);
    emit accepted();
    return true;
}
