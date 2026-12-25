#include "sheet_paper.h"

#include "interface_scale.h"
#include "sheet_cuts.h"
#include "sheet_dimensions.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QApplication>
#include <QFocusEvent>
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
            m_kept[view[u"kind"].toString()] = {lines, view[u"centres"].toArray(), view[u"cuts"].toArray(), view[u"cuttings"].toArray()};
    }
    if ((!m_selected.isEmpty() && !kinds().contains(m_selected)) || (!m_dimension.isEmpty() && dimensionOf(m_dimension).isEmpty()))
        choose({}, {});
    m_drag = {};
    m_label = {};
    update();
}

void SheetPaper::clear() {
    endEdit(false);
    m_sheet = {};
    m_kept.clear();
    m_drag = {};
    m_label = {};
    choose({}, {});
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
        return paperRect(view[u"box"]);
    return {view[u"x"].toDouble() - 10, view[u"y"].toDouble() - 10, 20, 20};
}

int SheetPaper::linesOf(const QString &kind) const { return static_cast<int>(m_kept.value(kind).lines.size()); }

QString SheetPaper::messageOf(const QString &kind) const { return viewOf(kind)[u"message"].toString(); }

void SheetPaper::select(const QString &kind) { choose(kind, {}); }

void SheetPaper::selectDimension(const QString &id) { choose({}, id); }

void SheetPaper::choose(const QString &view, const QString &dimension) {
    if (view == m_selected && dimension == m_dimension)
        return;
    m_selected = view;
    m_dimension = dimension;
    if (!dimension.isEmpty())
        say(spokenDimension(chosenDimension(), m_inches));
    else if (!view.isEmpty())
        say(viewTitle(view));
    update();
    emit selectedChanged();
}

void SheetPaper::say(const QString &words) {
    m_said = words;
    QAccessibleAnnouncementEvent event(this, words); // politely, as each stop of Tab is said
    QAccessible::updateAccessibility(&event);
}

QJsonObject SheetPaper::dimensionOf(const QString &id) const {
    for (const auto &one : dimensions())
        if (one.toObject()[u"id"].toString() == id)
            return one.toObject();
    return {};
}

QString SheetPaper::dimensionAt(const QPointF &paper) const {
    const auto all = dimensions();
    const double reach = scaled(4.0) / factor();
    for (qsizetype i = all.size() - 1; i >= 0; --i) // the last drawn is on top
        if (isOnDimension(all[i].toObject(), paper, reach))
            return all[i].toObject()[u"id"].toString();
    return {};
}

void SheetPaper::setTool(SheetTool *tool) {
    m_tool = tool;
    setMouseTracking(tool != nullptr);
    if (tool) {
        choose({}, {});
        setCursor(Qt::CrossCursor);
    } else {
        unsetCursor();
    }
    update();
}

/** The views in the order of the sheet, each with its dimensions after it. */
QList<SheetPaper::Stop> SheetPaper::stops() const {
    QList<Stop> stops;
    for (const auto &kind : kinds()) {
        stops << Stop{kind, {}};
        for (const auto &one : dimensions())
            if (one.toObject()[u"view"].toString() == kind)
                stops << Stop{{}, one.toObject()[u"id"].toString()};
    }
    return stops;
}

void SheetPaper::goTo(const Stop &stop) { choose(stop.view, stop.dimension); }

void SheetPaper::focusInEvent(QFocusEvent *event) {
    QWidget::focusInEvent(event);
    const auto all = stops();
    if (m_tool || all.isEmpty())
        return;
    if (event->reason() == Qt::TabFocusReason)
        goTo(all.first());
    else if (event->reason() == Qt::BacktabFocusReason)
        goTo(all.last());
}

/** Tab goes through the views and the dimensions before it leaves the paper (SCR-DRAW-01 A1). */
bool SheetPaper::focusNextPrevChild(bool next) {
    const auto all = stops();
    if (!hasFocus() || m_tool || all.isEmpty()) // also for the field of a title cell, which asks its parent
        return QWidget::focusNextPrevChild(next);
    qsizetype now = next ? -1 : all.size();
    for (qsizetype i = 0; i < all.size(); ++i)
        if (all[i].view == m_selected && all[i].dimension == m_dimension)
            now = i;
    const auto then = next ? now + 1 : now - 1;
    if (then < 0 || then >= all.size())
        return QWidget::focusNextPrevChild(next);
    goTo(all[then]);
    return true;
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
        if (paperRect(value.toObject()[u"rect"]).contains(paper))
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
    m_drag = {};
    m_label = {};
    if (m_tool)
        return m_tool->press(at);
    if (const auto dimension = dimensionAt(at); !dimension.isEmpty()) {
        selectDimension(dimension);
        m_label = {.dimension = dimension, .from = at, .middle = paperRect(chosenDimension()[u"rect"]).center(), .drawn = {}};
        return;
    }
    const auto kind = viewAt(at);
    select(kind);
    if (!kind.isEmpty())
        m_drag = {.kind = kind, .from = at, .middle = {viewOf(kind)[u"x"].toDouble(), viewOf(kind)[u"y"].toDouble()}, .moved = {}, .started = false};
}

void SheetPaper::mouseDoubleClickEvent(QMouseEvent *event) {
    const auto dimension = m_tool || event->button() != Qt::LeftButton ? QString() : dimensionAt(paperAt(event->position()));
    if (dimension.isEmpty())
        return mousePressEvent(event);
    selectDimension(dimension);
    m_label = {};
    emit openWanted(dimension); // last, as it may go to another workspace
}

void SheetPaper::leaveEvent(QEvent *event) {
    QWidget::leaveEvent(event);
    if (m_tool)
        m_tool->leave();
}

void SheetPaper::mouseMoveEvent(QMouseEvent *event) {
    if (m_tool)
        return m_tool->hover(paperAt(event->position()));
    if (!m_label.dimension.isEmpty() && event->buttons() & Qt::LeftButton) {
        const bool started = !m_label.drawn.isEmpty();
        if (!m_preview || (!started && (screenAt(m_label.from) - event->position()).manhattanLength() < QApplication::startDragDistance()))
            return;
        if (const auto drawn = m_preview(dimensionOf(m_label.dimension), m_label.middle + paperAt(event->position()) - m_label.from);
            !drawn.isEmpty()) // otherwise the core is busy, and it stays until the next move
            m_label.drawn = drawn;
        update();
        return;
    }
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
    if (event->button() == Qt::LeftButton && !m_label.dimension.isEmpty()) {
        const auto label = m_label;
        if (label.drawn.isEmpty()) {
            m_label = {}; // a click
            return;
        }
        m_label.from = m_label.middle = {}; // it is drawn where it was dropped until the sheet is read again
        const auto to = label.middle + paperAt(event->position()) - label.from;
        emit labelMoved(label.dimension, to.x(), to.y());
        return;
    }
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
    if (event->key() == Qt::Key_Escape && (m_drag.started || !m_selected.isEmpty() || !m_dimension.isEmpty())) {
        m_drag = {};
        m_label = {};
        choose({}, {});
        return;
    }
    const bool removes = event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace;
    if (removes && !m_tool && (!m_selected.isEmpty() || !m_dimension.isEmpty())) {
        emit removeWanted(m_dimension, m_selected);
        return;
    }
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && !m_tool && !m_dimension.isEmpty()) {
        emit openWanted(m_dimension); // as a double-click does
        return;
    }
    QWidget::keyPressEvent(event);
}

void SheetPaper::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    endEdit(true);
}

void SheetPaper::editCell(const QJsonObject &cell) {
    const auto rect = paperRect(cell[u"rect"]);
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
    const auto border = paperRect(m_sheet[u"border"]);
    painter.setPen(QPen(INK, std::max(1.0, 0.7 * k)));
    painter.drawRect(QRectF(screenAt(border.topLeft() + QPointF(0, border.height())), screenAt(border.topLeft() + QPointF(border.width(), 0))));
    drawTitle(painter);
    for (const auto &view : m_sheet[u"views"].toArray())
        drawView(painter, view.toObject());
    drawDimensions(painter); // over the lines of every view
    if (m_tool)
        m_tool->paint(painter, *this);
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

/** By how much a view is drawn beside its place while it, or the view it is in line with, is dragged; in mm. */
QPointF SheetPaper::shiftOf(const QJsonObject &view) const {
    if (m_drag.kind.isEmpty() || m_drag.moved.isNull())
        return {};
    if (view[u"kind"].toString() == m_drag.kind)
        return m_drag.moved;
    const auto parent = view[u"parent"].toObject();
    if (view[u"free"].toBool() || parent[u"kind"].toString() != m_drag.kind)
        return {};
    return parent[u"sharesX"].toBool() ? QPointF(m_drag.moved.x(), 0) : QPointF(0, m_drag.moved.y());
}

void SheetPaper::drawDimensions(QPainter &painter) const {
    for (const auto &value : dimensions()) {
        const auto one = value.toObject();
        const auto id = one[u"id"].toString();
        const auto shift = shiftOf(viewOf(one[u"view"].toString()));
        const bool found = one[u"state"].toString() == u"ok"_s;
        const auto &drawn = id == m_label.dimension && !m_label.drawn.isEmpty() ? m_label.drawn : one;
        drawDimension(painter, drawn, [&](const QPointF &paper) { return screenAt(paper + shift); }, factor(),
                      !found                ? AMBER
                      : id == m_dimension ? CHOSEN
                                          : INK,
                      !found);
        if (id != m_dimension)
            continue;
        const auto rect = paperRect(drawn[u"rect"]).translated(shift);
        const QRectF label(screenAt(rect.topLeft() + QPointF(0, rect.height())), screenAt(rect.topLeft() + QPointF(rect.width(), 0)));
        painter.setPen(QPen(CHOSEN, std::max(1.0, scaled(1.5)), Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(label.adjusted(-scaled(3.0), -scaled(2.0), scaled(3.0), scaled(2.0)));
    }
}

void SheetPaper::drawView(QPainter &painter, const QJsonObject &view) const {
    const auto kind = view[u"kind"].toString();
    const double k = factor();
    const auto shift = shiftOf(view);
    const auto at = [&](double x, double y) { return screenAt(QPointF(x, y) + shift); };
    const auto state = view[u"state"].toString();
    const auto colour = state == u"deleted"_s ? GONE : INK;
    const auto styles = m_sheet[u"styles"].toObject();
    const auto kept = m_kept.value(kind);
    const auto toScreen = [&](const QPointF &point) { return at(point.x(), point.y()); };
    drawHatching(painter, kept.cuts, toScreen, penOf(styles, u"hatch"_s, k, colour)); // under the lines
    for (const auto &value : kept.lines) {
        const auto line = value.toObject();
        const auto n = numbersIn(line[u"numbers"]);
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
        const auto n = numbersIn(value.toObject()[u"numbers"]);
        if (value.toObject()[u"form"].toString() == u"mark"_s && n.size() >= 3) {
            painter.drawLine(at(n[0] - n[2], n[1]), at(n[0] + n[2], n[1]));
            painter.drawLine(at(n[0], n[1] - n[2]), at(n[0], n[1] + n[2]));
        } else if (n.size() >= 4) {
            painter.drawLine(at(n[0], n[1]), at(n[2], n[3]));
        }
    }
    for (const auto &cutting : kept.cuttings)
        drawCutting(painter, cutting.toObject(), toScreen, k, penOf(styles, u"cutting"_s, k, colour));
    const auto box = boxOf(kind).translated(shift);
    const QRectF onScreen(screenAt(box.topLeft() + QPointF(0, box.height())), screenAt(box.topLeft() + QPointF(box.width(), 0)));
    setPaperFont(painter, TEXT, k);
    QStringList under;
    if (kind.startsWith(u"section-"))
        under << viewName(kind);
    if (kind.startsWith(u"detail-")) {
        painter.setPen(penOf(styles, u"hatch"_s, k, colour)); // thin: where it was cut out of its view
        painter.drawEllipse(onScreen);
        under << view[u"title"].toString(); // with its scale
    }
    else if (view.contains(u"scaleText"))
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
    for (const auto &value : block[u"cells"].toArray()) {
        const auto cell = value.toObject();
        const auto rect = paperRect(cell[u"rect"]);
        const QRectF place(screenAt(rect.topLeft() + QPointF(0, rect.height())), screenAt(rect.topLeft() + QPointF(rect.width(), 0)));
        painter.setPen(QPen(INK, std::max(1.0, 0.35 * k)));
        painter.drawRect(place);
        const auto inside = place.adjusted(1.2 * k, 0.8 * k, -1.2 * k, -0.8 * k);
        setPaperFont(painter, LABEL, k);
        painter.setPen(GONE);
        painter.drawText(inside, Qt::AlignLeft | Qt::AlignTop, cell[u"label"].toString());
        setPaperFont(painter, TEXT, k);
        painter.setPen(INK);
        painter.drawText(inside, Qt::AlignLeft | Qt::AlignBottom, painter.fontMetrics().elidedText(cell[u"text"].toString(), Qt::ElideRight,
                                                                                                    static_cast<int>(inside.width())));
    }
}

void SheetPaper::drawSpinner(QPainter &painter) const {
    const auto border = paperRect(m_sheet[u"border"]);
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
    const auto letter = kind.section(u'-', 1);
    if (kind.startsWith(u"section-"))
        return SheetPaper::tr("Section %1-%1").arg(letter);
    if (kind.startsWith(u"detail-"))
        return SheetPaper::tr("Detail %1").arg(letter);
    return kind;
}

/** Whether a view was taken from another one, and has a letter. */
static bool isTaken(const QString &kind) { return kind.contains(u'-'); }

QString viewTitle(const QString &kind) { return isTaken(kind) ? viewName(kind) : SheetPaper::tr("%1 view").arg(viewName(kind)); }

QString viewInWords(const QString &kind) {
    const auto title = viewTitle(kind);
    return title.left(1).toLower() + title.mid(1); // the letters stay as they are
}
