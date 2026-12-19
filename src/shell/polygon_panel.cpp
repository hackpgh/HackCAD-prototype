#include "polygon_panel.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "sketch_rules.h"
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
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <optional>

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
    : QWidget(parent), m_project(project), m_rules(rules), m_sides(new QLineEdit), m_width(new ValueField(project, u"length"_s)), m_message(new QLabel) {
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
    fields->setColumnStretch(1, 1);
    layout->addLayout(fields);

    m_message->setObjectName(u"polygonMessage"_s);
    m_message->setWordWrap(true);
    m_message->hide();
    layout->addWidget(m_message);

    connect(m_sides, &QLineEdit::editingFinished, this, &PolygonPanel::enterSides);
    connect(m_width, &ValueField::formulaChanged, this, &PolygonPanel::changeWidth);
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

/** Shows what the project has now, or hides the section. */
void PolygonPanel::read() {
    std::optional<QJsonObject> found;
    if (!m_sketch.isEmpty() && !m_entities.isEmpty()) {
        const QJsonObject args{{u"feature"_s, m_sketch}, {u"entities"_s, QJsonArray::fromStringList(m_entities)}};
        const auto text = m_project.query(u"sketch_polygon"_s, QJsonDocument(args).toJson(QJsonDocument::Compact));
        const auto view = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
        if (view.contains(u"sides"_s))
            found = view;
    }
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
