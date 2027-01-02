#include "cutout_mode.h"

#include "drawing.h"
#include "enclosure_panel.h"
#include "joint_ghost.h"
#include "port_rows.h"
#include "project.h"
#include "renderer.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>

#include <optional>

using namespace Qt::StringLiterals;

CutoutMode::CutoutMode(const ModeHost &host) : PreviewedMode(host, u"board_cutouts_preview"_s), m_panel(new CutoutPanel(host.project, host.properties.parentWidget())) {
    setUp(u"cutout"_s, *m_panel, host);
    opens(u"board_cutouts"_s, u"cutout"_s); // R-HIST-013
    listen(*m_panel);
    followProject();
    connect(m_panel, &CutoutPanel::currentChanged, this, [this] { m_viewport.update(); });
    join(host.modes);
}

QJsonObject CutoutMode::offer() const {
    const auto text = m_project.query(u"board_cutouts_preview"_s, R"({"args":{}})");
    return QJsonDocument::fromJson(text.value_or(QByteArray())).object();
}

void CutoutMode::begin() {
    forgetAnswer();
    m_panel->reset();
    const auto there = offer();
    m_panel->showPreview(there);
    if (const auto &items = m_selection.items(); !items.empty())
        useBody(QString::fromStdString(items.front().body));
    if (m_panel->chosenBoard().isEmpty() && boardsIn(there).size() == 1)
        m_panel->setBoard(boardsIn(there).first().feature);
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

void CutoutMode::forget() {
    forgetAnswer();
    m_panel->nameParts(false);
}

bool CutoutMode::load(const QJsonObject &step) {
    m_panel->load(step["settings"_L1].toObject(), step["formulas"_L1].toObject());
    show();
    return true;
}

void CutoutMode::show() {
    if (!isOn())
        return;
    present(!m_panel->shell().isEmpty(), [this] { m_panel->enter(); });
    ask();
}

void CutoutMode::useBody(const QString &body) {
    if (const auto board = boardNear(m_project, boardsIn(offer()), body); !board.isEmpty())
        m_panel->setBoard(board);
    else
        m_panel->setShell(body);
}

QJsonObject CutoutMode::wish() const {
    if (m_panel->chosenBoard().isEmpty() || m_panel->shell().isEmpty())
        return {{u"args"_s, QJsonObject()}}; // the boards that there are
    if (!m_panel->sizes().isComplete())
        return {};
    auto args = m_panel->arguments();
    if (edited().isEmpty())
        args.insert(u"part"_s, partOf(m_panel->shell()));
    else
        args.insert(u"feature"_s, edited());
    return {{u"args"_s, args}};
}

void CutoutMode::take(const QJsonObject &answer) {
    m_panel->showPreview(answer);
    m_panel->setAcceptable(answer["count"_L1].toInt() > 0 && !answer.contains("problem"_L1));
}

void CutoutMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn() || !conditionIsMet())
        return;
    render::Drawing openings(render::Plane{}), chosen(render::Plane{});
    const auto current = m_panel->current(), pointed = m_panel->ports().pointed();
    for (const auto &control : answer()["controls"_L1].toArray())
        for (const auto &line : control["lines"_L1].toArray())
            (control["id"_L1].toString() == current ? chosen : openings).line_in_space(closedLine(line));
    for (const auto &port : answer()["ports"_L1].toArray())
        if (port["on"_L1].toBool() && port["corners"_L1].isArray())
            (port["id"_L1].toString() == pointed ? chosen : openings).line_in_space(closedLine(port["corners"_L1]));
    addLines(view, openings, colours.ghost, 2);
    addLines(view, chosen, colours.accent, 4);
}

bool CutoutMode::click(const QPointF &at) { return clickBody(at); }

std::optional<QString> CutoutMode::hint() const {
    if (!isOn())
        return {};
    if (m_panel->chosenBoard().isEmpty())
        return m_panel->boards().count() == 0 ? tr("Draw a board or place a module first, no board has buttons, ports or a display yet") : tr("Click the board.");
    if (m_panel->shell().isEmpty())
        return tr("Click the shell that the openings go into.");
    return m_panel->isForPorts()      ? tr("Untick any port you do not want an opening for")
           : m_panel->isForDisplays() ? tr("Untick any display you do not want a window for")
                                      : tr("Untick any control you do not want an opening for");
}

bool CutoutMode::hintIsNeeded() const { return isOn() && (m_panel->chosenBoard().isEmpty() || m_panel->shell().isEmpty()); }

/** What stands in the way is a message, which stays in full (R-TYPE-014 C4). */
bool CutoutMode::hintFades() const { return isOn() && m_panel->boards().count() > 0; }

std::optional<bool> CutoutMode::hasOwnPick(const QString &what) const {
    if (what == "board"_L1)
        return !m_panel->chosenBoard().isEmpty();
    return what == "shell"_L1 ? std::optional(!m_panel->shell().isEmpty()) : std::nullopt;
}

bool CutoutMode::readFields() { return m_panel->sizes().enter(); }

std::optional<ModelOperationMode::Command> CutoutMode::command(QString *why) const {
    if (!why && edited().isEmpty()) // the base asks so for a ghost of the step; this tool draws its own
        return std::nullopt;
    if (lacks(m_panel->chosenBoard().isEmpty()   ? tr("Click the board.")
              : m_panel->shell().isEmpty()       ? tr("Click the shell that the openings go into.")
              : !m_panel->sizes().isComplete()   ? tr("Type the clearance and the chamfer")
              : answer().contains("problem"_L1) ? answer()["problem"_L1].toString()
                                                 : QString(),
              why))
        return std::nullopt;
    auto args = m_panel->arguments();
    args.insert(u"part"_s, partOf(m_panel->shell()));
    return Command{.type = u"add_board_cutouts"_s, .args = args};
}

void CutoutMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString CutoutMode::saying(const QString &name) const { return tr("%1 added, %n opening(s)", nullptr, answer()["count"_L1].toInt()).arg(name); }
