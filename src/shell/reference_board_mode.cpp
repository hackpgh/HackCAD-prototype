#include "reference_board_mode.h"

#include "board_photo_dialog.h"
#include "drawing.h"
#include "theme.h"
#include "interface_scale.h"
#include "joint_ghost.h"
#include "photo_file.h"
#include "project.h"
#include "project_files.h"
#include "renderer.h"
#include "tool_register.h"
#include "viewport.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QFileDialog>
#include <QJsonArray>
#include <QPointer>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

constexpr double CLOSE_BY = 10; ///< Pixels at 100 % within which a click means an edge.

struct Frame {
    render::Vec3 corner, along, across; ///< The front left corner on the upper face, and the directions of the sides.
    /** A point in mm from the front left corner. */
    render::Vec3 at(double x, double y) const { return corner + along * x + across * y; }
};

/** Where the board of a preview lies. */
Frame frameOf(const QJsonObject &preview) {
    const auto corners = preview["corners"_L1];
    const auto first = vectorIn(corners[0]), second = vectorIn(corners[1]), last = vectorIn(corners[3]);
    return {.corner = first, .along = (second - first) * (1 / render::length(second - first)), .across = (last - first) * (1 / render::length(last - first))};
}

} // namespace

ReferenceBoardMode::ReferenceBoardMode(const ModeHost &host)
    : PreviewedMode(host, u"reference_board_preview"_s), m_panel(new ReferenceBoardPanel(host.project, host.properties.parentWidget())), m_settings(host.settings),
      m_askPhoto([this] { return askPhoto(); }) {
    setUp(u"reference_board"_s, *m_panel, host);
    opens(u"reference_board"_s, u"reference_board"_s); // R-HIST-013
    listen(*m_panel);
    connect(m_panel, &ReferenceBoardPanel::photoWanted, this, &ReferenceBoardMode::tracePhoto);
    join(host.modes);
}

void ReferenceBoardMode::begin() {
    m_place = {};
    m_photo = {};
    m_hasPhoto = m_keepsPhoto = m_isTraced = false;
    forgetAnswer();
    m_panel->reset();
    m_panel->nameParts(true);
    m_panel->show();
    show();
}

void ReferenceBoardMode::forget() {
    forgetAnswer();
    m_photo = {}; // millions of bytes
    m_panel->nameParts(false);
}

bool ReferenceBoardMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    m_place = settings.contains("at"_L1) ? QJsonObject{{u"at"_s, settings["at"_L1]}} : QJsonObject();
    m_photo = {};
    m_hasPhoto = m_keepsPhoto = settings.contains("photo"_L1);
    m_isTraced = false;
    m_panel->load(settings, step["formulas"_L1].toObject());
    show();
    return true;
}

void ReferenceBoardMode::show() {
    if (!isOn())
        return;
    present(true, [this] { m_panel->enter(); });
    ask();
}

QString ReferenceBoardMode::askPhoto() const {
    return QFileDialog::getOpenFileName(m_viewport.window(), tr("Board from a photo"), ProjectFiles::folderOf(m_project, m_settings), tr("Photos (%1)").arg(photo_file::endings()));
}

// trace: R-ELEC-039.C6, DLG-ELEC-07.E5, I3
void ReferenceBoardMode::tracePhoto() {
    if (!isOn())
        return;
    if (m_photo.isEmpty() && m_hasPhoto)
        m_photo = QJsonDocument::fromJson(m_project.query(u"reference_board_photo"_s, QJsonDocument(QJsonObject{{u"feature"_s, edited()}}).toJson()).value_or(QByteArray())).object();
    const auto step = edited();
    const QPointer<BoardPhotoDialog> dialog(new BoardPhotoDialog(m_project, m_askPhoto, m_viewport.window()));
    dialog->showAgain(m_photo, m_keepsPhoto);
    const bool isUsed = dialog->exec() == QDialog::Accepted;
    if (!dialog)
        return;
    dialog->deleteLater();
    if (!isOn() || edited() != step)
        return;
    if (const auto photo = dialog->photo(); !photo.isEmpty())
        m_photo = photo; // also after Cancel, as a trace is work
    if (!isUsed)
        return;
    m_isTraced = true;
    m_keepsPhoto = dialog->keepsPhoto();
    m_panel->fill(dialog->board());
}

/** What the panel says; for a board that is there also that it has no holes or ports any more, as what is left out of a change stays. */
QJsonObject ReferenceBoardMode::arguments() const {
    auto args = m_panel->arguments();
    if (args.isEmpty() || edited().isEmpty())
        return args;
    if (!m_place.isEmpty())
        args.insert(u"at"_s, m_place["at"_L1]);
    if (!args.contains("ports"_L1))
        args.insert(u"ports"_s, QJsonArray());
    if (!args.contains("holes"_L1) && !args.contains("across"_L1))
        args.insert(u"holes"_s, QJsonArray());
    return args;
}

QJsonObject ReferenceBoardMode::wish() const {
    auto args = arguments();
    if (args.isEmpty())
        return {};
    if (!edited().isEmpty())
        args.insert(u"feature"_s, edited());
    return {{u"args"_s, args}};
}

void ReferenceBoardMode::take(const QJsonObject &answer) {
    m_panel->showPreview(answer);
    m_panel->setAcceptable(answer.contains("corners"_L1));
}

void ReferenceBoardMode::draw(render::View &view, const ViewColours &colours) {
    if (!isOn() || !conditionIsMet() || !answer().contains("corners"_L1))
        return;
    const auto &board = answer();
    const auto frame = frameOf(board);
    const double length = board["length"_L1].toDouble(), width = board["width"_L1].toDouble();
    const render::Vec3 down{0, 0, -board["thickness"_L1].toDouble()};
    render::Drawing lines(render::Plane{});
    const std::vector<render::Vec3> top{frame.at(0, 0), frame.at(length, 0), frame.at(length, width), frame.at(0, width), frame.at(0, 0)};
    lines.line_in_space(top);
    auto bottom = top;
    for (auto &point : bottom)
        point = point + down;
    lines.line_in_space(bottom);
    for (std::size_t i = 0; i + 1 < top.size(); ++i)
        lines.line_in_space({top[i], bottom[i]});
    for (const auto &hole : board["holes"_L1].toArray()) {
        std::vector<render::Vec3> round;
        for (int i = 0; i <= 24; ++i) {
            const double turn = i * std::numbers::pi / 12, r = hole["diameter"_L1].toDouble() / 2;
            round.push_back(frame.at(hole["x"_L1].toDouble() + r * std::cos(turn), hole["y"_L1].toDouble() + r * std::sin(turn)));
        }
        lines.line_in_space(round);
    }
    const auto &colour = colours.accent;
    view.layers.push_back({.body = lines.body(), .fill = {}, .line = {colour.redF(), colour.greenF(), colour.blueF(), 1}, .width = 2, .over = true});
    for (const auto &port : board["ports"_L1].toArray()) { // a small cross at the middle of each opening
        const auto at = vectorIn(port["at"_L1]);
        render::Drawing cross(render::Plane{});
        for (const auto &way : {frame.along, frame.across, render::Vec3{0, 0, 1}})
            cross.line_in_space({at - way * 2, at + way * 2});
        view.layers.push_back({.body = cross.body(), .fill = {}, .line = {colour.redF(), colour.greenF(), colour.blueF(), 1}, .width = 3, .over = true});
    }
}

/** Adds a port at the nearest edge (E3, A1 has the table for the keyboard). */
bool ReferenceBoardMode::click(const QPointF &at) {
    if (!isOn())
        return false;
    const auto &board = answer();
    if (!board.contains("corners"_L1))
        return true;
    const auto frame = frameOf(board);
    const double length = board["length"_L1].toDouble(), width = board["width"_L1].toDouble();
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    const struct {
        QString name;
        render::Vec3 from, to;
        double length;
    } edges[] = {{u"front"_s, frame.at(0, 0), frame.at(length, 0), length},
                 {u"back"_s, frame.at(0, width), frame.at(length, width), length},
                 {u"left"_s, frame.at(0, 0), frame.at(0, width), width},
                 {u"right"_s, frame.at(length, 0), frame.at(length, width), width}};
    double nearest = scaled(CLOSE_BY), distance = 0;
    QString name;
    for (const auto &edge : edges) {
        const auto from = m_viewport.camera().project(edge.from, size), to = m_viewport.camera().project(edge.to, size);
        const QPointF a(from.at.x, from.at.y), way = QPointF(to.at.x, to.at.y) - a;
        const double square = QPointF::dotProduct(way, way);
        const double part = square > 0 ? std::clamp(QPointF::dotProduct(at - a, way) / square, 0.0, 1.0) : 0;
        const auto off = at - a - way * part;
        if (const double away = std::hypot(off.x(), off.y()); away < nearest) {
            nearest = away;
            name = edge.name;
            distance = std::round(part * edge.length * 2) / 2; // to half a millimetre, as people measure
        }
    }
    if (!name.isEmpty())
        m_panel->addPort(name, distance);
    return true;
}

std::optional<QString> ReferenceBoardMode::hint() const {
    if (!isOn())
        return {};
    return tr("Type what you measure · Click a board edge to add a port");
}

bool ReferenceBoardMode::hintIsNeeded() const { return false; }

bool ReferenceBoardMode::readFields() { return m_panel->sizes().enter(); }

std::optional<ModelOperationMode::Command> ReferenceBoardMode::command(QString *why) const {
    if (!why && edited().isEmpty()) // the base asks so for a ghost of the step; this tool draws its own
        return std::nullopt;
    auto args = arguments();
    if (lacks(args.isEmpty() ? tr("Type a number in every field and every cell") : QString(), why))
        return std::nullopt;
    if (m_isTraced && m_keepsPhoto)
        args.insert(u"photo"_s, m_photo);
    else if (m_isTraced && m_hasPhoto)
        args.insert(u"withoutPhoto"_s, true);
    return Command{.type = u"add_reference_board"_s, .args = args};
}

void ReferenceBoardMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString ReferenceBoardMode::saying(const QString &name) const { return tr("%1 added as a reference").arg(name); }
