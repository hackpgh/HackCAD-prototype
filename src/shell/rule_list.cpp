#include "rule_list.h"

#include "interface_scale.h"
#include "picture_button.h"
#include "screen_part.h"
#include "sketch_glyphs.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QContextMenuEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QScrollBar>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>
#include <utility>

namespace {

constexpr int PAGE = 60; ///< Lines that get their widgets at once.
constexpr int GLYPH = 18;

/** An eye, or one that is closed, in the square of a PictureButton. */
void drawEye(QPainter &painter, const QPalette &palette, bool isOpen) {
    painter.setPen(QPen(palette.color(QPalette::ButtonText), 1.5, Qt::SolidLine, Qt::RoundCap));
    QPainterPath lid(QPointF(2, 10));
    if (isOpen) {
        lid.quadTo(10, 1.5, 18, 10);
        lid.quadTo(10, 18.5, 2, 10);
        painter.drawEllipse(QPointF(10, 10), 2.6, 2.6);
    } else {
        lid.quadTo(10, 17, 18, 10);
        painter.drawLine(QLineF(10, 13.5, 10, 16.8));
        painter.drawLine(QLineF(5.4, 12.6, 3.8, 15.2));
        painter.drawLine(QLineF(14.6, 12.6, 16.2, 15.2));
    }
    painter.drawPath(lid);
}

void drawBin(QPainter &painter, const QPalette &palette) {
    painter.setPen(QPen(palette.color(QPalette::ButtonText), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.drawLine(QLineF(3, 5.5, 17, 5.5));
    painter.drawPolyline(QPolygonF{{7.5, 5.5}, {7.5, 3}, {12.5, 3}, {12.5, 5.5}});
    painter.drawPolyline(QPolygonF{{5, 5.5}, {6, 17.5}, {14, 17.5}, {15, 5.5}});
    painter.drawLine(QLineF(8.5, 8.5, 8.7, 14.5));
    painter.drawLine(QLineF(11.5, 8.5, 11.3, 14.5));
}

/** The room for the sign of a rule, in front of its sentence. */
class RuleSign : public QWidget {
public:
    RuleSign() {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setScaledFixedSize(*this, {GLYPH, GLYPH});
    }
    void show(const QString &type, const QString &letter, const QColor &colour) {
        m_type = type;
        m_letter = letter;
        m_colour = colour;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(double(width()) / GLYPH, double(height()) / GLYPH);
        painter.setPen(QPen(m_colour, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (m_letter.isEmpty())
            return drawRule(painter, m_type);
        auto letters = font(); // "=A", as in the sketch
        letters.setPixelSize(12);
        letters.setBold(true);
        painter.setFont(letters);
        painter.drawText(QRectF(-2, 0, GLYPH + 4, GLYPH), Qt::AlignCenter, QLatin1Char('=') + m_letter);
    }

private:
    QString m_type, m_letter;
    QColor m_colour;
};

QString asHeading(QString name) {
    if (!name.isEmpty())
        name[0] = name[0].toUpper();
    return name;
}

} // namespace

/** One rule, SCR-SKETCH-02.E3 to E5. */
class RuleRow : public QFrame {
public:
    /** @param step goes some rows down, or up when the number is less than 0 */
    RuleRow(SketchRules &rules, const SketchRow &row, std::function<void(int)> step) : m_rules(rules), m_step(std::move(step)), m_id(row.id()) {
        setObjectName(QStringLiteral("rule"));
        setFrameShape(QFrame::StyledPanel);
        setAutoFillBackground(true);
        setFocusPolicy(Qt::TabFocus);
        auto *layout = new QHBoxLayout(this);
        setScaledMargins(*layout, 5, 3, 3, 3);
        setScaledSpacing(*layout, 5);
        m_text->setWordWrap(true);
        m_text->setTextFormat(Qt::PlainText);
        m_text->setObjectName(QStringLiteral("ruleText"));
        showsWordsFrom(*m_text, WordsFrom::core);
        m_text->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_eye = new PictureButton({}, [this](QPainter &painter, const QPalette &palette) { drawEye(painter, palette, !m_row.hidden); }, nullptr);
        m_eye->setObjectName(QStringLiteral("hideMark"));
        m_bin = new PictureButton({}, &drawBin, nullptr);
        m_bin->setObjectName(QStringLiteral("removeRule"));
        m_bin->setAccessibleName(RuleList::tr("Remove rule"));
        m_bin->setToolTip(RuleList::tr("Remove rule (Delete)"));
        layout->addWidget(m_sign);
        layout->addWidget(m_text, 1);
        for (auto *button : {m_eye, m_bin}) {
            button->setFlat(true);
            setScaledFixedSize(*button, {24, 24});
            layout->addWidget(button);
            button->setVisible(!isAsked()); // nothing can be hidden or removed that is not there
        }
        connect(m_eye, &QPushButton::clicked, this, [this] { m_rules.hide(SketchRow(m_row), !m_row.hidden); });
        connect(m_bin, &QPushButton::clicked, this, [this] { remove(); });
        setRow(row);
    }

    /** Removes the rule; that of a group of corners is changed in the Corners panel instead. */
    void remove() {
        if (m_row.type == QLatin1String("corners"))
            emit m_rules.cornersWanted(m_row);
        else
            m_rules.remove(SketchRow(m_row));
    }

    void setRow(const SketchRow &row) {
        m_row = row;
        const bool isCorners = row.type == QLatin1String("corners");
        m_bin->setToolTip(isCorners ? RuleList::tr("Change these corners in the Corners panel") : RuleList::tr("Remove rule (Delete)"));
        m_text->setText(row.text);
        m_eye->setAccessibleName(row.hidden ? RuleList::tr("Show mark") : RuleList::tr("Hide mark"));
        m_eye->setToolTip(row.hidden ? RuleList::tr("Show its mark in the sketch") : RuleList::tr("Hide its mark in the sketch. The rule still holds."));
        m_eye->update();
        mark();
    }
    /** Shows whether it is the one that was chosen, and whether it fights others. */
    void mark() {
        const QScopedValueRollback marking(m_isMarking, true);
        const bool isChosen = !isAsked() && m_rules.isChosen(m_id), isLit = !isAsked() && m_rules.lit() == m_id, isWrong = m_rules.isWrong(m_row);
        setBackgroundRole(isChosen ? QPalette::Highlight : isLit ? QPalette::AlternateBase : QPalette::Base);
        m_text->setForegroundRole(isChosen ? QPalette::HighlightedText : QPalette::WindowText);
        auto colours = palette();
        const auto wrong = wrongColour(window()->palette());
        const auto text = isChosen                         ? colours.color(QPalette::HighlightedText)
                          : isWrong                        ? wrong
                          : !m_row.driving || m_row.hidden ? colours.color(QPalette::PlaceholderText)
                                                           : colours.color(QPalette::Text);
        auto own = m_text->palette();
        own.setColor(QPalette::WindowText, text);
        own.setColor(QPalette::HighlightedText, text);
        m_text->setPalette(own);
        for (auto *button : {m_eye, m_bin}) {
            auto over = button->palette();
            over.setColor(QPalette::ButtonText, isChosen ? text : colours.color(QPalette::PlaceholderText));
            over.setColor(QPalette::Button, colours.color(isChosen ? QPalette::Highlight : isLit ? QPalette::AlternateBase : QPalette::Base));
            button->setPalette(over);
        }
        m_sign->show(isWrong ? QStringLiteral("warning") : m_row.type, isWrong ? QString() : m_row.letter,
                    isChosen || isWrong || !m_row.driving ? text : viewColours(colours).sketchFree);
        const auto said = m_row.names.isEmpty() ? m_text->text()
                          : m_row.names.size() == 1 && m_row.formula == m_row.names.first()
                              ? RuleList::tr("%1, from parameter %2").arg(m_text->text(), m_row.formula)
                              : RuleList::tr("%1, from the formula %2").arg(m_text->text(), m_row.formula);
        setAccessibleName(isAsked()  ? RuleList::tr("%1, not added yet").arg(said)
                          : isWrong ? RuleList::tr("%1, fights another rule").arg(said)
                                    : said);
        update();
    }

    qsizetype place = 0; ///< Among the rows of the list.

protected:
    void enterEvent(QEnterEvent *event) override {
        QFrame::enterEvent(event);
        m_rules.light(m_id);
    }
    void leaveEvent(QEvent *event) override {
        QFrame::leaveEvent(event);
        if (m_rules.lit() == m_id)
            m_rules.light({});
    }
    void focusInEvent(QFocusEvent *event) override {
        QFrame::focusInEvent(event);
        m_rules.light(m_id);
    }
    void focusOutEvent(QFocusEvent *event) override {
        QFrame::focusOutEvent(event);
        if (m_rules.lit() == m_id)
            m_rules.light({});
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() != Qt::LeftButton || !rect().contains(event->position().toPoint()) || isAsked())
            return;
        if (event->modifiers().testFlag(Qt::ShiftModifier))
            m_rules.chooseAlso(m_id);
        else
            m_rules.choose(m_id);
    }
    void contextMenuEvent(QContextMenuEvent *event) override {
        event->accept();
        if (!isAsked() && m_row.isDimension())
            emit m_rules.menuWanted(m_id, QRect(mapToGlobal(QPoint(0, 0)), size()), event->globalPos());
    }
    void mousePressEvent(QMouseEvent *event) override { event->accept(); }
    void keyPressEvent(QKeyEvent *event) override {
        switch (event->key()) {
        case Qt::Key_Delete:
        case Qt::Key_Backspace:
            if (!isAsked())
                remove();
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_Space:
            if (!isAsked())
                m_rules.choose(m_id);
            return;
        case Qt::Key_Down: m_step(1); return;
        case Qt::Key_Up: m_step(-1); return;
        default: QFrame::keyPressEvent(event);
        }
    }
    bool event(QEvent *event) override {
        if (event->type() == QEvent::ShortcutOverride) { // of the 3D view or the window
            const int key = static_cast<QKeyEvent *>(event)->key();
            if (key == Qt::Key_Delete || key == Qt::Key_Backspace || key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space)
                event->accept();
        }
        return QFrame::event(event);
    }
    void paintEvent(QPaintEvent *event) override {
        QFrame::paintEvent(event);
        if (!hasFocus())
            return;
        QPainter painter(this);
        painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(2.0)));
        painter.drawRect(QRectF(rect()).adjusted(1, 1, -1, -1));
    }
    void changeEvent(QEvent *event) override {
        QFrame::changeEvent(event);
        // Setting the background role sends this event even when the role stays: an answer to it would never end (#303).
        if (event->type() != QEvent::PaletteChange || !m_eye || m_isMarking || std::exchange(m_isMarkDue, true))
            return;
        const auto markLater = [this] { // when the window has its colours too
            m_isMarkDue = false;
            mark();
        };
        QMetaObject::invokeMethod(this, markLater, Qt::QueuedConnection);
    }

private:
    /** Whether it is the rule in question (SketchRules::question()), which is not in the sketch yet. */
    bool isAsked() const { return m_id.isEmpty(); }

    SketchRules &m_rules;
    std::function<void(int)> m_step;
    QString m_id;
    SketchRow m_row;
    RuleSign *m_sign = new RuleSign;
    QLabel *m_text = new QLabel;
    PictureButton *m_eye = nullptr, *m_bin = nullptr;
    bool m_isMarking = false, m_isMarkDue = false;
};

RuleList::RuleList(SketchRules &rules, QWidget *parent)
    : QWidget(parent), m_rules(rules), m_title(new QLabel), m_empty(new QLabel), m_fitting(new QPushButton(tr("Show valid constraints"))),
      m_area(new SteadyScrollArea) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-02"), tr("Constraints"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    m_title->setObjectName(QStringLiteral("SCR-SKETCH-02.E1"));
    auto bold = m_title->font();
    bold.setBold(true);
    m_title->setFont(bold);
    m_empty->setObjectName(QStringLiteral("noRules"));
    m_empty->setWordWrap(true);
    m_fitting->setObjectName(QStringLiteral("showFitting"));
    m_fitting->setFocusPolicy(Qt::TabFocus);
    auto *content = new QWidget;
    nameScreenPart(*content, QLatin1StringView("SCR-SKETCH-02.E3"), tr("Rules"));
    auto *rows = new QVBoxLayout(content);
    rows->setContentsMargins(0, 0, 0, 0);
    m_list = new QVBoxLayout;
    setScaledSpacing(*m_list, 4);
    rows->addLayout(m_list);
    rows->addStretch(1);
    m_area->setWidget(content);
    layout->addWidget(m_title);
    layout->addWidget(m_empty);
    layout->addWidget(m_fitting, 0, Qt::AlignLeft);
    layout->addWidget(m_area, 1);
    layout->addStretch(0); // keeps the words together when there is no list
    connect(m_fitting, &QPushButton::clicked, this, [this] { emit fittingWanted(m_fitting->mapToGlobal(QPoint(0, m_fitting->height()))); });
    connect(&rules, &SketchRules::changed, this, &RuleList::read);
    connect(&rules, &SketchRules::marked, this, &RuleList::mark);
    connect(m_area->verticalScrollBar(), &QScrollBar::valueChanged, this, &RuleList::more);
    connect(m_area->verticalScrollBar(), &QScrollBar::rangeChanged, this, &RuleList::more);
    read();
}

void RuleList::setSelection(const QStringList &shapes) {
    if (std::exchange(m_shapes, shapes) != shapes)
        read();
}

/** Sorts the rules under the shapes: each stands once, under the first of them that it ties. */
void RuleList::read() {
    QList<const SketchRow *> rows;
    const auto &question = m_rules.question();
    for (const auto &row : m_rules.rows())
        if (!question || row.id() != question->changes)
            rows << &row;
    if (question) // in red among those that it fights, and not counted
        rows << &question->added;
    QStringList order = m_shapes;
    if (order.isEmpty())
        for (const auto *row : std::as_const(rows))
            if (const auto first = row->groups.value(0); !order.contains(first))
                order << first;
    QHash<QString, QList<const SketchRow *>> groups;
    qsizetype count = 0;
    for (const bool isDriving : {true, false}) // a size that only follows is the last one of its shape
        for (const auto *row : std::as_const(rows)) {
            if (row->driving != isDriving)
                continue;
            const auto found = std::find_if(order.cbegin(), order.cend(), [&](const QString &shape) { return row->groups.contains(shape); });
            if (found == order.cend() && !(m_shapes.isEmpty() && row->groups.isEmpty()))
                continue;
            groups[found == order.cend() ? QString() : *found] << row;
            count += row->rules.isEmpty() ? 0 : 1;
        }
    m_lines.clear();
    for (const auto &shape : std::as_const(order)) {
        const auto mine = groups.value(shape);
        if (mine.isEmpty())
            continue;
        m_lines << Line{shape.isEmpty() ? tr("Whole sketch") : asHeading(m_rules.nameOf(shape)), nullptr};
        for (const auto *row : mine)
            m_lines << Line{{}, row};
    }
    m_title->setText(tr("Constraints (%1)").arg(count));
    const auto isFollowing = [&](const QString &shape) { return m_rules.stateOf(shape) == ShapeState::Projected; };
    const auto isLost = [&](const QString &shape) { return m_rules.stateOf(shape) == ShapeState::Lost; };
    const auto isReference = [&](const QString &shape) { return m_rules.stateOf(shape) == ShapeState::Reference; };
    m_empty->setText(m_shapes.isEmpty()                                           ? tr("No rules yet · Draw a shape and obvious rules are added for you")
                     : std::all_of(m_shapes.cbegin(), m_shapes.cend(), isFollowing) ? tr("No rules · The edge of the part says where this is")
                     : std::all_of(m_shapes.cbegin(), m_shapes.cend(), isLost)      ? tr("No rules · This stays where its lost edge was")
                     : std::all_of(m_shapes.cbegin(), m_shapes.cend(), isReference) ? tr("No rules on this reference · It follows the sketch that it shows")
                                                                                   : tr("Nothing holds this yet"));
    m_empty->setVisible(count == 0);
    m_fitting->setVisible(count == 0 && !m_shapes.isEmpty());
    m_area->setVisible(count > 0);
    m_count = std::min(m_lines.size(), std::max<qsizetype>(m_count, PAGE));
    fill();
    mark();
}

/** Gives the first lines their widgets. Those of rules that are still there stay, with the focus and the pointer on them. */
void RuleList::fill() {
    while (auto *item = m_list->takeAt(0))
        delete item;
    const auto before = std::exchange(m_rows, {});
    qsizetype focused = -1;
    const auto *focus = focusWidget();
    for (auto *row : before)
        if (focus && row->isVisible() && (row == focus || row->isAncestorOf(focus)))
            focused = row->place;
    qsizetype headings = 0;
    QWidget *last = nullptr;
    for (qsizetype i = 0; i < m_count; ++i) {
        const auto &line = m_lines[i];
        QWidget *widget = nullptr;
        if (line.row) {
            const auto id = line.row->id();
            auto *row = before.value(id);
            if (row)
                row->setRow(*line.row);
            else
                row = new RuleRow(m_rules, *line.row, [this, id](int by) { step(id, by); });
            row->place = m_rows.size();
            m_rows.insert(id, row);
            widget = row;
        } else {
            if (headings == m_headings.size()) {
                auto *heading = new QLabel;
                heading->setObjectName(QStringLiteral("ruleGroup"));
                showsWordsFrom(*heading, WordsFrom::core);
                heading->setTextFormat(Qt::PlainText);
                heading->setWordWrap(true);
                auto bold = heading->font();
                bold.setBold(true);
                heading->setFont(bold);
                m_headings << heading;
            }
            m_headings[headings]->setText(line.heading);
            widget = m_headings[headings++];
        }
        m_list->addWidget(widget);
        widget->setVisible(true);
        if (last && line.row)
            setTabOrder(last, widget);
        if (line.row)
            last = widget;
    }
    for (; headings < m_headings.size(); ++headings)
        m_headings[headings]->hide();
    bool lost = false;
    for (auto i = before.cbegin(); i != before.cend(); ++i)
        if (!m_rows.contains(i.key())) {
            lost = lost || i.value()->place == focused;
            i.value()->hide();
            i.value()->deleteLater(); // a click on it may be what led here
        }
    if (focused >= 0 && lost && !m_rows.isEmpty()) // so that Delete can go on with the next one
        step({}, int(focused));
}

/** Puts the focus on the rule some rows after another one, or that far from the top when none is named. */
void RuleList::step(const QString &from, int by) {
    const auto *start = m_rows.value(from);
    const auto wanted = std::clamp<qsizetype>(start ? start->place + by : by, 0, m_rows.size() - 1);
    for (auto *row : std::as_const(m_rows))
        if (row->place == wanted && row != start) {
            row->setFocus(Qt::TabFocusReason);
            m_area->ensureWidgetVisible(row);
        }
}

/** Shows which rule is lit and which is chosen, and scrolls to that one. */
void RuleList::mark() {
    for (auto *row : std::as_const(m_rows))
        row->mark();
    if (std::exchange(m_chosen, m_rules.chosen()) == m_rules.chosen() || m_chosen.isEmpty())
        return;
    const auto line = std::find_if(m_lines.cbegin(), m_lines.cend(), [this](const Line &one) { return one.row && one.row->id() == m_chosen; });
    if (line == m_lines.cend())
        return;
    if (const auto place = line - m_lines.cbegin(); place >= m_count) {
        m_count = std::min(m_lines.size(), place + PAGE);
        fill();
    }
    m_area->widget()->layout()->activate();
    m_area->ensureWidgetVisible(m_rows.value(m_chosen));
}

/** Makes the next widgets when somebody scrolls to the end of those that are there. */
void RuleList::more() {
    const auto *bar = m_area->verticalScrollBar();
    if (m_count >= m_lines.size() || bar->value() + bar->pageStep() < bar->maximum())
        return;
    m_count = std::min(m_lines.size(), m_count + PAGE);
    fill();
    mark();
}
