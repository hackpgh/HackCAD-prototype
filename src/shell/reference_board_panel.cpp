#include "reference_board_panel.h"

#include "length_field.h"
#include "measure_table.h"
#include "operation_panel_parts.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>

using namespace Qt::StringLiterals;

namespace {

constexpr double USUAL_PORT = 3.5; ///< Height of the opening in mm, as of USB-C.

QList<MeasureTable::Column> holeColumns() {
    return {{.key = u"x"_s, .title = ReferenceBoardPanel::tr("From left"), .tip = ReferenceBoardPanel::tr("From the left edge of the board to the middle of the hole")},
            {.key = u"y"_s, .title = ReferenceBoardPanel::tr("From front"), .tip = ReferenceBoardPanel::tr("From the front edge of the board to the middle of the hole")},
            {.key = u"diameter"_s,
             .title = ReferenceBoardPanel::tr("Diameter"),
             .tip = ReferenceBoardPanel::tr("Of this hole; leave it empty for the diameter above"),
             .mayBeEmpty = true}};
}

QList<MeasureTable::Column> portColumns() {
    using Panel = ReferenceBoardPanel;
    return {{.key = u"name"_s, .title = Panel::tr("Name"), .tip = Panel::tr("Such as USB or Power"), .isLength = false},
            {.key = u"edge"_s,
             .title = Panel::tr("Edge"),
             .tip = Panel::tr("The edge of the board that the plug goes in at"),
             .isLength = false,
             .words = {{u"front"_s, Panel::tr("Front")}, {u"back"_s, Panel::tr("Back")}, {u"left"_s, Panel::tr("Left")}, {u"right"_s, Panel::tr("Right")}}},
            {.key = u"distance"_s, .title = Panel::tr("At"), .tip = Panel::tr("From the left end of a front or back edge, or the front end of a side, to the middle of the port"), .mayBeZero = true},
            {.key = u"width"_s, .title = Panel::tr("Width"), .tip = Panel::tr("Width of the opening of the port")},
            {.key = u"height"_s, .title = Panel::tr("Height"), .tip = Panel::tr("Height of the opening of the port")},
            {.key = u"above"_s, .title = Panel::tr("Above"), .tip = Panel::tr("From the top of the board to the lower side of the opening"), .mayBeZero = true}};
}

} // namespace

ReferenceBoardPanel::ReferenceBoardPanel(Project &project, QWidget *parent)
    : StockedPanel(project, parent, false), m_pattern(new QComboBox),
      m_holes(new MeasureTable(project, u"boardHoles"_s, tr("Places of the holes"), tr("Add hole"), tr("Remove hole"), holeColumns())),
      m_ports(new MeasureTable(project, u"boardPorts"_s, tr("Ports"), tr("Add port"), tr("Remove port"), portColumns())),
      m_photo(new QPushButton(tr("Board from a photo…"))) {
    auto &start = addGroup(tr("Photo"), "DLG-ELEC-07.E9"_L1);
    m_photo->setObjectName(u"boardPhoto"_s);
    m_photo->setToolTip(tr("Trace the board on a photo with a ruler in it, and have the sizes, the holes and the ports filled in"));
    m_photo->setAutoDefault(false);
    start.addRow(m_photo);
    connect(m_photo, &QPushButton::clicked, this, &ReferenceBoardPanel::photoWanted);
    auto &size = addGroup(tr("Size"), "DLG-ELEC-07.E1"_L1);
    lengths().add(size, u"length"_s, tr("Length"), tr("board length"), tr("From left to right"));
    lengths().add(size, u"width"_s, tr("Width"), tr("board width"), tr("From front to back"));
    lengths().add(size, u"thickness"_s, tr("Thickness"), tr("board thickness"), tr("Of the bare board; most are 1.6 mm"));

    auto &holes = addGroup(tr("Mounting holes"), "DLG-ELEC-07.E2"_L1);
    m_pattern->setObjectName(u"boardHolePattern"_s);
    m_pattern->addItem(tr("None"), int(Holes::none));
    m_pattern->addItem(tr("4 in a rectangle"), int(Holes::rectangle));
    m_pattern->addItem(tr("At measured places"), int(Holes::measured));
    m_pattern->setToolTip(tr("Four holes around the middle of the board, or each hole at the place that you measure"));
    auto *words = new QLabel(tr("Mounting holes"));
    words->setBuddy(m_pattern);
    holes.addRow(words, m_pattern);
    auto &diameter = addGroup(tr("Diameter of the holes"), {});
    m_diameter = diameter.parentWidget();
    lengths().add(diameter, u"hole"_s, tr("Diameter"), tr("hole diameter"), tr("Measure across a hole"));
    auto &spacing = addGroup(tr("Spacing of the holes"), {});
    m_spacing = spacing.parentWidget();
    lengths().add(spacing, u"across"_s, tr("Spacing, left to right"), tr("hole spacing along the board"), tr("Between the middles of two holes"));
    lengths().add(spacing, u"along"_s, tr("Spacing, front to back"), tr("hole spacing across the board"), tr("Between the middles of two holes"));
    auto &places = addGroup(tr("Places of the holes"), {});
    places.addRow(m_holes);

    auto &ports = addGroup(tr("Ports"), "DLG-ELEC-07.E3"_L1);
    ports.addRow(operation_panel::headingOf(tr("Ports")));
    ports.addRow(m_ports);
    auto *caption = new WrappedLabel;
    caption->showText(tr("Above = height above the board"));
    ports.addRow(caption);
    m_ports->setNewRow({{u"name"_s, tr("USB")}, {u"edge"_s, u"front"_s}, {u"distance"_s, 10}, {u"width"_s, 9}, {u"height"_s, USUAL_PORT}, {u"above"_s, 0}});
    auto &tallest = addGroup(tr("Tallest part"), "DLG-ELEC-07.E4"_L1);
    tallest.addRow(operation_panel::headingOf(tr("Tallest part")));
    lengths().add(tallest, u"above"_s, tr("Above"), tr("height above the board"), tr("From the top of the board to the top of its tallest part"));
    lengths().add(tallest, u"below"_s, tr("Below"), tr("height below the board"), tr("How far parts or soldered pins reach down under the board"));
    addFoot("reference"_L1);

    connect(m_pattern, &QComboBox::currentIndexChanged, this, [this] {
        showPattern();
        emit edited();
    });
    connect(m_holes, &MeasureTable::edited, this, &ReferenceBoardPanel::edited);
    connect(m_ports, &MeasureTable::edited, this, &ReferenceBoardPanel::edited);
    reset();
}

void ReferenceBoardPanel::showPattern() {
    const auto pattern = Holes(m_pattern->currentData().toInt());
    m_diameter->setVisible(pattern != Holes::none);
    m_spacing->setVisible(pattern == Holes::rectangle);
    m_holes->parentWidget()->setVisible(pattern == Holes::measured);
}

void ReferenceBoardPanel::reset() {
    load({{u"length"_s, 50}, {u"width"_s, 30}}, {});
    showStep(false);
}

void ReferenceBoardPanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    sizes().load(settings, formulas);
    const QList<QPair<QString, QString>> usual{{u"thickness"_s, u"1.6 mm"_s}, {u"hole"_s, u"3 mm"_s}, {u"across"_s, u"40 mm"_s}, {u"along"_s, u"20 mm"_s}, {u"above"_s, u"10 mm"_s}, {u"below"_s, u"2 mm"_s}};
    for (const auto &[key, value] : usual)
        if (!settings.contains(key))
            sizes().start(key, value, value);
    const auto holes = settings["holes"_L1].toArray();
    {
        const QSignalBlocker quiet(m_pattern);
        m_pattern->setCurrentIndex(m_pattern->findData(int(!holes.isEmpty() ? Holes::measured : settings.contains("across"_L1) ? Holes::rectangle : Holes::none)));
    }
    m_holes->load(holes);
    m_ports->load(settings["ports"_L1].toArray());
    showPattern();
    showStep(true);
}

void ReferenceBoardPanel::addPort(const QString &edge, double distance) {
    m_ports->add({{u"name"_s, tr("Port %1").arg(m_ports->rows().value_or(QJsonArray()).size() + 1)},
                  {u"edge"_s, edge},
                  {u"distance"_s, distance},
                  {u"width"_s, 9},
                  {u"height"_s, USUAL_PORT},
                  {u"above"_s, 0}});
}

/** What was traced replaces the sizes, the holes and the ports; what a photo does not show stays as it is. */
void ReferenceBoardPanel::fill(const QJsonObject &board) {
    for (const auto &key : {u"length"_s, u"width"_s})
        sizes().start(key, exactLength(m_project, board[key].toDouble()), exactLength(m_project, board[key].toDouble()));
    const auto holes = board["holes"_L1].toArray();
    {
        const QSignalBlocker quiet(m_pattern);
        m_pattern->setCurrentIndex(m_pattern->findData(int(holes.isEmpty() ? Holes::none : Holes::measured)));
    }
    m_holes->load(holes);
    QJsonArray ports;
    for (const auto &traced : board["ports"_L1].toArray()) {
        auto port = traced.toObject();
        port.insert(u"name"_s, tr("Port %1").arg(ports.size() + 1));
        port.insert(u"height"_s, USUAL_PORT); // which a photo from above does not show
        port.insert(u"above"_s, 0);
        ports.append(port);
    }
    m_ports->load(ports);
    showPattern();
    settle();
    emit edited();
}

QJsonObject ReferenceBoardPanel::arguments() const {
    const auto holes = m_holes->rows(), ports = m_ports->rows();
    const auto pattern = Holes(m_pattern->currentData().toInt());
    if (!sizes().isComplete() || !ports || (pattern == Holes::measured && !holes))
        return {};
    auto args = sizes().arguments();
    if (pattern == Holes::none)
        args.remove(u"hole"_s);
    if (pattern != Holes::rectangle)
        for (const auto &key : {u"across"_s, u"along"_s})
            args.remove(key);
    if (pattern == Holes::measured && !holes->isEmpty())
        args.insert(u"holes"_s, *holes);
    if (!ports->isEmpty())
        args.insert(u"ports"_s, *ports);
    return args;
}

void ReferenceBoardPanel::showPreview(const QJsonObject &preview) {
    showRefusal(preview["problem"_L1].toString(), {});
    settle();
}
