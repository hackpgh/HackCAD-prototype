#include "polygon_panel.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "sketch_rules.h"
#include "translations.h"
#include "value_field.h"

#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr int FEWEST = 3;  ///< Sides of a polygon (R-SKT-052 C7).
constexpr int MOST = 64;

/** The number that was typed, when it is whole; nothing otherwise. Both the member's way of writing numbers and the plain one are read. */
std::optional<int> wholeNumber(const QString &text) {
    bool isRead = false;
    double number = QLocale().toDouble(text.trimmed(), &isRead);
    if (!isRead)
        number = QLocale::c().toDouble(text.trimmed(), &isRead);
    if (!isRead || !std::isfinite(number) || number != std::floor(number) || std::abs(number) > 1e6)
        return std::nullopt;
    return int(number);
}

} // namespace

PolygonPanel::PolygonPanel(Project &project, SketchRules &rules, QWidget *parent)
    : QWidget(parent), m_project(project), m_rules(rules), m_sides(new QLineEdit), m_width(new ValueField(project, u"length"_s)),
      m_angle(new ValueField(project, u"angle"_s)), m_turn(new QToolButton), m_held(new QLabel), m_message(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-02.E8"), tr("Polygon"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    auto *title = new QLabel(tr("Polygon"));
    auto bold = title->font();
    bold.setBold(true);
    title->setFont(bold);
    title->setObjectName(u"polygonTitle"_s);
    layout->addWidget(title);

    auto *fields = new QGridLayout;
    setScaledSpacing(*fields, 4);
    auto *sidesLabel = new QLabel(tr("Sides"));
    sidesLabel->setBuddy(m_sides);
    fields->addWidget(sidesLabel, 0, 0);
    auto *count = new QHBoxLayout;
    setScaledSpacing(*count, 2);
    m_sides->setObjectName(u"polygonSides"_s);
    m_sides->setAccessibleName(tr("Number of sides"));
    m_sides->setToolTip(tr("From %1 to %2; Up and Down make it one more or one less").arg(FEWEST).arg(MOST));
    m_sides->installEventFilter(this);
    count->addWidget(m_sides, 1);
    const auto button = [&](const QString &text, const char *name, const QString &spoken, const QKeySequence &key, int by) {
        auto *made = new QToolButton;
        made->setText(text);
        made->setObjectName(QLatin1StringView(name));
        made->setAccessibleName(spoken);
        made->setToolTip(tr("%1 (%2)").arg(spoken, key.toString(QKeySequence::NativeText)));
        made->setFocusPolicy(Qt::NoFocus); // the field keeps the focus: Up and Down do the same (R-SKT-052 C8)
        connect(made, &QToolButton::clicked, this, [this, by] { step(by); });
        count->addWidget(made);
    };
    button(QStringLiteral("−"), "countLess", tr("One side less"), QKeySequence(Qt::Key_Down), -1);
    button(QStringLiteral("+"), "countMore", tr("One side more"), QKeySequence(Qt::Key_Up), 1);
    fields->addLayout(count, 0, 1);
    auto *widthLabel = new QLabel(tr("Width"));
    widthLabel->setBuddy(m_width->line());
    fields->addWidget(widthLabel, 1, 0);
    m_width->setObjectName(u"polygonWidth"_s);
    m_width->setLabel(tr("width of the polygon, corner to corner"));
    m_width->setToolTip(tr("From corner to corner: a number, a parameter or a formula"));
    fields->addWidget(m_width, 1, 1);
    auto *angleLabel = new QLabel(tr("Angle"));
    angleLabel->setBuddy(m_angle->line());
    fields->addWidget(angleLabel, 2, 0);
    auto *angle = new QHBoxLayout;
    setScaledSpacing(*angle, 2);
    m_angle->setObjectName(u"polygonAngle"_s);
    m_angle->setLabel(tr("angle of the polygon"));
    m_angle->setToolTip(tr("Where its first corner is around the centre, from the x axis: a number, a parameter or a formula"));
    angle->addWidget(m_angle, 1);
    m_turn->setObjectName(u"polygonTurn"_s);
    m_turn->setText(tr("Turn"));
    m_turn->setAccessibleName(tr("Turn the polygon"));
    m_turn->setToolTip(tr("Turns it by half the angle between two corners: from corner up to flat side up"));
    m_turn->setFocusPolicy(Qt::TabFocus); // by keyboard too; a click leaves the focus where it is
    angle->addWidget(m_turn, 0, Qt::AlignTop);
    fields->addLayout(angle, 2, 1);
    fields->setColumnStretch(1, 1);
    layout->addLayout(fields);

    m_held->setObjectName(u"polygonHeld"_s);
    m_held->setWordWrap(true);
    showsWordsFrom(*m_held, WordsFrom::core);
    m_held->hide();
    layout->addWidget(m_held);

    m_message->setObjectName(u"polygonMessage"_s);
    m_message->setWordWrap(true);
    m_message->hide();
    layout->addWidget(m_message);

    connect(m_sides, &QLineEdit::editingFinished, this, &PolygonPanel::enterSides);
    connect(m_width, &ValueField::formulaChanged, this, &PolygonPanel::changeWidth);
    connect(m_angle, &ValueField::formulaChanged, this, &PolygonPanel::changeAngle);
    connect(m_angle, &ValueField::entered, this, &PolygonPanel::holdAngle);
    connect(m_turn, &QToolButton::clicked, this, &PolygonPanel::turn);
    connect(&m_project, &Project::changed, this, [this] {
        if (!m_sketch.isEmpty())
            read();
    });
    hide();
}

void PolygonPanel::select(const QString &sketch, const QStringList &entities, bool toolOn) {
    const auto wanted = toolOn ? QStringList() : entities;
    if (sketch != m_sketch || wanted != m_entities)
        say({}); // what the last change said stays until the selection changes (S6)
    m_sketch = sketch;
    m_entities = wanted;
    read();
}

/** The polygon that all of some entities of the open sketch belong to. */
std::optional<QJsonObject> PolygonPanel::polygonOf(const QStringList &entities) const {
    if (m_sketch.isEmpty() || entities.isEmpty())
        return std::nullopt;
    const QJsonObject args{{u"feature"_s, m_sketch}, {u"entities"_s, QJsonArray::fromStringList(entities)}};
    const auto text = m_project.query(u"sketch_polygon"_s, QJsonDocument(args).toJson(QJsonDocument::Compact));
    auto view = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    return view.contains(u"sides"_s) ? std::optional(std::move(view)) : std::nullopt;
}

/** Shows what the project has now, or hides the section. */
void PolygonPanel::read() {
    const auto found = polygonOf(m_entities);
    if (!found) {
        m_circle.clear();
        m_count = 0;
        hide();
        return;
    }
    m_circle = (*found)[u"circle"_s].toString();
    m_rule = (*found)[u"rule"_s].toString();
    m_count = (*found)[u"sides"_s].toInt();
    if (!m_sides->hasFocus() || !m_sides->isModified())
        m_sides->setText(QLocale().toString(m_count));
    m_sides->setModified(false);
    const auto formula = m_rule.isEmpty() ? m_project.show((*found)[u"width"_s].toDouble()).text : (*found)[u"formula"_s].toString();
    if (formula != m_formula || !m_width->isEdited()) {
        m_formula = formula;
        m_width->setFormula(formula);
    }
    m_angleRule = (*found)[u"angleRule"_s].toString();
    const auto angle = (*found)[u"angleFormula"_s].toString();
    if (angle != m_angleFormula || !m_angle->isEdited()) {
        m_angleFormula = angle;
        m_angle->setFormula(angle);
    }
    const auto held = (*found)[u"heldBy"_s].toString();
    m_angle->setEnabled(held.isEmpty()); // S8
    m_turn->setEnabled(held.isEmpty());
    m_held->setText(held.isEmpty() ? QString() : tr("Held by: %1").arg(held));
    m_held->setVisible(!held.isEmpty());
    show();
}

/** Enter in the Sides field, or the field lost the focus. */
void PolygonPanel::enterSides() {
    if (m_busy || m_circle.isEmpty())
        return;
    const auto typed = m_sides->text();
    if (typed.trimmed() == QLocale().toString(m_count) || typed.trimmed() == QString::number(m_count))
        return;
    const auto sides = wholeNumber(typed);
    if (!sides || *sides < FEWEST || *sides > MOST) {
        m_sides->setText(QLocale().toString(m_count)); // the polygon does not change (S5)
        m_sides->setModified(false);
        say(tr("A polygon has %1 to %2 sides").arg(FEWEST).arg(MOST));
        return;
    }
    changeSides(*sides);
}

/** − and +, Up and Down: one side less or more than what was typed, or else than the polygon has (C8). */
void PolygonPanel::step(int by) {
    if (m_circle.isEmpty())
        return;
    const auto typed = m_sides->isModified() ? wholeNumber(m_sides->text()) : std::nullopt;
    const int from = typed && *typed >= FEWEST && *typed <= MOST ? *typed : m_count;
    const int next = std::clamp(from + by, FEWEST, MOST);
    if (next == m_count) {
        m_sides->setText(QLocale().toString(m_count));
        m_sides->setModified(false);
        return;
    }
    changeSides(next);
}

/** Redraws the polygon with so many sides as one undo step, and says how many rules went with the sides that were removed (I4, S6). */
void PolygonPanel::changeSides(int sides) {
    m_busy = true;
    QJsonObject args{{u"feature"_s, m_sketch}, {u"entities"_s, QJsonArray{m_circle}}, {u"sides"_s, sides}};
    const auto asked = m_project.query(u"sketch_polygon"_s, QJsonDocument(args).toJson(QJsonDocument::Compact));
    const auto before = QJsonDocument::fromJson(asked.value_or(QByteArray())).object();
    const int removes = before[u"removes"_s].toInt();
    args.remove(u"entities"_s);
    args.insert(u"entity"_s, m_circle);
    const bool isDone = before[u"problem"_s].toString().isEmpty() && m_project.execute(commandText(u"set_polygon_sides"_s, args, newId()));
    m_busy = false;
    if (!isDone) {
        const auto problem = before[u"problem"_s].toString();
        m_sides->setText(QLocale().toString(m_count));
        m_sides->setModified(false);
        say(problem.isEmpty() ? m_project.problem() : problem);
        return;
    }
    m_sides->setModified(false);
    read();
    say(removes == 0   ? QString()
        : removes == 1 ? tr("1 rule on the removed sides was removed")
                       : tr("%n rules on the removed sides were removed", nullptr, removes));
}

/** A new width, through a diameter on the construction circle: the one that there is, or a new one (C3). */
void PolygonPanel::changeWidth(const QString &formula) {
    if (m_circle.isEmpty() || formula == m_formula)
        return;
    const auto why = m_rule.isEmpty() ? m_rules.addOffered(QJsonObject{{u"type"_s, u"diameter"_s}, {u"items"_s, QJsonArray{QJsonObject{{u"entity"_s, m_circle}}}}},
                                                           formula, m_width->create())
                                      : m_rules.change(m_rule, formula, m_width->create());
    if (!why.isEmpty())
        m_width->refuse(why);
}

/** The polygon at a typed angle, or without one turned by half the angle between two corners; one undo step (R-SKT-058 C2, C4). */
bool PolygonPanel::sendTurn(const QString &formula) {
    QJsonObject args{{u"feature"_s, m_sketch}, {u"entity"_s, m_circle}};
    if (!formula.isEmpty()) {
        args.insert(u"angle"_s, formula);
        if (const auto created = createArgument(m_angle->create()); !created.isEmpty())
            args.insert(u"create"_s, created);
    }
    say({});
    return m_project.execute(commandText(u"turn_polygon"_s, args, newId()));
}

void PolygonPanel::changeAngle(const QString &formula) {
    if (m_circle.isEmpty() || formula == m_angleFormula)
        return;
    if (!sendTurn(formula))
        m_angle->refuse(m_project.problem()); // C6
}

/** Enter on the angle that the field shows holds it as it is (C3); a new one is held already. */
void PolygonPanel::holdAngle() {
    if (m_circle.isEmpty() || !m_angleRule.isEmpty() || !m_angle->problem().isEmpty())
        return;
    if (!sendTurn(m_angleFormula))
        say(m_project.problem());
}

void PolygonPanel::turn() {
    if (!m_circle.isEmpty() && !sendTurn({}))
        say(m_project.problem());
}

void PolygonPanel::addTo(QMenu &menu, const QString &entity) {
    const auto found = polygonOf({entity});
    if (!found)
        return;
    const auto lines = (*found)[u"lines"_s].toVariant().toStringList();
    if (!lines.contains(entity))
        return; // its construction circle
    menu.addSeparator();
    auto *entry = menu.addAction(tr("Turn polygon…"), this, [this, lines] {
        emit sidesWanted(lines);
        focusAngle();
    });
    entry->setObjectName(u"turnPolygon"_s);
}

void PolygonPanel::focusAngle() {
    if (m_circle.isEmpty() || !m_angle->isEnabled())
        return; // the line under the field says what holds it
    m_angle->line()->setFocus(Qt::OtherFocusReason);
    m_angle->line()->selectAll();
}

void PolygonPanel::say(const QString &text) {
    m_message->setText(text);
    m_message->setVisible(!text.isEmpty());
}

bool PolygonPanel::eventFilter(QObject *object, QEvent *event) {
    if (object == m_sides && event->type() == QEvent::KeyPress) {
        const auto key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Up || key == Qt::Key_Down) {
            step(key == Qt::Key_Up ? 1 : -1);
            return true;
        }
    }
    return QWidget::eventFilter(object, event);
}
