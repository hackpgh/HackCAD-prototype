#include "board_panel.h"

#include "board_mill_box.h"
#include "board_paper.h"
#include "board_rules_fields.h"
#include "board_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "jumper_fields.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "proto_fields.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"
#include "wire_fields.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr double THICKNESS = 1.6;     ///< R-ELEC-008.C1.
constexpr double WIDTH = 100, HEIGHT = 60, CORNER = 3; ///< What a new board starts with; our own values.

/** Shows a length only when it is another one, so that a field in which somebody types keeps its text while the board is read again. */
void putInto(LengthField &field, double length) {
    if (field.length() != length || !field.problem().isEmpty())
        field.setLength(length);
}

QPushButton *button(const QString &name, const QString &words) {
    auto *made = new QPushButton(words);
    made->setObjectName(name);
    made->setAutoDefault(false);
    return made;
}

/** An entry of a list of the board, by its ID or its part. */
QJsonObject entryOf(const QJsonObject &board, QStringView list, QStringView key, const QString &id) {
    const auto entries = board[list].toArray();
    for (const auto &one : entries)
        if (const auto entry = one.toObject(); entry[key].toString() == id)
            return entry;
    return {};
}

/** The close hole for an M3 screw in the table of screw holes (R-MACH-005): the usual mounting hole of a board; 0 without a table. */
double mountingHole(const Project &project) {
    const auto text = project.query(u"hole_sizes"_s);
    const auto sizes = QJsonDocument::fromJson(text.value_or(QByteArray())).object()["sizes"_L1].toArray();
    const auto size = std::ranges::find_if(sizes, [](const auto &one) { return one["id"_L1] == "M3"_L1; });
    return size == sizes.end() ? 0 : (*size)["close"_L1]["diameter"_L1].toDouble();
}

} // namespace

BoardPanel::BoardPanel(Project &project) : m_project(project) {
    setObjectName(u"boardPanel"_s);
    setAccessibleName(tr("Circuit board"));
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget;
    auto *rows = operation_panel::panelLayout(*fields);
    m_rules = new BoardRulesFields(project);
    m_proto = new ProtoFields;
    m_proto->hide();
    m_wires = new WireFields;
    m_wires->hide();
    m_part = makePart();
    m_hole = makeHole();
    m_route = makeRoute();
    m_jumper = new JumperFields(project);
    m_size = makeSize();
    m_milling = new BoardMillBox;
    m_checkBox = makeCheck();
    m_unplacedBox = makeUnplaced();
    m_heightsBox = makeHeights();
    m_kicad = makeKicad();
    // What is selected comes first, as it is what somebody just clicked.
    for (auto *part : {m_heightsBox, m_kicad, m_part, m_hole, static_cast<QWidget *>(m_jumper), m_route, m_unplacedBox, static_cast<QWidget *>(m_wires), static_cast<QWidget *>(m_proto), m_size, static_cast<QWidget *>(m_rules), m_checkBox})
        rows->addWidget(part);
    rows->addStretch();
    operation_panel::addScrolled(*layout, fields);
    const auto foot = operation_panel::addOkCancel(*layout, "board"_L1);
    m_buttons = foot.row;
    connect(foot.ok, &QPushButton::clicked, this, &BoardPanel::okWanted);
    connect(foot.cancel, &QPushButton::clicked, this, &BoardPanel::cancelWanted);
    connect(m_proto, &ProtoFields::commandWanted, this, &BoardPanel::commandWanted);
    connect(m_wires, &WireFields::commandWanted, this, &BoardPanel::commandWanted);
    connect(m_jumper, &JumperFields::commandWanted, this, &BoardPanel::commandWanted);
    connect(m_jumper, &JumperFields::traceWanted, this, &BoardPanel::traceWanted);
    connect(m_jumper, &JumperFields::partWanted, this, &BoardPanel::jumperPartWanted);
    connect(m_wires, &WireFields::nextWanted, this, &BoardPanel::nextWanted);
    connect(m_wires, &WireFields::styleWanted, this, &BoardPanel::styleWanted);
    connect(m_rules, &BoardRulesFields::rulesWanted, this, [this](const QJsonObject &args) { emit commandWanted(u"set_board_rules"_s, args); });
}

LengthField *BoardPanel::field(const QString &name, const QString &spoken) {
    auto *made = new LengthField(m_project);
    made->setObjectName(name);
    made->setAccessibleName(spoken);
    return made;
}

// trace: R-ELEC-008.C1, C2, C9
QWidget *BoardPanel::makeSize() {
    auto *box = new QWidget;
    nameScreenPart(*box, "SCR-ELEC-02.E2"_L1, tr("Outline"));
    auto *layout = operation_panel::panelLayout(*box);
    m_sizeHeading = operation_panel::headingOf(tr("Board"));
    layout->addWidget(m_sizeHeading);
    auto *fields = new QWidget;
    auto *form = operation_panel::formOf(*fields);
    layout->addWidget(fields);
    m_outline = new QComboBox;
    m_outline->setObjectName(u"boardOutline"_s);
    operation_panel::mayBeNarrow(*m_outline);
    m_width = field(u"boardWidth"_s, tr("Width of the board"));
    m_height = field(u"boardHeight"_s, tr("Height of the board"));
    m_corner = field(u"boardCorner"_s, tr("Corner radius of the board"));
    m_thickness = field(u"boardThickness"_s, tr("Thickness of the board"));
    m_copper = new QComboBox;
    m_copper->setObjectName(u"boardCopper"_s);
    operation_panel::mayBeNarrow(*m_copper);
    m_copper->addItem(tr("1 (single-sided)"), 1);
    m_copper->addItem(tr("2 (double-sided)"), 2);
    form->addRow(tr("Outline"), m_outline);
    form->addRow(tr("Width"), m_width);
    form->addRow(tr("Height"), m_height);
    form->addRow(tr("Corner radius"), m_corner);
    operation_panel::addNamedRow(*form, tr("Copper layers"), m_copper, m_copper, "SCR-ELEC-02.E3"_L1);
    form->addRow(tr("Thickness"), m_thickness);

    auto *buttons = new QHBoxLayout;
    m_addHole = button(u"boardAddHole"_s, tr("Add hole"));
    m_addArea = button(u"boardAddArea"_s, tr("Keep-out area"));
    m_addArea->setToolTip(tr("Drag an area that stays free of traces, vias and pads"));
    buttons->addWidget(m_addHole);
    buttons->addWidget(m_addArea);
    layout->addLayout(buttons);
    connect(m_addHole, &QPushButton::clicked, this, &BoardPanel::holeWanted);
    connect(m_addArea, &QPushButton::clicked, this, &BoardPanel::areaWanted);

    for (const auto &[one, key] : {std::pair{m_width, u"width"_s}, {m_height, u"height"_s}, {m_corner, u"corner"_s}, {m_thickness, u"thickness"_s}}) {
        connect(one, &LengthField::lengthChanged, this, [this, key](double length) { sizeChanged(key, length); });
        connect(one, &QLineEdit::returnPressed, this, [this] {
            if (m_isNew)
                emit okWanted();
        }, Qt::QueuedConnection);
    }
    connect(m_width, &QLineEdit::textEdited, this, [this] { m_widthTyped = true; });
    connect(m_height, &QLineEdit::textEdited, this, [this] { m_heightTyped = true; });
    connect(m_copper, &QComboBox::activated, this, [this] {
        if (!m_isNew)
            emit commandWanted(u"set_board"_s, {{u"copper"_s, m_copper->currentData().toInt()}});
    });
    connect(m_outline, &QComboBox::activated, this, [this] {
        const auto sketch = m_outline->currentData().toString();
        if (m_isNew)
            emit newSizeChanged();
        else
            emit commandWanted(u"set_board"_s, {{u"sketch"_s, sketch.isEmpty() ? QJsonValue() : QJsonValue(sketch)}});
        for (auto *one : {m_width, m_height, m_corner})
            one->setEnabled(sketch.isEmpty());
    });
    return box;
}

void BoardPanel::sizeChanged(const QString &key, double length) {
    if (m_isNew)
        emit newSizeChanged();
    else
        emit commandWanted(u"set_board"_s, {{key, length}});
}

void BoardPanel::fillSketches(const QList<QPair<QString, QString>> &sketches, const QString &chosen) {
    m_outline->clear();
    m_outline->addItem(tr("Rectangle"), QString());
    for (const auto &[id, name] : sketches)
        m_outline->addItem(name, id);
    m_outline->setCurrentIndex(std::max(0, m_outline->findData(chosen)));
    for (auto *one : {m_width, m_height, m_corner})
        one->setEnabled(chosen.isEmpty());
}

void BoardPanel::beginNew(const QList<QPair<QString, QString>> &sketches) {
    m_isNew = true;
    m_board = {};
    m_selected.clear();
    m_widthTyped = m_heightTyped = false;
    fillSketches(sketches, {});
    m_width->setLength(WIDTH);
    m_height->setLength(HEIGHT);
    m_corner->setLength(CORNER);
    m_thickness->setLength(THICKNESS);
    m_copper->setCurrentIndex(m_copper->findData(2));
    m_size->show();
    m_sizeHeading->hide(); // the panel has the name of the tool already
    m_buttons->show();
    m_addHole->hide();
    m_addArea->hide();
    for (auto *part : {m_heightsBox, m_part, m_hole, static_cast<QWidget *>(m_jumper), m_route, m_unplacedBox, static_cast<QWidget *>(m_wires), static_cast<QWidget *>(m_proto), static_cast<QWidget *>(m_rules), m_checkBox, m_kicad})
        part->hide();
}

void BoardPanel::setDragged(double width, double height) {
    if (!m_widthTyped)
        m_width->setLength(width);
    if (!m_heightTyped)
        m_height->setLength(height);
}

void BoardPanel::typeWidth(const QString &digit) {
    m_width->setFocus(Qt::ShortcutFocusReason);
    m_width->setText(digit);
    m_widthTyped = true;
}

double BoardPanel::holeDiameter() const { return m_holeDiameter ? *m_holeDiameter : mountingHole(m_project); }

QJsonObject BoardPanel::newBoard() const {
    for (auto *one : {m_width, m_height, m_corner, m_thickness}) {
        one->read();
        if (!one->problem().isEmpty())
            return {};
    }
    QJsonObject board{{u"copper"_s, m_copper->currentData().toInt()}, {u"thickness"_s, m_thickness->length()}};
    if (const auto sketch = m_outline->currentData().toString(); !sketch.isEmpty()) {
        board[u"sketch"_s] = sketch;
        return board;
    }
    board[u"width"_s] = m_width->length();
    board[u"height"_s] = m_height->length();
    board[u"corner"_s] = m_corner->length();
    return board;
}

// trace: R-ELEC-008.C3, C5
QWidget *BoardPanel::makePart() {
    auto *box = new QWidget;
    nameScreenPart(*box, "SCR-ELEC-02.E5"_L1, tr("Selected part"));
    auto *layout = operation_panel::panelLayout(*box);
    m_partName = operation_panel::headingOf({});
    m_partName->setObjectName(u"partName"_s);
    layout->addWidget(m_partName);
    auto *fields = new QWidget;
    auto *form = operation_panel::formOf(*fields);
    layout->addWidget(fields);
    m_x = field(u"partX"_s, tr("X from the middle of the board"));
    m_y = field(u"partY"_s, tr("Y from the middle of the board"));
    m_rotation = new QDoubleSpinBox;
    m_rotation->setObjectName(u"partRotation"_s);
    m_rotation->setRange(-360, 360);
    m_rotation->setDecimals(1);
    m_rotation->setSingleStep(90);
    m_rotation->setSuffix(u"°"_s);
    m_rotation->setKeyboardTracking(false);
    m_side = new QComboBox;
    m_side->setObjectName(u"partSide"_s);
    m_side->addItem(tr("Top"), u"top"_s);
    m_side->addItem(tr("Bottom"), u"bottom"_s);
    m_partHeight = field(u"partHeight"_s, tr("Height above the board"));
    form->addRow(tr("X"), m_x);
    form->addRow(tr("Y"), m_y);
    form->addRow(tr("Rotation"), m_rotation);
    form->addRow(tr("Side"), m_side);
    form->addRow(tr("Height"), m_partHeight);
    auto *off = button(u"partOff"_s, tr("Take off the board"));
    layout->addWidget(off);
    const auto place = [this](const QString &key, const QJsonValue &value) { emit commandWanted(u"place_on_board"_s, {{u"part"_s, m_selected}, {key, value}}); };
    connect(m_x, &LengthField::lengthChanged, this, [place](double x) { place(u"x"_s, x); });
    connect(m_y, &LengthField::lengthChanged, this, [place](double y) { place(u"y"_s, y); });
    connect(m_partHeight, &LengthField::lengthChanged, this, [place](double height) { place(u"height"_s, height); });
    connect(m_rotation, &QDoubleSpinBox::valueChanged, this, [place](double turn) { place(u"rotation"_s, turn); });
    connect(m_side, &QComboBox::activated, this, [this, place] { place(u"side"_s, m_side->currentData().toString()); });
    connect(off, &QPushButton::clicked, this, [this] { emit commandWanted(u"take_off_board"_s, {{u"part"_s, m_selected}}); });
    return box;
}

QWidget *BoardPanel::makeHole() {
    auto *box = new QWidget;
    auto *layout = operation_panel::panelLayout(*box);
    layout->addWidget(operation_panel::headingOf(tr("Mounting hole")));
    auto *fields = new QWidget;
    auto *form = operation_panel::formOf(*fields);
    layout->addWidget(fields);
    m_holeX = field(u"holeX"_s, tr("X from the middle of the board"));
    m_holeY = field(u"holeY"_s, tr("Y from the middle of the board"));
    m_diameter = field(u"holeDiameter"_s, tr("Diameter of the hole"));
    form->addRow(tr("X"), m_holeX);
    form->addRow(tr("Y"), m_holeY);
    form->addRow(tr("Diameter"), m_diameter);
    m_deleteHole = button(u"holeDelete"_s, tr("Delete hole"));
    layout->addWidget(m_deleteHole);
    const auto change = [this](const QString &key, double value) { emit commandWanted(u"change_board_hole"_s, {{u"hole"_s, m_selected}, {key, value}}); };
    connect(m_holeX, &LengthField::lengthChanged, this, [change](double x) { change(u"x"_s, x); });
    connect(m_holeY, &LengthField::lengthChanged, this, [change](double y) { change(u"y"_s, y); });
    connect(m_diameter, &LengthField::lengthChanged, this, [this, change](double diameter) {
        m_holeDiameter = diameter;
        change(u"diameter"_s, diameter);
    });
    connect(m_deleteHole, &QPushButton::clicked, this, [this] { emit commandWanted(u"delete_board_items"_s, {{u"items"_s, QJsonArray{m_selected}}}); });
    return box;
}

// trace: R-ELEC-010.C2, C3, R-ELEC-012.C8
QWidget *BoardPanel::makeRoute() {
    auto *box = new QWidget;
    nameScreenPart(*box, "SCR-ELEC-02.E7"_L1, tr("Route"));
    auto *layout = operation_panel::panelLayout(*box);
    m_net = operation_panel::headingOf({});
    m_net->setObjectName(u"traceNet"_s);
    layout->addWidget(m_net);
    auto *fields = new QWidget;
    m_routeForm = operation_panel::formOf(*fields);
    layout->addWidget(fields);
    m_traceWidth = field(u"traceWidth"_s, tr("Width of the trace"));
    m_traceLayer = new QComboBox;
    m_traceLayer->setObjectName(u"traceLayer"_s);
    m_traceLayer->addItem(tr("Top copper"), u"top"_s);
    m_traceLayer->addItem(tr("Bottom copper"), u"bottom"_s);
    operation_panel::mayBeNarrow(*m_traceLayer);
    m_routeForm->addRow(tr("Width"), m_traceWidth);
    m_routeForm->addRow(tr("Layer"), m_traceLayer);
    auto *buttons = new QHBoxLayout;
    m_via = button(u"traceVia"_s, tr("Via"));
    m_via->setToolTip(tr("Go on on the other side of the board (V)"));
    m_lock = button(u"traceLock"_s, tr("Lock"));
    m_lock->setCheckable(true);
    m_lock->setToolTip(tr("Nothing but you moves a locked trace"));
    m_remove = button(u"traceDelete"_s, tr("Delete"));
    m_assist = button(u"routeAssist"_s, {});
    for (auto *one : {m_assist, m_via, m_lock, m_remove})
        buttons->addWidget(one);
    layout->addLayout(buttons);
    connect(m_traceWidth, &LengthField::lengthChanged, this, [this](double width) {
        if (m_selected.startsWith("trace-"_L1)) {
            emit commandWanted(u"change_trace"_s, {{u"trace"_s, m_selected}, {u"width"_s, width}});
            return;
        }
        m_routeWidth = width;
        emit routeWidthChanged();
    });
    connect(m_traceLayer, &QComboBox::activated, this,
            [this] { emit commandWanted(u"change_trace"_s, {{u"trace"_s, m_selected}, {u"layer"_s, m_traceLayer->currentData().toString()}}); });
    connect(m_lock, &QPushButton::clicked, this,
            [this](bool locked) { emit commandWanted(u"lock_traces"_s, {{u"traces"_s, QJsonArray{m_selected}}, {u"locked"_s, locked}}); });
    connect(m_remove, &QPushButton::clicked, this, [this] { emit commandWanted(u"delete_board_items"_s, {{u"items"_s, QJsonArray{m_selected}}}); });
    connect(m_via, &QPushButton::clicked, this, &BoardPanel::viaWanted);
    connect(m_assist, &QPushButton::clicked, this, [this] {
        if (m_searching)
            emit stopWanted();
        else
            emit assistWanted(m_assistNet);
    });
    return box;
}

// trace: R-ELEC-010.C6, C7
QWidget *BoardPanel::makeCheck() {
    auto *box = new QWidget;
    auto *layout = operation_panel::panelLayout(*box);
    m_connections = new QLabel;
    m_connections->setObjectName(u"boardConnections"_s);
    m_connectionsRow = new QWidget;
    auto *row = operation_panel::formOf(*m_connectionsRow);
    row->addRow(tr("Connections made"), m_connections);
    nameScreenPart(*m_connectionsRow, "SCR-ELEC-02.E19"_L1, tr("Connections made"));
    layout->addWidget(m_connectionsRow);
    auto *check = button(u"boardCheck"_s, tr("Design check"));
    m_tidy = button(u"boardTidy"_s, {});
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(check);
    buttons->addWidget(m_tidy);
    layout->addLayout(buttons);
    auto *result = new QWidget;
    nameScreenPart(*result, "SCR-ELEC-02.E8"_L1, tr("Result of the design check"));
    auto *results = operation_panel::panelLayout(*result);
    m_result = operation_panel::headingOf({});
    m_result->setObjectName(u"checkResult"_s);
    m_findings = operation_panel::rowList(u"checkFindings"_s, tr("What the design check found"));
    results->addWidget(m_result);
    results->addWidget(m_findings);
    m_elsewhere = new WrappedLabel;
    m_elsewhere->setObjectName(u"checkElsewhere"_s);
    m_elsewhere->showText(tr("This looked only at the board. For emergency stops, batteries, cables and the modules in the model, close the board and click Design check again."));
    m_elsewhere->hide();
    results->addWidget(m_elsewhere);
    layout->addWidget(result);
    m_result->hide();
    m_findings->hide();
    layout->addWidget(m_milling);
    connect(check, &QPushButton::clicked, this, &BoardPanel::checkWanted);
    connect(m_tidy, &QPushButton::clicked, this, [this] {
        if (m_searching)
            emit stopWanted();
        else
            emit assistWanted({});
    });
    const auto choose = [this](const QListWidgetItem *item) { emit rowChosen(item->data(Qt::UserRole).toJsonObject()); };
    connect(m_findings, &QListWidget::itemClicked, this, choose);
    connect(m_findings, &QListWidget::itemActivated, this, choose);
    return box;
}

QWidget *BoardPanel::makeUnplaced() {
    auto *box = new QWidget;
    auto *layout = operation_panel::panelLayout(*box);
    layout->addWidget(operation_panel::headingOf(tr("Not on the board yet")));
    m_unplaced = operation_panel::rowList(u"boardUnplaced"_s, tr("Parts that are not on the board yet"));
    showsWordsFrom(*m_unplaced, WordsFrom::data); // as the library calls the parts
    layout->addWidget(m_unplaced);
    const auto choose = [this](const QListWidgetItem *item) { emit placeWanted(item->data(Qt::UserRole).toString()); };
    connect(m_unplaced, &QListWidget::itemClicked, this, choose);
    connect(m_unplaced, &QListWidget::itemActivated, this, choose);
    return box;
}

QWidget *BoardPanel::makeHeights() {
    auto *box = new QWidget;
    box->setObjectName(u"boardHeights"_s);
    box->setAccessibleName(tr("Parts without a height"));
    auto *layout = operation_panel::panelLayout(*box);
    m_heightsWords = new QLabel;
    m_heightsWords->setObjectName(u"heightsWords"_s);
    m_heightsWords->setWordWrap(true);
    layout->addWidget(m_heightsWords);
    auto *fields = new QWidget;
    m_heightsForm = operation_panel::formOf(*fields);
    layout->addWidget(fields);
    box->hide();
    return box;
}

// trace: R-ELEC-013.C4, SCR-ELEC-02.E20
QWidget *BoardPanel::makeKicad() {
    auto *box = new QWidget;
    nameScreenPart(*box, "SCR-ELEC-02.E20"_L1, tr("A large board"));
    auto *layout = operation_panel::panelLayout(*box);
    m_kicadWords = new WrappedLabel;
    m_kicadWords->setObjectName(u"kicadWords"_s);
    layout->addWidget(m_kicadWords);
    auto *link = button(u"boardLinkKicad"_s, tr("Link a KiCad file"));
    auto *stay = button(u"boardStayHere"_s, tr("Not now"));
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(link);
    buttons->addWidget(stay);
    layout->addLayout(buttons);
    connect(link, &QPushButton::clicked, this, &BoardPanel::linkWanted);
    connect(stay, &QPushButton::clicked, this, [this] { emit commandWanted(u"decline_kicad"_s, {}); });
    return box;
}

void BoardPanel::showBoard(const QJsonObject &board, const QString &selected, const QList<QPair<QString, QString>> &sketches) {
    m_isNew = false;
    m_board = board;
    const bool isOther = std::exchange(m_selected, selected) != selected;
    m_buttons->hide();
    const bool isProto = board.contains(u"joined");
    m_proto->setVisible(isProto);
    m_wires->setVisible(isProto);
    m_size->setVisible(!isProto);
    m_unplacedBox->setObjectName(QString());
    if (isProto) {
        nameScreenPart(*m_unplacedBox, "SCR-ELEC-01.E7"_L1, tr("Parts to place"));
        for (auto *part : {m_heightsBox, m_part, m_hole, static_cast<QWidget *>(m_jumper), m_route, static_cast<QWidget *>(m_rules), m_checkBox, m_kicad})
            part->hide();
        m_proto->showBoard(board, selected);
        showUnplaced();
        const auto wires = board[u"wires"].toArray();
        const auto wire = std::ranges::find_if(wires, [&selected](const auto &one) { return BoardPaper::wireId(one.toObject()) == selected; });
        m_wires->showBoard(board, wire == wires.end() ? QJsonObject() : wire->toObject());
        if (isOther && !selected.isEmpty())
            reveal(wire == wires.end() ? static_cast<QWidget *>(m_proto) : m_wires);
        return;
    }
    m_sizeHeading->show();
    m_addHole->show();
    m_addArea->show();
    fillSketches(sketches, board[u"sketch"].toString());
    putInto(*m_width, board[u"width"].toDouble());
    putInto(*m_height, board[u"height"].toDouble());
    putInto(*m_corner, board[u"corner"].toDouble());
    putInto(*m_thickness, board[u"thickness"].toDouble());
    m_copper->setCurrentIndex(m_copper->findData(board[u"copper"].toInt(2)));
    m_rules->showRules(board[u"rules"].toObject());
    const int total = board[u"connections"].toInt(), open = board[u"open"].toInt();
    m_connectionsRow->setVisible(total > 0);
    m_connections->setText(tr("%1 / %2").arg(total - open).arg(total));
    showParts();
    if (isOther && !selected.isEmpty())
        reveal(!m_part->isHidden() ? m_part : !m_hole->isHidden() ? m_hole : !m_jumper->isHidden() ? m_jumper : m_route);
}

void BoardPanel::showMissing(const QJsonArray &leftOut) { m_proto->showMissing(leftOut); }

void BoardPanel::showParts() {
    showSelected();
    showRoute();
    showUnplaced();
    showHeights();
    showTidy();
    showKicad();
    m_rules->setVisible(!m_onlyHeights);
    m_checkBox->setVisible(!m_onlyHeights);
}

void BoardPanel::showOnlyHeights(bool only) {
    m_onlyHeights = only;
    if (!m_isNew && m_proto->isHidden())
        showParts();
}

void BoardPanel::setRouting(bool routing) {
    m_isRouting = routing;
    if (!m_isNew)
        showRoute();
}

void BoardPanel::setAsksHeights(bool asks) {
    m_asksHeights = asks;
    showHeights();
}

void BoardPanel::showSelected() {
    const auto jumper = entryOf(m_board, u"jumpers", u"id", m_selected);
    m_jumper->showJumper(m_onlyHeights ? QJsonObject() : jumper);
    const auto part = entryOf(m_board, u"parts", u"part", m_selected), hole = entryOf(m_board, u"holes", u"id", m_selected);
    m_part->setVisible(!part.isEmpty() && !m_onlyHeights);
    m_hole->setVisible(!hole.isEmpty() && !m_onlyHeights);
    m_size->setVisible(part.isEmpty() && hole.isEmpty() && jumper.isEmpty() && !m_onlyHeights);
    if (!part.isEmpty()) {
        m_partName->setText(u"%1 %2"_s.arg(m_selected, part[u"name"].toString()).trimmed());
        putInto(*m_x, part[u"x"].toDouble());
        putInto(*m_y, part[u"y"].toDouble());
        const QSignalBlocker quiet(m_rotation);
        m_rotation->setValue(part[u"rotation"].toDouble());
        m_side->setCurrentIndex(m_side->findData(part[u"side"].toString()));
        const auto height = part[u"height"];
        if (!height.isNull()) {
            putInto(*m_partHeight, height.toDouble());
        } else if (!m_partHeight->hasFocus()) {
            m_partHeight->setLength(0);
            m_partHeight->clear();
        }
        m_partHeight->setPlaceholderText(tr("not known"));
    }
    if (!hole.isEmpty()) {
        putInto(*m_holeX, hole[u"x"].toDouble());
        putInto(*m_holeY, hole[u"y"].toDouble());
        putInto(*m_diameter, hole[u"diameter"].toDouble());
    }
}

void BoardPanel::showRoute() {
    const auto trace = entryOf(m_board, u"traces", u"id", m_selected), via = entryOf(m_board, u"vias", u"id", m_selected);
    const auto &item = trace.isEmpty() ? via : trace;
    const bool isArea = !entryOf(m_board, u"keep_outs", u"id", m_selected).isEmpty();
    const bool isRouting = m_isRouting && item.isEmpty() && !isArea;
    const bool isNet = item.isEmpty() && !isArea && !isRouting && m_jumper->isHidden() && !m_litNet.isEmpty();
    m_route->setVisible((!item.isEmpty() || isArea || isRouting || isNet) && !m_onlyHeights);
    m_net->setText(isArea            ? tr("Keep-out area")
                   : isRouting       ? tr("New traces")
                   : isNet           ? tr("Net · %1").arg(m_litName)
                   : trace.isEmpty() ? tr("Via · %1").arg(via[u"shown"].toString())
                                     : tr("Trace · %1").arg(trace[u"shown"].toString()));
    m_routeForm->setRowVisible(m_traceWidth, isRouting || !trace.isEmpty());
    m_routeForm->setRowVisible(m_traceLayer, !trace.isEmpty() && m_board[u"copper"].toInt() == 2);
    m_via->setVisible(isRouting);
    m_lock->setVisible(!item.isEmpty());
    m_remove->setVisible(!isRouting && !isNet);
    m_assist->setVisible(!isRouting && !isArea);
    m_assistNet = item.isEmpty() ? m_litNet : item[u"net"].toString();
    showAssist();
    if (isRouting)
        putInto(*m_traceWidth, m_routeWidth > 0 ? m_routeWidth : m_board[u"rules"][u"width"].toDouble());
    else if (!trace.isEmpty())
        putInto(*m_traceWidth, trace[u"width"].toDouble());
    m_traceLayer->setCurrentIndex(m_traceLayer->findData(trace[u"layer"].toString()));
    m_lock->setChecked(item[u"locked"].toBool());
    m_lock->setText(m_lock->isChecked() ? tr("Unlock") : tr("Lock"));
}

/** Whether there is something for route assist to do for this net; if not, the tooltip says why. */
// trace: UXR-ELEC-003.C3
void BoardPanel::showAssist() {
    const auto wires = m_board[u"airwires"].toArray();
    int open = 0, ready = 0;
    for (const auto &wire : wires)
        if (wire[u"net"].toString() == m_assistNet) {
            ++open;
            ready += wire[u"start"].isArray() && wire[u"end"].isArray() ? 1 : 0;
        }
    const bool isStop = m_searching && !m_searching->isEmpty();
    m_assist->setText(isStop ? tr("Stop") : tr("Assist"));
    m_assist->setEnabled(isStop || (!m_searching && ready > 0));
    m_assist->setToolTip(isStop      ? tr("Stop looking; the board stays as it is")
                         : ready > 0 ? tr("Finds a way for the open connections of this net. Traces that are not locked make room")
                         : open > 0  ? tr("Put the other parts of this net on the board first")
                                     : tr("Every connection of this net is made"));
}

// trace: SCR-ELEC-02.I6
void BoardPanel::showTidy() {
    const auto traces = m_board[u"traces"].toArray();
    const bool has = std::ranges::any_of(traces, [](const auto &one) { return !one[u"locked"].toBool(); });
    const bool isStop = m_searching && m_searching->isEmpty();
    m_tidy->setText(isStop ? tr("Stop") : tr("Tidy routing"));
    m_tidy->setEnabled(isStop || (!m_searching && has));
    m_tidy->setToolTip(isStop             ? tr("Stop looking; the board stays as it is")
                       : has              ? tr("Draws all traces that are not locked again, if that makes them shorter")
                       : traces.isEmpty() ? tr("There are no traces yet")
                                          : tr("Every trace is locked. Unlock those that may move"));
}

void BoardPanel::showKicad() {
    const int count = m_board[u"too_many"].toInt();
    m_kicad->setVisible(count > 0 && !m_onlyHeights);
    m_kicadWords->showText(tr("This board has %1 connections. KiCad is a better tool for it.").arg(count));
}

void BoardPanel::showLitNet(const QString &net, const QString &shown) {
    if (std::exchange(m_litNet, net) == net && m_litName == shown)
        return;
    m_litName = shown;
    if (!m_isNew && m_proto->isHidden())
        showRoute();
}

void BoardPanel::setSearching(const std::optional<QString> &net) {
    m_searching = net;
    showAssist();
    showTidy();
}

void BoardPanel::showUnplaced() {
    const auto parts = m_board[u"unplaced"].toArray();
    m_unplacedBox->setVisible(!parts.isEmpty() && !m_onlyHeights);
    m_unplaced->clear();
    for (const auto &one : parts) {
        const auto part = one.toObject();
        const auto name = u"%1 %2"_s.arg(part[u"part"].toString(), part[u"name"].toString()).trimmed();
        const bool has = part[u"footprint"].toBool();
        auto *item = new QListWidgetItem(has ? name : tr("%1 (no footprint)").arg(name), m_unplaced);
        item->setData(Qt::UserRole, part[u"part"].toString());
        if (!has)
            item->setFlags(Qt::NoItemFlags);
    }
    operation_panel::fitRows(*m_unplaced);
}

// trace: R-ELEC-011.C6
void BoardPanel::showHeights() {
    QStringList without;
    if (m_asksHeights) {
        const auto parts = m_board[u"parts"].toArray();
        for (const auto &one : parts)
            if (one[u"height"].isNull())
                without << one[u"part"].toString();
    }
    m_heightsBox->setVisible(!without.isEmpty() && !m_isNew);
    if (without == m_heightsShown)
        return;
    m_heightsShown = without;
    m_heightsWords->setText(without.size() == 1 ? tr("1 part has no height: %1. Type a height.").arg(without.first())
                                                : tr("%1 parts have no height: %2. Type a height.").arg(without.size()).arg(without.join(u", "_s)));
    while (m_heightsForm->rowCount() > 0) {
        const auto row = m_heightsForm->takeRow(0); // The field may be what called this
        for (auto *item : {row.labelItem, row.fieldItem}) {
            if (item && item->widget()) {
                item->widget()->hide();
                item->widget()->deleteLater();
            }
            delete item;
        }
    }
    for (const auto &part : std::as_const(without)) {
        auto *height = field(u"height-"_s + part, tr("Height of %1").arg(part));
        height->clear();
        height->setPlaceholderText(tr("not known"));
        m_heightsForm->addRow(part, height);
        connect(height, &LengthField::lengthChanged, this,
                [this, part](double length) { emit commandWanted(u"place_on_board"_s, {{u"part"_s, part}, {u"height"_s, length}}); });
    }
}

void BoardPanel::showHeld(const QJsonObject &preview) {
    if (!m_proto->isHidden())
        m_proto->showHeld(preview);
}

void BoardPanel::showNext(const QJsonObject &next) { m_wires->showNext(next); }

void BoardPanel::revealCheck() { reveal(m_checkBox); }

/** Scrolls from the top as far as this section needs, once the lists have their height and the layout knows of it. */
void BoardPanel::reveal(QWidget *section) {
    m_revealed = section;
    const auto scroll = [this] {
        for (auto *above = parentWidget(); above && m_revealed; above = above->parentWidget())
            if (auto *area = qobject_cast<QScrollArea *>(above)) {
                area->viewport()->installEventFilter(this); // a filter that is there already is not added again
                area->verticalScrollBar()->setValue(0);
                area->ensureWidgetVisible(m_revealed, 0, 0);
                return;
            }
    };
    QTimer::singleShot(0, this, [this, scroll] { QTimer::singleShot(0, this, scroll); });
}

bool BoardPanel::eventFilter(QObject *object, QEvent *event) {
    if (event->type() == QEvent::Resize && m_revealed && isVisible())
        reveal(m_revealed);
    return QWidget::eventFilter(object, event);
}

// trace: R-ELEC-010.C5 to C7, SCR-ELEC-02.S3
void BoardPanel::showCheck(const QJsonObject &check, bool hasMore) {
    m_findings->clear();
    m_elsewhere->setVisible(!check.isEmpty() && hasMore);
    m_result->setVisible(!check.isEmpty());
    if (check.isEmpty()) {
        m_revealed = m_revealed == m_checkBox ? nullptr : m_revealed;
        m_findings->hide();
        return;
    }
    const auto errors = check[u"errors"].toArray(), unrouted = check[u"unrouted"].toArray();
    const bool isRight = errors.isEmpty() && unrouted.isEmpty();
    const auto words = board_words::resultText(errors.size(), unrouted.size());
    m_result->setText(words);
    colourWords(*m_result, isRight ? rightColour(palette()) : errors.isEmpty() ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    const auto add = [this](const QString &text, const QJsonObject &row) {
        auto *item = new QListWidgetItem(text, m_findings);
        item->setData(Qt::UserRole, row);
    };
    for (const auto &error : errors)
        add(board_words::findingText(m_project, m_board, error.toObject()), error.toObject());
    for (const auto &wire : unrouted)
        add(board_words::airwireText(wire.toObject()), wire.toObject());
    m_findings->setVisible(m_findings->count() > 0);
    operation_panel::fitRows(*m_findings);
    QTimer::singleShot(0, this, [this] { operation_panel::fitRows(*m_findings); }); // once it has its width
}
