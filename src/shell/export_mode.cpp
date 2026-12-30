#include "export_mode.h"

#include "batch_export_dialog.h"
#include "drawing_mode.h"
#include "drawing_page.h"
#include "interface_scale.h"
#include "model_tree.h"
#include "process_export_dialog.h"
#include "project.h"
#include "render_image.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"
#include "warning_sign.h"
#include "workspace_tabs.h"

#include "drawing.h"
#include "renderer.h"

#include <QAction>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QPainter>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

const QString SPLIT = QStringLiteral("split");
const QString EXPORT_ENTRY = QStringLiteral("export"), BATCH_ENTRY = QStringLiteral("batchExport"), PDF_ENTRY = QStringLiteral("exportPdf"),
              PROCESS_ENTRY = QStringLiteral("exportByProcess");
constexpr double EDGE_WIDTH = 4;
/** The view shows so much more than the open edges, for one to see which part of the body it is, and never less than so many mm. */
constexpr double AROUND = 3, LEAST_AROUND = 10;

/** The warning triangle as a label of the view. */
std::shared_ptr<const render::Image> signPicture(double ratio) {
    const auto size = int(std::ceil(scaled(WARNING_SIGN + 2) * ratio));
    QImage picture(size, size, QImage::Format_RGBA8888_Premultiplied);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(ratio, ratio);
    drawWarningSign(painter, {scaled(1.0), scaled(WARNING_SIGN + 1)}, QGuiApplication::palette());
    painter.end();
    return renderImage(picture);
}

/** What openCutting() takes for a sketch. */
QByteArray sketchRequest(const QString &sketch) {
    return QJsonDocument(QJsonObject{{QStringLiteral("sketch"), sketch}}).toJson(QJsonDocument::Compact);
}

bool isSketch(const Project &project, const QString &id) {
    return std::ranges::any_of(project.parts(), [&](const Project::Part &part) {
        return std::ranges::any_of(part.features, [&](const Project::Feature &step) { return step.id == id && step.type == QLatin1String("sketch"); });
    });
}

} // namespace

ExportMode::ExportMode(const ModeHost &host)
    : m_project(host.project), m_settings(host.settings), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport),
      m_modes(host.modes), m_workspaces(host.workspaces), m_showModel(host.showModel), m_action(new QAction(tr("&Export…"), this)),
      m_batch(new QAction(tr("&Batch export…"), this)), m_byProcess(new QAction(tr("Export by &process…"), this)) {
    setParent(&host.owner);
    m_action->setObjectName(QStringLiteral("fileExport"));
    m_action->setShortcut(Qt::CTRL | Qt::Key_E); // Qt turns Ctrl into Cmd on macOS
    m_action->setMenuRole(QAction::NoRole);
    m_action->setEnabled(!m_project.isClosed());
    connect(m_action, &QAction::triggered, this, [this] {
        if (m_workspaces.workspace() == WorkspaceSwitch::Drawing)
            openPdf();
        else
            open();
    });
    m_batch->setObjectName(QStringLiteral("fileBatchExport"));
    m_batch->setMenuRole(QAction::NoRole);
    m_batch->setEnabled(!m_project.isClosed());
    connect(m_batch, &QAction::triggered, this, &ExportMode::openBatch);
    m_byProcess->setObjectName(QStringLiteral("fileExportByProcess"));
    m_byProcess->setMenuRole(QAction::NoRole);
    m_byProcess->setEnabled(!m_project.isClosed());
    connect(m_byProcess, &QAction::triggered, this, &ExportMode::openByProcess);
    const auto follow = [this] {
        m_byProcess->setEnabled(!m_project.isClosed());
        m_action->setEnabled(!m_project.isClosed());
        m_batch->setEnabled(!m_project.isClosed());
    };
    connect(&m_project, &Project::opened, this, follow);
    connect(&m_project, &Project::changed, this, follow);
    connect(&m_project, &Project::bodiesChanged, this, &ExportMode::hideOpenEdges);
    connect(&host.tree, &ModelTree::cuttingWanted, this, [this](const QString &sketch) {
        openCutting(sketchRequest(sketch));
    });
    setShown(false);
    m_viewport.addLayer(*this, Rank::OpenEdges);
    join(host.modes);
}

std::optional<QString> ExportMode::hint() const {
    if (!isShown())
        return {};
    return tr("%1 is open along the red edges. Close it there, then export it · Esc hides them").arg(m_name);
}

QList<SearchEntry> ExportMode::searchEntries() const {
    if (m_project.isClosed())
        return {};
    return {SearchEntry{.id = EXPORT_ENTRY,
                        .name = tr("Export"),
                        .line = tr("Save bodies as STL files for a slicer, or as STEP for other CAD"),
                        .otherNames = {tr("STL"), tr("STEP"), tr("Save as STL"), tr("Slicer")},
                        .key = m_action->shortcut().toString(QKeySequence::NativeText),
                        .place = tr("File"),
                        .picture = {},
                        .reason = {}},
            SearchEntry{.id = BATCH_ENTRY,
                        .name = tr("Batch export"),
                        .line = tr("Save a file for each variant of the Variants table"),
                        .otherNames = {tr("Variants"), tr("Design table"), tr("Sizes")},
                        .key = {},
                        .place = tr("File"),
                        .picture = {},
                        .reason = {}},
            SearchEntry{.id = PROCESS_ENTRY,
                        .name = tr("Export by process"),
                        .line = tr("Save a folder for each process, with the files that belong there"),
                        .otherNames = {tr("Export all"), tr("Process"), tr("Laser"), tr("Cut")},
                        .key = {},
                        .place = tr("File"),
                        .picture = {},
                        .reason = {}},
            SearchEntry{.id = PDF_ENTRY,
                        .name = tr("Export PDF"),
                        .line = tr("Save the drawing sheets as a PDF, to print at their scale"),
                        .otherNames = {tr("PDF"), tr("Print a drawing"), tr("Save as PDF")},
                        .key = {},
                        .place = tr("Drawing"),
                        .picture = {},
                        .reason = {}}};
}

bool ExportMode::useEntry(const QString &id) {
    if (id == BATCH_ENTRY)
        openBatch();
    else if (id == EXPORT_ENTRY)
        open();
    else if (id == PDF_ENTRY)
        openPdf();
    else if (id == PROCESS_ENTRY)
        openByProcess();
    return id == PROCESS_ENTRY || id == BATCH_ENTRY || id == EXPORT_ENTRY || id == PDF_ENTRY;
}

QList<ModeMenuItem> ExportMode::menuItems() const { 
    return {{QStringLiteral("fileMenu"), m_action}, {QStringLiteral("fileMenu"), m_byProcess}, {QStringLiteral("fileMenu"), m_batch}};
}

void ExportMode::openBatch() {
    if (m_project.isClosed())
        return;
    hideOpenEdges();
    BatchExportDialog(m_project, m_settings, m_work, m_viewport.window()).exec();
}

void ExportMode::openByProcess() {
    if (m_project.isClosed())
        return;
    hideOpenEdges();
    ProcessExportDialog(m_project, m_settings, m_selection, m_work, m_viewport.window()).exec();
}

void ExportMode::open(const QString &format, const QStringList &bodies) {
    if (m_project.isClosed())
        return;
    hideOpenEdges();
    QStringList selected = bodies;
    std::optional<render::Item> face;
    QStringList sketches; // they are no bodies
    const std::vector<render::Item> none;
    const auto &items = bodies.isEmpty() ? m_selection.items() : none;
    for (const auto &item : items) {
        const auto id = QString::fromStdString(item.body);
        if (item.kind == render::Kind::face && !face)
            face = item;
        else if (item.kind == render::Kind::body)
            (isSketch(m_project, id) ? sketches : selected) << id;
    }
    const auto sketch = items.size() == 1 ? sketches.value(0) : QString(); // a file has the lines of one source
    const auto view = m_project.query(QStringLiteral("export"));
    const auto &shown = m_viewport.scene().bodies();
    QList<ExportDialog::Choice> choices;
    const auto offered = view ? QJsonDocument::fromJson(*view).object() : QJsonObject();
    auto bodiesOffered = offered[QLatin1String("bodies")].toArray();
    if (selected.size() == 1 && sketches.isEmpty()) // a reference or a bought body is meant only when it alone is picked (R-FAB-002 C1)
        for (const auto &value : offered[QLatin1String("byHand")].toArray())
            if (value.toObject()[QLatin1String("id")].toString() == selected.front())
                bodiesOffered.append(value);
    for (const auto &value : std::as_const(bodiesOffered)) {
        const auto id = value.toObject()[QLatin1String("id")].toString();
        const bool isShown = shown.contains(id.toStdString());
        if (isShown || selected.contains(id))
            choices << ExportDialog::Choice{.id = id,
                                            .name = value.toObject()[QLatin1String("name")].toString(),
                                            .chosen = selected.isEmpty() || selected.contains(id)};
    }
    ExportDialog dialog(m_project, m_settings, choices, selected.isEmpty(), m_work, m_viewport.window());
    if (face || !sketch.isEmpty())
        dialog.offerCutting();
    if (!format.isEmpty())
        dialog.chooseFormat(format);
    dialog.exec();
    if (dialog.otherFormat() == QStringLiteral("pdf"))
        openPdf();
    else if (face && !dialog.otherFormat().isEmpty())
        openCutting(QJsonDocument(QJsonObject{{QStringLiteral("body"), QString::fromStdString(face->body)}, {QStringLiteral("face"), double(face->number)}})
                        .toJson(QJsonDocument::Compact),
                    dialog.otherFormat());
    else if (!sketch.isEmpty() && !dialog.otherFormat().isEmpty())
        openCutting(sketchRequest(sketch), dialog.otherFormat());
    else if (dialog.openBody())
        showOpenEdges(*dialog.openBody());
    else if (!dialog.splitBody().isEmpty())
        split(dialog.splitBody());
}

void ExportMode::openPdf() {
    if (m_project.isClosed())
        return;
    hideOpenEdges();
    auto *drawing = m_modes.find<DrawingMode>();
    PdfDialog dialog(m_project, m_settings, drawing && drawing->page() ? drawing->page()->sheet() : QString(), m_pdfWork, m_viewport.window());
    dialog.exec();
    if (drawing && dialog.wantsNewSheet())
        drawing->newSheet();
    else if (drawing && !dialog.toShow().id.isEmpty())
        drawing->showDimension(dialog.toShow().sheet, dialog.toShow().id);
}

void ExportMode::openCutting(const QByteArray &request, const QString &format) {
    if (m_project.isClosed())
        return;
    const auto asked = QJsonDocument::fromJson(request).object();
    CuttingDialog::Source source{.request = request, .key = {}, .name = {}, .format = format};
    if (const auto sketch = asked[QLatin1String("sketch")].toString(); !sketch.isEmpty()) {
        source.key = sketch;
        source.name = sketch;
        const auto view = m_project.query(QStringLiteral("sketches"));
        for (const auto &value : QJsonDocument::fromJson(view.value_or(QByteArray())).object()[QLatin1String("sketches")].toArray())
            if (value.toObject()[QLatin1String("id")].toString() == sketch)
                source.name = value.toObject()[QLatin1String("name")].toString();
    } else {
        const auto body = asked[QLatin1String("body")].toString();
        const auto number = asked[QLatin1String("face")].toInt();
        source.key = body + QStringLiteral("#") + QString::number(number);
        auto name = body;
        const auto view = m_project.query(QStringLiteral("export"));
        for (const auto &value : (view ? QJsonDocument::fromJson(*view).object() : QJsonObject())[QLatin1String("bodies")].toArray())
            if (value.toObject()[QLatin1String("id")].toString() == body)
                name = value.toObject()[QLatin1String("name")].toString();
        source.name = tr("%1 face %2").arg(name).arg(number);
    }
    CuttingDialog dialog(m_project, m_settings, std::move(source), m_cuttingWork, m_viewport.window());
    dialog.exec();
}

/** The Split tool on a body that is larger than the bed (S2). */
void ExportMode::split(const QString &body) {
    if (!m_tools.isBuilt(SPLIT))
        return;
    m_showModel();
    m_selection.set({render::Item{.body = body.toStdString(), .kind = render::Kind::body, .number = 0}});
    m_tools.start(SPLIT);
}

void ExportMode::showOpenEdges(const ExportBody &body) {
    if (body.openEdges.empty())
        return;
    render::Drawing lines(render::Plane{});
    auto low = body.openEdges.front().from, high = low;
    for (const auto &edge : body.openEdges) {
        lines.line_in_space({edge.from, edge.to});
        for (const auto &point : {edge.from, edge.to}) {
            low = {std::min(low.x, point.x), std::min(low.y, point.y), std::min(low.z, point.z)};
            high = {std::max(high.x, point.x), std::max(high.y, point.y), std::max(high.z, point.z)};
        }
    }
    m_edges = lines.body();
    m_name = body.name;
    m_middle = {(low.x + high.x) / 2, (low.y + high.y) / 2, (low.z + high.z) / 2};
    m_showModel();
    setShown(true);
    const double half = std::max(LEAST_AROUND, std::max({high.x - low.x, high.y - low.y, high.z - low.z}) * AROUND) / 2;
    auto camera = m_viewport.camera();
    camera.fit(
        cornersOf({{m_middle.x - half, m_middle.y - half, m_middle.z - half}, {m_middle.x + half, m_middle.y + half, m_middle.z + half}}),
        {double(m_viewport.width()), double(m_viewport.height())});
    m_viewport.goTo({.camera = camera, .untouched = false});
    m_viewport.update();
    announce();
}

void ExportMode::hideOpenEdges() {
    if (!isShown())
        return;
    setShown(false);
    m_edges.reset();
    m_viewport.update();
    announce();
}

void ExportMode::draw(render::View &view, const ViewColours &colours) {
    const auto &red = colours.ghostFailed;
    view.layers.push_back(
        {.body = m_edges, .fill = {0, 0, 0, 0}, .line = render::Colour{red.redF(), red.greenF(), red.blueF(), 1}, .width = EDGE_WIDTH, .over = true});
    const auto seen = view.camera.project(m_middle, view.size);
    if (view.camera.perspective && seen.depth <= 0)
        return; // behind the eye
    if (!m_sign || m_signScale != view.scale) {
        m_signScale = view.scale;
        m_sign = signPicture(view.scale / interfaceScale());
    }
    view.labels.push_back({{std::round(seen.at.x - m_sign->width / 2.0), std::round(seen.at.y - m_sign->height / 2.0)}, m_sign});
}
