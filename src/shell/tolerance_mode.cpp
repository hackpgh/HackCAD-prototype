#include "tolerance_mode.h"

#include "interface_scale.h"
#include "project.h"
#include "render_image.h"
#include "renderer.h"
#include "selection.h"
#include "sketch_command.h"
#include "tolerance_panel.h"
#include "tool_register.h"
#include "translations.h"
#include "viewport.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFormLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

render::Vec3 point(const QJsonValue &value) {
    const auto at = value.toArray();
    return {at.at(0).toDouble(), at.at(1).toDouble(), at.at(2).toDouble()};
}

} // namespace

ToleranceMode::ToleranceMode(const ModeHost &host)
    : m_host(host), m_viewport(host.viewport), m_box(new QWidget), m_choice(new QFormLayout), m_parts(new QComboBox), m_names(new QComboBox),
      m_message(new WrappedLabel), m_panel(new TolerancePanel(host.project, "tolerance"_L1)),
      m_reader(host.project, u"tolerance_sizes"_s, [this](const QJsonObject &answer) { take(answer); }) {
    setParent(&host.owner);
    auto *layout = new QVBoxLayout(m_box);
    setScaledMargins(*layout, 0);
    setScaledMargins(*m_choice, 0);
    m_choice->setRowWrapPolicy(QFormLayout::WrapLongRows); // with wide letters the list goes below its name
    m_parts->setObjectName(u"tolerancePart"_s);
    m_parts->setAccessibleName(tr("Part"));
    m_names->setObjectName(u"toleranceSize"_s);
    m_names->setAccessibleName(tr("Size"));
    showsWordsFrom(*m_names, WordsFrom::core); // the step and which of its sizes
    for (auto *list : {m_parts, m_names}) { // a long name does not make the panel wider
        list->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        list->setMinimumContentsLength(8);
    }
    m_choice->addRow(tr("Part"), m_parts);
    m_choice->addRow(tr("Size"), m_names);
    layout->addLayout(m_choice);
    m_message->setObjectName(u"toleranceMessage"_s);
    showsWordsFrom(*m_message, WordsFrom::core);
    layout->addWidget(m_message);
    layout->addWidget(m_panel, 1);
    host.properties.insertWidget(host.properties.count() - 1, m_box, 1);
    m_box->hide();

    host.tools.keepFree(u"tolerance"_s); // also for the dimensions of an open sketch
    host.tools.build(u"tolerance"_s, [this] { start(); }, [this] { end(); }, this);
    m_viewport.addLayer(*this, Rank::Tolerance);
    m_viewport.keep(*this);
    host.onNarrowChanged([this] { m_opened = m_on && m_host.openProperties(true); });
    connect(m_parts, &QComboBox::activated, this, [this](int row) {
        m_part = m_parts->itemData(row).toString();
        m_size.reset();
        readSizes();
    });
    connect(m_names, &QComboBox::activated, this, [this](int row) { open(sizeOf(m_sizes.at(row).toObject())); });
    connect(m_panel, &TolerancePanel::edited, this, [this] {
        showSizes(); // the label changes at once (I2)
        announce();
    });
    connect(m_panel, &TolerancePanel::accepted, this, &ToleranceMode::commit);
    connect(m_panel, &TolerancePanel::cancelled, this, &ToleranceMode::endTool);
    connect(&host.selection, &Selection::changed, this, &ToleranceMode::follow);
    connect(&host.project, &Project::changed, this, &ToleranceMode::readSizes);
    connect(&host.project, &Project::bodiesChanged, this, &ToleranceMode::readSizes);
    join(host.modes);
}

ToleranceMode::Size ToleranceMode::sizeOf(const QJsonObject &row) { return {row["feature"_L1].toString(), row["field"_L1].toString()}; }

QJsonObject ToleranceMode::rowOf(const Size &size) const {
    for (const auto &row : m_sizes)
        if (sizeOf(row.toObject()) == size)
            return row.toObject();
    return {};
}

/** What a size reads: the chosen one as it is in the panel, before it is committed. */
QString ToleranceMode::labelOf(const QJsonObject &row) const {
    return m_size == sizeOf(row) && !m_panel->label().isEmpty() ? m_panel->label() : row["label"_L1].toString();
}

bool ToleranceMode::isLabelled(const QJsonObject &row) const { return row["at"_L1].isArray() && (row["toleranced"_L1].toBool() || m_size == sizeOf(row)); }

QStringList ToleranceMode::labels() const {
    QStringList all;
    for (const auto &row : m_sizes)
        if (isLabelled(row.toObject()))
            all << labelOf(row.toObject());
    return all;
}

QRectF ToleranceMode::placeOf(const QString &feature, const QString &field) const {
    for (const auto &[place, size] : m_places)
        if (size == Size(feature, field))
            return place;
    return {};
}

void ToleranceMode::openWith(const QString &feature, const QString &field) {
    m_host.tools.endActive();
    m_wanted = Size(feature, field);
    m_host.tools.start(u"tolerance"_s);
    m_wanted.reset(); // also when the tool did not start
}

void ToleranceMode::start() {
    m_on = true;
    m_size.reset();
    m_sizes = {};
    m_part.clear();
    m_problem.clear();
    const auto wanted = m_wanted;
    if (wanted) {
        for (const auto &part : m_host.project.parts())
            for (const auto &feature : part.features)
                if (feature.id == wanted->first)
                    m_part = part.id;
    }
    showSizes(); // nothing yet, and not what was there the last time
    m_box->show();
    m_panel->nameParts(true);
    m_opened = m_host.openProperties(true);
    if (wanted) {
        open(*wanted); // its fields do not wait for the list
        readSizes();
    } else {
        m_follows = true;
        follow();
        if (m_part.isEmpty())
            readSizes();
    }
    announce();
}

void ToleranceMode::end() {
    m_on = m_follows = false;
    m_reader.cancel();
    m_size.reset();
    m_sizes = {};
    m_places.clear();
    m_box->hide();
    m_panel->nameParts(false);
    if (std::exchange(m_opened, false))
        m_host.openProperties(false);
    m_viewport.update();
    announce();
}

void ToleranceMode::endTool() {
    if (m_on)
        m_host.tools.endActive();
}

/** Reads the sizes of the part. While the model is worked out the core refuses; bodiesChanged() then asks again. */
void ToleranceMode::readSizes() {
    if (!m_on)
        return;
    const auto &parts = m_host.project.parts();
    if (std::ranges::none_of(parts, [&](const auto &part) { return part.id == m_part; }))
        m_part = parts.isEmpty() ? QString() : parts.first().id;
    showParts();
    if (m_part.isEmpty())
        take({{u"message"_s, tr("There is no part yet")}});
    else
        m_reader.read({{u"part"_s, m_part}});
}

void ToleranceMode::take(const QJsonObject &answer) {
    if (!m_on || answer.contains("stopped"_L1))
        return;
    m_sizes = answer["sizes"_L1].toArray();
    m_problem = answer["message"_L1].toString();
    if (m_problem.isEmpty() && m_sizes.isEmpty())
        m_problem = tr("This part has no typed size yet");
    if (m_size && rowOf(*m_size).isEmpty())
        m_size.reset(); // its step went
    if (m_size)
        m_panel->refresh(rowOf(*m_size)["side"_L1].toString());
    if (std::exchange(m_follows, false))
        follow();
    showSizes();
    announce();
}

void ToleranceMode::showParts() {
    const auto &parts = m_host.project.parts();
    m_parts->clear();
    for (const auto &part : parts)
        m_parts->addItem(part.name, part.id);
    m_parts->setCurrentIndex(m_parts->findData(m_part));
    m_choice->setRowVisible(m_parts, parts.size() > 1);
}

void ToleranceMode::showSizes() {
    const QSignalBlocker quiet(m_names);
    m_names->clear();
    int now = -1;
    for (const auto &value : std::as_const(m_sizes)) {
        const auto row = value.toObject();
        if (m_size == sizeOf(row))
            now = m_names->count();
        m_names->addItem(row["name"_L1].toString() + u" · "_s + labelOf(row));
    }
    m_names->setCurrentIndex(now);
    m_names->setPlaceholderText(tr("Choose a size"));
    m_choice->setRowVisible(m_names, !m_sizes.isEmpty());
    m_message->showText(m_problem);
    m_panel->setVisible(m_size.has_value());
    m_viewport.update();
}

/** Opens the size of the face that is selected; a face of another part has its sizes read first. */
void ToleranceMode::follow() {
    if (!m_on || m_host.selection.items().empty())
        return;
    const auto &item = m_host.selection.items().back();
    const auto body = QString::fromStdString(item.body);
    for (const auto &part : m_host.project.parts())
        if (part.id != m_part && std::ranges::any_of(part.features, [&](const auto &feature) { return feature.id == body; })) {
            m_part = part.id;
            m_size.reset();
            m_sizes = {};
            m_follows = true;
            return readSizes();
        }
    if (item.kind != render::Kind::face || m_sizes.isEmpty())
        return;
    for (const auto &value : std::as_const(m_sizes)) {
        const auto row = value.toObject();
        for (const auto &face : row["faces"_L1].toArray())
            if (face["body"_L1].toString() == body && face["face"_L1].toInt(-1) == int(item.number)) {
                m_problem.clear();
                return open(sizeOf(row));
            }
    }
    m_problem = tr("No typed size gives this face alone. Choose the size in the list");
    showSizes();
    announce();
}

void ToleranceMode::open(const Size &size) {
    m_size = size;
    m_problem.clear();
    m_panel->open({{u"feature"_s, size.first}, {u"field"_s, size.second}}, rowOf(size)["side"_L1].toString());
    showSizes();
    announce();
}

void ToleranceMode::commit() {
    if (!m_size || !m_panel->read())
        return;
    if (!m_panel->isEdited())
        return endTool();
    auto args = m_panel->arguments();
    args.insert(u"feature"_s, m_size->first);
    args.insert(u"field"_s, m_size->second);
    if (!m_host.project.execute(commandText(u"set_tolerance"_s, args, newId())))
        return m_panel->refuse(m_host.project.problem());
    m_panel->restore(); // the new one; the tool stays for the next size
    showSizes();
    announce();
}

std::optional<QString> ToleranceMode::hint() const {
    if (!m_on)
        return {};
    if (!m_size)
        return tr("Click a round face or a label, or choose a size in the list");
    return m_panel->isFit() ? tr("Choose how the shaft should fit, then press Enter") : tr("Choose how far the size may be off, then press Enter");
}

std::optional<bool> ToleranceMode::hasPicked(const QString &what) const {
    return m_on && what == "size"_L1 ? std::optional(m_size.has_value()) : std::nullopt;
}

std::optional<QString> ToleranceMode::properties() const { return m_on ? std::optional(QString()) : std::nullopt; }

/** The first Esc brings the former tolerance back (I3), the next one ends the tool. */
void ToleranceMode::escape() {
    if (!m_size || !m_panel->isEdited())
        return endTool();
    m_panel->restore();
    showSizes();
    announce();
}

bool ToleranceMode::key(QKeyEvent &event) {
    const bool isEnter = event.key() == Qt::Key_Return || event.key() == Qt::Key_Enter, isEscape = event.key() == Qt::Key_Escape;
    if (!m_on || event.modifiers() & ~Qt::KeypadModifier || !(isEscape || (isEnter && m_size)))
        return false;
    event.accept();
    if (event.type() == QEvent::KeyPress)
        isEscape ? escape() : commit();
    return true;
}

bool ToleranceMode::press(const QMouseEvent &event, bool) {
    if (!m_on || event.button() != Qt::LeftButton)
        return false;
    const auto found = std::ranges::find_if(m_places, [&](const auto &place) { return place.first.contains(event.position()); });
    if (found == m_places.end())
        return false;
    open(Size(found->second));
    return true;
}

void ToleranceMode::draw(render::View &view, const ViewColours &) {
    m_places.clear();
    if (!m_on || !m_host.tools.held().isEmpty()) // an open sketch shows its own sizes
        return;
    const double ratio = m_viewport.devicePixelRatio();
    if (std::exchange(m_ratio, ratio) != ratio || m_pictures.size() > 200)
        m_pictures.clear();
    const render::Size size{double(m_viewport.width()), double(m_viewport.height())};
    for (const auto &value : std::as_const(m_sizes)) {
        const auto row = value.toObject();
        if (!isLabelled(row))
            continue;
        const auto at = view.camera.project(point(row["at"_L1]), size);
        if (view.camera.perspective && at.depth <= 0)
            continue;
        const auto text = labelOf(row);
        auto &picture = m_pictures[text];
        if (!picture.first) {
            const auto image = valuePicture(text, false, ratio);
            picture = {renderImage(image), QSizeF(image.size()) / ratio};
        }
        const QPointF corner(at.at.x + scaled(4.0), at.at.y + scaled(4.0));
        view.labels.push_back({{std::round(corner.x() * ratio), std::round(corner.y() * ratio)}, picture.first});
        m_places.append({QRectF(corner, picture.second), sizeOf(row)});
    }
}
