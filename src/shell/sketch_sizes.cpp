#include "sketch_sizes.h"

#include "new_parameter_dialog.h"
#include "interface_scale.h"
#include "project.h"
#include "sketch_geometry.h"
#include "sketch_marks.h"
#include "sketch_picks.h"
#include "uses_popup.h"
#include "value_dialog.h"
#include "value_in_place.h"
#include "view_modes.h"
#include "viewport.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QApplication>
#include <QKeyEvent>
#include <QLineF>
#include <QMenu>
#include <QMouseEvent>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace {

QString kindOf(const SketchRow &size) { return size.type == QLatin1String("angle") ? QStringLiteral("angle") : QStringLiteral("length"); }

/** The parameter that is all there is in the formula of a size; otherwise empty. */
QString onlyName(const SketchRow &size) { return size.names.size() == 1 && size.names.first() == size.formula ? size.formula : QString(); }

QString escaped(QString text) { return text.replace(QLatin1Char('&'), QStringLiteral("&&")); }

/** Turns something in a menu off and says why, where somebody sees it without resting on it. */
void refuse(QAction &action, const QString &why) {
    action.setEnabled(why.isEmpty());
    if (!why.isEmpty())
        action.setText(QString(action.text()).remove(QChar(0x2026)) + QStringLiteral(" · ") + escaped(why));
}

QString withWholeUnits(QString value) {
    return value.replace(QStringLiteral(" mm"), SketchSizes::tr(" millimetres")).replace(QStringLiteral(" in"), SketchSizes::tr(" inches")).replace(QChar(0xB0), SketchSizes::tr(" degrees"));
}

/** How far from the top end of a turned part a diameter is, with its unit; empty for another size. */
QString stationOf(const Project &project, const QString &sketch, const SketchRow &size) {
    if (size.type != QLatin1String("turning_diameter") || size.items.isEmpty())
        return {};
    const auto drawn = readSketch(project, sketch);
    const auto at = drawn ? placeOf(drawn->entities, size.items[0].entity, size.items[0].at) : std::nullopt;
    if (!at)
        return {};
    const auto unit = project.units().id == QLatin1String("mm") ? QStringLiteral("%1 mm") : QStringLiteral("%1 in");
    return unit.arg(project.show(-at->y).text); // the top end is at 0, the part along minus Y
}

/**
 * A size in whole words, such as "Width, 105 millimetres, from parameter height" (SCR-SKETCH-04.A1), or with the station of a turned
 * part "Diameter 1 1/2 inches at 6 inches from the top" (SCR-WOOD-06.A1).
 */
QString spokenSize(const SketchRow &size, const QString &station) {
    auto name = size.label;
    if (!name.isEmpty())
        name[0] = name[0].toUpper();
    const auto value = withWholeUnits(size.size);
    QStringList all{name, value};
    if (!station.isEmpty())
        all = {SketchSizes::tr("%1 %2 at %3 from the top").arg(name, QString(value).remove(QChar(0xD8)), withWholeUnits(station))};
    if (!onlyName(size).isEmpty())
        all << SketchSizes::tr("from parameter %1").arg(size.formula);
    else if (!size.names.isEmpty())
        all << SketchSizes::tr("from %1").arg(size.formula);
    if (!size.driving)
        all << SketchSizes::tr("only measured");
    return all.join(QStringLiteral(", "));
}

} // namespace

SketchSizes::SketchSizes(Project &project, SketchRules &rules, SketchMarks &marks, SketchPicks &picks, ValueInPlace &field, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_rules(rules), m_marks(marks), m_picks(picks), m_field(field), m_viewport(viewport), m_popup(new UsesPopup(project, viewport)) {
    viewport.addLayer(*this, Rank::SketchMarks);
    connect(m_popup, &UsesPopup::wanted, this, &SketchSizes::showHover);
    connect(&rules, &SketchRules::changed, this, [this] {
        m_rested.clear();
        m_popup->stop();
        if (!m_edited.isEmpty() && !m_rules.row(m_edited)) // such as after an undo
            m_field.escape();
    });
    connect(&field, &ValueInPlace::closed, this, [this] { m_edited.clear(); });
    connect(&rules, &SketchRules::menuWanted, this, &SketchSizes::openMenu);
    connect(&rules, &SketchRules::sizeWanted, this, &SketchSizes::change);
}

SketchSizes::~SketchSizes() { delete m_popup.data(); }

void SketchSizes::setActive(bool active) {
    m_active = active;
    if (active)
        return;
    cancelDrag();
    m_pressed.clear();
    m_rested.clear();
    m_popup->stop();
    if (!m_edited.isEmpty())
        m_field.escape();
}

bool SketchSizes::cancelDrag() {
    if (!std::exchange(m_moved, {}))
        return false;
    m_pressed.clear();
    m_marks.drag({}, {});
    return true;
}

/** The dimension whose mark is at a place; null when there is none. */
const SketchRow *SketchSizes::sizeAt(const QPointF &at) const {
    const auto *mark = m_active ? m_marks.find(at) : nullptr;
    const auto *row = mark ? m_rules.row(mark->rule) : nullptr;
    return row && row->isDimension() ? row : nullptr;
}

/** Where the mark of a size is in the view; the middle of it when there is none. */
QRect SketchSizes::boxOf(const QString &rule) const {
    const auto &marks = m_marks.marks();
    const auto mark = std::find_if(marks.begin(), marks.end(), [&](const auto &one) { return one.rule == rule; });
    return mark == marks.end() ? QRect(m_viewport.rect().center(), QSize(1, 1)) : mark->box.toAlignedRect();
}

/** The same on the screen. */
QRect SketchSizes::placeOf(const QString &rule) const {
    const auto box = boxOf(rule);
    return {m_viewport.mapToGlobal(box.topLeft()), box.size()};
}

void SketchSizes::hover(const std::optional<QPointF> &at) {
    const auto *size = at ? sizeAt(*at) : nullptr;
    const auto rule = size && !size->names.isEmpty() ? size->id() : QString();
    if (!rule.isEmpty() && m_rested != rule)
        m_popup->stop(); // it is about another size
    if (!rule.isEmpty())
        m_popup->begin();
    else if (!m_rested.isEmpty())
        m_popup->leave();
    m_rested = rule;
}

/** Says where else the parameters of a size are used, and its whole formula when the mark cuts it, or when it is drafted and names none (R-SKT-033 C7). */
void SketchSizes::showHover() {
    const auto *size = m_rules.row(m_rested);
    if (!size)
        return;
    const bool isWhole = onlyName(*size).isEmpty() || m_marks.style() == DimensionStyle::Standard;
    const auto whole = isWhole ? size->formula + QStringLiteral(" = ") + size->size : QString();
    m_popup->fill(whole, otherUses(m_project, size->formula, m_rules.sketch(), size->id()));
    m_popup->showAt(placeOf(size->id()));
}

std::optional<render::Vec2> SketchSizes::under(const QPointF &at) const {
    return m_marks.sight().under(at);
}

void SketchSizes::draw(render::View &, const ViewColours &) {
    if (!m_edited.isEmpty())
        m_field.follow(boxOf(m_edited));
}

bool SketchSizes::press(const QMouseEvent &event, bool twice) {
    if (!m_active || (event.button() != Qt::LeftButton && event.button() != Qt::RightButton) || m_viewport.modes().isOn() || m_viewport.isOnCorner(event.position()) ||
        event.modifiers().testFlag(Qt::AltModifier))
        return false;
    if (m_field.isOpen() && !m_field.finish())
        return true; // it says what is wrong with what is typed
    const auto *size = sizeAt(event.position());
    if (!size)
        return false;
    m_viewport.setFocus();
    m_pressed = size->id();
    m_from = event.position();
    m_grip = m_from - QRectF(boxOf(m_pressed)).center();
    m_opens = twice && event.button() == Qt::LeftButton && event.modifiers() == Qt::NoModifier;
    m_popup->stop();
    return true;
}

/** Drags the label, as soon as it is more than a click. */
bool SketchSizes::move(const QMouseEvent &event) {
    if (m_pressed.isEmpty() || !event.buttons().testFlag(Qt::LeftButton))
        return false;
    if (!m_moved && (m_opens || QLineF(m_from, event.position()).length() < QApplication::startDragDistance()))
        return true;
    const auto *mark = m_moved ? nullptr : m_marks.find(m_from);
    if (!m_moved && !(mark && mark->isSize))
        return true;
    if (const auto at = under(event.position() - m_grip)) {
        m_moved = at;
        m_marks.drag(m_pressed, *at);
    }
    return true;
}

bool SketchSizes::release(const QMouseEvent &event) {
    const auto rule = std::exchange(m_pressed, {});
    if (const auto at = std::exchange(m_moved, {})) {
        m_rules.placeLabel(rule, at);
        m_marks.drag({}, {});
        return true;
    }
    const auto *size = sizeAt(event.position());
    if (rule.isEmpty() || !size || size->id() != rule)
        return true;
    if (event.button() == Qt::RightButton)
        openMenu(rule, placeOf(rule), event.globalPosition().toPoint());
    else if (m_opens)
        change(rule);
    else
        emit m_marks.clicked(rule, event.modifiers().testFlag(Qt::ShiftModifier));
    return true;
}

/** Goes to the next label in reading order, or the one before. False past the last one, where the keys leave the view (A1). */
bool SketchSizes::step(int by) {
    struct One {
        QString rule;
        QPointF at;
    };
    std::vector<One> all;
    for (const auto &mark : m_marks.marks())
        if (mark.isSize)
            all.push_back({mark.rule, mark.box.center()});
    const double line = scaled(20.0); // labels in one line of it are read from left to right
    std::sort(all.begin(), all.end(), [&](const One &a, const One &b) {
        const double up = std::floor(a.at.y() / line), low = std::floor(b.at.y() / line);
        return up != low ? up < low : a.at.x() < b.at.x();
    });
    const auto now = std::find_if(all.begin(), all.end(), [&](const One &one) { return one.rule == m_rules.chosen(); });
    const auto next = now == all.end() ? (by > 0 ? 0 : std::ssize(all) - 1) : (now - all.begin()) + by;
    if (next < 0 || next >= std::ssize(all))
        return false;
    m_picks.clear();
    const auto rule = all[std::size_t(next)].rule;
    m_rules.choose(rule);
    say(rule);
    return true;
}

/** Tells a screen reader which size was chosen. */
void SketchSizes::say(const QString &rule) {
    const auto *size = m_rules.row(rule);
    if (!size || !QAccessible::isActive())
        return;
    QAccessibleAnnouncementEvent event(&m_viewport, spokenSize(*size, stationOf(m_project, m_rules.sketch(), *size)));
    QAccessible::updateAccessibility(&event);
}

/** Moves a label by a small step of the screen. */
bool SketchSizes::nudge(const QString &rule, int key) {
    const double by = scaled(10.0);
    const QPointF way = key == Qt::Key_Left    ? QPointF(-by, 0)
                        : key == Qt::Key_Right ? QPointF(by, 0)
                        : key == Qt::Key_Up    ? QPointF(0, -by)
                                               : QPointF(0, by);
    const auto &marks = m_marks.marks();
    const auto mark = std::find_if(marks.begin(), marks.end(), [&](const auto &one) { return one.isSize && one.rule == rule; });
    const auto at = mark == marks.end() ? std::nullopt : under(mark->box.center() + way);
    if (at)
        m_rules.placeLabel(rule, at);
    return at.has_value();
}

/** The keys are for the size that was chosen last, and Tab chooses one. */
bool SketchSizes::key(QKeyEvent &event) {
    if (!m_active || event.type() == QEvent::KeyRelease)
        return false;
    if (!m_edited.isEmpty() && m_field.isOpen())
        return m_field.take(event);
    const int key = event.key();
    const auto keys = event.modifiers() & ~Qt::KeypadModifier;
    const bool isPress = event.type() == QEvent::KeyPress;
    if ((key == Qt::Key_Tab && !keys) || key == Qt::Key_Backtab)
        return isPress && step(key == Qt::Key_Tab ? 1 : -1);
    const auto *size = m_rules.row(m_rules.chosen());
    if (!size || !size->isDimension())
        return false;
    const bool isMenu = key == Qt::Key_Menu || (key == Qt::Key_F10 && keys == Qt::ShiftModifier);
    const bool isEdit = key == Qt::Key_F2 && !keys;
    const bool isArrow = keys == Qt::AltModifier && (key == Qt::Key_Left || key == Qt::Key_Right || key == Qt::Key_Up || key == Qt::Key_Down);
    if (!isMenu && !isEdit && !isArrow)
        return false;
    event.accept();
    if (!isPress)
        return true;
    const auto rule = size->id();
    if (isArrow) {
        nudge(rule, key);
    } else if (isEdit) {
        change(rule);
    } else {
        const auto place = placeOf(rule);
        openMenu(rule, place, place.bottomLeft());
    }
    return true;
}

/** Offers what can be done with a size, or with all that are chosen when it is one of them. */
void SketchSizes::openMenu(const QString &rule, const QRect &place, const QPoint &at) {
    if (!m_active || !m_rules.row(rule))
        return;
    if (!m_rules.isChosen(rule)) {
        m_picks.clear();
        m_rules.choose(rule);
    }
    auto chosen = m_rules.allChosen();
    const auto rows = chosen;
    chosen.removeIf([](const SketchRow &row) { return !row.isDimension(); });
    const auto size = *m_rules.row(rule);
    const bool isAlone = chosen.size() == 1;
    const auto name = onlyName(size);
    const auto measures = std::any_of(chosen.cbegin(), chosen.cend(), [](const auto &row) { return !row.driving; }) ? tr("This size only measures") : QString();

    auto *menu = new QMenu(&m_viewport);
    menu->setObjectName(QStringLiteral("sizeMenu"));
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto add = [&](const QString &text, const char *id, const QString &why, const auto &act) {
        auto *action = menu->addAction(text, this, act);
        action->setObjectName(QLatin1StringView(id));
        refuse(*action, why);
    };
    add(tr("Make parameter…"), "makeParameter",
        !measures.isEmpty() ? measures
        : !isAlone          ? tr("%1 sizes are chosen: let them use one").arg(chosen.size())
        : !name.isEmpty()   ? tr("It is %1 already").arg(name)
                            : QString(),
        [this, chosen, place] { makeParameter(chosen, place); });
    auto *one = menu->addMenu(tr("Use one parameter"));
    one->setObjectName(QStringLiteral("useOneParameter"));
    offerParameters(*one, chosen, place);
    const auto why = !measures.isEmpty() ? measures : m_rules.whyNotShared(chosen);
    refuse(*one->menuAction(), why);
    menu->addSeparator();
    if (!name.isEmpty())
        add(tr("Change %1…").arg(escaped(name)), "changeParameter", {}, [this, name, rule] { changeParameterOf(rule, name); });
    add(size.names.isEmpty() ? tr("Change size…") : tr("Change only this size…"), "changeSize", !isAlone ? tr("Choose only one size") : measures,
        [this, rule] { changeOnly(rule); });
    auto *uses = menu->addMenu(tr("Show uses"));
    uses->setObjectName(QStringLiteral("showUses"));
    fillWithUses(*uses, m_project, otherUses(m_project, size.formula, m_rules.sketch(), rule));
    if (isAlone) { // each of these only where it has something to do
        menu->addSeparator();
        for (qsizetype i = 0; i < size.flips.size(); ++i)
            add(tr("Flip to %1").arg(size.flips[i]), "flip", {}, [this, size, i] { m_rules.flip(size, i); });
        if (size.type == QLatin1String("radius") || size.type == QLatin1String("diameter"))
            add(tr("Switch R / Ø"), "switchRound", {}, [this, size] { m_rules.switchRound(size); });
        if (size.isDimension())
            add(tr("Tolerance…"), "tolerance", measures, [this, rule] { emit toleranceWanted(m_rules.sketch(), rule); });
        add(size.driving ? tr("Make reference") : tr("Make driving"), "switchDriving", {}, [this, size] { m_rules.drive(size, !size.driving); });
    }
    menu->addSeparator();
    add(rows.size() == 1 ? (size.isDimension() ? tr("Remove") : tr("Remove rule")) : tr("Remove %1 rules").arg(rows.size()), "removeRule", {}, [this, rows] { m_rules.remove(rows); });
    menu->popup(at);
}

/** Lists the parameters that could give some sizes, and a new one. */
void SketchSizes::offerParameters(QMenu &menu, const QList<SketchRow> &sizes, const QRect &place) {
    auto *made = menu.addAction(tr("New parameter…"), this, [this, sizes, place] { makeParameter(sizes, place); });
    made->setObjectName(QStringLiteral("newParameter"));
    menu.addSeparator();
    const auto kind = kindOf(sizes.first());
    for (const auto &[name, parameter] : namesFor(m_project, m_rules.sketch())) {
        if (parameter.kind != kind || parameter.id.isEmpty() || !parameter.source.isEmpty() || !parameter.result.reason.isEmpty())
            continue;
        auto *action = menu.addAction(escaped(name) + QLatin1Char('\t') + parameter.result.shown, this,
                                      [this, sizes, id = parameter.id] { use(sizes, {}, id); });
        action->setObjectName(QStringLiteral("useParameter"));
        action->setData(name);
    }
}

/** Changes the parameter of a size, and so all its uses, or the size itself when it has none (R-PRM-008 C5). */
void SketchSizes::change(const QString &rule) {
    const auto *size = m_rules.row(rule);
    if (!size)
        return;
    if (!size->driving)
        return emit said(tr("This size is measured, so it can't be typed"));
    const auto name = onlyName(*size);
    name.isEmpty() ? changeOnly(rule) : changeParameterOf(rule, name);
}

void SketchSizes::changeParameterOf(const QString &rule, const QString &name) {
    for (const auto &known : namesFor(m_project, m_rules.sketch()))
        if (known.name == name) {
            if (const auto value = parameterToChange(m_project, known.value.id))
                type(rule, *value);
            return;
        }
}

/** Opens the field on the label of a size. */
void SketchSizes::type(const QString &rule, const ValueToChange &value) {
    m_popup->stop();
    m_field.ask(value, boxOf(rule));
    m_edited = rule;
}

void SketchSizes::changeOnly(const QString &rule) {
    const auto *size = m_rules.row(rule);
    if (!size)
        return;
    ValueToChange value;
    value.title = size->label;
    if (!value.title.isEmpty())
        value.title[0] = value.title[0].toUpper();
    value.note = size->names.isEmpty() ? QString() : tr("Only this size changes. A number takes the place of %1").arg(size->formula);
    value.formula = size->formula.isEmpty() ? size->written : size->formula;
    value.kind = kindOf(*size);
    value.owner = m_rules.sketch();
    value.field = rule;
    value.apply = [this, rule](const QString &formula, const QList<NewParameter> &create) { return m_rules.change(rule, bare(formula), create); };
    type(rule, value);
}

void SketchSizes::makeParameter(const QList<SketchRow> &sizes, const QRect &place) {
    const auto &first = sizes.first();
    const auto shown = first.names.isEmpty() ? first.size : first.formula + QStringLiteral(" = ") + first.size;
    const auto given = askForName(m_project, {first.label, first.formula.isEmpty() ? first.written : first.formula, shown, kindOf(first), sizes.size()}, m_viewport, place);
    if (!given)
        return;
    if (given->isThere) {
        for (const auto &parameter : readParameters(m_project))
            if (parameter.scope == PROJECT_SCOPE && parameter.name == given->name)
                return use(sizes, {}, parameter.id);
        return;
    }
    use(sizes, given->name, {});
}

void SketchSizes::use(const QList<SketchRow> &sizes, const QString &name, const QString &parameter) {
    if (const auto why = m_rules.useParameter(sizes, name, parameter); !why.isEmpty())
        emit said(why);
}
