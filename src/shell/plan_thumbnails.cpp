#include "plan_thumbnails.h"

#include "interface_scale.h"

#include <QApplication>
#include <QIcon>
#include <QImage>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QScrollBar>

#include <algorithm>

namespace {

constexpr QSize PICTURE(120, 92); ///< At 100 %, as in the design.
constexpr int COLUMNS = 3;

/** A page, painted large enough for its smallest words and then made smaller. */
QPixmap pictureOf(const PaperPage &page, QSize room, double ratio) {
    constexpr double PER_MM = 5;
    QImage large((page.size * PER_MM).toSize(), QImage::Format_RGB32);
    large.fill(Qt::white);
    {
        QPainter painter(&large);
        painter.setRenderHint(QPainter::Antialiasing);
        page.draw(painter, PER_MM);
    }
    const auto fine = (QSizeF(room) * ratio).toSize();
    const auto reduced = large.scaled(fine, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QImage all(fine, QImage::Format_ARGB32_Premultiplied);
    all.fill(Qt::transparent);
    {
        QPainter painter(&all);
        const QPoint corner((fine.width() - reduced.width()) / 2, (fine.height() - reduced.height()) / 2);
        painter.drawImage(corner, reduced);
        painter.setPen(QColor(0x80, 0x80, 0x80)); // the edge of the paper, also on a white window
        painter.drawRect(QRect(corner, reduced.size()).adjusted(0, 0, -1, -1));
    }
    auto picture = QPixmap::fromImage(all);
    picture.setDevicePixelRatio(ratio);
    return picture;
}

} // namespace

PlanThumbnails::PlanThumbnails(QWidget *parent) : QListWidget(parent) {
    setViewMode(QListView::IconMode);
    setMovement(QListView::Static);
    setResizeMode(QListView::Adjust);
    setDragEnabled(false);
    setWordWrap(true);
    setTextElideMode(Qt::ElideRight);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn); // so that three always fit beside it
    m_painting.setInterval(0);
    connect(&m_painting, &QTimer::timeout, this, &PlanThumbnails::paintNext);
    whenScaled(*this, [this] { showSizes(); });
}

void PlanThumbnails::showSizes() {
    const QSize picture(scaled(PICTURE.width()), scaled(PICTURE.height()));
    const QSize cell(picture.width() + scaled(12), picture.height() + 2 * fontMetrics().lineSpacing() + scaled(14));
    setIconSize(picture);
    setGridSize(cell);
    for (int i = 0; i < count(); ++i)
        item(i)->setSizeHint(cell);
    m_wanted = QSize(COLUMNS * cell.width() + verticalScrollBar()->sizeHint().width() + 2 * frameWidth() + scaled(6), 2 * cell.height());
    setMinimumSize(m_wanted - QSize(cell.width(), 0)); // two in a row on a small screen
    updateGeometry();
    m_next = 0;
    if (!m_pages.isEmpty())
        m_painting.start();
}

void PlanThumbnails::setPages(const QList<PaperPage> &pages, const QStringList &sheets, const QStringList &names) {
    stopDrag();
    const auto chosen = currentRow() >= 0 && currentRow() < m_sheets.size() ? m_sheets[currentRow()] : QString();
    const auto down = verticalScrollBar()->value();
    m_pages = pages;
    m_sheets = sheets;
    while (count() > pages.size())
        delete takeItem(count() - 1);
    for (int i = 0; i < pages.size(); ++i) {
        if (i == count())
            addItem(new QListWidgetItem);
        item(i)->setSizeHint(gridSize()); // the picture comes later
        item(i)->setText(names[i]);
        item(i)->setToolTip(tr("%1\nDrag it to another place, or press Alt and an arrow key").arg(names[i]));
        item(i)->setTextAlignment(Qt::AlignHCenter | Qt::AlignTop);
    }
    if (const auto at = sheets.indexOf(chosen); at >= 0)
        setCurrentRow(int(at));
    verticalScrollBar()->setValue(down);
    m_next = 0;
    if (pages.isEmpty())
        m_painting.stop();
    else
        m_painting.start();
}

void PlanThumbnails::paintNext() {
    if (m_next < m_pages.size()) {
        item(m_next)->setIcon(QIcon(pictureOf(m_pages[m_next], iconSize(), devicePixelRatioF())));
        ++m_next;
    }
    if (m_next >= m_pages.size())
        m_painting.stop();
}

void PlanThumbnails::stopDrag() {
    m_taken = m_place = -1;
    unsetCursor();
    viewport()->unsetCursor();
    viewport()->update();
}

/** The page before which something goes that is let go here: the nearest gap in the row under the pointer. */
int PlanThumbnails::placeAt(QPoint point) const {
    for (int i = 0; i < count(); ++i) {
        const auto place = visualItemRect(item(i));
        const bool lastOfRow = i + 1 == count() || visualItemRect(item(i + 1)).top() > place.top();
        if (point.y() > place.bottom() && !(i + 1 == count()))
            continue;
        if (point.x() < place.center().x())
            return i;
        if (lastOfRow)
            return i + 1;
    }
    return count();
}

/** Asks for the sheet of a page at the place before another page. */
void PlanThumbnails::move(int page, int place) {
    const auto sheet = m_sheets[page];
    // Among the pages of one sheet nothing can go: it lands behind them.
    while (place > 0 && place < m_sheets.size() && m_sheets[place - 1] == m_sheets[place])
        ++place;
    const auto before = place < m_sheets.size() ? m_sheets[place] : QString();
    const bool staysThere = before == sheet || (place > 0 && m_sheets[place - 1] == sheet);
    if (!staysThere)
        emit moveWanted(sheet, before);
}

void PlanThumbnails::mousePressEvent(QMouseEvent *event) {
    QListWidget::mousePressEvent(event);
    const auto *under = event->button() == Qt::LeftButton ? itemAt(event->position().toPoint()) : nullptr;
    m_taken = under ? row(under) : -1;
    m_pressed = event->position().toPoint();
}

void PlanThumbnails::mouseMoveEvent(QMouseEvent *event) {
    const auto point = event->position().toPoint();
    if (m_taken < 0 || !(event->buttons() & Qt::LeftButton))
        return;
    if (m_place < 0 && (point - m_pressed).manhattanLength() < QApplication::startDragDistance())
        return;
    viewport()->setCursor(Qt::ClosedHandCursor);
    const int edge = scaled(24); // near the upper and lower edge the list moves on
    if (point.y() < edge || point.y() > viewport()->height() - edge)
        verticalScrollBar()->setValue(verticalScrollBar()->value() + (point.y() < edge ? -edge : edge) / 2);
    m_place = placeAt(point);
    viewport()->update();
}

void PlanThumbnails::mouseReleaseEvent(QMouseEvent *event) {
    QListWidget::mouseReleaseEvent(event);
    const auto page = m_taken, place = m_place;
    stopDrag();
    if (page >= 0 && place >= 0)
        move(page, place);
}

void PlanThumbnails::keyPressEvent(QKeyEvent *event) {
    if (m_place >= 0 && event->key() == Qt::Key_Escape)
        return stopDrag();
    const bool back = event->key() == Qt::Key_Left || event->key() == Qt::Key_Up;
    const bool on = event->key() == Qt::Key_Right || event->key() == Qt::Key_Down;
    const auto page = currentRow();
    if (!(event->modifiers() & Qt::AltModifier) || !(back || on) || page < 0)
        return QListWidget::keyPressEvent(event);
    auto first = int(m_sheets.indexOf(m_sheets[page])), end = int(m_sheets.lastIndexOf(m_sheets[page])) + 1;
    if (back && first > 0)
        move(page, int(m_sheets.indexOf(m_sheets[first - 1])));
    else if (on && end < m_sheets.size())
        move(page, int(m_sheets.lastIndexOf(m_sheets[end])) + 1);
}

void PlanThumbnails::paintEvent(QPaintEvent *event) {
    QListWidget::paintEvent(event);
    if (m_place < 0 || count() == 0)
        return;
    const bool atEnd = m_place >= count();
    const auto cell = visualItemRect(item(atEnd ? count() - 1 : m_place));
    const int wide = std::max(2, scaled(3));
    QPainter painter(viewport());
    painter.fillRect(QRect(atEnd ? cell.right() - wide + 1 : cell.left(), cell.top(), wide, iconSize().height()), palette().color(QPalette::Highlight));
}
