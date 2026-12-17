#include "named_features_card.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFocusEvent>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRect>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

constexpr int GAP = 16;          ///< From the pointer to the card, so that it does not hide what was clicked.
constexpr int LIST_HEIGHT = 280; ///< The most that the rows take before they scroll, at 100 %.
const char *const FEATURE = "feature"; ///< The property of a row with the ID of its feature.

} // namespace

NamedFeaturesCard::NamedFeaturesCard(QWidget &view, bool needsWindow)
    : FloatingCard(view, needsWindow, Edge::Line), m_parts(new QComboBox), m_search(new QLineEdit), m_scroll(new QScrollArea), m_list(new QWidget),
      m_rows(new QVBoxLayout(m_list)), m_empty(new QLabel), m_done(new QPushButton(tr("Done"))) {
    setObjectName(QStringLiteral("DLG-SKETCH-04"));
    setAccessibleName(tr("Project from part"));
    nameScreenPart(*m_parts, QLatin1StringView("DLG-SKETCH-04.E1"), tr("Part"));
    nameScreenPart(*m_list, QLatin1StringView("DLG-SKETCH-04.E2"), tr("Named features"));
    nameScreenPart(*m_search, QLatin1StringView("DLG-SKETCH-04.E3"), tr("Find a feature"));
    nameScreenPart(*m_done, QLatin1StringView("DLG-SKETCH-04.E4"), tr("Done"));
    m_empty->setObjectName(QStringLiteral("namedFeaturesEmpty")); // S1; the screens test names E clauses only
    m_empty->setText(tr("This part has no named features · Click its edges or faces instead"));
    m_empty->setWordWrap(true);
    m_search->setPlaceholderText(tr("Find a feature"));
    m_search->setClearButtonEnabled(true);
    m_parts->setToolTip(tr("The part whose features are listed"));
    m_parts->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_rows, 2);
    m_rows->addStretch(1);
    m_scroll->setWidget(m_list);
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->setBackgroundRole(QPalette::Base);
    m_list->setBackgroundRole(QPalette::Base);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 10, 8, 10, 8);
    setScaledSpacing(*layout, 6);
    layout->addWidget(m_parts);
    layout->addWidget(m_search);
    layout->addWidget(m_scroll);
    layout->addWidget(m_empty);
    auto *row = new QHBoxLayout;
    row->addStretch(1);
    row->addWidget(m_done);
    layout->addLayout(row);
    m_done->setAutoDefault(true);
    m_done->installEventFilter(this);
    connect(m_done, &QPushButton::clicked, this, [this] {
        close();
        emit closed();
    });
    connect(m_parts, &QComboBox::activated, this, [this](int index) {
        if (const auto chosen = m_parts->itemData(index).toString(); chosen != m_part)
            emit partWanted(chosen);
    });
    connect(m_search, &QLineEdit::textChanged, this, &NamedFeaturesCard::search);
    view.installEventFilter(this); // a view that grows lower or higher fits the card again
    whenScaled(*this, [this] { fit(); });
    hide();
}

void NamedFeaturesCard::open(const QJsonObject &list, const QPoint &at) {
    m_part.clear();
    m_search->clear();
    m_at = at;
    fill(list);
    show();
    fit();
    raise();
    (m_boxes.isEmpty() ? static_cast<QWidget *>(m_done) : m_boxes.first())->setFocus(Qt::OtherFocusReason);
    QAccessibleAnnouncementEvent event(this, m_boxes.isEmpty() ? m_empty->text() : tr("%n named features", nullptr, int(m_boxes.size())));
    QAccessible::updateAccessibility(&event);
}

void NamedFeaturesCard::fill(const QJsonObject &list) {
    const auto part = list[QLatin1String("part")].toString();
    if (part != m_part)
        m_search->clear();
    m_part = part;
    {
        const QSignalBlocker quiet(m_parts);
        m_parts->clear();
        for (const auto &value : list[QLatin1String("parts")].toArray()) {
            const auto one = value.toObject();
            m_parts->addItem(one[QLatin1String("name")].toString(), one[QLatin1String("id")].toString());
        }
        m_parts->setCurrentIndex(m_parts->findData(m_part));
    }
    const auto features = list[QLatin1String("features")].toArray();
    bool same = features.size() == m_boxes.size();
    for (qsizetype i = 0; same && i < features.size(); ++i)
        same = m_boxes[i]->property(FEATURE).toString() == features[i].toObject()[QLatin1String("feature")].toString();
    if (!same) { // other rows: the old ones go once their own signals are over
        for (auto *box : std::as_const(m_boxes)) {
            box->hide();
            box->deleteLater();
        }
        m_boxes.clear();
        for (const auto &value : features) {
            const auto one = value.toObject();
            auto *box = new QCheckBox(one[QLatin1String("label")].toString());
            box->setProperty(FEATURE, one[QLatin1String("feature")].toString());
            box->setToolTip(tr("Ticked: all edges of it are in the sketch"));
            box->installEventFilter(this);
            connect(box, &QCheckBox::clicked, this, [this, box](bool on) {
                const QSignalBlocker quiet(box);
                box->setChecked(!on); // as it was, until the core says otherwise
                emit tickWanted(box->property(FEATURE).toString(), on);
            });
            m_rows->insertWidget(m_rows->count() - 1, box);
            m_boxes << box;
        }
    }
    for (qsizetype i = 0; i < m_boxes.size(); ++i) {
        const QSignalBlocker quiet(m_boxes[i]);
        m_boxes[i]->setChecked(features[i].toObject()[QLatin1String("ticked")].toBool());
    }
    m_empty->setVisible(m_boxes.isEmpty());
    m_scroll->setVisible(!m_boxes.isEmpty());
    m_search->setVisible(m_boxes.size() > ROWS_WITHOUT_SEARCH);
    search();
}

void NamedFeaturesCard::search() {
    const auto words = m_search->isVisible() ? m_search->text().trimmed() : QString();
    for (auto *box : std::as_const(m_boxes))
        box->setVisible(words.isEmpty() || box->text().contains(words, Qt::CaseInsensitive));
    fit();
}

/** The rows take up to LIST_HEIGHT, and less where the view is lower, so that the card stays inside the view; a row at the least. */
void NamedFeaturesCard::fit() {
    const auto *view = parentWidget();
    const int edge = scaled(8);
    m_list->adjustSize();
    const int wanted = std::min(m_list->sizeHint().height(), scaled(LIST_HEIGHT));
    m_scroll->setFixedHeight(wanted);
    m_scroll->setMinimumWidth(m_list->sizeHint().width() + m_scroll->verticalScrollBar()->sizeHint().width());
    adjustSize();
    if (const int over = height() - (view->height() - 2 * edge); over > 0 && m_scroll->isVisible()) {
        const int row = m_boxes.isEmpty() ? 0 : m_boxes.first()->sizeHint().height();
        m_scroll->setFixedHeight(std::max(std::min(wanted, row), wanted - over));
        adjustSize();
    }
    // beside the point it was opened at, inside the view, and below or left of the view's own buttons
    const int right = std::max(edge, view->width() - width() - edge), bottom = std::max(edge, view->height() - height() - edge);
    const QPoint beside = m_at + QPoint(scaled(GAP), scaled(GAP));
    QPoint place(std::clamp(beside.x(), edge, right), std::clamp(beside.y(), edge, bottom));
    if (m_clearOf && m_clearOf->isVisible()) {
        const auto busy = m_clearOf->geometry().adjusted(-edge, -edge, edge, edge);
        if (QRect(place, size()).intersects(busy)) {
            if (busy.bottom() + 1 <= bottom)
                place.setY(busy.bottom() + 1);
            else if (busy.left() - width() >= edge)
                place.setX(busy.left() - width());
        }
    }
    move(place);
}

void NamedFeaturesCard::keepClearOf(QWidget &other) {
    m_clearOf = &other;
    other.installEventFilter(this); // the corner grows with the scale, a moment after the card
}

void NamedFeaturesCard::moveTo(const QPoint &at) {
    m_at = at;
    if (isVisible())
        fit();
}

void NamedFeaturesCard::close() {
    if (!isVisible() && m_part.isEmpty())
        return;
    m_part.clear();
    hide();
    emit hovered({});
}

QList<QCheckBox *> NamedFeaturesCard::rows() const {
    QList<QCheckBox *> shown;
    for (auto *box : m_boxes)
        if (!box->isHidden())
            shown << box;
    return shown;
}

QList<QAbstractButton *> NamedFeaturesCard::buttons() const {
    QList<QAbstractButton *> all;
    for (auto *box : rows())
        all << box;
    return all << m_done;
}

QColor NamedFeaturesCard::lineColour() const { return viewColours(palette()).accent; }

/** I2: the row under the pointer, or else the one with the focus, lights its feature up. */
bool NamedFeaturesCard::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget() || watched == m_clearOf) { // only watched; its keys are its own
        if ((event->type() == QEvent::Resize || event->type() == QEvent::Move) && isVisible())
            fit();
        return false;
    }
    if (auto *box = qobject_cast<QCheckBox *>(watched); box && m_boxes.contains(box)) {
        const auto type = event->type();
        const bool isTabbed = type == QEvent::FocusIn && static_cast<QFocusEvent *>(event)->reason() != Qt::OtherFocusReason; // not on opening
        if (type == QEvent::Enter || isTabbed)
            emit hovered(box->property(FEATURE).toString());
        else if (type == QEvent::Leave || type == QEvent::FocusOut) {
            const auto *focus = qobject_cast<QCheckBox *>(window()->focusWidget());
            emit hovered(focus && focus != box && m_boxes.contains(focus) ? focus->property(FEATURE).toString() : QString());
        }
    }
    return FloatingCard::eventFilter(watched, event);
}

void NamedFeaturesCard::keyPressEvent(QKeyEvent *event) {
    if (event->key() != Qt::Key_Escape)
        return FloatingCard::keyPressEvent(event);
    close();
    emit closed();
}
