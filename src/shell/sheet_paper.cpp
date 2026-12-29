#include "sheet_paper.h"

#include "interface_scale.h"
#include "sheet_dimensions.h"
#include "sheet_drawing.h"
#include "sheet_symbols.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QApplication>
#include <QFocusEvent>
#include <QJsonValue>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QResizeEvent>

#include <algorithm>
#include <cmath>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

using sheet_colours::AMBER, sheet_colours::GONE, sheet_colours::INK;
const QColor CHOSEN(0x1e, 0x6f, 0xd9), PAPER(Qt::white);
constexpr double PICK = 3; ///< How far beside the box of a view a click still takes it, in mm.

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
        if (const auto drawn = viewLines(view); !drawn.lines.isEmpty() || view[u"state"].toString() == u"ok"_s)
            m_kept[view[u"kind"].toString()] = drawn;
    }
    const auto &[view, dimension, table, symbol] = m_chosen;
    if ((!view.isEmpty() && !kinds().contains(view)) || (!dimension.isEmpty() && dimensionOf(dimension).isEmpty()) ||
        (!table.table.isEmpty() && tableOf(table.table).isEmpty()) || (!symbol.isEmpty() && symbolOf(symbol).isEmpty()))
        choose({});
    else if (!table.hole.isEmpty() && rowOf(tableOf(table.table), table.hole).isEmpty())
        selectTable(QString(table.table)); // the hole is gone, its table is not
    m_hover = {};
    m_drag = {};
    m_label = {};
    m_boxDrag = {};
    trackPointer();
    update();
}

void SheetPaper::clear() {
    endEdit(false);
    m_sheet = {};
    m_kept.clear();
    m_hover = {};
    m_drag = {};
    m_label = {};
    m_boxDrag = {};
    choose({});
    trackPointer();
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

QRectF SheetPaper::boxOf(const QString &kind) const { return viewBox(viewOf(kind)); }

int SheetPaper::linesOf(const QString &kind) const { return static_cast<int>(m_kept.value(kind).lines.size()); }

QString SheetPaper::messageOf(const QString &kind) const { return viewOf(kind)[u"message"].toString(); }

void SheetPaper::select(const QString &kind) { choose({.view = kind}); }

void SheetPaper::selectDimension(const QString &id) { choose({.dimension = id}); }

void SheetPaper::selectTable(const QString &id) { choose({.table = {.table = id}}); }

void SheetPaper::selectSymbol(const QString &key) { choose({.symbol = key}); }

QString SheetPaper::symbolKey(const QJsonObject &symbol) { return symbol[u"kind"].toString() + u' ' + symbol[u"id"].toString(); }

void SheetPaper::choose(const Stop &stop) {
    if (stop == m_chosen)
        return;
    m_chosen = stop;
    if (!stop.dimension.isEmpty())
        say(spokenDimension(chosenDimension(), m_inches));
    else if (!stop.table.hole.isEmpty())
        say(spokenRow(rowOf(chosenTable(), stop.table.hole), m_inches));
    else if (!stop.table.table.isEmpty())
        say(spokenTable(chosenTable()));
    else if (!stop.symbol.isEmpty())
        say(spokenSymbol(chosenSymbol()));
    else if (!stop.view.isEmpty())
        say(viewTitle(stop.view));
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

QJsonObject SheetPaper::tableOf(const QString &id) const {
    for (const auto &one : holeTables())
        if (one.toObject()[u"id"].toString() == id)
            return one.toObject();
    return {};
}

QJsonObject SheetPaper::symbolOf(const QString &key) const {
    for (const auto &one : symbols())
        if (symbolKey(one.toObject()) == key)
            return one.toObject();
    return {};
}

QString SheetPaper::symbolAt(const QPointF &paper) const {
    const auto all = symbols();
    for (const double reach : {0.0, scaled(4.0) / factor()}) // the one that is hit before one that is only near
        for (qsizetype i = all.size() - 1; i >= 0; --i)
            if (isOnSymbol(all[i].toObject(), paper, reach))
                return symbolKey(all[i].toObject());
    return {};
}

/** The hole table at a point of the paper, with the row there. */
TableHole SheetPaper::tableUnder(const QPointF &paper) const {
    for (const auto &one : holeTables())
        if (const auto found = tableAt(one.toObject(), paper))
            return *found;
    return {};
}

/** The row in a table, or whose hole on a view, is at a point of the paper (I7). */
TableHole SheetPaper::holeUnder(const QPointF &paper) const {
    if (auto found = tableUnder(paper); !found.table.isEmpty())
        return found;
    for (const auto &one : holeTables())
        if (const auto found = holeAt(one.toObject(), paper, scaled(4.0) / factor()))
            return *found;
    return {};
}

/** The pointer is followed for a tool, and for the rows of a hole table with their holes. */
void SheetPaper::trackPointer() { setMouseTracking(m_tool || !holeTables().isEmpty()); }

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
    m_hover = {};
    trackPointer();
    if (tool) {
        choose({});
        setCursor(Qt::CrossCursor);
    } else {
        unsetCursor();
    }
    update();
}

/** The views in the order of the sheet, each with its dimensions, its hole table, row by row, and its symbols after it. */
QList<SheetPaper::Stop> SheetPaper::stops() const {
    QList<Stop> stops;
    for (const auto &kind : kinds()) {
        stops << Stop{.view = kind};
        for (const auto &one : dimensions())
            if (one.toObject()[u"view"].toString() == kind)
                stops << Stop{.dimension = one.toObject()[u"id"].toString()};
        for (const auto &one : holeTables()) {
            const auto table = one.toObject();
            if (table[u"view"].toString() != kind)
                continue;
            const auto id = table[u"id"].toString();
            stops << Stop{.table = {.table = id}};
            for (const auto &row : table[u"rows"].toArray())
                stops << Stop{.table = {.table = id, .hole = row.toObject()[u"hole"].toString()}};
        }
        for (const auto &one : symbols())
            if (one.toObject()[u"view"].toString() == kind)
                stops << Stop{.symbol = symbolKey(one.toObject())};
    }
    return stops;
}

void SheetPaper::focusInEvent(QFocusEvent *event) {
    QWidget::focusInEvent(event);
    const auto all = stops();
    if (m_tool || all.isEmpty())
        return;
    if (event->reason() == Qt::TabFocusReason)
        choose(all.first());
    else if (event->reason() == Qt::BacktabFocusReason)
        choose(all.last());
}

/** Tab goes through the views, the dimensions and the rows of the hole tables before it leaves the paper (SCR-DRAW-01 A1). */
bool SheetPaper::focusNextPrevChild(bool next) {
    const auto all = stops();
    if (!hasFocus() || m_tool || all.isEmpty()) // also for the field of a title cell, which asks its parent
        return QWidget::focusNextPrevChild(next);
    qsizetype now = next ? -1 : all.size();
    for (qsizetype i = 0; i < all.size(); ++i)
        if (all[i] == m_chosen)
            now = i;
    const auto then = next ? now + 1 : now - 1;
    if (then < 0 || then >= all.size())
        return QWidget::focusNextPrevChild(next);
    choose(all[then]);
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
    m_boxDrag = {};
    if (m_tool)
        return m_tool->press(at);
    if (const auto dimension = dimensionAt(at); !dimension.isEmpty()) {
        selectDimension(dimension);
        m_label = {.dimension = dimension, .from = at, .middle = paperRect(chosenDimension()[u"rect"]).center(), .drawn = {}};
        return;
    }
    if (const auto symbol = symbolAt(at); !symbol.isEmpty()) {
        selectSymbol(symbol);
        if (const auto chosen = chosenSymbol(); isFrame(chosen))
            m_boxDrag = {.frame = chosen[u"id"].toString(), .from = at};
        return;
    }
    if (const auto table = tableUnder(at); !table.table.isEmpty()) {
        choose({.table = table});
        m_boxDrag = {.table = table.table, .from = at};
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
    if (m_hover != TableHole()) {
        m_hover = {};
        update();
    }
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
    if (!(m_boxDrag.table + m_boxDrag.frame).isEmpty() && event->buttons() & Qt::LeftButton) {
        if (!m_boxDrag.started && (screenAt(m_boxDrag.from) - event->position()).manhattanLength() < QApplication::startDragDistance())
            return;
        const auto by = paperAt(event->position()) - m_boxDrag.from;
        m_boxDrag.started = true;
        m_boxDrag.moved = {half(by.x()), half(by.y())};
        update();
        return;
    }
    if (!event->buttons()) {
        if (const auto under = holeUnder(paperAt(event->position())); under != m_hover) {
            m_hover = under;
            update();
        }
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
    if (event->button() == Qt::LeftButton && m_boxDrag.started) {
        m_boxDrag.started = false; // it stays where it was dropped until the sheet is read again
        const auto drag = m_boxDrag;
        const auto corner = paperRect((drag.frame.isEmpty() ? tableOf(drag.table) : chosenSymbol())[u"rect"]).bottomLeft() + drag.moved; // y goes up on paper
        if (drag.moved.isNull())
            return;
        if (drag.frame.isEmpty())
            emit tableMoved(drag.table, corner.x(), corner.y());
        else
            emit frameMoved(drag.frame, corner.x(), corner.y());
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
    if (event->key() == Qt::Key_Escape && (m_drag.started || m_boxDrag.started || m_chosen != Stop())) {
        m_drag = {};
        m_label = {};
        m_boxDrag = {};
        choose({});
        return;
    }
    const bool removes = event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace;
    if (removes && !m_tool && m_chosen != Stop()) {
        if (const auto symbol = chosenSymbol(); !symbol.isEmpty())
            emit removeSymbolWanted(symbol);
        else
            emit removeWanted(m_chosen.dimension, m_chosen.view, m_chosen.table.table);
        return;
    }
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && !m_tool && !m_chosen.dimension.isEmpty()) {
        emit openWanted(m_chosen.dimension); // as a double-click does
        return;
    }
    QWidget::keyPressEvent(event);
}

void SheetPaper::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    endEdit(true);
}

void SheetPaper::editCell(const QJsonObject &cell) {
    const auto place = rectOnScreen(paperRect(cell[u"rect"]), [this](const QPointF &point) { return screenAt(point); });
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
    const auto at = [this](const QPointF &paper) { return screenAt(paper); };
    const auto sheet = rectOnScreen(QRectF(QPointF(), paperSize(m_sheet)), at);
    painter.fillRect(sheet.translated(2, 2), QColor(0, 0, 0, 40));
    painter.fillRect(sheet, PAPER); // white also in dark mode (SCR-DRAW-01 E1)
    drawSheetFrame(painter, m_sheet, at, factor());
    for (const auto &view : m_sheet[u"views"].toArray())
        drawView(painter, view.toObject());
    drawDimensions(painter); // over the lines of every view
    drawTables(painter);
    drawSymbols(painter);
    if (m_tool)
        m_tool->paint(painter, *this);
    if (m_updating)
        drawSpinner(painter);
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
                      : id == m_chosen.dimension ? CHOSEN
                                          : INK,
                      !found);
        if (id != m_chosen.dimension)
            continue;
        const auto label = rectOnScreen(paperRect(drawn[u"rect"]).translated(shift), [this](const QPointF &paper) { return screenAt(paper); });
        painter.setPen(QPen(CHOSEN, std::max(1.0, scaled(1.5)), Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(label.adjusted(-scaled(3.0), -scaled(2.0), scaled(3.0), scaled(2.0)));
    }
}

void SheetPaper::drawTables(QPainter &painter) const {
    for (const auto &value : holeTables()) {
        const auto table = value.toObject();
        const auto id = table[u"id"].toString();
        const auto dragged = id == m_boxDrag.table ? m_boxDrag.moved : QPointF();
        const auto shift = shiftOf(viewOf(table[u"view"].toString()));
        const TableLook look{.colour = INK, .marks = CHOSEN, .hole = lit().table == id ? lit().hole : QString(), .isChosen = id == m_chosen.table.table};
        drawHoleTable(painter, table, [&](const QPointF &paper) { return screenAt(paper + dragged); }, factor(), look);
        drawHoleTags(painter, table, [&](const QPointF &paper) { return screenAt(paper + shift); }, factor(), look);
    }
}

void SheetPaper::drawSymbols(QPainter &painter) const {
    for (const auto &value : symbols()) {
        const auto symbol = value.toObject();
        const bool isChosen = symbolKey(symbol) == m_chosen.symbol, isDragged = isFrame(symbol) && symbol[u"id"].toString() == m_boxDrag.frame;
        const auto view = shiftOf(viewOf(symbol[u"view"].toString()));
        const auto own = isDragged ? m_boxDrag.moved : isFrame(symbol) ? QPointF() : view; // a frame stays when its view is dragged
        const auto at = [&](const QPointF &paper) { return screenAt(paper + own); };
        drawSheetSymbol(painter, symbol, at, [&](const QPointF &paper) { return screenAt(paper + view); }, factor(),
                        !isRight(symbol) ? AMBER : isChosen ? CHOSEN : INK);
        if (!isChosen)
            continue;
        painter.setPen(QPen(CHOSEN, std::max(1.0, scaled(1.5)), Qt::DashLine));
        painter.drawRect(rectOnScreen(paperRect(symbol[u"rect"]), at).adjusted(-scaled(3.0), -scaled(2.0), scaled(3.0), scaled(2.0)));
    }
    drawSymbolNotes(painter, m_sheet[u"notes"].toArray(), [this](const QPointF &paper) { return screenAt(paper); }, factor());
}

void SheetPaper::drawView(QPainter &painter, const QJsonObject &view) const {
    const auto kind = view[u"kind"].toString();
    const auto at = [this, shift = shiftOf(view)](const QPointF &paper) { return screenAt(paper + shift); };
    const double k = factor();
    drawSheetView(painter, m_sheet, view, m_kept.value(kind), at, k);
    if (kind != m_chosen.view)
        return;
    painter.setPen(QPen(CHOSEN, std::max(1.0, scaled(1.5)), Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(rectOnScreen(viewBox(view), at).adjusted(-2 * k, -2 * k, 2 * k, 2 * k));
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
