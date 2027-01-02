#include "isolation_panel.h"

#include "bit_icon.h"
#include "board_source.h"
#include "cam_job.h"
#include "cards.h"
#include "cut_panel.h"
#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "height_choice.h"
#include "place_list.h"
#include "rate_field.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

#include <optional>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int PICTURE = 28;                      ///< In pixels at normal scale.
constexpr int MOST_PASSES = 20, MOST_OVERLAP = 90; ///< As the core takes them; the overlap in percent.

WrappedLabel *sentence(const QString &name, WordsFrom from = WordsFrom::core) {
    auto *label = new WrappedLabel;
    label->keepAllLines();
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    showsWordsFrom(*label, from);
    label->hide();
    return label;
}

std::optional<double> rateIn(const QJsonObject &settings, const QString &key) {
    const auto value = settings[key];
    return value.isDouble() ? std::optional(value.toDouble()) : std::nullopt;
}

} // namespace

IsolationPanel::IsolationPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_heading(headingOf({})), m_picture(new QLabel), m_bit(new QLabel), m_depth(new LengthField(project)), m_passes(new QSpinBox), m_overlap(new QSpinBox),
      m_speed(new RateField(RateField::Kind::speed, project)), m_feed(new RateField(RateField::Kind::feed, project)), m_plunge(new RateField(RateField::Kind::feed, project)),
      m_summary(sentence(u"isolationSummary"_s)), m_path(sentence(u"isolationPath"_s, WordsFrom::data)), m_troubles(sentence(u"isolationProblem"_s)), m_warnings(sentence(u"isolationWarnings"_s)),
      m_gapsText(sentence(u"isolationGaps"_s)), m_drills(sentence(u"isolationDrills"_s)), m_list(rowList(u"isolationGapList"_s, tr("Narrow gaps"))), m_offered(new SentenceButton),
      m_source(new BoardSource), m_left(new PlaceList(u"isolationLeft"_s, tr("Not milled"))), m_heights(new HeightChoice), m_checks(quietLabel({}, true)) {
    auto *layout = panelLayout(*this);
    m_heading->setObjectName(u"isolationHeading"_s);
    m_source->setObjectName("SCR-CAM-05.E1"_L1); // the job overview has one as well
    layout->addWidget(m_heading);
    auto *all = new QWidget;
    auto *column = new QVBoxLayout(all);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 10);
    for (auto *part : {static_cast<QWidget *>(m_source), static_cast<QWidget *>(m_troubles), static_cast<QWidget *>(m_warnings), makeGaps(), makeCut(), static_cast<QWidget *>(m_drills), static_cast<QWidget *>(m_left), static_cast<QWidget *>(m_heights)})
        column->addWidget(part);
    // trace: R-CAM-035.C15, SCR-CAM-05.E7
    m_checks->setWordWrap(true);
    m_checks->setObjectName("SCR-CAM-05.E7"_L1); // no spoken name: a screen reader reads the text itself
    column->addWidget(m_checks);
    connect(m_left, &PlaceList::chosen, this, [this](const QJsonObject &at) {
        emit placeChosen({.at = {at["x"_L1].toDouble(), at["y"_L1].toDouble(), at["z"_L1].toDouble()}, .text = {}});
    });
    showSource({});
    addScrolled(*layout, all);

    auto *close = new QPushButton(tr("Close"));
    close->setObjectName(u"isolationClose"_s);
    layout->addWidget(close, 0, Qt::AlignRight);
    connect(close, &QPushButton::clicked, this, &IsolationPanel::cancelled);
}

// trace: SCR-CAM-05.E3
QWidget *IsolationPanel::makeCut() {
    auto *part = new QWidget;
    nameScreenPart(*part, "SCR-CAM-05.E3"_L1, tr("Isolation"));
    auto *form = formOf(*part);
    m_bit->setObjectName(u"isolationBit"_s);
    m_bit->setWordWrap(true);
    showsWordsFrom(*m_bit, WordsFrom::data);
    auto *card = new QWidget;
    auto *row = new QHBoxLayout(card);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 8);
    row->addWidget(m_picture, 0, Qt::AlignTop);
    row->addWidget(m_bit, 1);
    form->addRow(card);
    auto *other = new SentenceButton;
    other->setText(tr("Choose another"));
    other->setObjectName(u"isolationOtherBit"_s);
    form->addRow(other);
    connect(other, &QPushButton::clicked, this, &IsolationPanel::otherBitWanted);

    m_depth->setObjectName(u"isolationDepth"_s);
    m_depth->showExactly(1);
    m_depth->explain(tr("How deep the bit goes into the board. It has to get through the copper; deeper makes the cut wider."));
    form->addRow(tr("Depth"), m_depth);
    connect(m_depth, &LengthField::lengthChanged, this, [this](double depth) { change(u"depth"_s, depth); });
    m_passes->setObjectName(u"isolationPasses"_s);
    m_passes->setRange(1, MOST_PASSES);
    m_passes->setToolTip(tr("How often the bit goes around the copper, each time further out. A wider gap is easier to solder."));
    form->addRow(tr("Passes"), m_passes);
    m_overlap->setObjectName(u"isolationOverlap"_s);
    m_overlap->setRange(0, MOST_OVERLAP);
    m_overlap->setSuffix(tr(" %"));
    m_overlap->setToolTip(tr("How much of a pass lies over the one before. With less than half, thin threads of copper can stay between them."));
    form->addRow(tr("Overlap"), m_overlap);
    for (const auto &[field, key] : {std::pair{m_passes, u"passes"_s}, {m_overlap, u"overlap"_s}}) {
        field->setKeyboardTracking(false); // a number counts once it is typed
        connect(field, &QSpinBox::valueChanged, this, [this, key](int number) { change(key, number); });
    }
    form->addRow(m_summary);

    for (const auto &[field, key, name, label] : {std::tuple{m_speed, u"spindleSpeed"_s, u"isolationSpeed"_s, tr("Spindle speed")}, std::tuple{m_feed, u"feed"_s, u"isolationFeed"_s, tr("Feed")},
                                                  std::tuple{m_plunge, u"plungeFeed"_s, u"isolationPlunge"_s, tr("Plunge feed")}}) {
        field->setObjectName(name);
        field->setAccessibleName(label);
        field->setPlaceholderText(tr("from the bit"));
        field->explain(tr("Empty, it is worked out from what the bit says about circuit boards. Type the number of the maker of your bit if it says nothing."));
        form->addRow(label, field);
        connect(field, &RateField::typed, this, [this, key](std::optional<double> rate) { change(key, rate ? QJsonValue(*rate) : QJsonValue(QJsonValue::Null)); });
    }
    form->addRow(m_path);
    return part;
}

// trace: SCR-CAM-05.E4, SCR-CAM-05.A1
QWidget *IsolationPanel::makeGaps() {
    m_gapPart = new QWidget;
    nameScreenPart(*m_gapPart, "SCR-CAM-05.E4"_L1, tr("Narrow gaps"));
    auto *column = new QVBoxLayout(m_gapPart);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 6);
    column->addWidget(m_gapsText);
    auto *line = quietLabel(tr("The copper on both sides of such a gap stays joined. Choose one to see it."), true);
    line->setWordWrap(true);
    column->addWidget(line);
    showsWordsFrom(*m_list, WordsFrom::core);
    column->addWidget(m_list);
    connect(m_list, &QListWidget::currentRowChanged, this, &IsolationPanel::gapChosen);
    connect(m_list, &QListWidget::itemClicked, this, [this] { emit gapChosen(gap()); }); // again, after the view was turned
    m_offered->setObjectName(u"isolationOffer"_s);
    showsWordsFrom(*m_offered, WordsFrom::core);
    column->addWidget(m_offered);
    connect(m_offered, &QPushButton::clicked, this, [this] {
        if (m_offer.contains("bit"_L1))
            setBit(m_offer["bit"_L1].toObject());
        else
            change(u"depth"_s, m_offer["depth"_L1]);
    });
    m_gapPart->hide();
    return m_gapPart;
}

// trace: R-CAM-035.C15, SCR-CAM-05.E1, SCR-CAM-05.E7
void IsolationPanel::showSource(const CamJob &job) {
    m_source->showJob(job);
    m_isOwnBoard = job.board.state != JobBoard::State::None;
    showChecks();
}

// trace: SCR-CAM-05.E6
void IsolationPanel::showHeights(const QJsonObject &map) {
    m_heights->showMap(map);
    m_isLevelled = map["on"_L1].toBool();
    showChecks();
}

void IsolationPanel::showChecks() {
    m_checks->setText((m_isLevelled ? tr("The widths are right only for heights that were measured with this bit and this zero, a bit with the tip that is entered, and a blank that does not move afterwards.")
                                    : tr("The widths are right only for a blank that lies flat, a bit with the tip that is entered, and Z zeroed on the copper.")) + u'\n' +
                      (!m_isOwnBoard
                           ? tr("HackCAD checks the moves against the copper that it read from the files, not that the files match your drawing. Compare them, and test with a meter that no nets touch before you put power on the board.")
                           : tr("HackCAD checks the moves against the copper of your board, not that the circuit does what you want. Test with a meter that no nets touch before you put power on the board.")) +
                      u'\n' + tr("Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off."));
}

// trace: R-CAM-035.C13
void IsolationPanel::showLeft(const QJsonArray &left) { m_left->showPlaces(tr("The job does not make this:"), left); }

int IsolationPanel::gap() const { return m_list->currentRow(); }

void IsolationPanel::begin(const QString &operation) {
    m_operation = operation;
    m_refused.clear();
    m_ownProblem.clear();
    m_summary->showText({});
    m_drills->showText({});
    m_heading->setText(tr("Isolation"));
    showGaps({});
}

void IsolationPanel::setMachine(const QJsonObject &machine) {
    m_machine = CutPanel::limitsOf(machine);
    m_feed->setLimits({}, rateIn(m_machine, u"feedXY"_s));
    m_plunge->setLimits({}, rateIn(m_machine, u"feedZ"_s));
    m_speed->setLimits(rateIn(m_machine, u"lowest"_s), rateIn(m_machine, u"highest"_s));
}

void IsolationPanel::change(const QString &key, const QJsonValue &value) {
    if (!m_isFilling)
        send({{u"settings"_s, QJsonObject{{key, value}}}});
}

void IsolationPanel::send(QJsonObject args) {
    args.insert(u"operation"_s, m_operation);
    if (!m_machine.isEmpty())
        args.insert(u"limits"_s, m_machine);
    refuse({});
    emit changeWanted(args);
}

void IsolationPanel::setBit(const QJsonObject &bit) {
    QJsonObject args{{u"bit"_s, bit}};
    if (bit["id"_L1].toString() != m_tool) // what was typed is for the other bit
        args.insert(u"settings"_s, QJsonObject{{u"feed"_s, QJsonValue::Null}, {u"plungeFeed"_s, QJsonValue::Null}, {u"spindleSpeed"_s, QJsonValue::Null}});
    send(args);
}

void IsolationPanel::refuse(const QString &reason) {
    m_refused = reason;
    showProblems();
}

void IsolationPanel::showProblems() {
    QStringList problems;
    for (const auto &one : {m_refused, m_ownProblem, m_problem})
        if (!one.isEmpty() && !problems.contains(one))
            problems << one;
    colourWords(*m_troubles, wrongColour(palette()));
    m_troubles->showText(problems.join(u'\n'));
}

void IsolationPanel::showOperation(const CamOperation &operation) {
    const QScopedValueRollback filling(m_isFilling, true);
    m_tool = operation.tool;
    m_bit->setText(operation.toolName.isEmpty() ? tr("No bit is chosen") : operation.toolNumber > 0 ? tr("T%1 · %2").arg(operation.toolNumber).arg(operation.toolName) : operation.toolName);
    m_picture->setPixmap(bitIcon(u"v_bit"_s, palette()).pixmap(scaled(PICTURE)));
    m_speed->setRate(rateIn(operation.settings, u"spindleSpeed"_s));
    m_feed->setRate(rateIn(operation.settings, u"feed"_s));
    m_plunge->setRate(rateIn(operation.settings, u"plungeFeed"_s));
    m_problem = operation.problem;
    showProblems();
    m_said = operation.warnings;
    m_path->showText(pathLine(operation));
}

void IsolationPanel::showIsolation(const QJsonObject &read, const QStringList &drills) {
    const QScopedValueRollback filling(m_isFilling, true);
    m_drills->showText(drills.join(u'\n'));
    colourWords(*m_drills, checkColour(palette()));
    auto warnings = m_said;
    for (const auto &one : read["gapWarnings"_L1].toArray())
        warnings.removeAll(one.toString()); // the gaps have their own part
    colourWords(*m_warnings, checkColour(palette()));
    m_warnings->showText(warnings.join(u'\n'));
    if (read.isEmpty())
        return;
    const auto side = read["side"_L1].toString();
    m_heading->setText(side == "bottom"_L1 ? tr("Isolation · bottom copper") : side == "top"_L1 ? tr("Isolation · top copper") : tr("Isolation"));
    m_depth->setLength(read["depth"_L1].toDouble());
    m_passes->setValue(read["passes"_L1].toInt());
    m_overlap->setValue(int(read["overlap"_L1].toDouble()));
    m_summary->showText(read["summary"_L1].toString());
    m_ownProblem = read["problem"_L1].toString();
    showProblems();
    showGaps(read);
}

// trace: R-CAM-035.C6, R-CAM-035.C9
void IsolationPanel::showGaps(const QJsonObject &read) {
    const int kept = gap();
    QList<CopperGap> gaps;
    for (const auto &one : read["gaps"_L1].toArray())
        gaps << CopperGap{.at = vectorOf(one["at"_L1]), .text = one["text"_L1].toString()};
    {
        const QSignalBlocker quiet(m_list);
        m_list->clear();
        for (const auto &one : gaps)
            m_list->addItem(tr("Gap %1 · %2").arg(m_list->count() + 1).arg(one.text));
        m_list->setCurrentRow(kept < gaps.size() ? kept : -1);
    }
    m_gaps = gaps;
    fitRows(*m_list);
    QTimer::singleShot(0, this, [this] { fitRows(*m_list); }); // once it has its width
    colourWords(*m_gapsText, checkColour(palette()));
    m_gapsText->showText(read["gapsText"_L1].toString());
    m_offer = read["offer"_L1].toObject();
    m_offered->setText(m_offer.value("text"_L1).toString());
    m_offered->setVisible(!m_offer.isEmpty());
    m_gapPart->setVisible(!gaps.isEmpty());
    emit gapsChanged();
}
