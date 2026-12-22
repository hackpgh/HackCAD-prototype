#include "sheet_paper.h"

#include "interface_scale.h"

#include <QAction>
#include <QApplication>
#include <QFont>
#include <QJsonValue>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QResizeEvent>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

const QColor INK(0x1a, 0x1a, 0x1a), GONE(0x9a, 0x9a, 0x9a), AMBER(0xb2, 0x6a, 0x00), CHOSEN(0x1e, 0x6f, 0xd9), PAPER(Qt::white);
constexpr double PICK = 3;    ///< How far beside the box of a view a click still takes it, in mm.
constexpr double LABEL = 2.2; ///< The height of the words of a title cell's label, in mm.
constexpr double TEXT = 3.5;  ///< That of its text.

QRectF rectOf(const QJsonValue &value) {
    const auto rect = value.toObject();
    return {rect[u"x"].toDouble(), rect[u"y"].toDouble(), rect[u"width"].toDouble(), rect[u"height"].toDouble()};
}

QList<double> numbersOf(const QJsonObject &line) {
    QList<double> numbers;
    for (const auto &n : line[u"numbers"].toArray())
        numbers << n.toDouble();
    return numbers;
}

double half(double value) { return std::round(value * 2) / 2; }

} // namespace

SheetPaper::SheetPaper(QWidget *parent) : QWidget(parent) {
    setObjectName(u"sheetPaper"_s);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(false);
    setScaledMinimumSize(*this, QSize(240, 180));
    m_spin.setInterval(80);
    connect(&m_spin, &QTimer::timeout, this, [this] {
        m_turn = (m_turn + 1) % 12;
        update();
    });
}

void SheetPaper::setSheet(const QJsonObject &sheet) {
    if (sheet[u"id"] != m_sheet[u"id"])
        m_kept.clear();
    m_sheet = sheet;
    for (const auto &value : sheet[u"views"].toArray()) {
        const auto view = value.toObject();
        const auto lines = view[u"lines"].toArray();
        if (!lines.isEmpty() || view[u"state"].toString() == u"ok"_s)
            m_kept[view[u"kind"].toString()] = {lines, view[u"centres"].toArray()};
    }
    if (!m_selected.isEmpty() && !kinds().contains(m_selected)) {
        m_selected.clear();
        emit selectedChanged();
    }
    m_drag = {};
    update();
}

void SheetPaper::clear() {
    endEdit(false);
    m_sheet = {};
    m_kept.clear();
    m_drag = {};
    select({});
    update();
}

void SheetPaper::setUpdating(bool updating) {
    if (updating == m_updating)
        return;
    m_updating = updating;
    if (updating)
        m_spin.start();
    else
        m_spin.stop(); // nothing moves while the sheet is still
    update();
}

QStringList SheetPaper::kinds() const {
    QStringList kinds;
    for (const auto &view : m_sheet[u"views"].toArray())
        kinds << view.toObject()[u"kind"].toString();
    return kinds;
}

QJsonObject SheetPaper::viewOf(const QString &kind) const {
    for (const auto &view : m_sheet[u"views"].toArray())
        if (view.toObject()[u"kind"].toString() == kind)
            return view.toObject();
    return {};
}

QRectF SheetPaper::boxOf(const QString &kind) const {
    const auto view = viewOf(kind);
    if (view.contains(u"box"))
        return rectOf(view[u"box"]);
    return {view[u"x"].toDouble() - 10, view[u"y"].toDouble() - 10, 20, 20};
}

int SheetPaper::linesOf(const QString &kind) const { return static_cast<int>(m_kept.value(kind).lines.size()); }

QString SheetPaper::messageOf(const QString &kind) const { return viewOf(kind)[u"message"].toString(); }

void SheetPaper::select(const QString &kind) {
    if (kind == m_selected)
        return;
    m_selected = kind;
    update();
    emit selectedChanged();
}

double SheetPaper::factor() const {
    const auto paper = m_sheet[u"paper"].toObject();
    const double width = paper[u"width"].toDouble(), height = paper[u"height"].toDouble();
    if (width <= 0 || height <= 0)
        return 1;
    const double margin = scaled(12.0);
    return std::max(0.01, std::min((this->width() - 2 * margin) / width, (this->height() - 2 * margin) / height));
}

QPointF SheetPaper::screenAt(const QPointF &paper) const {
    const auto size = m_sheet[u"paper"].toObject();
    const double k = factor(), width = size[u"width"].toDouble() * k, height = size[u"height"].toDouble() * k;
    const double left = (this->width() - width) / 2, top = (this->height() - height) / 2;
    return {left + paper.x() * k, top + height - paper.y() * k};
}

QPointF SheetPaper::paperAt(const QPointF &screen) const {
    const auto origin = screenAt({0, 0});
    const double k = factor();
    return {(screen.x() - origin.x()) / k, (origin.y() - screen.y()) / k};
}

QString SheetPaper::viewAt(const QPointF &paper) const {
    const auto all = kinds();
    for (auto kind = all.crbegin(); kind != all.crend(); ++kind) // the last drawn is on top
        if (boxOf(*kind).adjusted(-PICK, -PICK, PICK, PICK).contains(paper))
            return *kind;
    return {};
}

QJsonObject SheetPaper::cellAt(const QPointF &paper) const {
    for (const auto &value : m_sheet[u"titleBlock"].toObject()[u"cells"].toArray())
        if (rectOf(value.toObject()[u"rect"]).contains(paper))
            return value.toObject();
    return {};
}

/** Where a drag by this much in mm takes a view: in line with the view it was projected from unless it is free, by half millimetres. */
QPointF SheetPaper::moved(const QString &kind, const QPointF &by, bool free) const {
    QPointF result(half(by.x()), half(by.y()));
    const auto parent = viewOf(kind)[u"parent"].toObject();
    if (free || parent.isEmpty())
        return result;
    if (parent[u"sharesX"].toBool())
        result.setX(0);
    else
        result.setY(0);
    return result;
}

void SheetPaper::mousePressEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || m_sheet.isEmpty())
        return QWidget::mousePressEvent(event);
    endEdit(true);
    const auto at = paperAt(event->position());
    if (const auto cell = cellAt(at); !cell.isEmpty())
        return editCell(cell);
    const auto kind = viewAt(at);
    select(kind);
    m_drag = {};
    if (!kind.isEmpty())
        m_drag = {.kind = kind, .from = at, .middle = {viewOf(kind)[u"x"].toDouble(), viewOf(kind)[u"y"].toDouble()}, .moved = {}, .started = false};
}

void SheetPaper::mouseMoveEvent(QMouseEvent *event) {
    if (m_drag.kind.isEmpty() || !(event->buttons() & Qt::LeftButton))
        return QWidget::mouseMoveEvent(event);
    const auto by = paperAt(event->position()) - m_drag.from;
    if (!m_drag.started && (screenAt(m_drag.from) - event->position()).manhattanLength() < QApplication::startDragDistance())
        return;
    m_drag.started = true;
    m_drag.moved = moved(m_drag.kind, by, event->modifiers().testFlag(Qt::AltModifier));
    update();
}

void SheetPaper::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() != Qt::LeftButton || !m_drag.started)
        return QWidget::mouseReleaseEvent(event);
    const auto drag = m_drag;
    m_drag.started = false; // it stays where it was dropped until the sheet is read again
    if (drag.moved.isNull()) {
        m_drag = {};
        update();
        return;
    }
    const auto to = drag.middle + drag.moved;
    emit moveWanted(drag.kind, to.x(), to.y(), event->modifiers().testFlag(Qt::AltModifier));
}

void SheetPaper::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape && (m_drag.started || !m_selected.isEmpty())) {
        m_drag = {};
        select({});
        return;
    }
    QWidget::keyPressEvent(event);
}

void SheetPaper::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    endEdit(true);
}

void SheetPaper::editCell(const QJsonObject &cell) {
    const auto rect = rectOf(cell[u"rect"]);
    const QRectF place(screenAt(rect.topLeft() + QPointF(0, rect.height())), screenAt(rect.topLeft() + QPointF(rect.width(), 0)));
    m_cell = cell[u"cell"].toString();
    m_edit = new QLineEdit(this);
    m_edit->setObjectName(u"titleCellEdit"_s);
    m_edit->setAccessibleName(cell[u"label"].toString());
    m_edit->setText(cell[u"text"].toString());
    m_edit->setGeometry(place.toAlignedRect());
    m_edit->show();
    m_edit->setFocus();
    m_edit->selectAll();
    connect(m_edit, &QLineEdit::returnPressed, this, [this] { endEdit(true); });
    connect(m_edit, &QLineEdit::editingFinished, this, [this] { endEdit(true); });
    auto *escape = new QAction(m_edit);
    escape->setShortcut(Qt::Key_Escape);
    escape->setShortcutContext(Qt::WidgetShortcut);
    connect(escape, &QAction::triggered, this, [this] { endEdit(false); });
    m_edit->addAction(escape);
}

void SheetPaper::endEdit(bool keep) {
    if (!m_edit)
        return;
    auto *edit = std::exchange(m_edit, nullptr);
    const auto cell = std::exchange(m_cell, QString());
    const auto typed = edit->text().trimmed();
    edit->hide();
    edit->deleteLater();
    setFocus();
    if (!keep)
        return;
    for (const auto &value : m_sheet[u"titleBlock"].toObject()[u"cells"].toArray())
        if (value.toObject()[u"cell"].toString() == cell && value.toObject()[u"text"].toString() != typed)
            emit cellTyped(cell, typed);
}

void SheetPaper::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_sheet.isEmpty())
        return;
    const auto paper = m_sheet[u"paper"].toObject();
    const QRectF sheet(screenAt({0, paper[u"height"].toDouble()}), screenAt({paper[u"width"].toDouble(), 0}));
    painter.fillRect(sheet.translated(2, 2), QColor(0, 0, 0, 40));
    painter.fillRect(sheet, PAPER); // white also in dark mode (SCR-DRAW-01 E1)
    const double k = factor();
    const auto border = rectOf(m_sheet[u"border"]);
    painter.setPen(QPen(INK, std::max(1.0, 0.7 * k)));
    painter.drawRect(QRectF(screenAt(border.topLeft() + QPointF(0, border.height())), screenAt(border.topLeft() + QPointF(border.width(), 0))));
    drawTitle(painter);
    for (const auto &view : m_sheet[u"views"].toArray())
        drawView(painter, view.toObject());
    if (m_updating)
        drawSpinner(painter);
}

/** The pen of a style of the sheet at the size the paper is shown, with its dashes in mm. */
static QPen penOf(const QJsonObject &styles, const QString &style, double k, const QColor &colour) {
    const auto look = styles[style].toObject();
    const double width = std::max(0.6, look[u"width"].toDouble(0.5) * k);
    QPen pen(colour, width, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin);
    if (look.contains(u"dash")) {
        const double dash = look[u"dash"].toDouble() * k / width, gap = look[u"gap"].toDouble() * k / width;
        QList<qreal> pattern{dash, gap};
        if (look.contains(u"dot"))
            pattern << look[u"dot"].toDouble() * k / width << gap;
        pen.setDashPattern(pattern);
    }
    return pen;
}

void SheetPaper::drawView(QPainter &painter, const QJsonObject &view) const {
    const auto kind = view[u"kind"].toString();
    const double k = factor();
    QPointF shift; // of a view that is dragged, and of those in line with it
    if (!m_drag.kind.isEmpty() && !m_drag.moved.isNull()) {
        const auto parent = view[u"parent"].toObject();
        if (kind == m_drag.kind)
            shift = m_drag.moved;
        else if (!view[u"free"].toBool() && parent[u"kind"].toString() == m_drag.kind)
            shift = parent[u"sharesX"].toBool() ? QPointF(m_drag.moved.x(), 0) : QPointF(0, m_drag.moved.y());
    }
    const auto at = [&](double x, double y) { return screenAt(QPointF(x, y) + shift); };
    const auto state = view[u"state"].toString();
    const auto colour = state == u"deleted"_s ? GONE : INK;
    const auto styles = m_sheet[u"styles"].toObject();
    const auto kept = m_kept.value(kind);
    for (const auto &value : kept.lines) {
        const auto line = value.toObject();
        const auto n = numbersOf(line);
        painter.setPen(penOf(styles, line[u"style"].toString(), k, colour));
        const auto form = line[u"form"].toString();
        if (form == u"line"_s && n.size() >= 4) {
            painter.drawLine(at(n[0], n[1]), at(n[2], n[3]));
        } else if (form == u"circle"_s && n.size() >= 3) {
            painter.drawEllipse(at(n[0], n[1]), n[2] * k, n[2] * k);
        } else if (form == u"arc"_s && n.size() >= 5) {
            const auto middle = at(n[0], n[1]);
            const double r = n[2] * k;
            double sweep = n[4] - n[3];
            while (sweep <= 0)
                sweep += 2 * std::numbers::pi;
            QPainterPath path;
            const QRectF round(middle.x() - r, middle.y() - r, 2 * r, 2 * r);
            path.arcMoveTo(round, n[3] * 180 / std::numbers::pi);
            path.arcTo(round, n[3] * 180 / std::numbers::pi, sweep * 180 / std::numbers::pi);
            painter.drawPath(path);
        } else if (form == u"ellipse"_s && n.size() >= 5) {
            const double c = std::hypot(n[2] - n[0], n[3] - n[1]), b = n[4], a = std::hypot(b, c);
            painter.save();
            painter.translate(at(n[0], n[1]));
            painter.rotate(-std::atan2(n[3] - n[1], n[2] - n[0]) * 180 / std::numbers::pi);
            painter.drawEllipse(QPointF(), a * k, b * k);
            painter.restore();
        } else if (n.size() >= 4) { // a curve through points
            QPolygonF points;
            for (qsizetype i = 0; i + 1 < n.size(); i += 2)
                points << at(n[i], n[i + 1]);
            painter.drawPolyline(points);
        }
    }
    painter.setPen(penOf(styles, u"centre"_s, k, colour));
    for (const auto &value : kept.centres) {
        const auto n = numbersOf(value.toObject());
        if (value.toObject()[u"form"].toString() == u"mark"_s && n.size() >= 3) {
            painter.drawLine(at(n[0] - n[2], n[1]), at(n[0] + n[2], n[1]));
            painter.drawLine(at(n[0], n[1] - n[2]), at(n[0], n[1] + n[2]));
        } else if (n.size() >= 4) {
            painter.drawLine(at(n[0], n[1]), at(n[2], n[3]));
        }
    }
    const auto box = boxOf(kind).translated(shift);
    const QRectF onScreen(screenAt(box.topLeft() + QPointF(0, box.height())), screenAt(box.topLeft() + QPointF(box.width(), 0)));
    auto font = painter.font();
    font.setPixelSize(std::max(9, static_cast<int>(std::lround(TEXT * k))));
    painter.setFont(font);
    QStringList under;
    if (view.contains(u"scaleText"))
        under << tr("Scale %1").arg(view[u"scaleText"].toString());
    if (!view[u"message"].toString().isEmpty())
        under << view[u"message"].toString();
    if (!under.isEmpty()) {
        painter.setPen(state == u"ok"_s ? INK : state == u"deleted"_s ? GONE : AMBER);
        const QRectF words(onScreen.left() - 40 * k, onScreen.bottom() + 1.5 * k, onScreen.width() + 80 * k, 12 * k);
        painter.drawText(words, Qt::AlignHCenter | Qt::AlignTop | Qt::TextWordWrap, under.join(u'\n'));
    }
    if (kind == m_selected) {
        QPen pen(CHOSEN, std::max(1.0, scaled(1.5)), Qt::DashLine);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(onScreen.adjusted(-2 * k, -2 * k, 2 * k, 2 * k));
    }
}

void SheetPaper::drawTitle(QPainter &painter) const {
    const double k = factor();
    const auto block = m_sheet[u"titleBlock"].toObject();
    painter.setBrush(Qt::NoBrush);
    auto font = painter.font();
    for (const auto &value : block[u"cells"].toArray()) {
        const auto cell = value.toObject();
        const auto rect = rectOf(cell[u"rect"]);
        const QRectF place(screenAt(rect.topLeft() + QPointF(0, rect.height())), screenAt(rect.topLeft() + QPointF(rect.width(), 0)));
        painter.setPen(QPen(INK, std::max(1.0, 0.35 * k)));
        painter.drawRect(place);
        const auto inside = place.adjusted(1.2 * k, 0.8 * k, -1.2 * k, -0.8 * k);
        font.setPixelSize(std::max(7, static_cast<int>(std::lround(LABEL * k))));
        painter.setFont(font);
        painter.setPen(GONE);
        painter.drawText(inside, Qt::AlignLeft | Qt::AlignTop, cell[u"label"].toString());
        font.setPixelSize(std::max(8, static_cast<int>(std::lround(TEXT * k))));
        painter.setFont(font);
        painter.setPen(INK);
        painter.drawText(inside, Qt::AlignLeft | Qt::AlignBottom, painter.fontMetrics().elidedText(cell[u"text"].toString(), Qt::ElideRight,
                                                                                                    static_cast<int>(inside.width())));
    }
}

void SheetPaper::drawSpinner(QPainter &painter) const {
    const auto border = rectOf(m_sheet[u"border"]);
    const auto corner = screenAt(border.topLeft() + QPointF(border.width(), border.height()));
    const double r = scaled(7.0);
    const QRectF round(corner.x() - 3 * r, corner.y() + r, 2 * r, 2 * r);
    painter.setPen(QPen(GONE, scaled(2.0), Qt::SolidLine, Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);
    painter.drawArc(round, -m_turn * 30 * 16, 270 * 16);
}

QString viewName(const QString &kind) {
    if (kind == u"front"_s)
        return SheetPaper::tr("Front");
    if (kind == u"top"_s)
        return SheetPaper::tr("Top");
    if (kind == u"right"_s)
        return SheetPaper::tr("Right");
    if (kind == u"bottom"_s)
        return SheetPaper::tr("Bottom");
    if (kind == u"iso"_s)
        return SheetPaper::tr("Isometric");
    return kind;
}
