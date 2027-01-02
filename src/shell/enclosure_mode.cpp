#include "enclosure_mode.h"

#include "drawing.h"
#include "joint_ghost.h"
#include "model_tree.h"
#include "port_rows.h"
#include "project.h"
#include "renderer.h"
#include "selection.h"
#include "step_edit.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>

#include <optional>
#include <vector>

using namespace Qt::StringLiterals;

EnclosureMode::EnclosureMode(const ModeHost &host) : PreviewedMode(host, u"board_enclosure_preview"_s), m_panel(new EnclosurePanel(host.project, host.properties.parentWidget())) {
    setUp(u"enclosure"_s, *m_panel, host);
    opens(u"board_enclosure"_s, u"enclosure"_s); // R-HIST-013
    if (auto *steps = host.modes.find<StepEdit>()) // all settings are those of the base
        steps->offer(u"board_enclosure_lid"_s, [this](const QString &lid) {
            const auto text = m_project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, lid}}).toJson());
            const auto base = QJsonDocument::fromJson(text.value_or(QByteArray()))["settings"_L1]["of"_L1].toString();
            return !base.isEmpty() && editStep(base, u"board_enclosure"_s, u"enclosure"_s);
        });
    listen(*m_panel);
    followProject();
    connect(&m_panel->ports(), &PortRows::pointedChanged, this, [this] { m_viewport.update(); });
    connect(&host.tree, &ModelTree::enclosureWanted, this, &EnclosureMode::startWith);
    join(host.modes);
}

void EnclosureMode::startWith(const QString &board) {
    m_tools.start(u"enclosure"_s);
    if (!isOn())
        return;
    m_panel->setBoard(board);
    show();
}

void EnclosureMode::begin() {
    forgetAnswer();
    m_panel->reset();
    const auto boards = caseBoards(m_project);
    const auto &items = m_selection.items();
    auto board = items.empty() ? QString() : boardNear(m_project, boards, QString::fromStdString(items.front().body));
    if (board.isEmpty() && boards.size() == 1)
        board = boards.first().feature;
    m_panel->setBoard(board);
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

void EnclosureMode::forget() {
    forgetAnswer();
    m_panel->nameParts(false);
}

bool EnclosureMode::load(const QJsonObject &step) {
    m_panel->load(step["settings"_L1].toObject(), step["formulas"_L1].toObject());
    show();
    return true;
}

void EnclosureMode::show() {
    if (!isOn())
        return;
    present(!m_panel->chosenBoard().isEmpty(), [this] { m_panel->enter(); });
    ask();
}

void EnclosureMode::useBody(const QString &body) {
    if (const auto board = boardNear(m_project, caseBoards(m_project), body); !board.isEmpty())
        m_panel->setBoard(board);
}

QJsonObject EnclosureMode::wish() const {
    if (m_panel->chosenBoard().isEmpty())
        return {{u"args"_s, QJsonObject()}}; // the boards that there are
    if (!m_panel->sizes().isComplete())
        return {};
    auto args = m_panel->arguments();
    if (!edited().isEmpty())
        args.insert(u"feature"_s, edited());
    return {{u"args"_s, args}};
}

void EnclosureMode::take(const QJsonObject &answer) {
    m_panel->showPreview(answer);
    m_panel->setAcceptable(answer.contains("size"_L1));
}

void EnclosureMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn() || !conditionIsMet() || !answer().contains("size"_L1))
        return;
    render::Drawing walls(render::Plane{}), openings(render::Plane{}), pointed(render::Plane{});
    for (const auto side : {"base"_L1, "lid"_L1})
        for (const auto &line : answer()[side].toArray()) {
            std::vector<render::Vec3> points;
            for (const auto &at : line.toArray())
                points.push_back(vectorIn(at));
            walls.line_in_space(points);
        }
    const auto chosen = m_panel->ports().pointed();
    for (const auto &port : answer()["ports"_L1].toArray())
        if (port["on"_L1].toBool() && port["corners"_L1].isArray())
            (port["id"_L1] == chosen ? pointed : openings).line_in_space(closedLine(port["corners"_L1]));
    addLines(view, walls, colours.ghost, 1.5F);
    addLines(view, openings, colours.ghost, 2);
    addLines(view, pointed, colours.accent, 4);
}

bool EnclosureMode::click(const QPointF &at) { return clickBody(at); }

std::optional<QString> EnclosureMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->chosenBoard().isEmpty())
        return m_panel->boards().count() == 0 ? tr("Place a module or draw a board first, there is no board yet") : tr("Click a board or a mounting plate.");
    return tr("The lid is shown lifted · Untick an opening that you do not need · Enter makes the case");
}

bool EnclosureMode::hintIsNeeded() const { return isOn() && m_panel->chosenBoard().isEmpty(); }

/** What stands in the way is a message, which stays in full (R-TYPE-014 C4). */
bool EnclosureMode::hintFades() const { return isOn() && m_panel->boards().count() > 0; }

std::optional<bool> EnclosureMode::hasOwnPick(const QString &what) const {
    return what == "board"_L1 ? std::optional(!m_panel->chosenBoard().isEmpty()) : std::nullopt;
}

bool EnclosureMode::readFields() { return m_panel->sizes().enter(); }

std::optional<ModelOperationMode::Command> EnclosureMode::command(QString *why) const {
    if (!why && edited().isEmpty()) // the base asks so for a ghost of the step; this tool draws its own
        return std::nullopt;
    if (lacks(m_panel->chosenBoard().isEmpty()   ? tr("Click a board or a mounting plate.")
              : !m_panel->sizes().isComplete() ? tr("Type the sizes of the case")
                                               : QString(),
              why))
        return std::nullopt;
    return Command{.type = u"add_board_enclosure"_s, .args = m_panel->arguments()};
}

void EnclosureMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString EnclosureMode::saying(const QString &name) const { return tr("%1 added, a base and a lid").arg(name); }
