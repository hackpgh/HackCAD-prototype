#include "relief_panel.h"

#include "flow_layout.h"
#include "length_field.h"
#include "place_fields.h"
#include "project.h"
#include "relief_source.h"
#include "stock_facts.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int SMOOTH_PART = 4, FADE_PART = 2; ///< The most smoothing and the widest fade, as parts of the shorter side; the core has the same.
constexpr double WORTH_SAYING = 0.05;         ///< In mm: how far a place may be off the picture before the panel says it.
constexpr double SMALLEST_SHOWN = 0.0254;     ///< In mm: 0.001 in.
constexpr int COARSE = 256;                   ///< So many levels may show as steps (DLG-CAM-05.S2).

/** A length as a field takes it that reads back as the same one: a model is kept in true scale (R-CAM-032 C3). */
QString fieldText(Project &project, double length) {
    const auto shown = exactLength(project, length);
    if (const auto back = project.readLength(shown); back && std::abs(*back - length) < 0.0005)
        return shown;
    return QString::number(length, 'f', 4) + u" mm"_s;
}

/** The height of a step between two levels; a fine one would be rounded to 0 in inches. */
QString stepText(const Project &project, double step) {
    return step < SMALLEST_SHOWN ? ReliefPanel::tr("less than %1").arg(exactLength(project, SMALLEST_SHOWN)) : exactLength(project, step);
}

const std::array MAY_BE_EMPTY{u"stock"_s, u"smoothing"_s, u"fade"_s};

} // namespace

ReliefPanel::ReliefPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_source(new ReliefSource(project, this)), m_lengths(*this, project),
      m_linked(new QCheckBox(tr("Keep the shape of the picture"))), m_linkedHeight(new QLabel), m_trueScale(new QPushButton(tr("True scale"))),
      m_white(new QRadioButton(tr("White"))), m_black(new QRadioButton(tr("Black"))), m_on(new QLabel),
      m_noFace(crossOf(tr("Put it at the origin instead"))), m_place(new PlaceFields(project, this)), m_notes(new WrappedLabel), m_problem(new QLabel),
      m_warning(new QLabel) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows); // large letters
    m_source->addTo(*m_form, m_parts);
    connect(m_source, &ReliefSource::picked, this, &ReliefPanel::startFromPicture);
    connect(m_source, &ReliefSource::edited, this, &ReliefPanel::changed);

    const auto add = [&](const QString &key, const QString &label, const QString &spoken, const QString &tip) {
        auto *made = m_lengths.add(*m_form, key, label, spoken, tip);
        connect(made, &ValueField::formulaChanged, this, &ReliefPanel::changed);
        return made;
    };
    add(u"width"_s, tr("Width"), tr("relief width"), tr("From the first to the last column of the picture"));
    m_parts.append({m_linked, "DLG-CAM-05.E2"_L1});
    m_linked->setToolTip(tr("The height follows from the width. Without this the picture can be stretched."));
    m_form->addRow(m_linked);
    add(u"height"_s, tr("Height"), tr("relief height"), tr("From the first to the last row of the picture"));
    m_linkedHeight->setObjectName(u"reliefLinkedHeight"_s);
    m_form->addRow(tr("Height"), m_linkedHeight);
    add(u"depth"_s, tr("Maximum depth"), tr("relief depth"), tr("From the highest to the lowest place"));
    m_trueScale->setObjectName(u"reliefTrueScale"_s);
    m_trueScale->setToolTip(tr("Width, height and depth as the model has them"));
    m_form->addRow(m_trueScale);
    add(u"base"_s, tr("Base"), tr("relief base"), tr("How much is left under the lowest place"));
    auto *stock = add(u"stock"_s, tr("Stock thickness"), tr("stock thickness"), tr("Depth and base have to fit into it. Empty: not checked."));
    stock->setMayBeEmpty(true);
    m_parts.append({stock, "DLG-CAM-05.E3"_L1});
    connect(m_linked, &QCheckBox::toggled, this, [this](bool on) {
        if (const auto height = linkedHeight(); !on && !m_filling && height)
            setLength(u"height"_s, *height); // starts where it was
        changed();
    });
    connect(m_trueScale, &QPushButton::clicked, this, [this] {
        useModelSizes();
        changed();
    });

    auto *high = new QWidget;
    auto *ends = new FlowLayout(high); // wide letters take two lines
    ends->setContentsMargins(0, 0, 0, 0);
    for (auto *button : {m_white, m_black}) {
        ends->addWidget(button);
        button->installEventFilter(this);
    }
    m_white->setAccessibleName(tr("White is high"));
    m_black->setAccessibleName(tr("Black is high"));
    addPart(m_parts, *m_form, tr("High is"), m_white, high, "DLG-CAM-05.E4"_L1);
    connect(m_white, &QRadioButton::toggled, this, &ReliefPanel::changed);

    m_smooth = addSlider(u"smoothing"_s, tr("Smoothing"), tr("Rounds steps and noise away over this distance"), SMOOTH_PART);
    m_parts.append({m_smooth->parentWidget(), "DLG-CAM-05.E5"_L1});
    m_fade = addSlider(u"fade"_s, tr("Edge fade"), tr("Levels the relief out over this distance from its edges"), FADE_PART);

    m_on->setWordWrap(true);
    m_on->setObjectName(u"reliefGround"_s);
    addPart(m_parts, *m_form, tr("Place"), m_on, rowOf(m_on, m_noFace), "DLG-CAM-05.E8"_L1);
    connect(m_noFace, &QToolButton::clicked, this, &ReliefPanel::clearWanted);
    m_direction = addChoice(*m_form, u"reliefDirection"_s, tr("Direction"),
                            tr("Up: it stands on the face. Down: its highest place is level with the face, for a pocket of the same size."), {{tr("Up"), true}, {tr("Down"), false}});
    m_direction->installEventFilter(this);
    connect(m_direction, &QComboBox::currentIndexChanged, this, &ReliefPanel::changed);
    m_place->addTo(*m_form);
    connect(m_place, &PlaceFields::edited, this, &ReliefPanel::changed);

    m_notes->setObjectName(u"reliefNotes"_s);
    m_notes->keepAllLines();
    m_form->addRow(m_notes);
    addScrolled(*layout, fields);
    auto *foot = addFoot(*layout);
    for (auto *label : {m_problem, m_warning}) {
        showsWordsFrom(*label, WordsFrom::core);
        label->setWordWrap(true);
        foot->addRow(label);
    }
    m_problem->setObjectName(u"reliefProblem"_s);
    m_warning->setObjectName(u"reliefWarning"_s);
    const auto buttons = addOkCancel(*layout, "relief"_L1);
    m_ok = buttons.ok;
    m_parts.append({m_ok, "DLG-CAM-05.E7"_L1});
    attachStatus(*this, *foot, *m_problem, m_warning, *m_ok);
    connect(buttons.ok, &QPushButton::clicked, this, &ReliefPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &ReliefPanel::cancelled);
    nameParts(false);
}

/** A row with a slider and its field (DLG-CAM-05 E5, A1); the slider goes as far as the core takes it, a part of the shorter side. */
QSlider *ReliefPanel::addSlider(const QString &key, const QString &label, const QString &tip, int part) {
    auto *field = m_lengths.add(*m_form, key, label, label.toLower(), tip);
    field->setMayBeEmpty(true);
    auto *slider = new QSlider(Qt::Horizontal);
    slider->setObjectName(key + u"Slider"_s);
    slider->setAccessibleName(label);
    slider->setToolTip(tip);
    slider->setRange(0, 100);
    auto *row = qobject_cast<QHBoxLayout *>(field->parentWidget()->layout());
    row->insertWidget(0, slider, 1);
    row->setStretch(1, 1);
    connect(slider, &QSlider::valueChanged, this, [this, key, part](int value) {
        const auto side = shorterSide();
        if (!side)
            return;
        // whole hundredths, rounded down: never more than the core takes
        setLength(key, std::floor(*side / part * value) / 100);
        changed();
    });
    connect(field, &ValueField::formulaChanged, this, &ReliefPanel::changed);
    return slider;
}

ValueField &ReliefPanel::field(const QString &key) const { return *m_lengths.field(key); }

QString ReliefPanel::notes() const { return m_notes->text(); }

void ReliefPanel::setLength(const QString &key, double length) { field(key).setFormula(length > 0 ? fieldText(m_project, length) : QString()); }

std::optional<double> ReliefPanel::length(const QString &key) const {
    const auto formula = field(key).liveFormula();
    return formula.isEmpty() ? std::nullopt : m_project.readLength(formula);
}

// trace: R-CAM-031.C5
std::optional<double> ReliefPanel::linkedHeight() const {
    const auto width = length(u"width"_s);
    const auto &report = m_source->picture().report;
    const double across = report["across"_L1].toDouble(), down = report["down"_L1].toDouble();
    return width && across > 0 && down > 0 ? std::optional(*width * down / across) : std::nullopt;
}

std::optional<double> ReliefPanel::shorterSide() const {
    const auto width = length(u"width"_s), height = m_linked->isChecked() ? linkedHeight() : length(u"height"_s);
    return width && height && *width > 0 && *height > 0 ? std::optional(std::min(*width, *height)) : std::nullopt;
}

void ReliefPanel::reset() {
    m_filling = true;
    m_edits = false;
    m_marks = {};
    m_source->reset();
    m_lengths.start(u"width"_s, u"4 in"_s, u"100 mm"_s);
    m_lengths.start(u"height"_s, u"4 in"_s, u"100 mm"_s);
    m_lengths.start(u"depth"_s, u"1/4 in"_s, u"5 mm"_s);
    m_lengths.start(u"base"_s, u"1/8 in"_s, u"3 mm"_s);
    for (const auto &key : MAY_BE_EMPTY)
        field(key).setFormula({});
    m_linked->setChecked(true);
    m_white->setChecked(true);
    m_place->load({});
    setGround(Ground::origin);
    m_ok->setText(tr("Create relief"));
    m_filling = false;
    showState();
    refuse({});
    warn({});
    setAcceptable(false);
}

void ReliefPanel::load(const QString &relief, const QJsonObject &settings, const QJsonObject &formulas) {
    reset();
    m_filling = true;
    m_edits = true;
    m_source->load(relief);
    m_lengths.load(settings, formulas);
    for (const auto &key : MAY_BE_EMPTY)
        if (!settings.contains(key)) // or it would be 0
            field(key).setFormula({});
    m_linked->setChecked(!settings.contains("height"_L1));
    highButton(settings["high"_L1].toString() != "black"_L1).setChecked(true);
    m_place->load(settings);
    m_ok->setText(tr("OK"));
    m_filling = false;
    setGround(!settings.contains("face"_L1) ? Ground::origin : settings.contains("at"_L1) ? Ground::round : Ground::flat);
    m_filling = true;
    m_direction->setCurrentIndex(settings["raised"_L1].toBool() ? 0 : 1);
    m_filling = false;
    showState();
}

void ReliefPanel::setGround(Ground ground) {
    const bool filling = std::exchange(m_filling, true);
    if ((ground == Ground::origin) != (m_ground == Ground::origin) || !m_edits)
        m_direction->setCurrentIndex(ground == Ground::origin ? 1 : 0);
    m_ground = ground;
    m_filling = filling;
    showState();
}

// trace: R-CAM-032.C3
void ReliefPanel::useModelSizes() {
    const auto &model = m_source->model();
    if (!model)
        return;
    const bool filling = std::exchange(m_filling, true);
    m_linked->setChecked(true);
    setLength(u"width"_s, model->width);
    setLength(u"height"_s, model->height);
    setLength(u"depth"_s, model->range);
    m_white->setChecked(true);
    m_filling = filling;
}

/** A model starts in true scale; a picture has no size, so what stands in the fields stays. */
void ReliefPanel::startFromPicture() { useModelSizes(); }

void ReliefPanel::changed() {
    if (m_filling)
        return;
    showState();
    emit edited();
}

void ReliefPanel::showAccuracy(const QJsonObject &marks) {
    m_marks = marks;
    showState();
}

// trace: R-CAM-031.C6, C7
std::optional<ReliefPanel::Wrong> ReliefPanel::wrong() const {
    const auto needed = [&](const QString &key, const QString &reason) -> std::optional<Wrong> {
        const auto value = length(key);
        return !value || *value < 0.001 ? std::optional(Wrong{key, reason}) : std::nullopt;
    };
    if (auto why = needed(u"width"_s, tr("The width has to be more than 0.")))
        return why;
    if (auto why = m_linked->isChecked() ? std::nullopt : needed(u"height"_s, tr("The height has to be more than 0.")))
        return why;
    if (auto why = needed(u"depth"_s, tr("The depth has to be more than 0.")))
        return why;
    if (auto why = needed(u"base"_s, tr("The base has to be more than 0.")))
        return why;
    const auto stock = length(u"stock"_s);
    const double whole = *length(u"depth"_s) + *length(u"base"_s);
    if (stock && whole > *stock + 1e-6) // DLG-CAM-05.S3
        return Wrong{u"depth"_s, tr("Leaves nothing below the carving: depth and base are %1 together, and the stock is %2 thick.")
                                     .arg(lengthWords(m_project, whole), lengthWords(m_project, *stock))};
    if (const auto side = shorterSide())
        for (const auto &[key, part, reason] : {std::tuple(u"smoothing"_s, SMOOTH_PART, tr("The smoothing can be %1 at most: a quarter of the shorter side.")),
                                                std::tuple(u"fade"_s, FADE_PART, tr("The edge fade can be %1 at most: half of the shorter side."))})
            if (const auto value = length(key); value && *value > *side / part + 1e-6)
                return Wrong{key, reason.arg(lengthWords(m_project, *side / part))};
    return std::nullopt;
}

QString ReliefPanel::missing() const {
    if (!m_source->hasPicture())
        return !m_source->problem().isEmpty() ? m_source->problem()
               : m_source->isReading()        ? tr("The picture is still being read.")
                                              : tr("Choose a grayscale picture, or use a model");
    const auto why = wrong();
    return why ? why->reason : QString();
}

void ReliefPanel::showState() {
    const bool isLinked = m_linked->isChecked();
    const auto height = linkedHeight();
    m_form->setRowVisible(field(u"height"_s).parentWidget(), !isLinked);
    m_form->setRowVisible(m_linkedHeight, isLinked && height);
    m_linkedHeight->setText(height ? lengthWords(m_project, *height) : QString());
    m_form->setRowVisible(m_trueScale, m_source->model().has_value());
    const auto side = shorterSide();
    for (const auto &[slider, key, part] : {std::tuple(m_smooth, u"smoothing"_s, SMOOTH_PART), std::tuple(m_fade, u"fade"_s, FADE_PART)}) {
        const QSignalBlocker quiet(slider);
        slider->setEnabled(side.has_value());
        slider->setValue(side ? int(std::lround(length(key).value_or(0) / (*side / part) * 100)) : 0);
    }
    m_on->setText(m_ground == Ground::origin ? tr("At the origin") : m_ground == Ground::flat ? tr("On the picked face") : tr("Around the picked face"));
    m_noFace->setVisible(m_ground != Ground::origin);
    m_place->show(m_ground != Ground::round, true);
    const auto bad = m_source->hasPicture() ? wrong() : std::nullopt;
    m_lengths.showUnfit(bad ? bad->key : QString());

    QStringList notes;
    const QLocale locale;
    if (m_source->hasPicture()) {
        const int levels = m_source->picture().report["levels"_L1].toInt();
        const auto depth = length(u"depth"_s);
        if (levels > 1 && levels <= COARSE && depth && length(u"smoothing"_s).value_or(0) <= 0) // DLG-CAM-05.S2
            notes << tr("This picture has %1 levels, so steps of %2 may show. Smoothing hides them.").arg(levels).arg(stepText(m_project, *depth / (levels - 1)));
        if (const auto &model = m_source->model()) {
            if (model->hidden > 0) // R-CAM-032 C6
                notes << (model->hidden < 0.001 ? tr("Less than 0.1 % of the surface lies under an overhang and is not carved.")
                                                : tr("%1 % of the surface lies under an overhang and is not carved.").arg(locale.toString(model->hidden * 100, 'f', 1)));
            if (model->isCoarser)
                notes << tr("The body is large, so its height is read every %1 only.").arg(lengthWords(m_project, model->spacing));
            notes << tr("The relief stays as it is when the model changes.");
        }
        if (const double off = m_marks["off"_L1].toDouble(); off > WORTH_SAYING)
            notes << tr("Fine details are rounded: up to %1 off the picture, more than %2 on %3 % of the area.")
                         .arg(exactLength(m_project, off), exactLength(m_project, WORTH_SAYING), locale.toString(m_marks["shareOff"_L1].toDouble() * 100, 'f', 1));
    }
    notes << tr("HackCAD has no cuts for reliefs yet: a milling job leaves it uncut. It can be printed or exported.");
    m_notes->showText(notes.join(u"\n"_s));
}

bool ReliefPanel::read() {
    m_place->read();
    return m_lengths.enter();
}

QJsonObject ReliefPanel::arguments() const {
    auto args = m_lengths.arguments();
    for (const auto &key : args.keys())
        if (args[key].isString() && args[key].toString().isEmpty())
            args.remove(key);
    if (m_linked->isChecked())
        args.remove("height"_L1);
    if (!m_source->isStored())
        args.insert("depths"_L1, m_source->picture().kept);
    args.insert("high"_L1, m_white->isChecked() ? u"white"_s : u"black"_s);
    args.insert("raised"_L1, m_direction->currentData().toBool());
    m_place->addArguments(args);
    if (m_ground == Ground::round) { // it lies around the place that was clicked
        args.remove("x"_L1);
        args.remove("y"_L1);
    }
    return args;
}

void ReliefPanel::enter() {
    if (m_source->hasPicture())
        m_lengths.enterFirst();
    else
        m_source->focus();
}

void ReliefPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : part == m_ok ? u"reliefOk"_s : QString());
}

bool ReliefPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return ToolPanel::eventFilter(watched, event);
}
