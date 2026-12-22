#include "sketch_shelf.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_canvas.h"
#include "sketch_geometry.h"

#include <QBoxLayout>
#include <QComboBox>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <QTreeWidget>

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <utility>
#include <vector>

namespace {

constexpr int FEATURE = Qt::UserRole;      ///< The ID of the sketch, as ModelTree sets it.
constexpr int PART = Qt::UserRole + 2;     ///< Its part, likewise.
constexpr int PART_NAME = Qt::UserRole + 3; ///< The name of its part.
constexpr int USES = Qt::UserRole + 4;     ///< How often it is used.
constexpr int KEY = Qt::UserRole + 5;      ///< Different whenever its picture would be.

/** "Used 3 times", "Used once" or "Not used" (E3). */
QString usesText(int uses) {
    if (uses == 0)
        return SketchShelf::tr("Not used");
    if (uses == 1)
        return SketchShelf::tr("Used once");
    return SketchShelf::tr("Used %1 times").arg(uses);
}

/** A card: the picture at half its size on the left, the name, the part and the uses beside it (E3). */
class CardDelegate : public QStyledItemDelegate {
public:
    CardDelegate(SketchThumbnails &thumbnails, QObject *parent) : QStyledItemDelegate(parent), m_thumbnails(thumbnails) {}

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        const auto size = QStyledItemDelegate::sizeHint(option, index);
        return {size.width(), std::max(size.height(), scaled(SketchThumbnails::HEIGHT / 2 + 8))};
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QStyleOptionViewItem plain(option);
        initStyleOption(&plain, index);
        plain.text.clear();
        plain.icon = {};
        const auto *style = plain.widget ? plain.widget->style() : nullptr;
        if (style)
            style->drawControl(QStyle::CE_ItemViewItem, &plain, painter, plain.widget);
        const int gap = scaled(4);
        const QSize shrunk = scaled(QSize(SketchThumbnails::WIDTH / 2, SketchThumbnails::HEIGHT / 2));
        const QRect picture(option.rect.left() + gap, option.rect.top() + (option.rect.height() - shrunk.height()) / 2, shrunk.width(), shrunk.height());
        const auto image = m_thumbnails.picture(index.data(FEATURE).toString(), index.data(KEY).toByteArray(), painter->device()->devicePixelRatioF());
        painter->drawPixmap(picture, image);
        const bool selected = option.state.testFlag(QStyle::State_Selected);
        const auto group = option.state.testFlag(QStyle::State_Active) ? QPalette::Active : QPalette::Inactive;
        const QRect text = option.rect.adjusted(picture.right() + 2 * gap - option.rect.left(), gap, -gap, -gap);
        painter->save();
        painter->setFont(index.data(Qt::FontRole).value<QFont>());
        painter->setPen(option.palette.color(group, selected ? QPalette::HighlightedText : QPalette::Text));
        const QFontMetrics metrics(painter->font());
        const int line = metrics.height();
        painter->drawText(QRect(text.left(), text.top(), text.width(), line), Qt::AlignLeft | Qt::AlignVCenter,
                          metrics.elidedText(index.data(Qt::DisplayRole).toString(), Qt::ElideRight, text.width()));
        painter->setFont(option.font);
        if (!selected)
            painter->setPen(option.palette.color(group, QPalette::PlaceholderText));
        const QFontMetrics plainMetrics(option.font);
        for (int i = 1; i <= 2; ++i) {
            const auto words = i == 1 ? index.data(PART_NAME).toString() : usesText(index.data(USES).toInt());
            painter->drawText(QRect(text.left(), text.top() + i * line, text.width(), line), Qt::AlignLeft | Qt::AlignVCenter,
                              plainMetrics.elidedText(words, Qt::ElideRight, text.width()));
        }
        painter->restore();
    }

private:
    SketchThumbnails &m_thumbnails;
};

/** A button of the shelf, a little smaller than a dialog's. */
QPushButton *shelfButton(const QString &text, bool checkable = false) {
    auto *button = new QPushButton(text);
    button->setCheckable(checkable);
    button->setAutoDefault(false);
    return button;
}

/** A row of widgets without margins. */
QWidget *row(std::initializer_list<QWidget *> widgets, bool across = true) {
    auto *holder = new QWidget;
    auto *layout = across ? static_cast<QBoxLayout *>(new QHBoxLayout(holder)) : new QVBoxLayout(holder);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    for (auto *widget : widgets)
        layout->addWidget(widget);
    return holder;
}

} // namespace

QPixmap SketchThumbnails::picture(const QString &sketch, const QByteArray &key, qreal ratio) {
    auto &kept = m_kept[sketch];
    if (kept.picture.isNull() || kept.key != key || kept.ratio != ratio) {
        kept = {key, ratio, draw(sketch, ratio)};
        ++m_drawn;
        m_lastSize = kept.picture.deviceIndependentSize().toSize();
    }
    return kept.picture;
}

void SketchThumbnails::keepOnly(const QSet<QString> &sketches) {
    for (auto it = m_kept.begin(); it != m_kept.end();)
        it = sketches.contains(it.key()) ? std::next(it) : m_kept.erase(it);
}

/** The shapes of a sketch, without those only there to help, fitted into the picture with a margin, as seen from straight on. */
QPixmap SketchThumbnails::draw(const QString &sketch, qreal ratio) const {
    QPixmap picture(QSize(qRound(WIDTH * ratio), qRound(HEIGHT * ratio)));
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::white);
    const auto state = readSketch(m_project, sketch);
    if (!state)
        return picture;
    std::vector<std::vector<render::Vec2>> lines;
    double left = std::numeric_limits<double>::max(), bottom = left, right = -left, top = -left;
    for (const auto &value : state->entities) {
        const auto entity = value.toObject();
        if (entity[QLatin1String("construction")].toBool())
            continue;
        auto points = outlineOf(entity);
        if (points.empty())
            points = {readPoint(entity[QLatin1String("position")])};
        for (const auto &point : points) {
            left = std::min(left, point.x);
            right = std::max(right, point.x);
            bottom = std::min(bottom, point.y);
            top = std::max(top, point.y);
        }
        lines.push_back(std::move(points));
    }
    if (lines.empty())
        return picture;
    const double margin = 8, width = std::max(right - left, 1e-6), height = std::max(top - bottom, 1e-6);
    const double scale = std::min((WIDTH - 2 * margin) / width, (HEIGHT - 2 * margin) / height);
    const QPointF middle((left + right) / 2, (bottom + top) / 2);
    const auto seen = [&](const render::Vec2 &point) { // up is up
        return QPointF(WIDTH / 2.0 + (point.x - middle.x()) * scale, HEIGHT / 2.0 - (point.y - middle.y()) * scale);
    };
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor(0x30, 0x30, 0x30), 1.5));
    for (const auto &line : lines) {
        if (line.size() == 1) {
            painter.drawEllipse(seen(line.front()), 1.5, 1.5);
            continue;
        }
        QPainterPath path(seen(line.front()));
        for (std::size_t i = 1; i < line.size(); ++i)
            path.lineTo(seen(line[i]));
        painter.drawPath(path);
    }
    return picture;
}

SketchShelf::SketchShelf(const Project &project, QTreeWidget &list, QLabel &empty, QWidget *parent)
    : QWidget(parent), m_project(project), m_list(list), m_empty(empty), m_part(new QComboBox), m_tag(new QComboBox),
      m_used(shelfButton(tr("Used"), true)), m_notUsed(shelfButton(tr("Not used"), true)), m_thumbnails(project) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-06.E1"), tr("Sketches"));
    m_part->setObjectName(QStringLiteral("sketchPart"));
    m_part->setAccessibleName(tr("Part"));
    m_tag->setObjectName(QStringLiteral("sketchTag"));
    m_tag->setAccessibleName(tr("Tag"));
    m_used->setObjectName(QStringLiteral("sketchUsed"));
    m_notUsed->setObjectName(QStringLiteral("sketchNotUsed"));
    m_filters = row({row({m_part, m_tag}), row({m_used, m_notUsed})}, false);
    nameScreenPart(*m_filters, QLatin1StringView("SCR-SKETCH-06.E2"), tr("Filters"));
    auto *clear = shelfButton(tr("Clear filters"));
    clear->setObjectName(QStringLiteral("clearFilters"));
    auto *noMatch = new QLabel(tr("No sketch matches"));
    noMatch->setObjectName(QStringLiteral("noSketchMatches"));
    noMatch->setForegroundRole(QPalette::PlaceholderText);
    m_noMatch = row({noMatch, clear}, false);
    m_noMatch->layout()->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_copy = shelfButton(tr("Use here ▸ Copy"));
    m_copy->setObjectName(QStringLiteral("useCopy"));
    m_copy->setToolTip(tr("Place a copy of this sketch on a face: it has its own lines and sizes"));
    auto *linked = shelfButton(tr("Use here ▸ Linked"));
    linked->setEnabled(false);
    linked->setToolTip(tr("Linked copies are not built yet"));
    m_copyChoices = row({m_copy, linked}, false);
    nameScreenPart(*m_copyChoices, QLatin1StringView("SCR-SKETCH-06.E5"), tr("Use here"));
    m_list.setItemDelegate(new CardDelegate(m_thumbnails, &m_list));
    m_list.setUniformRowHeights(true);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    layout->addWidget(m_filters);
    layout->addWidget(&m_list, 1);
    layout->addWidget(m_noMatch, 1);
    layout->addWidget(&m_empty, 1);
    layout->addWidget(m_copyChoices);
    m_empty.setText(tr("No sketches yet · Click a face and press S to draw one")); // S1
    m_empty.setObjectName(QStringLiteral("noSketches"));
    connect(m_part, &QComboBox::currentIndexChanged, this, &SketchShelf::apply);
    connect(m_tag, &QComboBox::currentIndexChanged, this, &SketchShelf::apply);
    connect(m_used, &QPushButton::toggled, this, [this](bool on) {
        if (on)
            m_notUsed->setChecked(false);
        apply();
    });
    connect(m_notUsed, &QPushButton::toggled, this, [this](bool on) {
        if (on)
            m_used->setChecked(false);
        apply();
    });
    connect(clear, &QPushButton::clicked, this, [this] { filter({}, {}, ANY); });
    connect(&m_list, &QTreeWidget::itemSelectionChanged, this, &SketchShelf::showChoices);
    connect(m_copy, &QPushButton::clicked, this, [this] {
        if (const auto sketch = selectedSketch(); !sketch.isEmpty())
            emit copyWanted(sketch);
    });
    refresh();
}

void SketchShelf::refresh() {
    const auto view = m_project.query(QStringLiteral("sketches"));
    const auto list = QJsonDocument::fromJson(view.value_or(QByteArray())).object()[QLatin1String("sketches")].toArray();
    QHash<QString, QJsonObject> read;
    QStringList parts, tags;
    QHash<QString, QString> partIds;
    m_tags.clear();
    for (const auto &value : list) {
        const auto one = value.toObject();
        const auto id = one[QLatin1String("id")].toString();
        read.insert(id, one);
        const auto partName = one[QLatin1String("partName")].toString();
        if (!partIds.contains(partName)) {
            parts << partName;
            partIds.insert(partName, one[QLatin1String("part")].toString());
        }
        for (const auto &tag : one[QLatin1String("tags")].toArray()) {
            m_tags[id] << tag.toString();
            if (!tags.contains(tag.toString()))
                tags << tag.toString();
        }
    }
    std::sort(tags.begin(), tags.end(), [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) < 0; });
    QSet<QString> shown;
    for (int i = 0; i < m_list.topLevelItemCount(); ++i) {
        auto *card = m_list.topLevelItem(i);
        const auto id = card->data(0, FEATURE).toString();
        const auto one = read.value(id);
        const int uses = one[QLatin1String("uses")].toInt();
        card->setData(0, PART_NAME, one[QLatin1String("partName")].toString());
        card->setData(0, USES, uses);
        card->setData(0, KEY, one[QLatin1String("key")].toString().toUtf8());
        // A1: "Case openings, sketch in Case, used 3 times"
        card->setData(0, Qt::AccessibleTextRole, tr("%1, sketch in %2, %3")
                                                     .arg(one[QLatin1String("name")].toString(), one[QLatin1String("partName")].toString(),
                                                          usesText(uses).toLower()));
        shown << id;
    }
    m_thumbnails.keepOnly(shown);
    {
        const QSignalBlocker partBlocker(m_part), tagBlocker(m_tag);
        const auto part = m_part->currentData().toString();
        m_part->clear();
        m_part->addItem(tr("All parts"));
        for (const auto &name : std::as_const(parts))
            m_part->addItem(name, partIds.value(name));
        m_part->setCurrentIndex(std::max(0, m_part->findData(part)));
        fillChoices(*m_tag, tr("All tags"), tags);
    }
    apply();
}

void SketchShelf::fillChoices(QComboBox &box, const QString &all, const QStringList &items) {
    const auto current = box.currentIndex() > 0 ? box.currentText() : QString();
    box.clear();
    box.addItem(all);
    box.addItems(items);
    box.setCurrentIndex(std::max(0, box.findText(current)));
}

void SketchShelf::filter(const QString &part, const QString &tag, int used) {
    {
        const QSignalBlocker partBlocker(m_part), tagBlocker(m_tag), usedBlocker(m_used), notUsedBlocker(m_notUsed);
        m_part->setCurrentIndex(part.isEmpty() ? 0 : std::max(0, m_part->findText(part)));
        m_tag->setCurrentIndex(tag.isEmpty() ? 0 : std::max(0, m_tag->findText(tag)));
        m_used->setChecked(used == USED);
        m_notUsed->setChecked(used == NOT_USED);
    }
    apply();
}

/** Hides the cards that a filter leaves out: all filters must match (R-SKT-038 C3). */
void SketchShelf::apply() {
    const auto part = m_part->currentIndex() > 0 ? m_part->currentData().toString() : QString();
    const auto tag = m_tag->currentIndex() > 0 ? m_tag->currentText() : QString();
    int visible = 0;
    for (int i = 0; i < m_list.topLevelItemCount(); ++i) {
        auto *card = m_list.topLevelItem(i);
        const int uses = card->data(0, USES).toInt();
        const bool matches = (part.isEmpty() || card->data(0, PART).toString() == part)
                             && (tag.isEmpty() || m_tags.value(card->data(0, FEATURE).toString()).contains(tag))
                             && (!m_used->isChecked() || uses > 0) && (!m_notUsed->isChecked() || uses == 0);
        card->setHidden(!matches);
        visible += matches ? 1 : 0;
    }
    const bool any = m_list.topLevelItemCount() > 0;
    m_filters->setVisible(any);
    m_tag->setEnabled(m_tag->count() > 1);
    m_list.setVisible(visible > 0);
    m_noMatch->setVisible(any && visible == 0); // S2
    m_empty.setVisible(!any);                   // S1
    showChoices();
}

QString SketchShelf::selectedSketch() const {
    const auto selected = m_list.selectedItems();
    if (selected.size() != 1 || selected.first()->isHidden())
        return {};
    return selected.first()->data(0, FEATURE).toString();
}

void SketchShelf::setSketchOpen(bool open) {
    m_open = open;
    showChoices();
}

/** Use here for the selected card while no sketch is open (E5). */
void SketchShelf::showChoices() { m_copyChoices->setVisible(!m_open && !selectedSketch().isEmpty()); }
