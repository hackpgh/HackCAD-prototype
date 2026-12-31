#include "tutorial_mode.h"

#include "export_mode.h"
#include "project.h"
#include "settings.h"
#include "side_panel.h"
#include "sketch_command.h"
#include "tool_register.h"
#include "translations.h"
#include "viewport.h"

#include <QAction>
#include <QBoxLayout>
#include <QComboBox>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QLineEdit>
#include <QPushButton>
#include <QScopedValueRollback>

#include <algorithm>
#include <climits>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** How often the ring is put where its control is now, in ms: controls come, go and move without a word. */
constexpr int LOOK_MS = 150;

QByteArray jsonOf(const QJsonObject &object) { return QJsonDocument(object).toJson(QJsonDocument::Compact); }

} // namespace

TutorialMode::TutorialMode(const ModeHost &host)
    : m_host(host), m_panel(new TutorialPanel), m_controls(std::make_unique<TutorialControls>(host, m_panel->exportButton())),
      m_pointer(new TutorialPointer(host.viewport, *m_panel)), m_goTo(new QAction(tr("Go to the &marked control"), this)) {
    setParent(&host.owner);
    m_panel->hide();
    host.properties.insertWidget(0, m_panel);
    m_goTo->setObjectName(u"tutorialGoTo"_s);
    m_goTo->setShortcut(Qt::CTRL | Qt::Key_J);
    m_goTo->setMenuRole(QAction::NoRole);
    m_goTo->setVisible(false);
    connect(m_goTo, &QAction::triggered, this, &TutorialMode::goToControl);
    connect(m_panel, &TutorialPanel::showMeWanted, this, &TutorialMode::showMe);
    connect(m_panel, &TutorialPanel::backWanted, this, &TutorialMode::back);
    connect(m_panel, &TutorialPanel::onWanted, this, &TutorialMode::on);
    connect(m_panel, &TutorialPanel::undoWanted, this, &TutorialMode::undoToStep);
    connect(m_panel, &TutorialPanel::leaveWanted, this, &TutorialMode::leave);
    connect(m_panel, &TutorialPanel::ownWanted, this, &TutorialMode::ownWanted);
    connect(m_panel, &TutorialPanel::anotherWanted, this, &TutorialMode::anotherWanted);
    connect(m_panel, &TutorialPanel::exportWanted, this, [this] {
        if (auto *exports = m_host.modes.find<ExportMode>())
            exports->open();
    });
    // After the tool that made the change has ended, which waits for the rebuild to tell whether its step could be built.
    m_soon.setSingleShot(true);
    connect(&m_soon, &QTimer::timeout, this, [this] {
        if (!m_host.project.rebuild().isRunning)
            refresh();
    });
    connect(&host.project, &Project::changed, &m_soon, qOverload<>(&QTimer::start));
    connect(&host.project, &Project::rebuildMoved, &m_soon, qOverload<>(&QTimer::start));
    connect(&host.project, &Project::opened, this, [this] {
        if (!m_isBusy)
            end(); // another project, or none; what was reached is kept
    });
    connect(&host.project, &Project::fileMade, this, [this](const QString &kind) {
        if (isOn() && !m_made.contains(kind)) {
            m_made << kind;
            refresh();
        }
    });
    m_look.setInterval(LOOK_MS);
    connect(&m_look, &QTimer::timeout, this, &TutorialMode::look);
    connect(m_pointer, &TutorialPointer::moved, this, [this] {
        if (m_look.isActive())
            look();
    });
    join(host.modes);
}

TutorialMode::~TutorialMode() {
    delete m_pointer;
    delete m_panel;
}

void TutorialMode::begin(const TutorialOffer &offer) {
    start(offer, {});
    if (isOn())
        keep(true); // from the first minute on it can be continued
}

void TutorialMode::resume(const TutorialOffer &offer, const QJsonObject &progress) { start(offer, progress); }

void TutorialMode::start(const TutorialOffer &offer, const QJsonObject &progress) {
    end();
    m_offer = offer;
    m_made = progress["made"_L1].toVariant().toStringList();
    m_skipped.clear();
    for (const auto &number : progress["skipped"_L1].toArray())
        m_skipped << number.toInt();
    const auto now = read();
    if (!now)
        return end();
    m_steps = now->steps;
    m_current = now->current;
    m_holds = now->holds;
    m_mark = now->undo;
    m_backAt = 0;
    m_isOff = false;
    m_before = m_current > 1 ? coreWords(m_steps[m_current - 2]["text"_L1].toString()) : QString();
    m_goTo->setVisible(true);
    m_look.start();
    if (const auto *area = m_host.owner.findChild<PanelArea *>()) // made after the modes; queued, since it is told while the window lays itself out
        connect(area, &PanelArea::panelsChanged, this, &TutorialMode::put, Qt::ConnectionType(Qt::QueuedConnection | Qt::UniqueConnection));
    if (m_current > 0)
        m_controls->reveal(actions());
    show();
    put();
    m_panel->show();
    if (m_current > 0)
        m_panel->announce();
}

void TutorialMode::end() {
    if (!isOn())
        return;
    m_look.stop();
    m_pointer->stop();
    m_pointer->pointAt({});
    m_goTo->setVisible(false);
    m_offer.reset();
    m_steps = {};
    m_action = {};
    m_panel->hide();
}

std::optional<TutorialMode::Progress> TutorialMode::read() const {
    QJsonArray skipped;
    for (const auto number : m_skipped)
        skipped << number;
    const auto answer = m_host.project.query(u"tutorial"_s, jsonOf({{u"tutorial"_s, m_offer->id},
                                                                     {u"made"_s, QJsonArray::fromStringList(m_made)},
                                                                     {u"skipped"_s, skipped}}));
    const auto progress = answer ? QJsonDocument::fromJson(*answer).object() : QJsonObject();
    if (!progress.contains("steps"_L1))
        return {};
    return Progress{progress["steps"_L1].toArray(), progress["current"_L1].toInt(), progress["holds"_L1].toInt(), progress["undo"_L1].toInt()};
}

QJsonArray TutorialMode::actions() const { return m_steps.at(m_current - 1)["do"_L1].toArray(); }

/** Looks at the document after a change: is the step done, or did the member do something else? */
void TutorialMode::refresh() {
    if (!isOn() || m_isBusy || m_host.project.isClosed())
        return;
    const auto now = read();
    if (!now)
        return;
    const auto was = m_current;
    const auto order = [](int current) { return current == 0 ? INT_MAX : current; };
    const bool isNearer = order(now->current) > order(was) || (now->current == was && now->holds > m_holds);
    m_steps = now->steps;
    m_current = now->current;
    m_holds = now->holds;
    if (isNearer || now->undo < m_mark) {
        m_mark = now->undo;
        m_isOff = false;
    } else {
        m_isOff = now->undo > m_mark;
    }
    if (m_current == was)
        return show();
    m_backAt = 0;
    m_pointer->stop();
    const bool isForward = order(m_current) > order(was);
    m_before = m_current > 1 ? coreWords(m_steps[m_current - 2]["text"_L1].toString()) : QString();
    if (isForward)
        keep(true);
    if (m_current == 0) {
        QList<std::pair<QString, QString>> others;
        for (const auto &offer : tutorialOffers(m_host.project))
            if (offer.id != m_offer->id)
                others << std::pair(offer.id, offer.name);
        m_panel->showEnd(m_offer->finished, others);
        m_pointer->pointAt({});
        m_goTo->setVisible(false);
        m_look.stop();
        return;
    }
    m_isNew = true;
    m_goTo->setVisible(true);
    if (!m_look.isActive())
        m_look.start();
    m_controls->reveal(actions());
    show();
    m_panel->announce();
}

/** Fills the panel and puts the ring where it belongs. */
void TutorialMode::show() {
    if (!isOn() || m_current == 0)
        return;
    const auto number = m_backAt > 0 ? m_backAt : m_current;
    const auto step = m_steps.at(number - 1);
    const auto steps = int(m_steps.size());
    const auto was = std::exchange(m_action, m_controls->next(actions()));
    // A field that waits for a size has the keys, so that it is enough to type; that of a sketch takes them from the view.
    if (auto *field = qobject_cast<QLineEdit *>(m_action.place.widget.data());
        field && m_action.data.contains("keys"_L1) && m_action.data["using"_L1] != "rectangle"_L1 && was.data != m_action.data && !field->hasFocus()) {
        field->setFocus(Qt::OtherFocusReason);
        field->selectAll();
    }
    TutorialPage page;
    page.name = m_offer->name;
    page.number = number;
    page.steps = steps;
    page.done = m_current - 1;
    page.minutes = int(std::ceil(double(m_offer->minutes) * (steps - m_current + 1) / steps));
    page.before = m_before;
    page.text = coreWords(step["text"_L1].toString());
    page.why = coreWords(step["why"_L1].toString());
    page.isBack = m_backAt > 0;
    if (page.isBack)
        for (const auto &action : step["do"_L1].toArray())
            page.actions << coreWords(action["text"_L1].toString());
    else
        page.actions << m_action.text;
    page.isOff = m_isOff && !page.isBack && m_host.tools.active().isEmpty(); // a step that is open again is a change too
    page.exports = std::ranges::any_of(actions(), [](const auto &action) { return action["control"_L1] == "export"_L1; });
    m_panel->showStep(page);
    if (!m_pointer->isShowing())
        m_pointer->pointAt(page.isBack ? TutorialPlace() : m_action.place);
}

void TutorialMode::look() {
    put();
    // The step that was just made is selected, by a tool that may still be at work when the next step begins.
    if (m_isNew && m_current > 0 && !m_host.project.rebuild().isRunning && m_host.tools.active().isEmpty()) {
        m_isNew = false;
        m_controls->freeHands(actions());
    }
    show();
}

/** Keeps the panel where it is seen: above the properties, or over the view while those are away. */
void TutorialMode::put() {
    if (!isOn())
        return;
    const auto *area = m_host.owner.findChild<PanelArea *>();
    const bool isBeside = area && (!area->isNarrow() || area->isPanelOpen(PanelArea::Right));
    auto &place = isBeside ? m_host.properties : m_host.aboveView;
    if (place.indexOf(m_panel) < 0) {
        m_panel->setFlat(!isBeside);
        place.insertWidget(0, m_panel);
        m_panel->show();
    }
}

/** Saves the project when asked, and writes down how far the member is. */
void TutorialMode::keep(bool saves) {
    if (!m_save)
        return;
    if (m_current == 0) {
        m_save();
        return m_host.settings.keepTutorial(m_offer->id, {});
    }
    QString path;
    {
        const QScopedValueRollback busy(m_isBusy, true);
        path = saves ? m_save() : m_host.project.path();
    }
    if (path.isEmpty())
        return; // it could not be saved: ProjectFiles has said so
    QJsonArray skipped;
    for (const auto number : m_skipped)
        skipped << number;
    m_host.settings.keepTutorial(m_offer->id, {{u"path"_s, path},
                                               {u"step"_s, m_current},
                                               {u"steps"_s, m_steps.size()},
                                               {u"made"_s, QJsonArray::fromStringList(m_made)},
                                               {u"skipped"_s, skipped}});
}

void TutorialMode::leave() {
    if (!isOn())
        return;
    if (m_current > 0)
        keep(true);
    end();
    m_host.viewport.setFocus();
}

void TutorialMode::undoToStep() {
    if (!isOn())
        return;
    m_controls->endTools();
    {
        const QScopedValueRollback busy(m_isBusy, true);
        for (auto now = read(); now && now->undo > m_mark; now = read()) {
            const auto before = now->undo;
            m_host.project.undo();
            if (const auto after = read(); !after || after->undo >= before)
                break; // it cannot be taken back
        }
    }
    refresh();
}

void TutorialMode::skip() {
    if (!isOn() || m_current == 0)
        return;
    m_pointer->stop();
    m_controls->endTools();
    refresh(); // a sketch that was finished may have been the rest of it
    if (m_current == 0)
        return;
    const auto number = m_current;
    const auto commandsOf = [&](const Progress &progress) { return progress.steps.at(number - 1)["commands"_L1].toArray(); };
    QString problem;
    {
        const QScopedValueRollback busy(m_isBusy, true);
        auto now = read();
        const auto count = now ? commandsOf(*now).size() : 0;
        const auto group = newId(); // one undo takes back the whole step
        const auto run = [&](const QString &type, const QJsonObject &args) {
            if (!m_host.project.execute(commandText(type, args, group)))
                problem = m_host.project.problem();
        };
        if (count > 0 && m_host.project.parts().isEmpty()) // as the first sketch of a member makes it
            run(u"create_part"_s, {{u"name"_s, QCoreApplication::translate("SketchPlacement", "Part 1")}});
        for (qsizetype i = 0; i < count && problem.isEmpty() && now && now->current == number; ++i, now = read()) {
            const auto command = commandsOf(*now).at(i).toObject();
            run(command["type"_L1].toString(), command["args"_L1].toObject());
        }
        if (now && now->current == number && problem.isEmpty()) {
            if (now->steps.at(number - 1).toObject().contains("made"_L1))
                m_skipped << number;
            else
                problem = tr("This step could not be done for you.");
        }
    }
    refresh();
    if (!problem.isEmpty())
        m_panel->showProblem(tr("%1 Undo to the last step and try it by hand.").arg(problem));
}

void TutorialMode::back() {
    const auto from = m_backAt > 0 ? m_backAt : m_current;
    if (from > 1)
        m_backAt = from - 1;
    m_pointer->stop();
    show();
    m_panel->announce();
}

/** Skip step, or Next. */
void TutorialMode::on() {
    if (m_backAt == 0)
        return skip();
    m_backAt = m_backAt + 1 == m_current ? 0 : m_backAt + 1;
    show();
    m_panel->announce();
}

void TutorialMode::showMe() {
    if (!isOn() || m_current == 0)
        return;
    m_backAt = 0;
    show();
    const auto &data = m_action.data;
    auto &view = m_host.viewport;
    if (data["control"_L1] == "view"_L1 && m_action.place && !m_action.place.isPoint) { // the place to click lies outside of what is seen
        view.zoomToFit();
        show();
    }
    if (!m_action.place)
        return;
    QString keys;
    for (const auto key : data["keys"_L1].toString()) {
        if (key == '\t'_L1)
            keys += tr("   Tab   ");
        else if (key == '\n'_L1)
            keys += tr("   Enter");
        else
            keys += key;
    }
    if (const auto *list = qobject_cast<const QComboBox *>(m_action.place.widget.data()))
        keys = list->itemText(list->findData(data["choose"_L1].toString()));
    QList<TutorialGesture> gestures;
    const auto around = [&view](const QPointF &at) { return TutorialPlace{&view, QRectF(at.x() - 12, at.y() - 12, 24, 24), true}; };
    if (const auto at = data.contains("move"_L1) ? m_controls->pointOf(data["move"_L1].toArray()) : std::nullopt)
        gestures << TutorialGesture{around(*at), {}};
    for (const auto &click : data["control"_L1] == "view"_L1 ? data["click"_L1].toArray() : QJsonArray())
        if (const auto at = m_controls->pointOf(click.toArray()))
            gestures << TutorialGesture{around(*at), {}};
    if (gestures.isEmpty() || data.contains("move"_L1))
        gestures << TutorialGesture{m_action.place, keys};
    m_pointer->show(gestures);
}

void TutorialMode::goToControl() {
    if (!isOn() || m_current == 0)
        return;
    m_backAt = 0;
    m_controls->reveal(actions());
    show();
    auto *widget = m_action.place.widget.data();
    if (!widget)
        return;
    widget->window()->activateWindow();
    if (widget->focusPolicy() == Qt::NoFocus)
        widget->setFocusPolicy(Qt::StrongFocus);
    widget->setFocus(Qt::ShortcutFocusReason);
}
