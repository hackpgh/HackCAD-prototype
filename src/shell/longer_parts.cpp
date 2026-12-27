#include "longer_parts.h"

#include "drawing.h"
#include "interface_scale.h"
#include "place_beside.h"
#include "project.h"
#include "render_image.h"
#include "renderer.h"
#include "selection.h"
#include "stock_cuts.h"
#include "theme.h"
#include "tool_register.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QTimer>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

LongerParts::LongerParts(const ModeHost &host) : m_project(host.project), m_viewport(host.viewport), m_line(new QLabel) {
    setParent(&host.owner);
    m_line->setObjectName(u"SCR-WOOD-03.E5"_s);
    m_line->setAccessibleName(tr("Joints made"));
    m_line->setWordWrap(true);
    m_line->hide();
    whenScaled(*m_line, [line = m_line.data()] { line->setContentsMargins(scaled(8), 0, scaled(8), scaled(4)); });
    int row = 0; // under the process of the body (PropertiesName)
    while (row < host.properties.count() && !(host.properties.itemAt(row)->widget() && host.properties.itemAt(row)->widget()->objectName() == "processOfBody"_L1))
        ++row;
    host.properties.insertWidget(std::min(row + 1, host.properties.count()), m_line);
    m_viewport.addLayer(*this, Rank::ModelTool);
    m_viewport.keep(*this);
    connect(&host.selection, &Selection::changed, this, &LongerParts::acted);
    connect(&host.tools, &ToolRegister::activeChanged, this, &LongerParts::acted);
    connect(&m_project, &Project::changed, this, &LongerParts::acted);
    connect(&m_project, &Project::opened, this, &LongerParts::clear);
}

LongerParts::~LongerParts() { delete m_line; }

void LongerParts::tell(const QStringList &joints) {
    clear();
    const auto read = QJsonDocument::fromJson(m_project.query(u"joints"_s).value_or(QByteArray())).object();
    QStringList lengthened;
    for (const auto &one : read["joints"_L1].toArray())
        if (joints.contains(one["feature"_L1].toString()) && one["longer"_L1].isObject())
            lengthened << one["second"_L1].toString();
    for (const auto &one : read["parts"_L1].toArray())
        if (const auto body = one["body"_L1].toString(); lengthened.contains(body))
            m_parts.append({body, one["name"_L1].toString(), one["note"_L1].toString()});
    m_words = joints.size() == 1 ? tr("1 joint") : tr("%1 joints").arg(joints.size()); // no plural forms without a translation
    if (!m_parts.isEmpty())
        m_words += u" · "_s + (m_parts.size() == 1 ? tr("1 part got longer") : tr("%1 parts got longer").arg(m_parts.size()));
    m_isNew = true;
    QTimer::singleShot(0, this, [this] { m_isNew = false; });
    if (m_line) {
        m_line->setText(u"✓ "_s + m_words);
        QStringList lines;
        for (const auto &part : std::as_const(m_parts))
            lines << tr("%1: %2").arg(part.name, part.note);
        m_line->setToolTip(lines.join(u'\n'));
        m_line->setAccessibleDescription(lines.join(u", "_s));
        m_line->show();
    }
    for (auto *card : m_viewport.findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
        card->installEventFilter(this);
    m_viewport.update();
}

bool LongerParts::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (!m_words.isEmpty() && (type == QEvent::Show || type == QEvent::Hide || type == QEvent::Move || type == QEvent::Resize))
        m_viewport.update();
    return QObject::eventFilter(watched, event);
}

void LongerParts::acted() {
    if (!m_isNew)
        clear();
}

void LongerParts::clear() {
    if (m_words.isEmpty())
        return;
    m_words.clear();
    m_parts.clear();
    m_notes.clear();
    m_told.reset();
    if (m_line)
        m_line->hide();
    m_viewport.update();
}

/** Any click ends it, also one on an empty place that changes no selection; the view then does what it does with the click. */
bool LongerParts::click(const QPointF &) {
    clear();
    return false;
}

void LongerParts::draw(render::View &view, const ViewColours &colours) {
    if (m_words.isEmpty())
        return;
    const double ratio = m_viewport.devicePixelRatio();
    if (ratio != m_ratio || !m_told) {
        m_ratio = ratio;
        m_told = renderImage(valuePicture(u"✓ "_s + m_words, false, ratio));
        m_notes.clear();
        for (const auto &part : std::as_const(m_parts))
            m_notes.push_back(renderImage(valuePicture(part.note, false, ratio)));
    }
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    if (!m_line || !m_line->isVisible())
        view.labels.push_back({{std::round((size.width * ratio - m_told->width) / 2), std::round((size.height - scaled(12.0)) * ratio - m_told->height)}, m_told});
    const auto &tint = colours.accentFace;
    const auto over = lyingOver(m_viewport, ratio);
    for (std::size_t i = 0; i < m_notes.size(); ++i) {
        const auto body = m_parts[qsizetype(i)].body.toStdString();
        const auto *shape = m_viewport.scene().find(body);
        if (!shape)
            continue;
        view.colours[body] = {tint.redF(), tint.greenF(), tint.blueF(), 1};
        // On its middle, or elsewhere along it where that is covered.
        const auto extent = shape->bounds.high - shape->bounds.low;
        const render::Vec3 along = extent.x >= extent.y && extent.x >= extent.z ? render::Vec3{extent.x, 0, 0}
                                   : extent.y >= extent.z                       ? render::Vec3{0, extent.y, 0}
                                                                                : render::Vec3{0, 0, extent.z};
        const double step = m_notes[i]->height + scaled(3.0) * ratio;
        std::vector<render::Vec2> places;
        for (const double share : {0.0, -0.15, 0.15, -0.3, 0.3}) {
            const auto seen = view.camera.project((shape->bounds.low + shape->bounds.high) * 0.5 + along * share, size);
            if ((view.camera.perspective && seen.depth <= 0) || !isInside(seen.at, size))
                continue;
            for (const double down : {0.0, -1.0, 1.0, -2.0, 2.0})
                places.push_back({seen.at.x * ratio, seen.at.y * ratio + down * step});
        }
        if (places.empty())
            continue;
        addLabel(view, m_notes[i], places, {size.width * ratio, size.height * ratio}, over);
    }
}
