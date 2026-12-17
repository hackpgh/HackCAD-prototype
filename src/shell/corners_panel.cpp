#include "corners_panel.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_corners.h"
#include "theme.h"
#include "value_field.h"

#include <QAbstractButton>
#include <QApplication>
#include <QButtonGroup>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr int BUTTON = 20;   ///< Across a corner button of the map, at 100 %.
constexpr int MAP = 84;      ///< How high the map is.
constexpr int MAP_EDGE = 14; ///< Room around the shape on the map, for the buttons.

const char *const GROUP = "cornerGroup"; ///< The property of what a corner can be dropped on: the letter of its group.

/** What people read on a chip (E2). */
QString presetName(const QString &preset) {
    if (preset == QLatin1String("all"))
        return CornersPanel::tr("All the same");
    if (preset == QLatin1String("top_bottom"))
        return CornersPanel::tr("Top / bottom");
    if (preset == QLatin1String("left_right"))
        return CornersPanel::tr("Left / right");
    if (preset == QLatin1String("diagonals"))
        return CornersPanel::tr("Diagonals");
    return CornersPanel::tr("Each its own");
}

/** The letter of the group that a widget, or one that holds it, stands for; empty for none. */
QString groupUnder(QWidget *widget) {
    for (; widget; widget = widget->parentWidget())
        if (const auto letter = widget->property(GROUP); letter.isValid())
            return letter.toString();
    return {};
}

/** A small button with text only, which takes the focus on Tab. */
QToolButton *smallButton(const QString &text) {
    auto *button = new QToolButton;
    button->setText(text);
    button->setAccessibleName(text);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button->setFocusPolicy(Qt::StrongFocus);
    return button;
}

/** The letter of a group in its colour, on which a corner can be dropped. */
class LetterDisc : public QWidget {
public:
    explicit LetterDisc(QWidget *parent = nullptr) : QWidget(parent) { setScaledFixedSize(*this, QSize(BUTTON, BUTTON)); }
    void present(const QString &letter, bool wrong) {
        m_letter = letter;
        m_wrong = wrong;
        setProperty(GROUP, letter);
        setAccessibleName(CornersPanel::tr("Group %1").arg(letter));
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        paintCornerBadge(painter, QRectF(rect()).adjusted(1, 1, -1, -1), m_letter, false, m_wrong);
    }

private:
    QString m_letter;
    bool m_wrong = false;
};

} // namespace

/** A corner on the map (E1): its group's letter in its colour, which takes clicks, drags and the arrow keys. */
class CornerButton : public QAbstractButton {
public:
    CornerButton(CornersPanel &panel, int corner, QWidget *parent) : QAbstractButton(parent), m_panel(panel), m_corner(corner) {
        setFocusPolicy(Qt::StrongFocus);
        setObjectName(u"corner%1"_s.arg(corner + 1));
        setScaledFixedSize(*this, QSize(BUTTON, BUTTON));
    }

    void present(const QString &letter, bool chosen, bool wrong, const QString &spoken) {
        m_letter = letter;
        m_chosen = chosen;
        m_wrong = wrong;
        setProperty(GROUP, letter);
        setAccessibleName(spoken);
        setToolTip(CornersPanel::tr("%1\nClick to choose, Shift-click to add, Alt-click for its own value; drag onto another letter to join "
                                    "that group")
                       .arg(spoken));
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        const QRectF box = QRectF(rect()).adjusted(1, 1, -1, -1);
        paintCornerBadge(painter, box, m_letter, m_chosen, m_wrong);
        if (hasFocus()) {
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(QPen(palette().color(QPalette::Highlight), scaled(1.5)));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(QRectF(rect()).adjusted(0.75, 0.75, -0.75, -0.75));
        }
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() != Qt::LeftButton)
            return QAbstractButton::mousePressEvent(event);
        m_from = event->position();
        m_dragging = false;
        setFocus(Qt::MouseFocusReason);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (!m_from || m_dragging || QLineF(*m_from, event->position()).length() < QApplication::startDragDistance())
            return;
        m_dragging = true;
        setCursor(Qt::ClosedHandCursor);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() != Qt::LeftButton || !m_from)
            return QAbstractButton::mouseReleaseEvent(event);
        m_from.reset();
        unsetCursor();
        if (std::exchange(m_dragging, false))
            return m_panel.drop(m_corner, event->globalPosition().toPoint());
        if (event->modifiers().testFlag(Qt::AltModifier))
            return m_panel.say(m_panel.m_corners.own(m_corner));
        m_panel.m_corners.choose(m_corner, event->modifiers().testFlag(Qt::ShiftModifier));
    }

    void keyPressEvent(QKeyEvent *event) override {
        const int count = int(m_panel.m_buttons.size());
        switch (event->key()) {
        case Qt::Key_Right:
        case Qt::Key_Down: // clockwise, as the corners are listed
            m_panel.m_buttons.value((m_corner + 1) % count)->setFocus(Qt::TabFocusReason);
            return;
        case Qt::Key_Left:
        case Qt::Key_Up:
            m_panel.m_buttons.value((m_corner + count - 1) % count)->setFocus(Qt::TabFocusReason);
            return;
        case Qt::Key_Space:
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (event->modifiers().testFlag(Qt::AltModifier))
                m_panel.say(m_panel.m_corners.own(m_corner));
            else
                m_panel.m_corners.choose(m_corner, event->modifiers().testFlag(Qt::ShiftModifier));
            return;
        default:
            QAbstractButton::keyPressEvent(event);
        }
    }

private:
    CornersPanel &m_panel;
    int m_corner;
    QString m_letter;
    bool m_chosen = false, m_wrong = false;
    std::optional<QPointF> m_from;
    bool m_dragging = false;
};

/** One group (E3 to E5): its letter and corners, how they end, and their size, with the largest that fits when it does not. */
class GroupRow : public QFrame {
public:
    GroupRow(CornersPanel &panel, QWidget *parent)
        : QFrame(parent), m_panel(panel), m_disc(new LetterDisc), m_names(new QLabel), m_field(new ValueField(panel.m_corners.project())),
          m_largest(new QPushButton), m_largestRow(new QWidget) {
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*layout, 4);
        auto *top = new QHBoxLayout;
        setScaledSpacing(*top, 6);
        top->addWidget(m_disc);
        m_names->setWordWrap(true);
        top->addWidget(m_names, 1);
        layout->addLayout(top);

        auto *finish = new QHBoxLayout;
        setScaledSpacing(*finish, 2);
        auto *buttons = new QButtonGroup(this);
        for (const auto &[name, text] : {std::pair{u"round"_s, CornersPanel::tr("Round")}, std::pair{u"chamfer"_s, CornersPanel::tr("Chamfer")},
                                          std::pair{u"sharp"_s, CornersPanel::tr("Sharp")}}) {
            auto *button = smallButton(text);
            button->setCheckable(true);
            button->setObjectName(name);
            buttons->addButton(button);
            finish->addWidget(button);
            m_finishes << button;
            connect(button, &QToolButton::clicked, this, [this, name] { pick(name); });
        }
        buttons->setExclusive(true);
        auto *finishBox = new QWidget;
        finishBox->setLayout(finish);
        finish->setContentsMargins(0, 0, 0, 0);
        finish->addStretch();
        finishBox->setObjectName(u"cornerFinish"_s); // E4, in the rows of E3
        finishBox->setAccessibleName(CornersPanel::tr("Corner type"));
        layout->addWidget(finishBox);

        m_field->setObjectName(u"cornerSize"_s); // E5, in the rows of E3
        m_field->setAccessibleName(CornersPanel::tr("Size of the corners"));
        m_field->line()->setPlaceholderText(CornersPanel::tr("Size"));
        layout->addWidget(m_field);
        connect(m_field, &ValueField::formulaChanged, this, &GroupRow::size);

        auto *largest = new QHBoxLayout(m_largestRow);
        largest->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*largest, 4);
        m_largest->setObjectName(u"largestThatFits"_s);
        m_largest->setFocusPolicy(Qt::StrongFocus);
        largest->addWidget(m_largest);
        largest->addStretch();
        layout->addWidget(m_largestRow);
        connect(m_largest, &QPushButton::clicked, this, [this] { // R-SKT-036 C3, SCR-SKETCH-03.I4
            const auto text = m_largestValue;
            m_field->setFormula(text);
            m_shown = text;
            m_panel.say(m_panel.m_corners.setSize(m_letter, text, {}, m_pending));
        });
    }

    const QString &letter() const { return m_letter; }

    void present(const CornersState::Group &group) {
        const auto &corners = m_panel.m_corners;
        if (group.letter != m_letter)
            m_pending.clear();
        m_letter = group.letter;
        setProperty(GROUP, group.letter);
        setObjectName(u"cornerGroup%1"_s.arg(group.letter)); // one of the rows of E3
        setAccessibleName(CornersPanel::tr("Corners %1").arg(group.letter));
        const auto &refused = corners.state().refused;
        const bool isRefused = refused && refused->group == group.letter;
        m_disc->present(group.letter, isRefused || !group.error.isEmpty());
        QStringList names;
        for (const auto corner : group.corners)
            names << corners.nameOf(corner);
        m_names->setText(names.join(u", "_s));
        const auto finish = m_pending.isEmpty() ? group.finish : m_pending;
        for (auto *button : std::as_const(m_finishes))
            button->setChecked(button->objectName() == finish);
        const bool isSharp = finish == QLatin1String("sharp");
        m_field->setVisible(!isSharp); // E4
        m_field->setLabel(finish == QLatin1String("chamfer") ? CornersPanel::tr("chamfer of corners %1").arg(group.letter)
                                                             : CornersPanel::tr("radius of corners %1").arg(group.letter));
        const auto formula = group.finish == QLatin1String("sharp") ? QString()
                             : group.formula.isEmpty()                ? corners.shown(group.value)
                                                                      : group.formula;
        if (formula != m_shown && !isRefused) {
            m_shown = formula;
            m_field->setFormula(formula);
        }
        const double largest = isRefused ? refused->largest : group.largest;
        m_largestRow->setVisible(!isSharp && (isRefused || !group.error.isEmpty()));
        m_largestValue = corners.shown(largest);
        m_largest->setText(CornersPanel::tr("Largest that fits: %1").arg(m_largestValue));
    }

    /** Puts the focus on how the group ends. */
    void ask() {
        for (auto *button : std::as_const(m_finishes))
            if (button->isChecked())
                return button->setFocus(Qt::OtherFocusReason);
    }

private:
    /** Round, chamfer or sharp; a sharp group that has no size yet waits for one (R-SKT-034 C2). */
    void pick(const QString &finish) {
        const auto *group = m_panel.m_corners.state().group(m_letter);
        if (!group)
            return;
        if (finish == group->finish && m_pending.isEmpty())
            return;
        const auto problem = m_panel.m_corners.setFinish(m_letter, finish);
        if (problem.isEmpty()) {
            m_pending.clear();
            return m_panel.say({});
        }
        if (group->finish == QLatin1String("sharp") && finish != QLatin1String("sharp")) {
            m_pending = finish; // the field asks for the size, and both go in one step
            m_panel.refresh();
            m_field->line()->setFocus(Qt::OtherFocusReason);
            return;
        }
        m_panel.say(problem);
        m_panel.refresh();
    }

    void size(const QString &formula) {
        const auto pending = std::exchange(m_pending, QString());
        const QPointer<GroupRow> here(this);
        const auto problem = m_panel.m_corners.setSize(m_letter, formula, m_field->create(), pending);
        if (!here)
            return;
        if (problem.isEmpty()) {
            m_panel.say({});
            return;
        }
        m_pending = pending;
        const auto &refused = m_panel.m_corners.state().refused;
        // the size in force stays (R-SKT-036 C4); the field keeps the text and says why
        m_field->refuse(refused && refused->group == m_letter ? CornersPanel::tr("Too large: the corners take more than their side") : problem);
        m_panel.refresh();
    }

    CornersPanel &m_panel;
    QString m_letter, m_shown, m_pending;
    LetterDisc *m_disc;
    QLabel *m_names;
    QList<QToolButton *> m_finishes;
    ValueField *m_field;
    QString m_largestValue;
    QPushButton *m_largest;
    QWidget *m_largestRow;
};

/** The small copy of the shape that holds the corner buttons (E1). */
class CornerMap : public QWidget {
public:
    CornerMap(const SketchCorners &corners, const QList<CornerButton *> &buttons) : m_corners(corners), m_buttons(buttons) {
        whenScaled(*this, [this] { setFixedHeight(scaled(MAP)); });
    }

    void place() {
        const auto points = this->points();
        for (int i = 0; i < m_buttons.size() && i < points.size(); ++i)
            m_buttons[i]->move((points[i] - QPointF(m_buttons[i]->width(), m_buttons[i]->height()) / 2).toPoint());
        update();
    }

protected:
    void resizeEvent(QResizeEvent *) override { place(); }

    void paintEvent(QPaintEvent *) override {
        const auto points = this->points();
        if (points.size() < 3)
            return;
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(palette().color(QPalette::WindowText), scaled(1.0)));
        painter.setBrush(palette().color(QPalette::AlternateBase));
        painter.drawPolygon(QPolygonF(points));
    }

private:
    /** Where the corners are on the map: the shape fitted into it, upright as in the sketch. */
    QList<QPointF> points() const {
        const auto &corners = m_corners.state().corners;
        QList<QPointF> out;
        if (corners.isEmpty())
            return out;
        double left = corners[0].point.x, right = left, bottom = corners[0].point.y, top = bottom;
        for (const auto &one : corners) {
            left = std::min(left, one.point.x);
            right = std::max(right, one.point.x);
            bottom = std::min(bottom, one.point.y);
            top = std::max(top, one.point.y);
        }
        const QRectF room = QRectF(rect()).adjusted(scaled(MAP_EDGE), scaled(MAP_EDGE), -scaled(MAP_EDGE), -scaled(MAP_EDGE));
        const double wide = std::max(right - left, 1e-9), high = std::max(top - bottom, 1e-9);
        const double scale = std::min(room.width() / wide, room.height() / high);
        const QPointF middle = room.center();
        for (const auto &one : corners)
            out << middle + QPointF((one.point.x - (left + right) / 2) * scale, -(one.point.y - (bottom + top) / 2) * scale);
        return out;
    }

    const SketchCorners &m_corners;
    const QList<CornerButton *> &m_buttons;
};

CornersPanel::CornersPanel(SketchCorners &corners, QWidget *parent)
    : QWidget(parent), m_corners(corners), m_title(new QLabel(tr("Corners"))), m_openOutline(new QLabel(tr("Close this outline to set its corners"))),
      m_problem(new QLabel), m_content(new QWidget), m_rowsBox(new QWidget), m_own(smallButton(tr("Own value"))), m_equal(smallButton(tr("Make equal"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-03"), tr("Corners"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    auto bold = m_title->font();
    bold.setBold(true);
    m_title->setFont(bold);
    m_title->setObjectName(u"cornersTitle"_s);
    layout->addWidget(m_title);
    m_openOutline->setObjectName(u"cornersOpen"_s);
    m_openOutline->setWordWrap(true);
    layout->addWidget(m_openOutline);

    auto *content = new QVBoxLayout(m_content);
    content->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*content, 6);
    m_map = new CornerMap(m_corners, m_buttons);
    nameScreenPart(*m_map, QLatin1StringView("SCR-SKETCH-03.E1"), tr("Corner map"));
    content->addWidget(m_map);

    auto *actions = new QHBoxLayout;
    setScaledSpacing(*actions, 4);
    m_own->setObjectName(u"ownValue"_s);
    m_own->setToolTip(tr("Give the chosen corner a group of its own, at its present size (Alt-click)"));
    nameScreenPart(*m_equal, QLatin1StringView("SCR-SKETCH-03.E7"), tr("Make equal"));
    m_equal->setToolTip(tr("Put the chosen corners into the first one's group"));
    actions->addWidget(m_own);
    actions->addWidget(m_equal);
    actions->addStretch();
    content->addLayout(actions);
    connect(m_own, &QToolButton::clicked, this, [this] {
        if (!m_corners.chosen().isEmpty())
            say(m_corners.own(m_corners.chosen().front()));
    });
    connect(m_equal, &QToolButton::clicked, this, [this] { say(m_corners.makeEqual()); });

    auto *chips = new QWidget;
    nameScreenPart(*chips, QLatin1StringView("SCR-SKETCH-03.E2"), tr("Grouping"));
    auto *grid = new QGridLayout(chips);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 2);
    int at = 0;
    for (const auto *preset : {"all", "top_bottom", "left_right", "diagonals", "each"}) {
        const auto name = QString::fromLatin1(preset);
        auto *chip = smallButton(presetName(name));
        chip->setObjectName(name);
        chip->setCheckable(true);
        chip->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        grid->addWidget(chip, at / 2, at % 2);
        ++at;
        m_chips << chip;
        connect(chip, &QToolButton::clicked, this, [this, name] {
            say(m_corners.usePreset(name));
            refresh(); // the highlight follows the grouping, also when it did not change
        });
    }
    content->addWidget(chips);

    nameScreenPart(*m_rowsBox, QLatin1StringView("SCR-SKETCH-03.E3"), tr("Groups of corners")); // a row for each group: E3 to E5
    auto *rows = new QVBoxLayout(m_rowsBox);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 10);
    content->addWidget(m_rowsBox);
    m_problem->setObjectName(u"cornersProblem"_s);
    m_problem->setWordWrap(true);
    QPalette red;
    red.setColor(QPalette::WindowText, wrongColour(palette()));
    m_problem->setPalette(red);
    m_problem->hide();
    content->addWidget(m_problem);
    layout->addWidget(m_content);

    connect(&m_corners, &SketchCorners::changed, this, &CornersPanel::refresh);
    refresh();
}

void CornersPanel::setOpen(bool open) {
    m_open = open;
    refresh();
}

QWidget *CornersPanel::cornerButton(int corner) const { return m_buttons.value(corner); }

QWidget *CornersPanel::groupRow(const QString &letter) const {
    for (auto *row : m_rows)
        if (row->letter() == letter)
            return row;
    return nullptr;
}

void CornersPanel::askAbout(const QString &letter) {
    for (auto *row : std::as_const(m_rows))
        if (row->letter() == letter)
            row->ask();
}

void CornersPanel::say(const QString &problem) {
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty());
}

void CornersPanel::drop(int corner, const QPoint &global) {
    auto *top = window(); // what is under the pointer in this window; a drop elsewhere does nothing
    const auto letter = groupUnder(top->childAt(top->mapFromGlobal(global)));
    if (!letter.isEmpty())
        say(m_corners.moveTo(corner, letter));
}

/** Shows the corners as they are now. */
void CornersPanel::refresh() {
    const auto &state = m_corners.state();
    const bool closed = state.outline == QLatin1String("closed");
    setVisible(m_open && state.outline != QLatin1String("none")); // S4: no corners, no panel
    m_openOutline->setVisible(state.outline == QLatin1String("open")); // S5
    m_content->setVisible(closed);
    if (!closed) {
        say({});
        return;
    }
    while (m_buttons.size() > state.corners.size())
        m_buttons.takeLast()->deleteLater();
    while (m_buttons.size() < state.corners.size()) {
        auto *button = new CornerButton(*this, int(m_buttons.size()), m_map);
        button->show();
        m_buttons << button;
    }
    const auto &refused = state.refused;
    for (int i = 0; i < m_buttons.size(); ++i) {
        const auto &letter = state.corners[i].letter;
        const auto *group = state.group(letter);
        const bool wrong = (refused && refused->corners.contains(i)) || (group && !group->error.isEmpty());
        m_buttons[i]->present(letter, m_corners.chosen().contains(i), wrong, m_corners.spoken(i));
    }
    static_cast<CornerMap *>(m_map)->place();

    const auto chosen = m_corners.chosen();
    const auto *first = chosen.isEmpty() ? nullptr : state.group(state.corners.value(chosen.front()).letter);
    m_own->setVisible(chosen.size() == 1 && first && first->corners.size() > 1); // E1: a click opens Own value
    m_equal->setVisible(chosen.size() >= 2);                                       // E7

    const auto now = m_corners.preset();
    for (auto *chip : std::as_const(m_chips)) {
        chip->setVisible(state.presets.contains(chip->objectName())); // S1, S2
        chip->setChecked(chip->objectName() == now);
    }

    while (m_rows.size() > state.groups.size())
        m_rows.takeLast()->deleteLater();
    while (m_rows.size() < state.groups.size()) {
        auto *row = new GroupRow(*this, m_rowsBox);
        m_rowsBox->layout()->addWidget(row);
        row->show(); // at once, not after the layout's queued call, so that the focus can go into it
        m_rows << row;
    }
    for (int i = 0; i < m_rows.size(); ++i)
        m_rows[i]->present(state.groups[i]);
}
