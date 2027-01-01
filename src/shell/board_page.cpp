#include "board_page.h"

#include "board_paper.h"
#include "flow_layout.h"
#include "interface_scale.h"
#include "library_details.h"
#include "library_drag.h"
#include "schematic_paper.h"
#include "screen_part.h"

#include <QComboBox>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

const QString NO_OUTLINE = u"none"_s; ///< No sketch has this ID.

QToolButton *layerButton(const QString &words, const QString &tip, const QString &name) {
    auto *button = new QToolButton;
    button->setText(words);
    button->setToolTip(tip);
    button->setCheckable(true);
    button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    button->setFocusPolicy(Qt::StrongFocus);
    button->setObjectName(name);
    return button;
}

} // namespace

BoardPage::BoardPage(QWidget &view, bool needsWindow) : QFrame(&view), m_paper(new BoardPaper) {
    if (needsWindow) { // over a picture that the graphics card draws into the view's own window
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Window);
    setCursor(Qt::ArrowCursor);
    setAcceptDrops(true);
    m_paper->setObjectName(u"boardPaper"_s);

    m_message = new QWidget;
    m_message->setObjectName(u"boardMessage"_s);
    auto *row = new QHBoxLayout(m_message);
    setScaledMargins(*row, 8, 4, 110, 4); // The block with the count of what is unmade or unrouted stands in this corner, beside the buttons.
    m_words = new QLabel;
    m_words->setObjectName(u"boardWords"_s);
    m_words->setTextFormat(Qt::PlainText);
    m_words->setWordWrap(true);
    row->addWidget(m_words, 1);
    m_fixes = new QHBoxLayout;
    row->addLayout(m_fixes);
    m_message->hide();

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 0);
    auto *strip = makeStrip();
    m_views = new CircuitViews(m_paper, strip);
    m_views->addButton(m_solid);
    layout->addWidget(m_views, 1);
    layout->addWidget(m_message);
    setFocusProxy(m_paper);
    hide();
    connect(m_paper, &BoardPaper::layersChanged, this, &BoardPage::showLayers);
    view.installEventFilter(this);
    showLayers();
    showKind(false, tr("Circuit board"));
}

// trace: SCR-ELEC-02.E4, E16
QWidget *BoardPage::makeStrip() {
    auto *strip = new QWidget;
    auto *row = new FlowLayout(strip); // wide letters take two lines
    setScaledMargins(*row, 8, 4, 8, 4);
    setScaledSpacing(*row, 4);
    m_boards = new QComboBox;
    m_boards->setObjectName(u"boardList"_s);
    m_boards->setAccessibleName(tr("Board"));
    m_boards->hide();
    row->addWidget(m_boards);
    connect(m_boards, &QComboBox::activated, this, [this](int index) { emit boardChosen(m_boards->itemData(index).toString()); });

    auto *layers = m_layers = new QWidget;
    nameScreenPart(*layers, "SCR-ELEC-02.E4"_L1, tr("Layers"));
    auto *inner = new QHBoxLayout(layers);
    setScaledMargins(*inner, 0);
    setScaledSpacing(*inner, 4);
    m_top = layerButton(tr("Top copper"), tr("Draw on the top copper · X swaps the sides"), u"layerTop"_s);
    m_bottom = layerButton(tr("Bottom copper"), tr("Draw on the bottom copper · X swaps the sides"), u"layerBottom"_s);
    m_other = layerButton(tr("Other side"), tr("Show the copper of the other side too"), u"layerOther"_s);
    m_silk = layerButton(tr("Silkscreen"), tr("Show the outlines and names of the parts"), u"layerSilk"_s);
    m_drill = layerButton(tr("Drill"), tr("Show the holes"), u"layerDrill"_s);
    for (auto *button : {m_top, m_bottom, m_other, m_silk, m_drill})
        inner->addWidget(button);
    row->addWidget(layers);
    row->addWidget(m_links = makeLinks());
    row->addWidget(m_jumpers = makeJumpers());

    auto *whole = new QPushButton(tr("Fit"));
    whole->setObjectName(u"boardFit"_s);
    whole->setToolTip(tr("Show the whole board"));
    whole->setAutoDefault(false);
    row->addWidget(whole);
    row->addWidget(m_reference = makeReference());
    auto *solid = m_solid = new QPushButton;
    solid->setAutoDefault(false);

    connect(m_top, &QToolButton::clicked, this, [this] {
        if (m_paper->copperLayers() < 2)
            emit topMissing();
        m_paper->setTopActive(true);
        showLayers();
    });
    connect(m_bottom, &QToolButton::clicked, this, [this] {
        m_paper->setTopActive(false);
        showLayers();
    });
    connect(m_other, &QToolButton::clicked, this, [this](bool on) { m_paper->setShown(m_paper->isTopActive() ? BoardPaper::BottomCopper : BoardPaper::TopCopper, on); });
    connect(m_silk, &QToolButton::clicked, this, [this](bool on) { m_paper->setShown(BoardPaper::Silkscreen, on); });
    connect(m_drill, &QToolButton::clicked, this, [this](bool on) { m_paper->setShown(BoardPaper::Drill, on); });
    connect(whole, &QPushButton::clicked, m_paper, &BoardPaper::fit);
    connect(solid, &QPushButton::clicked, this, &BoardPage::solidWanted);
    return strip;
}

/** What is drawn over the board to look at, and is no part of it. */
// trace: SCR-ELEC-02.I10
QComboBox *BoardPage::makeReference() {
    auto *list = new QComboBox;
    nameScreenPart(*list, "SCR-ELEC-02.E21"_L1, tr("Show as reference"));
    list->setToolTip(tr("Show the outline of the case or a sketch over the board, as a dashed line. It is only to look at and is not exported"));
    list->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    list->setMinimumContentsLength(10);
    setScaledMinimumWidth(*list, 64); // it gives room to the buttons of the layers when letters are wide
    list->addItem(tr("Case outline"), QString());
    list->addItem(tr("No outline"), NO_OUTLINE);
    connect(list, &QComboBox::currentIndexChanged, this, [this, list] {
        m_paper->setCaseShown(list->currentData().toString() != NO_OUTLINE);
        emit referenceChanged();
    });
    return list;
}

QString BoardPage::reference() const {
    const auto chosen = m_reference->currentData().toString();
    return chosen == NO_OUTLINE ? QString() : chosen;
}

void BoardPage::showReferences(const QList<QPair<QString, QString>> &sketches) {
    const auto was = m_reference->currentData().toString();
    {
        const QSignalBlocker quiet(m_reference);
        while (m_reference->count() > 2)
            m_reference->removeItem(2);
        for (const auto &[id, name] : sketches)
            m_reference->addItem(tr("Case and %1").arg(name), id);
        m_reference->setCurrentIndex(std::max(0, m_reference->findData(was)));
    }
    if (m_reference->currentData().toString() != was) // the sketch is gone
        emit referenceChanged();
}

/** The tools of a board with holes, each shown on the boards that it works on, and the board turned over. */
// trace: SCR-ELEC-01.E12, E13
QWidget *BoardPage::makeLinks() {
    auto *links = new QWidget;
    nameScreenPart(*links, "SCR-ELEC-01.E12"_L1, tr("Tools to connect"));
    auto *row = new QHBoxLayout(links);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 4);
    m_wire = layerButton(tr("Wire"), tr("Draw a wire from hole to hole · W"), u"linkWire"_s);
    m_bridge = layerButton(tr("Bridge"), tr("Join two pads with solder, or part them again"), u"linkBridge"_s);
    m_cut = layerButton(tr("Cut strip"), tr("Cut the copper of a strip at a hole, or mend it again"), u"linkCut"_s);
    m_underside = layerButton(tr("Underside"), tr("Turn the board over, to solder and cut on its copper side"), {});
    nameScreenPart(*m_underside, "SCR-ELEC-01.E13"_L1, m_underside->text());
    const auto tool = [this](QToolButton *button, BoardPaper::Tool which) {
        connect(button, &QToolButton::clicked, this, [this, which](bool on) {
            emit toolWanted(on ? which : BoardPaper::Tool::Select);
            showLinks();
        });
    };
    tool(m_wire, BoardPaper::Tool::Wire);
    tool(m_bridge, BoardPaper::Tool::Bridge);
    tool(m_cut, BoardPaper::Tool::CutStrip);
    connect(m_underside, &QToolButton::clicked, m_paper, &BoardPaper::setUnderside);
    connect(m_paper, &BoardPaper::toolChanged, this, &BoardPage::showLinks);
    for (auto *button : {m_wire, m_bridge, m_cut, m_underside})
        row->addWidget(button);
    row->addWidget(makePromote());
    return links;
}

/** Turns what is selected into a jumper, or a jumper that is selected into a trace. */
// trace: SCR-ELEC-02.E14
QWidget *BoardPage::makeJumpers() {
    auto *jumpers = new QWidget;
    nameScreenPart(*jumpers, "SCR-ELEC-02.E14"_L1, tr("Jumpers"));
    auto *row = new QHBoxLayout(jumpers);
    setScaledMargins(*row, 0);
    auto *make = layerButton({}, {}, u"makeJumper"_s);
    make->setCheckable(false);
    row->addWidget(make);
    const auto isJumper = [this] { return !m_paper->jumper(m_paper->selected()).isEmpty(); };
    const auto showWords = [make, isJumper] {
        make->setText(isJumper() ? tr("Make trace") : tr("Make jumper"));
        make->setToolTip(isJumper() ? tr("Takes the jumper off and makes a trace instead, if there is room")
                                    : tr("Puts a wire on the parts side in place of the dashed line or trace that is selected · J"));
    };
    showWords();
    connect(m_paper, &BoardPaper::selectedChanged, this, showWords);
    connect(make, &QToolButton::clicked, this, [this, isJumper] {
        if (isJumper())
            emit traceWanted();
        else
            emit jumperWanted();
    });
    return jumpers;
}

// trace: SCR-ELEC-01.E10
QWidget *BoardPage::makePromote() {
    auto *promote = layerButton(tr("Promote"), tr("Turn this tested board into one to keep: milled copper, or a perfboard"), {});
    nameScreenPart(*promote, "SCR-ELEC-01.E10"_L1, promote->text());
    promote->setCheckable(false);
    auto *kinds = new QMenu(promote);
    kinds->setObjectName(u"promoteMenu"_s);
    kinds->addAction(tr("Milled board"), this, [this] { emit promoteWanted(u"milled"_s); });
    kinds->addAction(tr("Perfboard"), this, [this] { emit promoteWanted(u"perfboard"_s); });
    promote->setMenu(kinds);
    promote->setPopupMode(QToolButton::InstantPopup);
    return promote;
}

void BoardPage::showLinks() {
    const auto type = m_paper->board()[u"type"].toString();
    const bool isProto = m_paper->isProto();
    m_links->setVisible(isProto);
    m_jumpers->setVisible(!isProto && !m_paper->board().contains(u"link"));
    m_bridge->setVisible(type == "perfboard"_L1 || type == "buspattern"_L1);
    m_cut->setVisible(type == "stripboard"_L1);
    m_underside->setVisible(m_paper->board()[u"underside"].toBool());
    m_wire->setChecked(m_paper->tool() == BoardPaper::Tool::Wire);
    m_bridge->setChecked(m_paper->tool() == BoardPaper::Tool::Bridge);
    m_cut->setChecked(m_paper->tool() == BoardPaper::Tool::CutStrip);
    m_underside->setChecked(m_paper->isUnderside());
    if (isProto)
        m_paper->setAccessibleName(m_paper->isUnderside() ? tr("Underside (flipped on X)") : tr("Board with holes, seen from the top"));
}

/** The side that is drawn on cannot be hidden, as nobody would see what they draw. */
void BoardPage::showLayers() {
    const bool top = m_paper->isTopActive();
    m_top->setChecked(top);
    m_bottom->setChecked(!top);
    m_other->setVisible(m_paper->copperLayers() == 2);
    m_other->setChecked(m_paper->isShown(top ? BoardPaper::BottomCopper : BoardPaper::TopCopper));
    m_silk->setChecked(m_paper->isShown(BoardPaper::Silkscreen));
    m_drill->setChecked(m_paper->isShown(BoardPaper::Drill));
    showLinks();
}

void BoardPage::showPage(bool shown) {
    if (shown) {
        setGeometry(parentWidget()->rect());
        show();
        raise();
    } else {
        m_paper->giveUp();
        say({});
        hide();
    }
}

void BoardPage::showBoards(const QList<QPair<QString, QString>> &boards, const QString &open) {
    const QSignalBlocker quiet(m_boards);
    m_boards->clear();
    for (const auto &[id, name] : boards)
        m_boards->addItem(name, id);
    m_boards->setCurrentIndex(m_boards->findData(open));
    m_boards->setVisible(boards.size() > 1);
    showLinks();
}

// trace: R-ELEC-014.C1
void BoardPage::showViews(const QList<CircuitViews::Pane> &panes) {
    m_views->arrange(panes);
    QWidget *shown = nullptr;
    for (const auto &pane : panes) {
        if (pane.shows == CircuitViews::Shows::Edited) {
            setFocusProxy(m_paper);
            showKind(m_isProto, m_kind);
            return;
        }
        if (pane.shows == CircuitViews::Shows::Drawing)
            shown = &m_views->schematic();
    }
    setFocusProxy(shown); // none for the words about a board that is missing, which has a button
    if (!panes.isEmpty())
        nameAs(panes.first().view, CircuitViews::nameOf(panes.first().view));
}

/** Names the page and the button that leaves it for what is shown. */
void BoardPage::nameAs(CircuitView view, const QString &name) {
    const auto screen = view == CircuitView::Board ? "SCR-ELEC-02"_L1 : view == CircuitView::Breadboard ? "SCR-ELEC-01"_L1 : "SCR-ELEC-03"_L1;
    nameScreenPart(*this, screen, name);
    const bool isSolid = view == CircuitView::Board; // which has a body in 3D
    const auto words = isSolid ? tr("Board to 3D") : tr("Back to 3D");
    if (view == CircuitView::Schematic) {
        m_solid->setObjectName(u"leaveSchematic"_s);
        m_solid->setAccessibleName(words);
    } else {
        nameScreenPart(*m_solid, view == CircuitView::Breadboard ? "SCR-ELEC-01.E16"_L1 : "SCR-ELEC-02.E16"_L1, words);
    }
    m_solid->setText(words);
    m_solid->setToolTip(isSolid ? tr("Show the board as a solid with its parts") : tr("Go back to the model. The board stays in the model tree"));
}

void BoardPage::showKind(bool isProto, const QString &name) {
    m_isProto = isProto;
    m_kind = name;
    nameAs(isProto ? CircuitView::Breadboard : CircuitView::Board, name);
    m_paper->setObjectName(isProto ? u"SCR-ELEC-01.E2"_s : u"boardPaper"_s);
    m_paper->setAccessibleName(isProto ? tr("Board with holes, seen from the top") : tr("Board, seen from the top"));
    m_layers->setVisible(!isProto);
    m_reference->setVisible(!isProto);
}

QString BoardPage::said() const { return m_message->isHidden() ? QString() : m_words->text(); }

// trace: UXR-ELEC-003.C1, C2
void BoardPage::say(const QString &words, const QList<BoardFix> &fixes) {
    const bool isNew = words != m_words->text() || m_message->isHidden();
    m_words->setText(words);
    while (auto *item = m_fixes->takeAt(0)) {
        item->widget()->hide();
        item->widget()->deleteLater(); // this may be its own click
        delete item;
    }
    for (const auto &fix : fixes) {
        auto *button = new QPushButton(fix.label);
        button->setObjectName(u"boardFix%1"_s.arg(m_fixes->count() + 1));
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, fix.run);
        m_fixes->addWidget(button);
    }
    m_message->setVisible(!words.isEmpty());
    if (isNew && !words.isEmpty())
        m_paper->say(words);
}

// trace: SCR-ELEC-02.I2
void BoardPage::dragEnterEvent(QDragEnterEvent *event) {
    const auto insertion = LibraryDrag::insertionIn(*event->mimeData());
    if (!m_paper->isVisibleTo(this) || insertion.part.isEmpty() || !event->possibleActions().testFlag(Qt::CopyAction))
        return;
    event->setDropAction(Qt::CopyAction);
    event->accept();
    emit carried(insertion);
    m_paper->carryTo(m_paper->mapFrom(this, event->position()));
}

void BoardPage::dragMoveEvent(QDragMoveEvent *event) {
    if (!m_paper->isHolding())
        return;
    event->setDropAction(Qt::CopyAction);
    event->accept();
    m_paper->carryTo(m_paper->mapFrom(this, event->position()));
}

void BoardPage::dragLeaveEvent(QDragLeaveEvent *) { m_paper->giveUp(); }

void BoardPage::dropEvent(QDropEvent *event) {
    if (!m_paper->isHolding())
        return;
    event->setDropAction(Qt::CopyAction);
    event->accept();
    m_paper->carryTo(m_paper->mapFrom(this, event->position()));
    m_paper->putDown();
}

bool BoardPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize && !isHidden())
        setGeometry(parentWidget()->rect());
    return QFrame::eventFilter(watched, event);
}
