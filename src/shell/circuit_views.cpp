#include "circuit_views.h"

#include "board_paper.h"
#include "interface_scale.h"
#include "schematic_paper.h"
#include "screen_part.h"

#include <QAction>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr auto ALL = {CircuitView::Board, CircuitView::Breadboard, CircuitView::Schematic};

/** The end of the object names of what belongs to a view. */
QString keyOf(CircuitView view) {
    switch (view) {
    case CircuitView::Board:
        return u"Board"_s;
    case CircuitView::Breadboard:
        return u"Breadboard"_s;
    case CircuitView::Schematic:
        break;
    }
    return u"Schematic"_s;
}

/** A button of the switcher. That of a view that is shown has a line in the accent colour, like the tabs of the workspaces: the fill alone is hard to see in the dark theme. */
class ViewButton : public QToolButton {
protected:
    void paintEvent(QPaintEvent *event) override {
        QToolButton::paintEvent(event);
        if (isChecked())
            QPainter(this).fillRect(QRect(scaled(6), height() - scaled(4), width() - scaled(12), scaled(3)), palette().highlight());
    }
};

} // namespace

QString CircuitViews::nameOf(CircuitView view) {
    switch (view) {
    case CircuitView::Board:
        return tr("Board");
    case CircuitView::Breadboard:
        return tr("Breadboard");
    case CircuitView::Schematic:
        break;
    }
    return tr("Schematic");
}

/** What a view is for, in words for somebody who opens it for the first time. */
static QString purposeOf(CircuitView view) {
    switch (view) {
    case CircuitView::Board:
        return CircuitViews::tr("the board you mill: where the parts sit, and the copper between them");
    case CircuitView::Breadboard:
        return CircuitViews::tr("the board with holes: where to plug in or solder the parts and wires");
    case CircuitView::Schematic:
        break;
    }
    return CircuitViews::tr("what is connected to what. It does not show where the parts sit");
}

CircuitViews::CircuitViews(BoardPaper *edited, QWidget *strip) : m_looked(new BoardPaper), m_schematic(new SchematicPaper) {
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 0);
    layout->addWidget(makeSwitch());
    m_splitter = new QSplitter(Qt::Horizontal);
    m_splitter->setObjectName(u"circuitSplit"_s);
    m_splitter->setChildrenCollapsible(false);
    layout->addWidget(m_splitter, 1);

    auto *board = new QWidget;
    auto *inner = new QVBoxLayout(board);
    setScaledMargins(*inner, 0);
    setScaledSpacing(*inner, 0);
    inner->addWidget(strip);
    inner->addWidget(edited, 1);
    m_edited = addColumn(u"viewEdited"_s, board);

    m_looked->setObjectName(u"lookedPaper"_s);
    m_looked->setLooksOnly(true);
    m_look = addColumn(u"viewLooked"_s, m_looked);
    auto *edit = new QPushButton(tr("Edit here"));
    edit->setObjectName(u"editHere"_s);
    edit->setToolTip(tr("Change this board. The other one can only be looked at then"));
    edit->setAutoDefault(false);
    m_look.head->addWidget(edit);
    connect(edit, &QPushButton::clicked, this, &CircuitViews::editWanted);

    m_schematic->setObjectName(u"SCR-ELEC-03.E2"_s);
    m_schematic->setAccessibleName(tr("Schematic"));
    m_drawing = addColumn(u"viewDrawing"_s, m_schematic);
    addDrawingFields();
    for (const auto view : {CircuitView::Board, CircuitView::Breadboard})
        m_offers.insert(view, addColumn(u"viewOffer"_s + keyOf(view), makeOffer(view)));
}

// trace: SCR-ELEC-01.E1, SCR-ELEC-02.E1, SCR-ELEC-03.E1
QWidget *CircuitViews::makeSwitch() {
    auto *bar = m_bar = new QWidget;
    m_row = new QHBoxLayout(bar);
    setScaledMargins(*m_row, 8, 4, 8, 0);
    setScaledSpacing(*m_row, 4);
    const auto button = [this](const QString &words, const QString &name) {
        auto *made = new ViewButton;
        made->setText(words);
        made->setObjectName(name);
        made->setToolButtonStyle(Qt::ToolButtonTextOnly);
        made->setFocusPolicy(Qt::StrongFocus);
        m_row->addWidget(made);
        return made;
    };
    auto *menu = new QMenu(this);
    for (const auto view : ALL) {
        auto *one = button(nameOf(view), u"view"_s + keyOf(view));
        one->setCheckable(true);
        one->setToolTip(tr("%1: %2").arg(nameOf(view), purposeOf(view)));
        connect(one, &QToolButton::clicked, this, [this, view, one] {
            one->setChecked(true); // a click on the view that is open leaves it open
            emit wanted(view);
        });
        m_buttons.insert(view, one);
        auto *beside = menu->addAction(tr("%1 beside it").arg(nameOf(view)), this, [this, view] { emit besideWanted(view); });
        beside->setObjectName(u"split"_s + keyOf(view));
        beside->setCheckable(true);
        m_beside.insert(view, beside);
    }
    menu->addSeparator();
    m_alone = menu->addAction(tr("One view only"), this, [this] { emit besideWanted(std::nullopt); });
    m_alone->setObjectName(u"splitNone"_s);
    auto *split = button(tr("Split"), u"viewSplit"_s);
    split->setToolTip(tr("Show two views side by side. What you click in one lights up in the other"));
    split->setPopupMode(QToolButton::InstantPopup);
    split->setMenu(menu);
    m_breadboard = new QPushButton;
    m_breadboard->setObjectName(u"SCR-ELEC-01.E19"_s);
    m_breadboard->setAutoDefault(false);
    m_breadboard->hide();
    connect(m_breadboard, &QPushButton::clicked, this, &CircuitViews::breadboardWanted);
    m_row->addWidget(m_breadboard);
    m_row->addStretch(1); // the view has its own buttons on the right
    return bar;
}

/** What changes the look of the schematic, over it. */
// trace: SCR-ELEC-03.E4, E5
void CircuitViews::addDrawingFields() {
    auto *label = new QLabel(tr("Symbols"));
    m_style = new QComboBox;
    m_style->addItem(tr("ANSI"), u"ansi"_s);
    m_style->addItem(tr("IEC"), u"iec"_s);
    m_style->setToolTip(tr("How the parts are drawn. ANSI is usual in North America: a resistor is a zigzag line. IEC is usual in Europe: a resistor is a box"));
    nameScreenPart(*m_style, "SCR-ELEC-03.E4"_L1, tr("Symbol style"));
    label->setBuddy(m_style);
    connect(m_style, &QComboBox::activated, this, [this] { emit styleWanted(m_style->currentData().toString()); });
    auto *tidy = new QPushButton(tr("Tidy layout"));
    nameScreenPart(*tidy, "SCR-ELEC-03.E5"_L1, tidy->text());
    tidy->setToolTip(tr("Puts all symbols in order again, also those you moved"));
    tidy->setAutoDefault(false);
    connect(tidy, &QPushButton::clicked, this, &CircuitViews::tidyWanted);
    for (auto *one : std::initializer_list<QWidget *>{label, m_style, tidy})
        m_drawing.head->addWidget(one, 0, Qt::AlignTop);
}

void CircuitViews::showStyle(const QString &style) {
    const QSignalBlocker quiet(m_style);
    m_style->setCurrentIndex(m_style->findData(style));
}

void CircuitViews::offerBreadboard(bool isOffered) { m_offered->setVisible(isOffered); }

void CircuitViews::setBreadboardButton(const QString &words, const QString &tip) {
    m_breadboard->setText(words);
    m_breadboard->setToolTip(tip);
    m_breadboard->setVisible(!words.isEmpty());
}

void CircuitViews::addButton(QWidget *button) { m_row->insertWidget(m_row->count() - 1, button); }

CircuitViews::Column CircuitViews::addColumn(const QString &name, QWidget *content) {
    Column made;
    made.widget = new QWidget;
    made.widget->setObjectName(name);
    auto *layout = new QVBoxLayout(made.widget);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 0);
    made.head = new QHBoxLayout;
    setScaledMargins(*made.head, 8, 4, 8, 4);
    setScaledSpacing(*made.head, 6);
    made.name = new QLabel;
    auto bold = made.name->font();
    bold.setBold(true);
    made.name->setFont(bold);
    made.name->setObjectName(u"viewName"_s);
    made.purpose = new QLabel;
    made.purpose->setObjectName(u"viewPurpose"_s);
    made.purpose->setWordWrap(true);
    made.purpose->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    made.head->addWidget(made.name, 0, Qt::AlignTop);
    made.head->addWidget(made.purpose, 1, Qt::AlignTop);
    layout->addLayout(made.head);
    layout->addWidget(content, 1);
    made.widget->hide();
    m_splitter->addWidget(made.widget);
    return made;
}

/** What a view says that has nothing to show, with what can be made there. */
// trace: R-ELEC-014.C7, SCR-ELEC-01.S9
QWidget *CircuitViews::makeOffer(CircuitView view) {
    auto *offer = new QWidget;
    auto *layout = new QVBoxLayout(offer);
    auto *words = new QLabel(view == CircuitView::Board ? tr("There is no circuit board to mill yet.") : tr("There is no breadboard or proto board yet."));
    words->setObjectName(u"offerWords"_s);
    words->setWordWrap(true);
    words->setAlignment(Qt::AlignCenter);
    auto *add = new QPushButton(tr("Add board"));
    add->setObjectName(u"addBoard"_s);
    add->setAutoDefault(false);
    connect(add, &QPushButton::clicked, this, &CircuitViews::boardWanted);
    layout->addStretch(1);
    layout->addWidget(words);
    layout->addWidget(add, 0, Qt::AlignCenter);
    if (view == CircuitView::Breadboard) {
        m_offered = new QPushButton(tr("Show as breadboard"));
        m_offered->setObjectName(u"showAsBreadboard"_s);
        m_offered->setToolTip(tr("Makes a breadboard with the parts and wires of your circuit, which you can change"));
        m_offered->setAutoDefault(false);
        connect(m_offered, &QPushButton::clicked, this, &CircuitViews::breadboardWanted);
        layout->addWidget(m_offered, 0, Qt::AlignCenter);
    }
    layout->addStretch(1);
    return offer;
}

const CircuitViews::Column &CircuitViews::columnOf(const Pane &pane) const {
    switch (pane.shows) {
    case Shows::Edited:
        return m_edited;
    case Shows::Looked:
        return m_look;
    case Shows::Drawing:
        return m_drawing;
    case Shows::Offer:
        break;
    }
    return *m_offers.constFind(pane.view);
}

// trace: R-ELEC-014.C1, C2, UXR-ELEC-001.V1
void CircuitViews::arrange(const QList<Pane> &panes) {
    QList<QWidget *> shown;
    QList<int> widths;
    const auto first = panes.isEmpty() ? CircuitView::Board : panes.first().view;
    nameScreenPart(*m_bar, QLatin1String(first == CircuitView::Board ? "SCR-ELEC-02.E1" : first == CircuitView::Breadboard ? "SCR-ELEC-01.E1" : "SCR-ELEC-03.E1"), tr("View of the circuit"));
    for (const auto &pane : panes) {
        const auto &column = columnOf(pane);
        column.name->setText(nameOf(pane.view));
        column.purpose->setText(purposeOf(pane.view));
        if (m_splitter->indexOf(column.widget) != shown.size())
            m_splitter->insertWidget(int(shown.size()), column.widget);
        shown << column.widget;
    }
    const bool isOther = std::ranges::any_of(shown, [](const auto *one) { return one->isHidden(); });
    for (int i = 0; i < m_splitter->count(); ++i) {
        const bool isShown = shown.contains(m_splitter->widget(i));
        m_splitter->widget(i)->setVisible(isShown);
        widths << (isShown ? 1000 : 0);
    }
    if (isOther)
        m_splitter->setSizes(widths); // halves; what the member dragged stays while the views are the same
    const auto has = [&](CircuitView view) { return std::ranges::any_of(panes, [view](const auto &pane) { return pane.view == view; }); };
    for (const auto view : ALL) {
        m_buttons[view]->setChecked(has(view));
        m_beside[view]->setVisible(panes.isEmpty() || panes.first().view != view);
        m_beside[view]->setChecked(panes.size() > 1 && has(view));
    }
    m_alone->setEnabled(panes.size() > 1);
    m_isSplit = panes.size() > 1;
    showWords();
}

/** Leaves the words over a single view out where the drawing would have no room, such as over the table of the pin map; the buttons say them too. */
void CircuitViews::showWords() {
    const bool isShown = m_isSplit || height() >= scaled(260);
    auto columns = m_offers.values();
    columns << m_edited << m_look << m_drawing;
    for (const auto &column : std::as_const(columns)) {
        column.name->setVisible(isShown);
        column.purpose->setVisible(isShown);
    }
}

void CircuitViews::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    showWords();
}
