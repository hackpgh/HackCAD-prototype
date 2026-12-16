#include "sketch_sizes.h"

#include "new_parameter_dialog.h"
#include "project.h"
#include "sketch_marks.h"
#include "sketch_picks.h"
#include "uses_popup.h"
#include "value_dialog.h"
#include "view_modes.h"
#include "viewport.h"

#include <QAction>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>

#include <algorithm>
#include <utility>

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

} // namespace

SketchSizes::SketchSizes(Project &project, SketchRules &rules, SketchMarks &marks, SketchPicks &picks, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_rules(rules), m_marks(marks), m_picks(picks), m_viewport(viewport), m_popup(new UsesPopup(project, viewport)) {
    viewport.addLayer(*this, Rank::SketchMarks);
    connect(m_popup, &UsesPopup::wanted, this, &SketchSizes::showHover);
    connect(&rules, &SketchRules::changed, this, [this] {
        m_rested.clear();
        m_popup->stop();
    });
    connect(&rules, &SketchRules::menuWanted, this, &SketchSizes::openMenu);
}

SketchSizes::~SketchSizes() { delete m_popup.data(); }

void SketchSizes::setActive(bool active) {
    m_active = active;
    if (active)
        return;
    m_pressed.clear();
    m_rested.clear();
    m_popup->stop();
}

/** The dimension whose mark is at a place; null when there is none. */
const SketchRow *SketchSizes::sizeAt(const QPointF &at) const {
    const auto *mark = m_active ? m_marks.find(at) : nullptr;
    const auto *row = mark ? m_rules.row(mark->rule) : nullptr;
    return row && row->isDimension() ? row : nullptr;
}

/** Where the mark of a size is on the screen; the middle of the view when it has none. */
QRect SketchSizes::placeOf(const QString &rule) const {
    const auto &marks = m_marks.marks();
    const auto mark = std::find_if(marks.begin(), marks.end(), [&](const auto &one) { return one.rule == rule; });
    const auto box = mark == marks.end() ? QRect(m_viewport.rect().center(), QSize(1, 1)) : mark->box.toAlignedRect();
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

/** Says where else the parameters of a size are used, and its whole formula when the mark cuts it. */
void SketchSizes::showHover() {
    const auto *size = m_rules.row(m_rested);
    if (!size)
        return;
    const auto whole = onlyName(*size).isEmpty() ? size->formula + QStringLiteral(" = ") + size->size : QString();
    m_popup->fill(whole, otherUses(m_project, size->formula, m_rules.sketch(), size->id()));
    m_popup->showAt(placeOf(size->id()));
}

bool SketchSizes::press(const QMouseEvent &event, bool twice) {
    const bool changes = event.button() == Qt::LeftButton && twice && event.modifiers() == Qt::NoModifier;
    if ((!changes && event.button() != Qt::RightButton) || m_viewport.modes().isOn() || m_viewport.isOnCorner(event.position()))
        return false;
    const auto *size = sizeAt(event.position());
    if (!size)
        return false;
    m_viewport.setFocus();
    m_pressed = size->id();
    m_popup->stop();
    return true;
}

bool SketchSizes::release(const QMouseEvent &event) {
    const auto rule = std::exchange(m_pressed, {});
    const auto *size = sizeAt(event.position());
    if (rule.isEmpty() || !size || size->id() != rule)
        return true;
    if (event.button() == Qt::RightButton)
        openMenu(rule, placeOf(rule), event.globalPosition().toPoint());
    else // after the view is done with the button, as a dialog takes the next events
        QMetaObject::invokeMethod(this, [this, rule] { change(rule, placeOf(rule)); }, Qt::QueuedConnection);
    return true;
}

/** The menu key is for the size that was chosen last. */
bool SketchSizes::key(QKeyEvent &event) {
    const bool asks = event.key() == Qt::Key_Menu || (event.key() == Qt::Key_F10 && event.modifiers() == Qt::ShiftModifier);
    const auto *size = m_active && asks && event.type() != QEvent::KeyRelease ? m_rules.row(m_rules.chosen()) : nullptr;
    if (!size || !size->isDimension())
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress) {
        const auto place = placeOf(size->id());
        openMenu(size->id(), place, place.bottomLeft());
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
        add(tr("Change %1…").arg(escaped(name)), "changeParameter", {}, [this, name, place] {
            for (const auto &known : namesFor(m_project, m_rules.sketch()))
                if (known.name == name)
                    return changeParameter(m_project, known.value.id, m_viewport, place);
        });
    add(size.names.isEmpty() ? tr("Change size…") : tr("Change only this size…"), "changeSize", !isAlone ? tr("Choose only one size") : measures,
        [this, rule, place] { changeOnly(rule, place); });
    auto *uses = menu->addMenu(tr("Show uses"));
    uses->setObjectName(QStringLiteral("showUses"));
    fillWithUses(*uses, m_project, otherUses(m_project, size.formula, m_rules.sketch(), rule));
    menu->addSeparator();
    add(rows.size() == 1 ? tr("Remove rule") : tr("Remove %1 rules").arg(rows.size()), "removeRule", {}, [this, rows] { m_rules.remove(rows); });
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
void SketchSizes::change(const QString &rule, const QRect &place) {
    const auto *size = m_rules.row(rule);
    if (!size)
        return;
    if (!size->driving)
        return emit said(tr("This size only measures"));
    const auto name = onlyName(*size);
    for (const auto &known : name.isEmpty() ? QList<NameShown>() : namesFor(m_project, m_rules.sketch()))
        if (known.name == name)
            return changeParameter(m_project, known.value.id, m_viewport, place);
    changeOnly(rule, place);
}

void SketchSizes::changeOnly(const QString &rule, const QRect &place) {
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
    askForValue(m_project, value, m_viewport, place);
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
