#include "stock_cuts.h"

#include "drawing.h"
#include "interface_scale.h"
#include "model_tree.h"
#include "place_beside.h"
#include "project.h"
#include "properties_name.h"
#include "render_image.h"
#include "scene.h"
#include "screen_part.h"
#include "selection.h"
#include "theme.h"
#include "tool_register.h"
#include "translations.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <span>

using namespace Qt::StringLiterals;

namespace {

constexpr double SHARE = 0.4; ///< Of the part along the grain that the arrow takes.
constexpr double HEAD = 9;    ///< Pixels at 100 %.

render::Vec3 vectorOf(const QJsonValue &value) { return {value[0].toDouble(), value[1].toDouble(), value[2].toDouble()}; }

} // namespace

QList<StockCut> readStockCuts(const Project &project) {
    QList<StockCut> cuts;
    const auto read = QJsonDocument::fromJson(project.query(u"stock_cuts"_s).value_or(QByteArray())).object()["cuts"_L1].toArray();
    const auto panels = QJsonDocument::fromJson(project.query(u"glue_ups"_s).value_or(QByteArray())).object()["panels"_L1].toArray();
    for (const auto &one : read) {
        StockCut cut;
        cut.body = one["body"_L1].toString();
        cut.part = one["part"_L1].toString();
        cut.stock = one["stock"_L1]["id"_L1].toString();
        cut.stockName = one["stock"_L1]["name"_L1].toString();
        cut.grain = one["grain"_L1].toString();
        cut.note = one["note"_L1].toString();
        if (const auto shown = one["shown"_L1]; shown.isObject()) {
            cut.length = shown["length"_L1]["text"_L1].toString();
            cut.width = shown["width"_L1]["text"_L1].toString();
            cut.thickness = shown["thickness"_L1]["text"_L1].toString();
            cut.exact = u"%1 × %2 × %3"_s.arg(shown["length"_L1]["exact"_L1].toString(), shown["width"_L1]["exact"_L1].toString(),
                                              shown["thickness"_L1]["exact"_L1].toString());
        }
        if (const auto arrow = one["arrow"_L1]; arrow.isObject()) {
            const auto direction = vectorOf(arrow["direction"_L1]);
            cut.arrow = GrainArrow{vectorOf(arrow["at"_L1]), direction, vectorOf(arrow["aside"_L1]), arrow["length"_L1].toDouble()};
        }
        const auto panel = std::ranges::find_if(panels, [&](const auto &made) { return made["body"_L1].toString() == cut.body; });
        if (panel != panels.end())
            cut.boards = (*panel)["text"_L1].toString();
        cuts << cut;
    }
    return cuts;
}

QString grainWords(bool alongLength, const QString &length, const QString &width) {
    if (length.isEmpty() || width.isEmpty() || length == width)
        return alongLength ? StockCutFacts::tr("along the length") : StockCutFacts::tr("along the width");
    return StockCutFacts::tr("along the %1 side").arg(alongLength ? length : width);
}

void addLabelBeside(render::View &view, const std::shared_ptr<render::Image> &image, const render::Vec2 &at, const render::Vec2 &middle, double first,
                    const render::Size &within) {
    const render::Vec2 out{at.x - middle.x, at.y - middle.y};
    const double reach = std::max(std::hypot(out.x, out.y), 1e-6);
    std::array<render::Vec2, 5> places;
    for (std::size_t i = 0; i < places.size(); ++i) {
        const double away = (first + double(i)) * image->height;
        places[i] = {at.x + out.x / reach * away, at.y + out.y / reach * away};
    }
    addLabel(view, image, places, within);
}

void addLabel(render::View &view, const std::shared_ptr<render::Image> &image, std::span<const render::Vec2> places, const render::Size &within,
              const QList<QRect> &taken) {
    const auto inside = [](double corner, double size, double room) { return room > 0 ? std::max(0.0, std::min(corner, room - size)) : corner; };
    const auto cornerOf = [&](const render::Vec2 &middle) {
        return render::Vec2{std::round(inside(middle.x - image->width / 2.0, image->width, within.width)),
                            std::round(inside(middle.y - image->height / 2.0, image->height, within.height))};
    };
    const auto isFree = [&](const render::Vec2 &middle) {
        const auto at = cornerOf(middle);
        if (const QRect all(int(at.x), int(at.y), image->width, image->height); std::ranges::any_of(taken, [&](const auto &one) { return one.intersects(all); }))
            return false;
        return std::ranges::none_of(view.labels, [&](const auto &other) {
            return at.x < other.at.x + other.image->width && other.at.x < at.x + image->width && at.y < other.at.y + other.image->height &&
                   other.at.y < at.y + image->height;
        });
    };
    const auto place = std::ranges::find_if(places, isFree);
    if (place == places.end() && !taken.isEmpty() && within.width > 0) {
        auto busy = taken;
        for (const auto &other : view.labels)
            busy << QRect(int(other.at.x), int(other.at.y), other.image->width, other.image->height);
        const QRect about(int(places.front().x), int(places.front().y), 1, 1);
        const auto beside = placeBeside(about, {int(image->width), int(image->height)}, {int(within.width), int(within.height)}, busy);
        view.labels.push_back({{double(beside.x()), double(beside.y())}, image});
        return;
    }
    view.labels.push_back({cornerOf(place == places.end() ? places.front() : *place), image});
}

void GrainMark::draw(render::View &view, const ViewColours &colours, const render::Size &size, double ratio, const GrainArrow &arrow) {
    const double pixel = view.camera.pixel(arrow.at, size);
    const double half = std::max(arrow.length * SHARE / 2, scaled(HEAD) * pixel); // still an arrow on a small part
    const double head = std::min(scaled(HEAD) * pixel, half);
    const auto foot = arrow.at - arrow.direction * half, tip = arrow.at + arrow.direction * half;
    const auto back = tip - arrow.direction * head;
    render::Drawing lines(render::Plane{});
    lines.line_in_space({foot, tip});
    lines.line_in_space({back + arrow.across * (head * 0.6), tip, back - arrow.across * (head * 0.6)});
    const auto &line = colours.accent;
    view.layers.push_back({.body = lines.body(), .fill = {}, .line = {line.redF(), line.greenF(), line.blueF(), 1}, .width = 3, .over = true});

    if (const auto word = StockCutFacts::tr("grain"); word != m_text || ratio != m_ratio || !m_word) {
        m_text = word;
        m_ratio = ratio;
        m_word = renderImage(valuePicture(word, false, ratio));
    }
    const auto from = view.camera.project(foot, size), to = view.camera.project(tip, size);
    if (view.camera.perspective && (from.depth <= 0 || to.depth <= 0))
        return;
    // Above the middle of the arrow, off the line whichever way that runs on the screen; elsewhere when another text is there.
    const render::Vec2 middle{(from.at.x + to.at.x) / 2, (from.at.y + to.at.y) / 2};
    const double long_ = std::max(std::hypot(to.at.x - from.at.x, to.at.y - from.at.y), 1e-6);
    const render::Vec2 along{(to.at.x - from.at.x) / long_, (to.at.y - from.at.y) / long_};
    const render::Vec2 above = along.x >= 0 ? render::Vec2{along.y, -along.x} : render::Vec2{-along.y, along.x};
    const auto placed = [&](const render::Vec2 &at, const render::Vec2 &way) {
        const double away = scaled(6.0) * ratio + std::abs(way.x) * m_word->width / 2.0 + std::abs(way.y) * m_word->height / 2.0;
        return render::Vec2{at.x * ratio + way.x * away, at.y * ratio + way.y * away};
    };
    const std::array places{placed(middle, above), placed(middle, {-above.x, -above.y}), placed(from.at, {-along.x, -along.y}), placed(to.at, along)};
    addLabel(view, m_word, places);
}

StockCutFacts::StockCutFacts(const ModeHost &host)
    : m_project(host.project), m_selection(host.selection), m_tools(host.tools), m_viewport(host.viewport), m_tree(host.tree), m_line(new QLabel) {
    setParent(&host.owner);
    m_line->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    showsWordsFrom(*m_line, WordsFrom::data);
    putUnderProcess(host.properties, *m_line, u"stockOfBody"_s, tr("Stock, finished size and grain"));
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    for (const auto changed : {&Project::changed, &Project::opened, &Project::unitsChanged})
        connect(&m_project, changed, this, &StockCutFacts::read);
    connect(&m_project, &Project::bodiesChanged, this, &StockCutFacts::read); // their finished sizes
    connect(&m_selection, &Selection::changed, this, &StockCutFacts::show);
    connect(&m_tree, &ModelTree::chosenChanged, this, &StockCutFacts::show);
    connect(&m_tools, &ToolRegister::activeChanged, this, &StockCutFacts::show);
    read();
}

StockCutFacts::~StockCutFacts() { delete m_line; }

const StockCut *StockCutFacts::shown() const { return m_shown < 0 ? nullptr : &m_cuts[m_shown]; }

const StockCut *StockCutFacts::find(const QString &body) const {
    const auto found = std::ranges::find(m_cuts, body, &StockCut::body);
    return found == m_cuts.end() ? nullptr : &*found;
}

void StockCutFacts::read() {
    m_cuts = m_project.isClosed() ? QList<StockCut>() : readStockCuts(m_project);
    show();
}

/** Finds the one part that is selected, in the view or in the tree. */
void StockCutFacts::show() {
    if (!m_line)
        return;
    m_shown = -1;
    if (m_tools.active().isEmpty() && m_tools.held().isEmpty()) {
        const auto &items = m_selection.items();
        const bool isOne = !items.empty() && std::ranges::all_of(items, [&](const auto &item) { return item.body == items.front().body; });
        const auto body = isOne ? QString::fromStdString(items.front().body) : QString();
        const auto part = items.empty() ? m_tree.chosenPart() : QString();
        const auto found = std::ranges::find_if(m_cuts, [&](const auto &cut) { return (!body.isEmpty() && cut.body == body) || (!part.isEmpty() && cut.part == part); });
        if (found != m_cuts.end())
            m_shown = found - m_cuts.begin();
    }
    if (const auto *cut = shown()) {
        auto text = cut->stockName;
        if (!cut->length.isEmpty())
            text += u'\n' + tr("Finished %1 × %2 × %3").arg(cut->length, cut->width, cut->thickness);
        if (!cut->boards.isEmpty())
            text += u'\n' + cut->boards;
        if (!cut->note.isEmpty())
            text += u'\n' + cut->note;
        if (!cut->grain.isEmpty())
            text += u'\n' + tr("Grain %1").arg(grainWords(cut->grain == "length"_L1, cut->length, cut->width));
        m_line->setText(text);
        m_line->setToolTip(cut->exact.isEmpty() ? QString() : tr("Exactly %1").arg(cut->exact));
    }
    m_line->setVisible(shown() != nullptr);
    m_viewport.update();
}

void StockCutFacts::draw(render::View &view, const ViewColours &colours) {
    if (const auto *cut = shown(); cut && cut->arrow)
        m_mark.draw(view, colours, {double(m_viewport.width()), double(m_viewport.height())}, m_viewport.devicePixelRatio(), *cut->arrow);
}
