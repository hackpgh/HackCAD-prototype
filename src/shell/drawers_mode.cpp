#include "drawers_mode.h"

#include "cabinets.h"
#include "library_parts.h"
#include "library_rail.h"
#include "project.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** The sizes of a part of the library as the command for drawers takes them; a size without a length or a gap is left out. */
QList<QJsonObject> slidesIn(const LibraryParts &parts, const QString &id, Project &project) {
    QList<QJsonObject> slides;
    const auto file = QJsonDocument::fromJson(parts.file(id).toUtf8()).object();
    for (const auto &size : file["sizes"_L1].toArray()) {
        QJsonObject slide{{u"id"_s, id}, {u"size"_s, size["name"_L1]}, {u"name"_s, size["name"_L1]}};
        for (const auto *key : {"length", "gap", "travel", "height"})
            if (const auto length = project.readLength(size["values"_L1][QLatin1StringView(key)].toString()); length && *length > 0)
                slide.insert(QLatin1StringView(key), *length);
        if (slide.contains("length"_L1) && slide.contains("gap"_L1))
            slides << slide;
    }
    return slides;
}

} // namespace

DrawersMode::DrawersMode(const ModeHost &host)
    : PreviewedMode(host, u"cabinet_preview"_s), m_library(host.library), m_panel(new DrawersPanel(host.project, host.properties.parentWidget())) {
    setUp(u"drawers"_s, *m_panel, host);
    opens(u"drawers"_s, u"drawers"_s); // R-HIST-013
    listen(*m_panel);
    connect(&m_library, &LibraryRail::read, this, [this] {
        if (!isOn())
            return;
        offerSlides();
        ask();
    });
    join(host.modes);
}

void DrawersMode::offerSlides() {
    QList<QJsonObject> slides;
    QStringList names;
    if (const auto parts = m_library.parts())
        for (const auto &part : parts->parts())
            if (part.tags.contains("drawer slide"_L1, Qt::CaseInsensitive))
                for (const auto &slide : slidesIn(*parts, part.id, m_project)) {
                    slides << slide;
                    names << part.name;
                }
    m_panel->offerSlides(slides, names);
}

void DrawersMode::begin() {
    m_cabinet.clear();
    m_ghost = {};
    forgetAnswer();
    m_panel->reset();
    offerSlides();
    m_panel->nameParts(true);
    m_panel->show();
    for (const auto &item : m_selection.items())
        useBody(QString::fromStdString(item.body));
    if (m_cabinet.isEmpty()) { // the only one that has none needs no click
        QStringList without;
        for (const auto &one : readCabinets(m_project))
            if (!one.drawers)
                without << one.feature;
        if (without.size() == 1)
            m_cabinet = without.first();
    }
    show();
}

void DrawersMode::forget() {
    forgetAnswer();
    m_panel->nameParts(false);
    m_ghost = {};
}

bool DrawersMode::load(const QJsonObject &step) {
    const auto settings = step["settings"_L1].toObject();
    m_cabinet = settings["cabinet"_L1].toString();
    m_panel->load(settings);
    show();
    return true;
}

void DrawersMode::useBody(const QString &body) {
    if (!edited().isEmpty())
        return;
    const auto all = readCabinets(m_project);
    if (const auto found = std::ranges::find_if(all, [&](const auto &one) { return one.has(body); }); found != all.end())
        m_cabinet = found->feature;
}

bool DrawersMode::click(const QPointF &at) { return clickBody(at); }

void DrawersMode::show() {
    if (!isOn())
        return;
    const auto all = readCabinets(m_project);
    const auto found = std::ranges::find(all, m_cabinet, &Cabinet::feature);
    m_panel->showCabinet(found == all.end() ? QString() : found->name);
    setConditionPart(partOf(m_cabinet));
    present(!m_cabinet.isEmpty(), [this] { m_panel->enter(); });
    ask();
}

QJsonObject DrawersMode::wish() const {
    if (m_cabinet.isEmpty())
        return {};
    auto args = m_panel->arguments();
    if (const auto choices = m_panel->choices(); !choices.isEmpty())
        args.insert(u"choices"_s, choices);
    if (edited().isEmpty())
        args.insert(u"cabinet"_s, m_cabinet);
    else
        args.insert(u"feature"_s, edited());
    return {{u"command"_s, edited().isEmpty() ? u"add_drawers"_s : u"edit_drawers"_s}, {u"args"_s, args}};
}

void DrawersMode::take(const QJsonObject &answer) {
    m_panel->showPreview(answer);
    m_panel->setAcceptable(answer.contains("boards"_L1));
    m_ghost = boardGhost(answer["boards"_L1].toArray());
}

void DrawersMode::draw(render::View &view, const ViewColours &colours) {
    if (isOn() && conditionIsMet())
        addGhost(view, m_ghost, colours.ghost);
}

std::optional<QString> DrawersMode::hint() const {
    if (!isOn())
        return {};
    return m_cabinet.isEmpty() ? tr("Click a cabinet") : tr("Pick the drawers · Enter adds them");
}

bool DrawersMode::hintIsNeeded() const { return isOn() && m_cabinet.isEmpty(); }

bool DrawersMode::readFields() { return true; }

std::optional<ModelOperationMode::Command> DrawersMode::command(QString *why) const {
    if (!why && edited().isEmpty()) // the base asks so for a ghost of the step; this tool draws its own
        return std::nullopt;
    if (lacks(m_cabinet.isEmpty() ? tr("Click the cabinet that gets the drawers") : QString(), why))
        return std::nullopt;
    auto args = m_panel->arguments();
    args.insert(u"cabinet"_s, m_cabinet);
    if (const auto choices = m_panel->choices(); edited().isEmpty() && !choices.isEmpty())
        args.insert(u"choices"_s, choices);
    return Command{.type = u"add_drawers"_s, .args = args};
}

void DrawersMode::refuse(const QString &reason) { m_panel->refuse(reason); }

QString DrawersMode::saying(const QString &name) const { return tr("%1 added").arg(name); }
