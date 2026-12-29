#include "sketch_constrain.h"

#include "drawing.h"
#include "sketch_geometry.h"
#include "sketch_project.h"
#include "sketch_rule_kinds.h"
#include "sketch_targets.h"
#include "theme.h"
#include "view_modes.h"

#include <QAction>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>

#include <algorithm>
#include <optional>
#include <utility>

SketchConstrain::SketchConstrain(Project &project, SketchRules &rules, SketchPicks &picks, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_rules(rules), m_picks(picks), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchMarks);
}

SketchConstrain::~SketchConstrain() {
    if (m_picker)
        disconnect(m_picker, nullptr, this, nullptr);
    delete m_picker.data();
}

void SketchConstrain::setSketch(const std::optional<SketchState> &sketch) {
    m_sketch = sketch;
    m_ghost.reset();
    if (!sketch && m_picker)
        m_picker->close();
}

SketchConstrain::Fits SketchConstrain::fits() const {
    if (!m_sketch)
        return {};
    const QJsonObject args{{QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("items"), writeItems(m_picks.items())}};
    const auto text = m_project.query(QStringLiteral("sketch_fits"), QJsonDocument(args).toJson());
    const auto json = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    const auto strings = [&](QLatin1StringView name) {
        QStringList out;
        for (const auto &value : json[name].toArray())
            out << value.toString();
        return out;
    };
    return {strings(QLatin1StringView("fitting")), strings(QLatin1StringView("already"))};
}

void SketchConstrain::use(const QString &rule) {
    if (!m_sketch)
        return;
    const auto fit = fits();
    if (!fit.rules.contains(rule) && !fit.already.contains(rule)) {
        const auto &kind = ruleKind(rule);
        emit said(tr("%1 needs %2").arg(kind.name, kind.needs));
    } else if (rule == QLatin1String("construction")) {
        emit constructionWanted();
    } else {
        m_rules.add(rule, m_picks.items());
    }
}

void SketchConstrain::pickAt(const QPoint &point) {
    if (m_picker)
        m_picker->close();
    const auto fit = fits();
    m_picker = new RulePicker(fit.rules, !fit.already.isEmpty(), &m_viewport);
    connect(m_picker, &RulePicker::previewed, this, &SketchConstrain::preview);
    connect(m_picker, &RulePicker::closed, this, [this] { preview({}); });
    connect(m_picker, &RulePicker::chosen, this, [this](const QString &rule) {
        m_viewport.setFocus();
        use(rule);
    });
    m_picker->openAt(point);
}

/** Shows where the shapes would go with a rule; nothing for an empty one. */
void SketchConstrain::preview(const QString &rule) {
    m_ghost.reset();
    if (m_sketch && !rule.isEmpty() && rule != QLatin1String("construction")) {
        const QJsonObject args{
            {QStringLiteral("feature"), m_sketch->id}, {QStringLiteral("type"), rule}, {QStringLiteral("items"), writeItems(m_picks.items())}};
        const auto text = m_project.query(QStringLiteral("sketch_rule"), QJsonDocument(args).toJson());
        render::Drawing ghost(m_sketch->place);
        for (const auto &entity : QJsonDocument::fromJson(text.value_or(QByteArray())).object()[QLatin1String("entities")].toArray())
            ghost.line(outlineOf(entity.toObject()));
        m_ghost = ghost.body();
    }
    m_viewport.update();
}

void SketchConstrain::draw(render::View &view, const ViewColours &colours) {
    const auto &c = colours.accent;
    if (m_ghost)
        view.layers.push_back({.body = m_ghost, .fill = {}, .line = {c.redF(), c.greenF(), c.blueF(), c.alphaF()}, .width = 2, .over = true});
}

bool SketchConstrain::press(const QMouseEvent &event, bool) {
    return m_active && event.button() == Qt::RightButton && !m_viewport.modes().isOn() && !m_viewport.isOnCorner(event.position());
}

/** Opens the menu, on what is there or on what is selected. */
bool SketchConstrain::release(const QMouseEvent &event) {
    if (!m_active)
        return true;
    m_picks.selectAt(event.position());
    const auto point = event.globalPosition().toPoint();
    const auto kinds = fits().rules;
    auto *menu = new QMenu(&m_viewport);
    menu->setObjectName(QStringLiteral("sketchMenu"));
    menu->setAttribute(Qt::WA_DeleteOnClose);
    auto *constrain = menu->addAction(tr("Constrain…"), this, [this, point] { pickAt(point); });
    constrain->setObjectName(QStringLiteral("pickRule"));
    constrain->setEnabled(!m_picks.items().isEmpty());
    const auto construction = QStringLiteral("construction");
    auto *helper = menu->addAction(ruleKind(construction).name, this, &SketchConstrain::constructionWanted);
    const auto &items = m_picks.items();
    const bool hasReference = m_sketch && std::any_of(items.begin(), items.end(), [this](const SketchItem &item) {
        const auto entity = entityOf(m_sketch->entities, item.entity);
        return !overlayOf(entity).isEmpty() || entity.contains(QLatin1StringView("pattern")); // it is a helper already, or a copy: nothing here moves it
    });
    helper->setEnabled(kinds.contains(construction) && !hasReference);
    auto *lock = menu->addAction(tr("Lock position"), this, [this] { m_rules.lockPosition(m_picks.items()); });
    lock->setObjectName(QStringLiteral("lockPosition"));
    const auto place = placeOfSelection(m_rules, m_picks.items());
    lock->setEnabled(place == SelectionPlace::loose && !hasReference);
    if (place == SelectionPlace::placed && !hasReference)
        lock->setText(tr("Lock position · Already in place"));
    QStringList selected;
    for (const auto &item : m_picks.items())
        selected << item.entity;
    const auto links = m_sketch && !selected.isEmpty() ? linksOf(*m_sketch, selected) : QList<SketchLink>();
    if (!links.isEmpty()) {
        menu->addSeparator();
        auto *pick = menu->addAction(tr("Pick a new source"), this, [this, id = links.first().entity] { emit sourceWanted(id); });
        pick->setObjectName(QStringLiteral("pickSource"));
        pick->setEnabled(links.size() == 1);
        QStringList ids;
        for (const auto &link : links)
            ids << link.entity;
        auto *end = menu->addAction(links.size() == 1 ? tr("Break link") : tr("Break %n links", nullptr, int(links.size())), this,
                                    [this, ids] { emit breakWanted(ids); });
        end->setObjectName(QStringLiteral("breakLink"));
    }
    emit menuOpens(*menu, event.position(), point);
    menu->popup(point);
    return true;
}

bool SketchConstrain::key(QKeyEvent &event) {
    if (!m_active || event.type() == QEvent::KeyRelease || event.key() != Qt::Key_Space || event.modifiers() != Qt::NoModifier)
        return false;
    event.accept();
    if (event.type() != QEvent::KeyPress || event.isAutoRepeat())
        return true;
    if (m_picks.items().isEmpty())
        emit repeatWanted();
    else
        pickAt(m_viewport.mapToGlobal(m_at.value_or(QPointF(m_viewport.rect().center()))).toPoint());
    return true;
}
