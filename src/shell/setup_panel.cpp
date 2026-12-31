#include "setup_panel.h"

#include "cards.h"
#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QButtonGroup>
#include <QFormLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QScopedValueRollback>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <tuple>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr double USUAL_PIN = 6.35; ///< In mm: 1/4 in (R-CAM-017 C2).
constexpr int STILL = 112;         ///< The height of a still picture, in units of the desktop at 100 %.
constexpr std::array FLIPS{"x", "y", "none"};

/** A label that takes as many lines as it needs. */
QLabel *lineOf(const QString &name, bool isFromCore) {
    auto *line = new QLabel;
    line->setObjectName(name);
    line->setWordWrap(true);
    line->setTextFormat(Qt::PlainText);
    if (isFromCore)
        showsWordsFrom(*line, WordsFrom::core);
    return line;
}

QPushButton *helpOf(const QString &text, const QString &name) {
    auto *button = new QPushButton(text);
    button->setObjectName(name);
    button->setAutoDefault(false);
    return button;
}

/** Whether the pins stand one behind the other, so that they are counted from the front and the back edge. */
bool isFrontToBack(const QJsonArray &pins, const QString &kind) {
    if (pins.size() != 2)
        return kind == "over_y"_L1;
    return std::abs(pins[0]["y"_L1].toDouble() - pins[1]["y"_L1].toDouble()) > std::abs(pins[0]["x"_L1].toDouble() - pins[1]["x"_L1].toDouble());
}

} // namespace

TurnStills::TurnStills() {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    whenScaled(*this, [this] { updateGeometry(); });
}

void TurnStills::setPicture(const std::optional<TurnPicture> &picture) {
    m_picture = picture;
    update();
}

QSize TurnStills::sizeHint() const { return {scaled(200), 3 * scaled(STILL)}; }

// trace: R-CAM-018.C3, DLG-CAM-02.A1
void TurnStills::paintEvent(QPaintEvent *) {
    if (!m_picture)
        return;
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::WindowText));
    const double high = height() / 3.0, line = fontMetrics().height();
    const std::array names{SetupPanel::tr("1 Before"), SetupPanel::tr("2 Halfway"), SetupPanel::tr("3 After")};
    for (int i = 0; i < 3; ++i) {
        painter.drawText(QRectF(0, i * high, width(), line), Qt::AlignLeft | Qt::AlignVCenter, names[i]);
        drawTurn(painter, QRectF(0, i * high + line, width(), high - line), *m_picture, i * 90);
    }
}

SetupPanel::SetupPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_heading(headingOf(tr("Add setup"))), m_sentence(lineOf(u"DLG-CAM-02.E5"_s, true)), m_check(lineOf(u"DLG-CAM-02.E4"_s, true)),
      m_notes(lineOf(u"setupPinNotes"_s, true)), m_pinsHeading(headingOf(tr("Registration pins"))), m_problem(lineOf(u"setupProblem"_s, true)),
      m_sides{lineOf(u"setupPin1Side"_s, false), lineOf(u"setupPin2Side"_s, false)}, m_flips(new QButtonGroup(this)), m_replay(helpOf(tr("Replay"), u"setupReplay"_s)),
      m_onAxis(helpOf(tr("Put pins on the axis"), u"setupOnAxis"_s)), m_useMargin(helpOf(tr("Use this margin"), u"setupUseMargin"_s)), m_diameter(new LengthField(project)),
      m_edges{new LengthField(project), new LengthField(project)}, m_stills(new TurnStills) {
    auto *layout = panelLayout(*this);
    layout->addWidget(m_heading);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    addFlips(*m_form);
    m_sentence->setAccessibleName(tr("How to turn the blank over"));
    m_form->addRow(m_sentence);
    m_stills->setObjectName("setupStills"_L1);
    m_stills->setAccessibleName(tr("The turn in three pictures"));
    m_form->addRow(m_stills);
    auto *again = rowOf(m_replay);
    nameScreenPart(*again, "DLG-CAM-02.E2"_L1, tr("Replay"));
    m_replay->setToolTip(tr("Show again how the blank is turned over."));
    m_form->addRow(again);
    addPins(*m_form);
    addScrolled(*layout, fields);
    m_foot = addFoot(*layout);
    m_foot->addRow(m_problem);
    m_foot->addRow(m_useMargin);
    const auto buttons = addOkCancel(*layout, "setup"_L1);
    nameScreenPart(*buttons.row, "DLG-CAM-02.E6"_L1, tr("Add setup and Cancel"));
    m_ok = buttons.ok;
    connect(buttons.ok, &QPushButton::clicked, this, [this] {
        for (auto *field : {m_diameter, m_edges[0], m_edges[1]})
            field->read(); // what is typed counts, though the field still has the keys
        if (isAcceptable())
            emit accepted();
    });
    connect(buttons.cancel, &QPushButton::clicked, this, &SetupPanel::cancelled);
    attachStatus(*this, *m_foot, *m_problem, nullptr, *buttons.ok);

    connect(m_replay, &QPushButton::clicked, this, &SetupPanel::replayWanted);
    connect(m_flips, &QButtonGroup::idClicked, this, [this] {
        m_isTyped = false; // the pins go to the other axis
        change();
    });
    connect(m_diameter, &LengthField::lengthChanged, this, &SetupPanel::change);
    for (auto *edge : m_edges)
        connect(edge, &LengthField::lengthChanged, this, [this] {
            m_isTyped = m_isTyped || !m_isFilling;
            change();
        });
    connect(m_onAxis, &QPushButton::clicked, this, [this] {
        m_isTyped = false;
        change();
    });
    connect(m_useMargin, &QPushButton::clicked, this, [this] {
        m_margin = m_needed;
        m_isTyped = false;
        change();
    });
    setStill(false);
}

void SetupPanel::addFlips(QFormLayout &form) {
    auto *ways = new QWidget;
    auto *column = new QVBoxLayout(ways);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 2);
    const std::array words{std::tuple{tr("On X axis"), tr("Over the front edge: it goes to the back."), u"flipX"_s}, std::tuple{tr("On Y axis"), tr("Over the left edge: it goes to the right."), u"flipY"_s},
                           std::tuple{tr("Same side up"), tr("The blank lies as the model is drawn, with its top up."), u"flipNone"_s}};
    for (std::size_t i = 0; i < words.size(); ++i) {
        const auto &[text, tip, name] = words[i];
        auto *button = new QRadioButton(text);
        button->setObjectName(name);
        button->setToolTip(tip);
        m_flips->addButton(button, int(i));
        column->addWidget(button);
    }
    ways->setFocusProxy(m_flips->button(0));
    addNamedRow(form, tr("Flip"), ways, rowOf(ways), "DLG-CAM-02.E1"_L1);
}

void SetupPanel::addPins(QFormLayout &form) {
    form.addRow(m_pinsHeading);
    m_pinRow = new QWidget;
    nameScreenPart(*m_pinRow, "DLG-CAM-02.E3"_L1, tr("Registration pins"));
    auto *rows = formOf(*m_pinRow);
    m_diameter->setObjectName(u"setupPinDiameter"_s);
    m_diameter->setToolTip(tr("Two pins of this size hold the blank in its place after the turn. A 1/4 in dowel or steel pin is usual."));
    rows->addRow(tr("Pin diameter"), m_diameter);
    const std::array names{tr("Pin 1"), tr("Pin 2")};
    for (std::size_t i = 0; i < m_edges.size(); ++i) {
        m_edges[i]->setObjectName(u"setupPin%1"_s.arg(i + 1));
        m_edges[i]->setToolTip(tr("How far the middle of the pin is from the edge of the blank. The pin stays on the axis of the turn."));
        auto *name = new QLabel(names[i]);
        name->setBuddy(m_edges[i]);
        rows->addRow(name, rowOf(m_edges[i], m_sides[i]));
    }
    form.addRow(m_pinRow);
    m_check->setAccessibleName(tr("Whether the pin holes line up"));
    form.addRow(m_check);
    form.addRow(m_onAxis);
    form.addRow(m_notes);
}

void SetupPanel::setStill(bool isStill) {
    m_isStill = isStill;
    m_form->setRowVisible(m_stills, isStill);
    m_form->setRowVisible(m_replay->parentWidget(), !isStill);
}

QString SetupPanel::flip() const { return QString::fromLatin1(FLIPS[std::max(0, m_flips->checkedId())]); }

void SetupPanel::change() {
    if (m_isFilling)
        return;
    m_isTouched = true;
    setAcceptable(false); // until the core has looked at it
    emit edited();
}

void SetupPanel::start(const CamJob &job, const QString &setup, const QString &flip, const QJsonObject &travel) {
    const QScopedValueRollback filling(m_isFilling, true);
    m_job = job.id;
    m_setup = setup;
    m_travel = travel;
    m_pins = {};
    m_margin.reset();
    m_needed = 0;
    m_hasMargin = job.blank["kind"_L1].toString() == "margin"_L1;
    m_isFirst = !setup.isEmpty() && !job.setups.isEmpty() && job.setups.first().id == setup;
    m_isTouched = setup.isEmpty();
    m_isTyped = false;
    double diameter = USUAL_PIN;
    for (const auto &one : job.setups) // all pins of a job have one size, as one bit drills their holes
        if (const auto pins = one.turn["pins"_L1].toArray(); !pins.isEmpty())
            diameter = pins.first()["diameter"_L1].toDouble();
    m_diameter->setLength(diameter);
    m_heading->setText(setup.isEmpty() ? tr("Add setup") : tr("Change setup"));
    m_ok->setText(setup.isEmpty() ? tr("Add setup") : tr("Save"));
    const auto chosen = std::ranges::find(FLIPS, flip, [](const char *one) { return QString::fromLatin1(one); });
    m_flips->button(chosen == FLIPS.end() ? 0 : int(chosen - FLIPS.begin()))->setChecked(true);
    showTurn({});
    setAcceptable(false);
}

void SetupPanel::begin(const CamJob &job, const QJsonObject &travel) { start(job, {}, u"x"_s, travel); }

void SetupPanel::edit(const CamJob &job, const CamSetup &setup, const QJsonObject &travel) { start(job, setup.id, setup.flip, travel); }

QJsonObject SetupPanel::question() const {
    QJsonObject question{{u"job"_s, m_job}, {u"flip"_s, flip()}};
    if (!m_setup.isEmpty())
        question[u"setup"_s] = m_setup;
    if (m_isTouched) {
        question[u"diameter"_s] = m_diameter->length();
        if (m_isTyped)
            question[u"edges"_s] = QJsonArray{m_edges[0]->length(), m_edges[1]->length()};
    }
    if (m_margin)
        question[u"margin"_s] = *m_margin;
    return question;
}

QJsonObject SetupPanel::arguments() const {
    QJsonObject args{{u"flip"_s, flip()}, {u"pins"_s, m_pins}};
    args[m_setup.isEmpty() ? u"job"_s : u"setup"_s] = m_setup.isEmpty() ? m_job : m_setup;
    if (m_margin)
        args[u"margin"_s] = *m_margin;
    if (!m_travel.isEmpty())
        args[u"travel"_s] = m_travel;
    return args;
}

/** The fields keep what was typed while there is no room for the pins. */
void SetupPanel::showPins(const QJsonObject &turn) {
    const auto pins = turn["pins"_L1].toArray();
    const auto kind = turn["kind"_L1].toString();
    const bool isRefused = turn.contains("refused"_L1), isTurned = !kind.isEmpty() && kind != "stays"_L1;
    m_pins = {};
    for (const auto &pin : pins)
        m_pins.append(QJsonObject{{u"x"_s, pin["x"_L1]}, {u"y"_s, pin["y"_L1]}, {u"diameter"_s, pin["diameter"_L1]}});
    m_form->setRowVisible(m_pinsHeading, isTurned && !m_isFirst); // nothing was cut before the first setup that a pin could keep in line
    m_form->setRowVisible(m_pinRow, isTurned && !m_isFirst);
    const bool isAcross = isFrontToBack(pins, kind);
    const auto side = isAcross ? "y"_L1 : "x"_L1;
    const bool isSwapped = pins.size() == 2 && pins[0][side].toDouble() > pins[1][side].toDouble();
    const std::array ends{isAcross ? tr("from the front edge") : tr("from the left edge"), isAcross ? tr("from the back edge") : tr("from the right edge")};
    for (std::size_t i = 0; i < m_edges.size(); ++i) {
        m_sides[i]->setText(ends[(i == 1) != isSwapped ? 1 : 0]);
        m_edges[i]->setAccessibleName(tr("Pin %1, %2").arg(i + 1).arg(m_sides[i]->text()));
        if (!isRefused && qsizetype(i) < pins.size() && !m_edges[i]->hasFocus())
            m_edges[i]->setLength(pins[qsizetype(i)]["edge"_L1].toDouble());
    }
}

// trace: R-CAM-017.C3, R-CAM-017.C5, R-CAM-018.C5
void SetupPanel::showTurn(const QJsonObject &turn) {
    const QScopedValueRollback filling(m_isFilling, true);
    m_sentence->setText(turn["sentence"_L1].toString());
    m_form->setRowVisible(m_sentence, !m_sentence->text().isEmpty());
    const auto picture = TurnPicture::from(turn);
    const bool isTurned = picture && picture->isTurned();
    m_stills->setPicture(picture);
    m_form->setRowVisible(m_stills, m_isStill && isTurned);
    m_form->setRowVisible(m_replay->parentWidget(), !m_isStill && isTurned);
    showPins(turn);
    const auto problem = turn["problem"_L1].toString(), check = turn["check"_L1].toString(), refused = turn["refused"_L1].toString();
    m_check->setText(problem.isEmpty() && !check.isEmpty() ? tr("%1 ✓").arg(check) : check);
    colourWords(*m_check, problem.isEmpty() ? rightColour(palette()) : wrongColour(palette()));
    m_form->setRowVisible(m_check, !check.isEmpty());
    m_form->setRowVisible(m_onAxis, !problem.isEmpty() && refused.isEmpty());
    QStringList notes;
    for (const auto &note : turn["notes"_L1].toArray())
        notes << note.toString();
    if (const auto length = turn["pinLength"_L1].toString(); refused.isEmpty() && !length.isEmpty())
        notes << length;
    m_notes->setText(notes.join(u"\n"_s));
    m_form->setRowVisible(m_notes, !notes.isEmpty());
    m_needed = turn["margin"_L1].toDouble();
    m_foot->setRowVisible(m_useMargin, m_hasMargin && m_needed > 0);
    refuse(refused);
    setAcceptable(!turn.isEmpty() && refused.isEmpty());
}
