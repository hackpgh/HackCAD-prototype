#include "sketch_pattern_panel.h"

#include "interface_scale.h"
#include "parameters.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_canvas.h"
#include "sketch_pattern.h"
#include "sketch_rules.h"
#include "translations.h"
#include "value_field.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <cmath>
#include <cstddef>
#include <optional>

using namespace Qt::StringLiterals;

namespace {

const QString ACROSS = u"horizontal"_s, UP = u"vertical"_s, SHOWN = u"shown"_s, PICK = u"pick"_s; ///< What an entry of a list of directions or centres does.

/** Selects the entry of a list with some data; adds one for what the pattern has now when `name` says what that is. */
void showChoice(QComboBox &box, const QString &data, const QString &name) {
    const QSignalBlocker quiet(box);
    if (const int old = box.findData(SHOWN); old >= 0)
        box.removeItem(old);
    if (data == SHOWN)
        box.insertItem(box.count() - 1, name, SHOWN); // above the entry that picks another
    box.setCurrentIndex(box.findData(data));
}

} // namespace

SketchPatternPanel::SketchPatternPanel(Project &project, SketchPattern &patterns, const SketchRules &rules, QWidget *parent)
    : QWidget(parent), m_project(project), m_patterns(patterns), m_rules(rules), m_title(new QLabel), m_kind(new QComboBox), m_centre(new QComboBox),
      m_centreName(new QLabel(tr("Around"))), m_two(new QCheckBox(tr("Second direction"))), m_message(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-02.E10"), tr("Sketch pattern"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    auto bold = m_title->font();
    bold.setBold(true);
    m_title->setFont(bold);
    m_title->setObjectName(u"patternTitle"_s);
    layout->addWidget(m_title);

    m_first = makeWay(tr("Along"), tr("Direction of the pattern"), "patternWay");
    m_second = makeWay(tr("Along"), tr("Second direction of the pattern"), "patternWay2");
    const auto countTip = tr("How many, the original included: a number, a parameter or a formula");
    const auto spacingTip = tr("From one to the next; a minus sign goes the other way");
    m_fields = {makeField(u"count"_s, u"number"_s, tr("Count"), tr("count of the pattern"), countTip),
                makeField(u"spacing"_s, u"length"_s, tr("Spacing"), tr("spacing of the pattern"), spacingTip),
                makeField(u"count2"_s, u"number"_s, tr("Count"), tr("count in the second direction"), countTip),
                makeField(u"spacing2"_s, u"length"_s, tr("Spacing"), tr("spacing in the second direction"), spacingTip),
                makeField(u"total"_s, u"angle"_s, tr("Angle"), tr("total angle of the pattern"),
                          tr("360° spaces the copies evenly around; less puts the last one at the end of the angle"))};

    m_kind->setObjectName(u"patternKind"_s);
    m_kind->setAccessibleName(tr("Kind of pattern"));
    m_kind->addItem(tr("Linear"), false);
    m_kind->addItem(tr("Circular"), true);
    m_centre->setObjectName(u"patternCentre"_s);
    m_centre->setAccessibleName(tr("Centre of the pattern"));
    m_centre->addItem(tr("Origin of the sketch"), ACROSS);
    m_centre->addItem(tr("Pick a point…"), PICK);
    m_centreName->setBuddy(m_centre);
    m_two->setObjectName(u"patternTwo"_s);
    m_two->setToolTip(tr("Repeats the row in another direction, as a grid"));

    auto *grid = new QGridLayout;
    setScaledSpacing(*grid, 4);
    int row = 0;
    const auto put = [&](QLabel *name, QWidget *field) {
        grid->addWidget(name, row, 0);
        grid->addWidget(field, row++, 1);
    };
    auto *kindName = new QLabel(tr("Kind"));
    kindName->setBuddy(m_kind);
    put(kindName, m_kind);
    put(m_first.name, m_first.box);
    put(m_centreName, m_centre);
    put(m_fields[Count].name, m_fields[Count].value);
    put(m_fields[Spacing].name, m_fields[Spacing].value);
    put(m_fields[Total].name, m_fields[Total].value);
    grid->addWidget(m_two, row++, 0, 1, 2);
    put(m_second.name, m_second.box);
    put(m_fields[SecondCount].name, m_fields[SecondCount].value);
    put(m_fields[SecondSpacing].name, m_fields[SecondSpacing].value);
    grid->setColumnStretch(1, 1);
    layout->addLayout(grid);

    m_message->setObjectName(u"patternMessage"_s);
    m_message->setWordWrap(true);
    showsWordsFrom(*m_message, WordsFrom::core);
    layout->addWidget(m_message);
    auto *buttons = new QHBoxLayout;
    setScaledSpacing(*buttons, 4);
    const auto button = [&](const QString &text, const QString &tip, const char *name, void (SketchPattern::*does)(const QString &)) {
        auto *made = new QPushButton(text);
        made->setObjectName(QLatin1StringView(name));
        made->setToolTip(tip);
        connect(made, &QPushButton::clicked, this, [this, does] { (m_patterns.*does)(m_pattern["id"_L1].toString()); });
        buttons->addWidget(made);
    };
    button(tr("Break all links"), tr("Every copy becomes a shape of its own that you can change"), "patternBreakAll", &SketchPattern::breakAll);
    button(tr("Remove copies"), tr("Takes the pattern away; the originals stay"), "patternRemove", &SketchPattern::remove);
    buttons->addStretch(1);
    layout->addLayout(buttons);

    for (int which = 0; which < Values; ++which)
        connect(m_fields[std::size_t(which)].value, &ValueField::formulaChanged, this, [this, which](const QString &formula) { enter(Value(which), formula); });
    connect(m_kind, &QComboBox::activated, this, &SketchPatternPanel::chooseKind);
    connect(m_centre, &QComboBox::activated, this, &SketchPatternPanel::chooseCentre);
    connect(m_first.box, &QComboBox::activated, this, [this] { chooseWay(false); });
    connect(m_second.box, &QComboBox::activated, this, [this] { chooseWay(true); });
    connect(m_two, &QCheckBox::clicked, this, [this](bool on) { change({{u"count2"_s, on ? u"2"_s : u"1"_s}}); });
    hide();
}

SketchPatternPanel::Field SketchPatternPanel::makeField(const QString &key, const QString &kind, const QString &name, const QString &spoken, const QString &tip) {
    Field made{.key = key, .name = new QLabel(name), .value = new ValueField(m_project, kind), .shown = {}};
    made.value->setObjectName(u"pattern_"_s + key);
    made.value->setLabel(spoken);
    made.value->setToolTip(tip);
    made.name->setBuddy(made.value->line());
    return made;
}

SketchPatternPanel::Way SketchPatternPanel::makeWay(const QString &name, const QString &spoken, const char *object) {
    Way made{.name = new QLabel(name), .box = new QComboBox};
    made.box->setObjectName(QLatin1StringView(object));
    made.box->setAccessibleName(spoken);
    made.box->addItem(tr("Horizontal"), ACROSS);
    made.box->addItem(tr("Vertical"), UP);
    made.box->addItem(tr("Pick a line…"), PICK);
    made.name->setBuddy(made.box);
    return made;
}

void SketchPatternPanel::select(const std::optional<SketchState> &sketch, const QStringList &shapes, bool toolOn) {
    m_sketch = sketch ? sketch->id : QString();
    const auto origin = sketch ? sketch->originAt() : render::Vec2{};
    m_x = origin.x;
    m_y = origin.y;
    const auto wanted = toolOn && !m_patterns.isPicking() ? QStringList() : shapes;
    if (wanted != m_shapes)
        m_said.clear();
    m_shapes = wanted;
    read();
}

/** Shows what the project has now, or hides the section. */
void SketchPatternPanel::read() {
    const auto last = m_pattern["id"_L1].toString();
    m_pattern = m_sketch.isEmpty() ? QJsonObject() : m_patterns.patternOf(m_shapes);
    if (m_pattern.isEmpty()) {
        hide();
        return;
    }
    const auto id = m_pattern["id"_L1].toString();
    const bool isOther = id != last;
    const bool isCircular = m_pattern["circular"_L1].toBool();
    const auto fields = m_pattern["fields"_L1].toObject();
    m_title->setText(tr("%1 · %2").arg(m_pattern["name"_L1].toString(), m_pattern["label"_L1].toString()));
    m_kind->setCurrentIndex(m_kind->findData(isCircular));
    showWay(m_first, m_pattern["line"_L1].toString(), m_pattern["angle"_L1].toDouble());
    showWay(m_second, m_pattern["line2"_L1].toString(), m_pattern["angle2"_L1].toDouble());
    const auto about = m_pattern["about"_L1].toArray();
    const auto centre = m_pattern["centre"_L1]["entity"_L1].toString();
    const bool isOrigin = centre.isEmpty() && std::hypot(about[0].toDouble() - m_x, about[1].toDouble() - m_y) < 1e-6;
    showChoice(*m_centre, isOrigin ? ACROSS : SHOWN, centre.isEmpty() ? tr("A fixed point") : m_rules.nameOf(centre));

    QString problem;
    for (auto &field : m_fields) {
        const auto now = fields[field.key].toObject();
        const auto written = now["written"_L1].toString();
        if (isOther)
            field.value->setOwner(m_sketch, id + u'.' + field.key);
        if (isOther || written != field.shown || !field.value->isEdited()) {
            field.shown = written;
            field.value->setFormula(written);
        }
        if (problem.isEmpty())
            problem = now["problem"_L1].toString(); // of a parameter that gives no count now
    }
    const auto second = fields["count2"_L1].toObject();
    const bool isGrid = !isCircular && (second["written"_L1].toString() != "1"_L1);
    {
        const QSignalBlocker quiet(m_two);
        m_two->setChecked(isGrid);
    }
    const auto showRow = [](QLabel *name, QWidget *field, bool isShown) {
        name->setVisible(isShown);
        field->setVisible(isShown);
    };
    showRow(m_first.name, m_first.box, !isCircular);
    showRow(m_centreName, m_centre, isCircular);
    showRow(m_fields[Spacing].name, m_fields[Spacing].value, !isCircular);
    showRow(m_fields[Total].name, m_fields[Total].value, isCircular);
    m_two->setVisible(!isCircular);
    showRow(m_second.name, m_second.box, isGrid);
    showRow(m_fields[SecondCount].name, m_fields[SecondCount].value, isGrid);
    showRow(m_fields[SecondSpacing].name, m_fields[SecondSpacing].value, isGrid);
    say(m_said.isEmpty() ? problem : m_said);
    show();
}

void SketchPatternPanel::say(const QString &text) {
    m_message->setText(text);
    m_message->setVisible(!text.isEmpty());
}

void SketchPatternPanel::showWay(const Way &way, const QString &line, double angle) {
    const bool isAcross = line.isEmpty() && std::abs(angle) < 1e-9, isUp = line.isEmpty() && std::abs(angle - 90) < 1e-9;
    showChoice(*way.box, isAcross ? ACROSS : isUp ? UP : SHOWN, line.isEmpty() ? tr("At %1°").arg(QLocale().toString(angle, 'g', 6)) : m_rules.nameOf(line));
}

/** Sends a change, and says why it was refused. */
void SketchPatternPanel::change(const QJsonObject &args) {
    m_said = m_patterns.change(m_pattern["id"_L1].toString(), args);
    read();
}

void SketchPatternPanel::enter(Value which, const QString &formula) {
    auto &field = m_fields[std::size_t(which)];
    if (m_pattern.isEmpty() || formula == field.shown)
        return;
    QJsonObject args{{field.key, formula}};
    if (const auto created = createArgument(field.value->create()); !created.isEmpty())
        args.insert(u"create"_s, created);
    m_said.clear();
    if (const auto why = m_patterns.change(m_pattern["id"_L1].toString(), args); !why.isEmpty())
        field.value->refuse(why);
}

void SketchPatternPanel::chooseWay(bool second) {
    const auto wanted = (second ? m_second : m_first).box->currentData().toString();
    const auto id = m_pattern["id"_L1].toString();
    if (wanted == PICK)
        m_patterns.pick(second ? SketchPattern::SECOND_LINE : SketchPattern::FIRST_LINE, id);
    else if (wanted != SHOWN)
        change({{second ? u"angle2"_s : u"angle"_s, wanted == UP ? 90 : 0}});
    read(); // the list shows what the pattern has until a line is picked
}

void SketchPatternPanel::chooseCentre() {
    const auto wanted = m_centre->currentData().toString();
    if (wanted == PICK)
        m_patterns.pick(SketchPattern::CENTRE, m_pattern["id"_L1].toString());
    else if (wanted != SHOWN)
        change({{u"about"_s, QJsonArray{m_x, m_y}}});
    read();
}

/** The other kind; where the shapes lie around the centre that it would have, the member picks another one. */
void SketchPatternPanel::chooseKind() {
    const bool isCircular = m_kind->currentData().toBool();
    if (isCircular == m_pattern["circular"_L1].toBool())
        return;
    const auto id = m_pattern["id"_L1].toString();
    change({{u"circular"_s, isCircular}});
    if (isCircular && !m_said.isEmpty())
        m_patterns.pick(SketchPattern::CENTRE, id, {{u"circular"_s, true}});
}
