#include "position_mode.h"

#include "assembly_scene.h"
#include "assembly_work.h"
#include "picked_place.h"
#include "position_rows.h"
#include "project.h"
#include "stock_facts.h"
#include "theme.h"
#include "viewport.h"

#include <QAccessible>
#include <QBoxLayout>
#include <QJsonArray>
#include <QLocale>
#include <QMouseEvent>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** Whether the kinds of picks for a rule are always whole parts, for the one at a place in the list. */
bool isOfParts(const QString &kind, qsizetype at) { return kind == "spacing"_L1 || kind == "lock"_L1 || (kind == "symmetric"_L1 && at < 2); }

/** A value as the panel shows it. */
QString valueWords(const Project &project, const QString &kind, double value) {
    return kind == "angle"_L1 ? QString::number(value, 'g', 6) : lengthWords(project, value);
}

} // namespace

PositionMode::PositionMode(const ModeHost &host, AssemblyWork &work, QObject *parent)
    : AssemblyTool(host, work, new PositionPanel(host.project, host.properties.parentWidget()), parent), m_panel(&static_cast<PositionPanel &>(shownPanel())),
      m_clash(work, host.viewport, nullptr), m_trial(host.project, u"mate_preview"_s, [this](const QJsonObject &answer) { show(answer); }) {
    connect(m_panel, &PositionPanel::kindWanted, this, [this](const QString &kind) { start(kind); });
    connect(m_panel, &PositionPanel::pickDropped, this, &PositionMode::drop);
    connect(m_panel, &PositionPanel::backWanted, this, &PositionMode::leaveDraft);
    connect(m_panel, &PositionPanel::alongWanted, this, [this](const QString &along) {
        if (!m_draft)
            return;
        m_draft->along = along;
        m_draft->hasOtherWay = true;
        m_draft->awaitsValue = PositionPanel::hasValue(m_draft->kind);
        tryIt();
    });
    auto &rows = m_panel->rows();
    connect(&rows, &PositionRows::editWanted, this, [this](const QString &placing) { edit(placing, false); });
    connect(&rows, &PositionRows::pickAgainWanted, this, [this](const QString &placing) { edit(placing, true); });
    connect(&rows, &PositionRows::offWanted, this, [this](const QString &placing, bool isOff) {
        leaveDraft();
        if (make(u"edit_placing"_s, {{"placing"_L1, placing}, {"off"_L1, isOff}}))
            refresh();
    });
    connect(&rows, &PositionRows::deleteWanted, this, [this](const QString &placing) {
        leaveDraft();
        if (make(u"delete_placings"_s, {{"placings"_L1, QJsonArray{placing}}}))
            refresh();
    });
    connect(&m_clash, &PositionClash::wayKept, this, [this](int way) {
        if (!m_refused || way < 0 || way >= m_ways.size())
            return;
        auto args = *std::exchange(m_refused, std::nullopt);
        args.insert("without"_L1, QJsonArray::fromStringList(args["without"_L1].toVariant().toStringList() + m_ways[way]));
        if (make(QString(m_refusedType), args))
            done();
    });
    connect(&m_clash, &PositionClash::measureWanted, this, [this] {
        if (!m_refused)
            return;
        auto args = *std::exchange(m_refused, std::nullopt);
        args.insert("off"_L1, true);
        if (make(QString(m_refusedType), args))
            done();
    });
    connect(&m_clash, &PositionClash::oldKept, this, [this] {
        m_refused.reset();
        leaveDraft();
    });
    connect(&work, &AssemblyWork::choiceChanged, this, &PositionMode::takeChosen);
    connect(&work, &AssemblyWork::stateChanged, this, [this] {
        if (isInUse())
            refresh();
    });
}

PositionMode::~PositionMode() = default;

void PositionMode::open() {
    if (!m_work.isShown())
        return;
    const auto chosen = m_work.chosen();
    m_work.openGroup(m_work.place());
    close();
    for (const auto &path : chosen)
        m_picks << wholeOf(AssemblyList::lastOf(path));
    m_work.setPositioning(true);
    AssemblyTool::begin();
}

void PositionMode::forget() {
    m_trial.cancel();
    m_clash.drop();
    m_refused.reset();
    m_picks.clear();
    m_draft.reset();
    m_hovered.reset();
    m_state.clear();
    m_work.showElsewhere({});
    m_work.setPositioning(false);
}

// ------------------------------------------------------------------------------------------------------------------- what is picked

PositionMode::Pick PositionMode::wholeOf(const QString &instance) const {
    const auto *one = m_work.list().instance(AssemblyList::join(m_work.open(), instance));
    return {.instance = instance, .words = one ? one->name : QString(), .place = {{"place"_L1, instance}}, .item = {}};
}

/** Parts that are chosen in the tree are picked as a whole. */
void PositionMode::takeChosen() {
    if (!isInUse() || m_work.chosen().isEmpty())
        return;
    for (const auto &path : m_work.chosen())
        if (const auto unit = AssemblyList::unitIn(path, m_work.open()); !unit.isEmpty())
            take(wholeOf(AssemblyList::lastOf(unit)));
    // the tree is still telling whom it chose
    QMetaObject::invokeMethod(this, [this] {
        if (isInUse())
            m_work.choose({});
    }, Qt::QueuedConnection);
}

void PositionMode::take(const Pick &pick) {
    m_clash.drop();
    m_refused.reset();
    const auto same = std::ranges::find(m_picks, pick.instance, &Pick::instance);
    if (same != m_picks.end()) {
        *same = pick; // another place on it
    } else if (m_draft && m_draft->kind != "spacing"_L1 && !m_picks.isEmpty()) {
        const auto at = m_draft->next;
        m_picks[at >= 0 && at < m_picks.size() ? at : m_picks.size() - 1] = pick;
    } else {
        m_picks << pick;
    }
    if (m_draft) {
        m_draft->next = -1;
        m_draft->hasOtherEnds = true;
        m_draft->along.clear();
        m_draft->hasOtherWay = false;
        m_draft->awaitsValue = m_draft->kind == "distance"_L1 || m_draft->kind == "angle"_L1;
    }
    tryIt();
}

void PositionMode::drop(int pick) {
    if (pick < 0 || pick >= m_picks.size())
        return;
    m_picks.removeAt(pick);
    if (m_draft && !fitting().contains(m_draft->kind))
        return leaveDraft();
    if (m_draft)
        m_draft->hasOtherEnds = true;
    tryIt();
}

QStringList PositionMode::fitting() const {
    switch (m_picks.size()) {
    case 0:
        return {};
    case 1:
        return {u"lock"_s};
    case 2: {
        QStringList kinds{u"centre"_s, u"distance"_s, u"align"_s, u"spacing"_s, u"angle"_s};
        if (std::ranges::none_of(m_picks, &Pick::isWhole))
            kinds << u"concentric"_s;
        return kinds;
    }
    case 3:
        return {u"spacing"_s, u"symmetric"_s};
    default:
        return {u"spacing"_s};
    }
}

// --------------------------------------------------------------------------------------------------------------- one rule at a time

void PositionMode::start(const QString &kind) {
    if (!isInUse() || m_draft || !fitting().contains(kind))
        return;
    m_draft = Draft{.kind = kind, .placing = {}, .along = {}, .before = {}};
    if (!PositionPanel::hasValue(kind) && kind != "align"_L1) { // there is nothing to ask
        if (const auto args = arguments(); args && make(type(), *args))
            done();
        return;
    }
    m_draft->awaitsValue = kind != "spacing"_L1 && kind != "align"_L1;
    refresh();
    m_panel->setFormula({}, PositionPanel::hasValue(kind));
    tryIt();
}

void PositionMode::edit(const QString &placing, bool again) {
    const auto *found = m_work.placements().placing(placing);
    if (!isInUse() || !found)
        return;
    leaveDraft();
    Draft draft{.kind = found->kind, .placing = placing, .along = found->along, .before = {}};
    if (found->value)
        draft.before = found->formula.isEmpty() ? valueWords(m_project, found->kind, *found->value) : found->formula;
    m_picks.clear();
    for (const auto &end : found->ends) {
        if (end.isLost && draft.next < 0)
            draft.next = m_picks.size();
        m_picks << Pick{.instance = end.instance, .words = end.words, .place = end.pick, .item = {}};
    }
    if (again && draft.next < 0)
        draft.next = m_picks.size() - 1;
    m_draft = draft;
    refresh();
    m_panel->setFormula(draft.before, PositionPanel::hasValue(draft.kind) && !again);
    tryIt();
}

/** Nothing is made or changed any more; the part stays picked. */
void PositionMode::leaveDraft() {
    m_clash.drop();
    m_refused.reset();
    if (m_draft && !m_draft->placing.isEmpty())
        m_picks = m_picks.isEmpty() || !m_work.list().instance(AssemblyList::join(m_work.open(), m_picks.first().instance)) ? QList<Pick>{}
                                                                                                                         : QList<Pick>{wholeOf(m_picks.first().instance)};
    m_draft.reset();
    if (isInUse())
        tryIt();
}

/** After a rule was made or changed: the part stays picked for the next one. */
void PositionMode::done() {
    if (!m_picks.isEmpty())
        m_picks = {wholeOf(m_picks.first().instance)};
    m_draft.reset();
    tryIt();
    m_panel->enter();
}

QString PositionMode::type() const { return m_draft && !m_draft->placing.isEmpty() ? u"edit_placing"_s : u"add_placing"_s; }

/** What the command gets; nothing while a value is missing that is needed. */
std::optional<QJsonObject> PositionMode::arguments() const {
    const auto &draft = *m_draft;
    const bool isNew = draft.placing.isEmpty();
    QJsonObject args = isNew ? inOpen({{"kind"_L1, draft.kind}}) : QJsonObject{{"placing"_L1, draft.placing}};
    if (isNew || draft.hasOtherEnds) {
        QJsonArray ends;
        for (qsizetype i = 0; i < m_picks.size(); ++i)
            ends.append(isOfParts(draft.kind, i) ? QJsonObject{{"place"_L1, m_picks[i].instance}} : m_picks[i].place);
        args.insert("ends"_L1, ends);
        const auto facing = frame().unturned(m_view.camera().back());
        args.insert("facing"_L1, QJsonArray{facing.x, facing.y, facing.z});
    }
    if (!draft.along.isEmpty() && (isNew || draft.hasOtherWay || draft.hasOtherEnds))
        args.insert("along"_L1, draft.along);
    if (!PositionPanel::hasValue(draft.kind) || draft.awaitsValue)
        return args;
    const auto formula = m_panel->liveFormula();
    if (formula.isEmpty()) {
        if (draft.kind != "spacing"_L1 || m_picks.size() < 3)
            return {};
        args.insert("value"_L1, QJsonValue::Null);
    } else if (isNew || formula != draft.before) { // what is only shown rounded stays as it is
        args.insert("value"_L1, formula);
    }
    return args;
}

/** Runs a command; when the core refuses, asks it what is in the way. */
bool PositionMode::make(const QString &type, const QJsonObject &args) {
    m_trial.cancel();
    m_clash.drop();
    if (run(type, args)) {
        m_refused.reset();
        m_panel->refuse({});
        return true;
    }
    if (type != "delete_placings"_L1) {
        m_refusedType = type;
        m_refused = args;
        if (!m_trial.read({{"type"_L1, type}, {"args"_L1, args}}))
            m_refused.reset(); // the panel has said why already
    }
    if (m_draft && !PositionPanel::hasValue(m_draft->kind) && m_draft->kind != "align"_L1 && m_draft->placing.isEmpty())
        m_draft.reset(); // its button can be clicked again
    refresh();
    return false;
}

bool PositionMode::accept() {
    if (!isInUse() || !m_draft || !m_panel->readValue())
        return false;
    const auto args = arguments();
    if (!args)
        return false;
    if (args->size() == 1 && args->contains("placing"_L1)) { // nothing is different
        leaveDraft();
        return true;
    }
    if (!make(type(), *args))
        return false;
    done();
    return true;
}

void PositionMode::escape() {
    if (m_clash.isAsking()) {
        m_clash.drop();
        m_refused.reset();
    } else if (m_draft) {
        leaveDraft();
    } else {
        close();
    }
}

// ------------------------------------------------------------------------------------------------------------------ what comes of it

void PositionMode::tryIt() {
    m_clash.drop();
    m_refused.reset();
    refresh();
    const auto args = m_draft && canAsk() ? arguments() : std::nullopt;
    if (!args) {
        m_trial.cancel();
        m_work.showElsewhere({});
        m_panel->refuse(m_draft && canAsk() && m_draft->kind == "spacing"_L1 ? tr("Type how far apart the parts are.") : QString());
        m_panel->setAcceptable(false);
        return;
    }
    if (!m_trial.read({{"type"_L1, type()}, {"args"_L1, *args}})) {
        m_panel->refuse(m_project.problem());
        m_panel->setAcceptable(false);
    }
}

void PositionMode::show(const QJsonObject &answer) {
    if (!isInUse())
        return;
    if (m_refused)
        return ask(answer);
    if (!m_draft)
        return;
    const bool holds = answer["holds"_L1].toBool();
    const auto placing = answer["placing"_L1];
    if (holds) {
        m_draft->along = placing["along"_L1].toString();
        if (std::exchange(m_draft->awaitsValue, false)) {
            m_panel->setFormula(valueWords(m_project, m_draft->kind, placing["value"_L1].toDouble()), true);
            m_view.update();
        }
    }
    m_work.showElsewhere(holds ? AssemblyWork::placedIn(answer) : QHash<QString, render::Placement>{});
    m_panel->refuse(holds ? QString() : answer["reason"_L1].toString());
    // with something in the way OK asks what shall go
    m_panel->setAcceptable(holds || !answer["conflicts"_L1].toArray().isEmpty() || !answer["placings"_L1].toArray().isEmpty());
    refresh();
}

/** Asks what shall go, when the core named what is in the way (R-ASM-011 C5 to C7). */
void PositionMode::ask(const QJsonObject &answer) {
    const auto &args = *m_refused;
    ClashQuestion question;
    question.said << ClashQuestion::Said{.text = answer["reason"_L1].toString(), .rules = {}};
    m_ways.clear();
    const auto *was = m_work.placements().placing(args["placing"_L1].toString());
    const auto kind = was ? was->kind : args["kind"_L1].toString();
    const bool hasValue = PositionPanel::hasValue(kind);
    auto wanted = args["value"_L1].toString();
    if (wanted.isEmpty() && was)
        wanted = was->value ? valueWords(m_project, kind, *was->value) : QString();
    if (wanted.isEmpty() || !hasValue)
        wanted = PositionPanel::nameOf(kind);
    const auto add = [&](const QString &id, const QString &words) {
        question.ways << ClashQuestion::Way{
            .rules = {id}, .removes = words, .text = tr("Keep %1 · removes: %2", "a new rule or its value, and the rule that goes for it").arg(wanted, words), .entities = {}};
        m_ways << QStringList{id};
    };
    const auto placings = answer["placings"_L1].toArray();
    for (qsizetype i = placings.size(); i-- > 0;) // the one that was added last comes first
        if (const auto *one = m_work.placements().placing(placings[i].toString()))
            add(one->id, one->words);
    for (const auto &id : answer["conflicts"_L1].toArray())
        if (const auto *mate = m_work.mates().mate(id.toString()))
            add(mate->id, tr("joint %1", "the parts of a joint").arg(m_work.pairOf(*mate)));
    if (question.ways.isEmpty()) {
        m_refused.reset();
        return m_panel->refuse(answer["reason"_L1].toString());
    }
    question.old = tr("Keep it as it is");
    if (const auto now = answer["measured"_L1]; hasValue && now.isDouble()) {
        const auto words = valueWords(m_project, kind, now.toDouble());
        question.old = tr("Keep %1", "the value that there is").arg(words);
        question.measure = tr("Show (%1), don't enforce it", "the value that there is").arg(words);
    }
    QStringList about;
    for (const auto &pick : std::as_const(m_picks))
        about << AssemblyList::join(m_work.open(), pick.instance);
    if (was && about.isEmpty())
        for (const auto &end : was->ends)
            about << AssemblyList::join(m_work.open(), end.instance);
    m_work.showElsewhere({}); // C6
    m_panel->refuse(tr("These rules disagree. Choose in the view what to keep.")); // the card says which
    m_clash.ask(question, about);
}

void PositionMode::follow() {
    const auto isGone = [this](const Pick &pick) { return !m_work.list().instance(AssemblyList::join(m_work.open(), pick.instance)); };
    if (m_draft && !m_draft->placing.isEmpty() ? !m_work.placements().placing(m_draft->placing) : std::ranges::any_of(m_picks, isGone))
        m_draft.reset();
    if (!m_draft)
        m_picks.removeIf(isGone);
    for (auto &pick : m_picks)
        if (pick.isWhole() && !isGone(pick))
            pick.words = wholeOf(pick.instance).words;
    tryIt();
}

void PositionMode::refresh() {
    PositionShown shown;
    const auto &placements = m_work.placements();
    for (const auto &pick : std::as_const(m_picks))
        shown.picks << pick.words;
    shown.fitting = fitting();
    if (m_draft) {
        shown.kind = m_draft->kind;
        shown.isEdit = !m_draft->placing.isEmpty();
        shown.along = m_draft->kind == "align"_L1 || m_draft->kind == "distance"_L1 ? m_draft->along : QString();
    }
    const auto level = m_work.list().groupAt(m_work.open());
    const auto first = m_picks.isEmpty() ? QString() : m_picks.first().instance;
    for (const auto &one : placements.placings)
        if (one.parent == level && (first.isEmpty() || std::ranges::any_of(one.ends, [&](const auto &end) { return end.instance == first; })))
            shown.rules << &one;
    if (!first.isEmpty()) {
        const auto *part = m_work.list().instance(AssemblyList::join(m_work.open(), first));
        shown.part = part ? part->name : m_picks.first().words;
    }
    const auto *state = first.isEmpty() ? nullptr : placements.state(first);
    if (state) {
        shown.state = state->words;
        shown.isPlaced = state->firmness == PlacementList::Firmness::Placed;
    }
    m_panel->show(shown);
    if (shown.state != std::exchange(m_state, shown.state) && !shown.state.isEmpty()) { // A1
        QAccessibleAnnouncementEvent event(m_panel, tr("%1: %2", "a part, and how firmly it is placed").arg(shown.part, shown.state));
        QAccessible::updateAccessibility(&event);
    }
    m_view.update();
    announce();
}

// --------------------------------------------------------------------------------------------------------------------- in the view

void PositionMode::draw(render::View &view, const ViewColours &) {
    view.hovered = m_hovered;
    for (const auto &pick : std::as_const(m_picks)) {
        if (pick.item) {
            view.selected.push_back(*pick.item);
            continue;
        }
        const auto path = AssemblyList::join(m_work.open(), pick.instance);
        for (const auto &[id, placed] : m_work.scene().bodies())
            if (const auto its = assembly_scene::pathOf(id); its == path || its.startsWith(path + u'/'))
                view.selected.push_back({.body = id, .kind = render::Kind::body, .number = 0});
    }
}

void PositionMode::hover(const std::optional<QPointF> &at) {
    m_hovered.reset();
    if (at && isShown() && !m_clash.isAsking())
        m_hovered = PickedPlace::under(m_view, m_work, *at);
}

bool PositionMode::click(const QPointF &at) {
    if (!isShown())
        return false;
    if (m_clash.isAsking())
        return true; // the card waits for an answer
    const auto picked = PickedPlace::at(m_view, m_work, m_project, at);
    if (!picked)
        return true;
    const auto instance = AssemblyList::lastOf(AssemblyList::unitIn(picked->path, m_work.open()));
    // The part that moves is meant as a whole by a click on a flat face of it; one more click there means that face.
    const bool moves = m_picks.isEmpty() || m_picks.first().instance == instance;
    const bool again = moves && !m_picks.isEmpty() && m_picks.first().isWhole() && m_onWhole == picked->item;
    m_onWhole.reset();
    if (!picked->problem.isEmpty() || picked->pick.isEmpty()) {
        take(wholeOf(instance));
    } else if (moves && !again && picked->sort == "plane"_L1) {
        take(wholeOf(instance));
        m_onWhole = picked->item;
    } else {
        take({.instance = instance, .words = picked->words, .place = picked->pick, .item = picked->item});
    }
    return true;
}

bool PositionMode::press(const QMouseEvent &event, bool twice) {
    return isShown() && event.button() == Qt::LeftButton && twice; // a double-click opens no sub-assembly while parts are picked
}

std::optional<QString> PositionMode::hint() const {
    if (!isInUse())
        return {};
    QString next;
    if (m_clash.isAsking())
        next = tr("Choose which constraint stays");
    else if (m_draft && m_draft->next >= 0)
        next = tr("Click what it holds to now");
    else if (m_draft && m_draft->kind == "distance"_L1)
        next = tr("Type the distance, then press Enter");
    else if (m_draft && m_draft->kind == "spacing"_L1)
        next = m_picks.size() > 2 ? tr("Type how far apart they are, or leave it empty to spread them evenly, then press Enter") : tr("Type how far apart they are, then press Enter");
    else if (m_draft && m_draft->kind == "angle"_L1)
        next = tr("Type the angle in degrees, then press Enter");
    else if (m_draft && m_draft->kind == "align"_L1)
        next = tr("Choose the direction, then press Enter");
    else if (m_draft)
        next = tr("Click something else that it holds to, then press Enter");
    else if (m_picks.isEmpty())
        next = tr("Click the part to position; it is the one that moves");
    else if (m_picks.size() == 1)
        next = tr("Click the part, face or edge to position it by");
    else
        next = tr("Choose a constraint, or click one more part");
    return tr("%1 · Esc goes back", "what to do next").arg(next);
}

std::optional<QString> PositionMode::name() const { return isInUse() ? std::optional(QString()) : std::nullopt; } // the panel has a title of its own
