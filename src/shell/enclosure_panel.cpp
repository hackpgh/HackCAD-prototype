#include "enclosure_panel.h"

#include "operation_panel_parts.h"
#include "port_rows.h"
#include "project.h"
#include "stock_facts.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSignalBlocker>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using operation_panel::addChoice;
using operation_panel::textsIn;

QList<CaseBoard> boardsIn(const QJsonObject &preview) {
    QList<CaseBoard> all;
    for (const auto &one : preview["boards"_L1].toArray())
        all.append({one["feature"_L1].toString(), one["name"_L1].toString()});
    return all;
}

QList<CaseBoard> caseBoards(const Project &project) {
    const auto text = project.query(u"board_enclosure_preview"_s, R"({"args":{}})");
    return boardsIn(QJsonDocument::fromJson(text.value_or(QByteArray())).object());
}

QString boardNear(const Project &project, const QList<CaseBoard> &boards, const QString &id) {
    const auto has = [&boards](const QString &step) { return std::ranges::any_of(boards, [&step](const auto &one) { return one.feature == step; }); };
    if (has(id))
        return id;
    for (const auto &part : project.parts())
        if (part.id == id || std::ranges::any_of(part.features, [&id](const auto &one) { return one.id == id; }))
            for (const auto &feature : part.features)
                if (has(feature.id))
                    return feature.id;
    return {};
}

EnclosurePanel::EnclosurePanel(Project &project, QWidget *parent)
    : StockedPanel(project, parent, false), m_ports(new PortRows(project, u"caseOpenings"_s, this)), m_vents(new QCheckBox(tr("Over parts that get warm"))), m_rests(new WrappedLabel),
      m_noPorts(new WrappedLabel), m_warm(new WrappedLabel), m_size(new WrappedLabel), m_checked(new WrappedLabel) {
    m_board = addChoice(addGroup(tr("Board"), "DLG-ELEC-03.E1"_L1), u"caseBoard"_s, tr("Board"), tr("The board or the mounting plate that goes into the case"), {});
    m_board->setPlaceholderText(tr("Pick a board or a mounting plate"));
    m_board->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // neither these words nor a long name widen the panel
    showsWordsFrom(*m_board, WordsFrom::data);

    lengths().add(addGroup(tr("Wall"), "DLG-ELEC-03.E2"_L1), u"wall"_s, tr("Wall"), tr("wall thickness"), tr("How thick the walls, the floor and the lid are"));
    lengths().add(addGroup(tr("Clearance"), "DLG-ELEC-03.E3"_L1), u"clearance"_s, tr("Clearance"), tr("clearance"),
                  tr("Between the edge of the board and the wall: 1 mm around a board. A mounting plate has none and may need some filing"));

    auto &stands = addGroup(tr("Standoffs"), "DLG-ELEC-03.E4"_L1);
    m_fixing = addChoice(stands, u"caseFixing"_s, tr("Standoffs"),
                         tr("What the holes of the standoffs are for: brass inserts that you press in with a soldering iron, or screws that cut their own thread"),
                         {{tr("Heat-set insert"), u"insert"_s}, {tr("Screw into plastic"), u"screw"_s}});
    m_screw = addChoice(stands, u"caseScrew"_s, tr("Screw"), tr("The largest screw that goes through each hole of the board, or the size that you have"), {{tr("Largest that fits"), QString()}});
    lengths().add(stands, u"standoff"_s, tr("Height"), tr("standoff height"), tr("From the floor to the lower side of the board. Parts below the board can make them higher"));
    m_rests->setObjectName(u"caseRests"_s);
    stands.addRow(m_rests);

    m_lid = addChoice(addGroup(tr("Lid"), "DLG-ELEC-03.E5"_L1), u"caseLid"_s, tr("Lid"),
                      tr("A lid that snaps on uses the gap of your printer. A lid with screws needs posts in the corners, which stand out of the case"),
                      {{tr("Snap fit"), u"snap"_s}, {tr("Screws"), u"screws"_s}});
    m_fan = addChoice(addGroup(tr("Fan"), "DLG-ELEC-03.E6"_L1), u"caseFan"_s, tr("Fan"), tr("A round grille and four screw holes in the lid. The fan is screwed on from outside"),
                      {{tr("None"), 0}, {tr("30 mm"), 30}, {tr("40 mm"), 40}});

    auto &openings = addGroup(tr("Openings"), "DLG-ELEC-03.E7"_L1);
    openings.addRow(operation_panel::headingOf(tr("Openings")));
    openings.addRow(&m_ports->list());
    m_noPorts->setObjectName(u"caseNoPorts"_s);
    openings.addRow(m_noPorts);

    auto &vents = addGroup(tr("Vents"), "DLG-ELEC-03.E9"_L1);
    m_vents->setObjectName(u"caseVents"_s);
    m_vents->setToolTip(tr("Slots in the lid, 2 mm wide, over the parts that the library marks as warm"));
    vents.addRow(tr("Vents"), m_vents);
    m_warm->setObjectName(u"caseWarm"_s);
    showsWordsFrom(*m_warm, WordsFrom::data);
    vents.addRow(m_warm);

    auto &facts = addGroup(tr("The case"), "DLG-ELEC-03.E11"_L1);
    m_size->setObjectName(u"caseSize"_s);
    facts.addRow(m_size);
    m_checked->setObjectName(u"caseChecked"_s);
    facts.addRow(m_checked);
    addFoot("enclosure"_L1);

    for (auto *choice : {m_board, m_fixing, m_screw, m_lid, m_fan})
        connect(choice, &QComboBox::currentIndexChanged, this, &EnclosurePanel::edited);
    connect(m_vents, &QCheckBox::toggled, this, &EnclosurePanel::edited);
    connect(m_ports, &PortRows::edited, this, &EnclosurePanel::edited);
    reset();
}

void EnclosurePanel::reset() {
    load({}, {});
    showStep(false);
}

void EnclosurePanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    sizes().load(settings, formulas);
    const QList<QPair<QString, QString>> usual{{u"wall"_s, u"2 mm"_s}, {u"clearance"_s, u"1 mm"_s}, {u"standoff"_s, u"5 mm"_s}};
    for (const auto &[key, value] : usual) // as on the packages of boards and screws, in a project in inches too
        if (!settings.contains(key))
            sizes().start(key, value, value);
    m_usualClearance = settings.contains("clearance"_L1) ? QString() : sizes().field(u"clearance"_s)->line()->text();
    {
        const QSignalBlocker board(m_board), fixing(m_fixing), screw(m_screw), lid(m_lid), fan(m_fan), vents(m_vents);
        showBoards(caseBoards(m_project));
        setBoard(settings["board"_L1].toString());
        const auto size = settings["size"_L1].toString();
        if (m_screw->findData(size) < 0)
            m_screw->addItem(size, size);
        for (const auto &[choice, value] : {std::pair{m_fixing, QVariant(settings["fixing"_L1].toString())}, {m_screw, QVariant(size)}, {m_lid, QVariant(settings["lid"_L1].toString())},
                                            {m_fan, QVariant(settings["fan"_L1].toInt())}})
            choice->setCurrentIndex(qMax(0, choice->findData(value)));
        m_vents->setChecked(settings["vents"_L1].toBool(true));
    }
    m_ports->load(textsIn(settings["off"_L1]), textsIn(settings["notches"_L1]));
    showStep(true);
    showPreview({});
}

QString EnclosurePanel::chosenBoard() const { return m_board->currentData().toString(); }

void EnclosurePanel::setBoard(const QString &feature) { m_board->setCurrentIndex(feature.isEmpty() ? -1 : m_board->findData(feature)); }

QJsonObject EnclosurePanel::arguments() const {
    auto args = sizes().arguments();
    if (!m_usualClearance.isEmpty() && sizes().field(u"clearance"_s)->line()->text() == m_usualClearance)
        args.remove(u"clearance"_s);
    args.insert(u"board"_s, chosenBoard());
    args.insert(u"fixing"_s, m_fixing->currentData().toString());
    args.insert(u"size"_s, m_screw->currentData().toString());
    args.insert(u"lid"_s, m_lid->currentData().toString());
    args.insert(u"fan"_s, m_fan->currentData().toInt());
    args.insert(u"off"_s, QJsonArray::fromStringList(m_ports->off()));
    args.insert(u"notches"_s, QJsonArray::fromStringList(m_ports->notches()));
    args.insert(u"vents"_s, m_vents->isChecked());
    return args;
}

void EnclosurePanel::showBoards(const QList<CaseBoard> &boards) {
    QList<CaseBoard> shown;
    for (int i = 0; i < m_board->count(); ++i)
        shown.append({m_board->itemData(i).toString(), m_board->itemText(i)});
    if (shown == boards)
        return;
    const QSignalBlocker quiet(m_board);
    const auto was = chosenBoard();
    m_board->clear();
    for (const auto &board : boards)
        m_board->addItem(board.name, board.feature);
    setBoard(was);
}

void EnclosurePanel::showScrews(const QJsonArray &sizes) {
    const QSignalBlocker quiet(m_screw);
    for (const auto &one : sizes)
        if (m_screw->findData(one.toString()) < 0)
            m_screw->addItem(one.toString(), one.toString());
}

/** What the case is like, and what nobody has checked: a mistake is found only after hours of printing. */
void EnclosurePanel::showFacts(const QJsonObject &preview) {
    const bool isMade = preview.contains("ports"_L1);
    QStringList words;
    if (isMade && preview["corners"_L1].toBool())
        words << tr("This board has no mounting holes. It will rest on corner supports.") << tr("They carry it, and nothing holds it down.");
    else if (isMade)
        words << tr("Screws: %1", "a list of sizes").arg(textsIn(preview["screws"_L1]).join(u", "_s));
    if (const double stands = preview["standoff"_L1].toDouble(); isMade && stands > 0)
        words << tr("The standoffs are %1 high.").arg(lengthWords(m_project, stands));
    m_rests->showText(words.join(u' '));

    QStringList warm;
    for (const auto &one : preview["warm"_L1].toArray())
        warm << tr("%1 (%2)", "a part that gets warm, and how many there are").arg(one["name"_L1].toString()).arg(one["count"_L1].toInt());
    m_warm->showText(!isMade ? QString() : warm.isEmpty() ? tr("No part of this board is marked as warm.") : warm.join(u", "_s));
    m_vents->setEnabled(!isMade || !warm.isEmpty());
    m_noPorts->showText(isMade && preview["ports"_L1].toArray().isEmpty() ? tr("The library knows no ports of this board. Draw a sketch on a wall to cut an opening of your own.") : QString());

    const auto size = preview["size"_L1].toArray();
    m_size->showText(!isMade ? QString()
                             : tr("Outside %1 × %2 × %3, inside %4 high.")
                                   .arg(lengthWords(m_project, size[0].toDouble()), lengthWords(m_project, size[1].toDouble()), lengthWords(m_project, size[2].toDouble()),
                                        lengthWords(m_project, preview["inside"_L1].toDouble())));
    QStringList checked;
    if (isMade) {
        if (const auto unknown = textsIn(preview["unknown"_L1]); !unknown.isEmpty())
            checked << tr("The height of %1 is not known. Measure it before you print.").arg(unknown.join(u", "_s));
        checked << tr("The case fits the sizes that HackCAD has for the board. It does not check your board itself, the housing of your plug, or whether the board goes in past its ports: measure "
                      "before you print for hours.");
    }
    m_checked->showText(checked.join(u' '));
}

void EnclosurePanel::showPreview(const QJsonObject &preview) {
    if (preview.contains("boards"_L1))
        showBoards(boardsIn(preview));
    showScrews(preview["sizes"_L1].toArray());
    showRefusal(preview["problem"_L1].toString(), preview["field"_L1].toString());
    auto *clearance = sizes().field(u"clearance"_s);
    if (!m_usualClearance.isEmpty() && preview.contains("clearance"_L1) && clearance->line()->text() == m_usualClearance && !clearance->line()->hasFocus()) {
        const auto words = preview["clearance"_L1].toDouble() > 0 ? lengthWords(m_project, preview["clearance"_L1].toDouble()) : u"0 mm"_s;
        sizes().start(u"clearance"_s, words, words);
        m_usualClearance = clearance->line()->text();
    }
    if (preview.contains("ports"_L1) || chosenBoard().isEmpty())
        m_ports->show(preview["ports"_L1].toArray());
    showFacts(preview);
    settle();
}
