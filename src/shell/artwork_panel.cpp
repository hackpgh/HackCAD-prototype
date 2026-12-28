#include "artwork_panel.h"

#include "drawing_fields.h"
#include "length_field.h"
#include "parameters.h"
#include "place_fields.h"
#include "project.h"
#include "region_pick.h"
#include "sketch_canvas.h"
#include "step_edit.h"
#include "stock_facts.h"
#include "text_fields.h"
#include "translations.h"
#include "value_field.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** The rows of some length fields. */
void showLengths(QFormLayout &form, const LengthFields &fields, std::initializer_list<QString> keys, bool shown) {
    for (const auto &key : keys)
        form.setRowVisible(fields.field(key)->parentWidget(), shown);
}

} // namespace

ArtworkPanel::ArtworkPanel(Project &project, Settings &settings, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_source(new QComboBox), m_sketch(new QComboBox), m_preset(new QComboBox), m_direction(new QComboBox),
      m_text(new TextFields(project, settings, TextFields::LostFont::Replaces, this)), m_drawing(new DrawingFields(project, this)),
      m_place(new PlaceFields(project, this)), m_height(*this, project), m_scale(*this, project), m_span(*this, project), m_depth(*this, project),
      m_bit(*this, project), m_zero(new QLabel), m_problem(new QLabel), m_warning(new QLabel), m_noZero(crossOf(tr("Take the opening away"))),
      m_leftRight(new QCheckBox(tr("Left-right rule"))), m_through(new QCheckBox(tr("Through"))), m_result(new QButtonGroup(this)) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    const auto edits = [this] { changed(); };
    const auto choices = [&](QComboBox *box, const QString &name, const QList<std::pair<QString, QString>> &items) {
        for (const auto &[id, words] : items)
            box->addItem(words, id);
        mayBeNarrow(*box);
        box->setAccessibleName(name);
        box->installEventFilter(this);
    };

    choices(m_source, tr("Source"), {{u"text"_s, tr("Text")}, {u"drawing"_s, tr("Drawing file")}, {u"sketch"_s, tr("Sketch")}, {u"scale"_s, tr("Scale")}});
    addPart(m_parts, *m_form, tr("Source"), m_source, rowOf(m_source), "SCR-MODEL-14.E1"_L1);
    connect(m_source, &QComboBox::currentIndexChanged, this, [this] {
        showRows();
        changed();
    });
    choices(m_preset, tr("Preset"), {{QString(), tr("None")}, {u"fence"_s, tr("Fence scale")}});
    m_preset->setToolTip(tr("Two rules for the fence of a router table, one at each end of it, with zero at the bit"));
    m_presetRow = addPart(m_parts, *m_form, tr("Preset"), m_preset, rowOf(m_preset), "SCR-MODEL-14.E7"_L1);
    connect(m_preset, &QComboBox::currentIndexChanged, this, [this] { choosePreset(); });

    m_text->addTo(*m_form);
    m_parts.append({&m_text->words(), "SCR-MODEL-14.E2"_L1});
    connect(m_text, &TextFields::edited, this, edits);
    connect(m_text, &TextFields::entered, this, &ArtworkPanel::accepted);
    m_height.add(*m_form, u"height"_s, tr("Height"), tr("text height"), tr("How high a capital H is"));

    m_drawing->addTo(*m_form);
    m_parts.append({&m_drawing->width(), "SCR-MODEL-14.E3"_L1});
    m_parts.append({&m_drawing->reportRow(), "SCR-MODEL-14.E9"_L1});
    connect(m_drawing, &DrawingFields::edited, this, edits);
    connect(m_drawing, &DrawingFields::entered, this, &ArtworkPanel::accepted);

    const auto row = [&](const QString &name, QWidget *field, QWidget *beside = nullptr) {
        auto *label = new QLabel(name);
        label->setBuddy(field);
        auto *whole = rowOf(field, beside);
        m_form->addRow(label, whole);
        return whole;
    };
    mayBeNarrow(*m_sketch);
    m_sketch->setAccessibleName(tr("Sketch"));
    m_sketch->setPlaceholderText(tr("Pick a sketch"));
    m_sketch->setToolTip(tr("All closed shapes of the sketch go on the face"));
    m_sketch->installEventFilter(this);
    m_sketchRow = row(tr("Sketch"), m_sketch);
    connect(m_sketch, &QComboBox::currentIndexChanged, this, [this] {
        const auto id = m_sketch->currentData().toString();
        const auto state = id.isEmpty() ? std::nullopt : readSketch(m_project, id);
        m_regions = state ? materialRegions(*state) : QStringList();
        changed();
    });

    m_parts.append({m_scale.add(*m_form, u"length"_s, tr("Length"), tr("scale length"), tr("From zero to the end of the scale")),
                    "SCR-MODEL-14.E6"_L1});
    m_scale.add(*m_form, u"tick"_s, tr("Tick every"), tr("tick distance"), tr("How far it is from line to line"));
    m_scale.add(*m_form, u"numberEvery"_s, tr("Number every"), tr("number distance"), tr("How far it is from number to number, a multiple of the ticks"));
    m_zero->setWordWrap(true);
    m_zeroRow = row(tr("Zero point"), m_zero, m_noZero);
    connect(m_noZero, &QToolButton::clicked, this, [this] { setOpening({}); });
    choices(m_direction, tr("Direction"),
            {{u"right"_s, tr("Left to right")}, {u"left"_s, tr("Right to left")}, {u"up"_s, tr("Front to back")}, {u"down"_s, tr("Back to front")}});
    m_directionRow = row(tr("Direction"), m_direction);
    connect(m_direction, &QComboBox::currentIndexChanged, this, edits);
    m_leftRight->setToolTip(tr("Adds a rule to both sides of the bit opening"));
    m_form->addRow(m_leftRight);
    m_parts.append({m_leftRight, "SCR-MODEL-14.E8"_L1});
    connect(m_leftRight, &QCheckBox::toggled, this, edits);
    auto *span = m_span.add(*m_form, u"span"_s, tr("Rules apart"), tr("distance between the rules"),
                            tr("From one rule to the other, as far as the ends of the fence; empty for as far as the face lets them, up to 24 in"));
    span->setMayBeEmpty(true);
    m_parts.append({span, "SCR-MODEL-14.E10"_L1});

    auto *results = new QWidget;
    auto *resultRow = new QHBoxLayout(results);
    resultRow->setContentsMargins(0, 0, 0, 0);
    resultRow->setSpacing(0);
    for (const bool raise : {true, false}) {
        auto *button = new QToolButton;
        button->setText(raise ? tr("Emboss (raise)") : tr("Engrave (sink)"));
        button->setAccessibleName(button->text());
        button->setCheckable(true);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_result->addButton(button, raise ? 1 : 0);
        resultRow->addWidget(button);
    }
    m_form->addRow(new QLabel(tr("Result"))); // above its two choices, which need the whole width
    m_form->addRow(results);
    m_parts.append({results, "SCR-MODEL-14.E4"_L1});
    connect(m_result, &QButtonGroup::idToggled, this, [this](int, bool on) {
        if (on)
            chooseResult();
    });
    auto *depth = m_depth.add(*m_form, u"depth"_s, tr("Depth"), tr("depth"), tr("How far it stands out of the face, or goes into it"));
    m_depthName = qobject_cast<QLabel *>(m_form->labelForField(depth->parentWidget()));
    m_through->setToolTip(tr("Cuts the shapes out through the whole part, as a stencil"));
    m_form->addRow(m_through);
    m_parts.append({m_through, "SCR-MODEL-14.E11"_L1});
    connect(m_through, &QCheckBox::toggled, this, [this] {
        showRows();
        changed();
    });
    auto *bit = m_bit.add(*m_form, u"bit"_s, tr("Thinnest line"), tr("width of the bit or nozzle"),
                          tr("How wide the bit or the nozzle is, to be told about lines it cannot make; empty for the nozzle of the printer"));
    bit->setMayBeEmpty(true);
    m_parts.append({bit, "SCR-MODEL-14.E12"_L1});

    m_place->addTo(*m_form);
    m_parts.append({&m_place->right(), "SCR-MODEL-14.E5"_L1});
    connect(m_place, &PlaceFields::edited, this, edits);

    for (auto *label : {m_problem, m_warning}) {
        showsWordsFrom(*label, WordsFrom::core); // why it cannot be made, or what to look at
        label->setWordWrap(true);
        m_form->addRow(label);
    }
    m_problem->setObjectName(u"artworkProblem"_s);
    m_warning->setObjectName(u"artworkWarning"_s);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, "artwork"_L1);
    m_ok = buttons.ok;
    attachStatus(*this, *m_form, *m_problem, m_warning, *m_ok);
    connect(buttons.ok, &QPushButton::clicked, this, &ArtworkPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &ArtworkPanel::cancelled);
    m_result->button(1)->setChecked(true);
    nameParts(false);
}

void ArtworkPanel::changed() {
    if (!m_filling)
        emit edited();
}

void ArtworkPanel::reset(bool engrave) {
    m_filling = true;
    m_opening = {};
    m_keptSketch.clear();
    m_keptRegions.clear();
    m_source->setCurrentIndex(0);
    m_preset->setCurrentIndex(0);
    m_direction->setCurrentIndex(0);
    m_sketch->setCurrentIndex(-1);
    m_leftRight->setChecked(false);
    m_through->setChecked(false);
    m_text->reset();
    m_drawing->reset();
    m_place->load({});
    m_height.start(u"height"_s, u"1/2 in"_s, u"10 mm"_s);
    m_scale.start(u"length"_s, u"4 in"_s, u"100 mm"_s);
    m_scale.start(u"tick"_s, u"1/4 in"_s, u"5 mm"_s);
    m_scale.start(u"numberEvery"_s, u"1 in"_s, u"10 mm"_s);
    field(u"span"_s).setFormula({});
    field(u"bit"_s).setFormula({});
    m_result->button(engrave ? 0 : 1)->setChecked(true);
    startDepth();
    m_onFlat = true;
    m_filling = false;
    showRows();
    refuse({});
    warn({});
    setAcceptable(true);
}

/** Raised, two or three layers of a print show well; sunk, 0.02 in is what the scale of a router table takes. */
void ArtworkPanel::startDepth() { m_depth.start(u"depth"_s, isRaised() ? u"0.6 mm"_s : u"0.02 in"_s, isRaised() ? u"0.6 mm"_s : u"0.5 mm"_s); }

void ArtworkPanel::chooseResult() {
    if (!m_filling)
        startDepth();
    showRows();
    changed();
}

// trace: R-FEAT-029.C4
void ArtworkPanel::choosePreset() {
    if (!m_filling && isFence()) { // SCR-MODEL-14.E7
        const bool filling = std::exchange(m_filling, true);
        field(u"length"_s).setFormula(u"7 1/2 in"_s);
        field(u"tick"_s).setFormula(u"1/4 in"_s);
        field(u"numberEvery"_s).setFormula(u"1 in"_s);
        m_result->button(0)->setChecked(true);
        field(u"depth"_s).setFormula(u"0.02 in"_s);
        m_filling = filling;
    }
    showRows();
    changed();
}

void ArtworkPanel::showRows() {
    const auto from = source();
    const bool scale = from == "scale"_L1, fence = isFence();
    m_text->show(from == "text"_L1);
    showLengths(*m_form, m_height, {u"height"_s}, from == "text"_L1);
    m_drawing->show(from == "drawing"_L1);
    m_form->setRowVisible(m_sketchRow, from == "sketch"_L1);
    m_form->setRowVisible(m_presetRow, scale);
    showLengths(*m_form, m_scale, {u"length"_s, u"tick"_s, u"numberEvery"_s}, scale);
    m_form->setRowVisible(m_zeroRow, scale);
    m_form->setRowVisible(m_directionRow, scale);
    m_form->setRowVisible(m_leftRight, fence);
    showLengths(*m_form, m_span, {u"span"_s}, fence);
    showLengths(*m_form, m_depth, {u"depth"_s}, isRaised() || !m_through->isChecked());
    m_form->setRowVisible(m_through, !isRaised());
    m_place->show(from != "sketch"_L1 && m_onFlat, from != "sketch"_L1 && !fence);
    m_depthName->setText(isRaised() ? tr("Height") : tr("Depth"));
    field(u"depth"_s).line()->setAccessibleName(isRaised() ? tr("Height") : tr("Depth"));
    m_zero->setText(!m_opening.isEmpty() ? (fence ? tr("Bit opening") : tr("Round opening")) : fence ? tr("Click the bit opening") : tr("Middle of the face"));
    m_noZero->setVisible(!m_opening.isEmpty());
    m_direction->setEnabled(!fence);
    if (fence) { // the rules of a fence run towards it
        const bool filling = std::exchange(m_filling, true);
        m_direction->setCurrentIndex(m_direction->findData(u"up"_s));
        m_filling = filling;
    }
}

void ArtworkPanel::setSketches(const QList<std::pair<QString, QString>> &sketches) {
    const auto chosen = m_sketch->currentData().toString();
    const bool filling = std::exchange(m_filling, true);
    m_sketch->clear();
    for (const auto &[id, name] : sketches)
        m_sketch->addItem(name, id);
    m_sketch->setCurrentIndex(m_sketch->findData(chosen));
    m_filling = filling;
}

void ArtworkPanel::load(const QJsonObject &settings, const QJsonObject &formulas, const QJsonObject &report) {
    reset(!settings["raise"_L1].toBool());
    m_filling = true;
    const auto text = [&](const QString &key) { return settingText(m_project, settings, formulas, key); };
    setSource(settings["source"_L1].toString());
    if (source() == "text"_L1) {
        m_text->load(settings["words"_L1].toString(), settings["font"_L1].toString(QString()));
        m_height.load(settings, formulas);
    } else if (source() == "drawing"_L1) {
        m_drawing->load(settings["file"_L1].toString(), report, settings["closeGaps"_L1].toBool(), settings.contains("width"_L1) ? text(u"width"_s) : QString());
    } else if (source() == "sketch"_L1) {
        useSketch(settings["sketch"_L1].toString());
        m_keptSketch = settings["sketch"_L1].toString();
        for (const auto &region : settings["regions"_L1].toArray())
            m_keptRegions << region.toString();
    } else {
        m_preset->setCurrentIndex(std::max(0, m_preset->findData(settings["preset"_L1].toString())));
        m_scale.load(settings, formulas);
        m_opening = settings["opening"_L1].toObject();
        if (!isFence())
            m_direction->setCurrentIndex(std::max(0, m_direction->findData(settings["direction"_L1].toString())));
        m_leftRight->setChecked(settings["leftRight"_L1].toBool());
        if (settings.contains("span"_L1))
            m_span.load(settings, formulas);
    }
    m_through->setChecked(settings["through"_L1].toBool());
    if (settings.contains("depth"_L1))
        m_depth.load(settings, formulas);
    if (settings.contains("bit"_L1))
        m_bit.load(settings, formulas);
    m_place->load(settings);
    m_filling = false;
    showRows();
}

QString ArtworkPanel::source() const { return m_source->currentData().toString(); }

void ArtworkPanel::setSource(const QString &source) { m_source->setCurrentIndex(std::max(0, m_source->findData(source))); }

void ArtworkPanel::useSketch(const QString &sketch) {
    setSource(u"sketch"_s);
    m_sketch->setCurrentIndex(m_sketch->findData(sketch));
}

bool ArtworkPanel::isFence() const { return source() == "scale"_L1 && m_preset->currentData().toString() == "fence"_L1; }

void ArtworkPanel::setOpening(const QJsonObject &edge) {
    m_opening = edge;
    showRows();
    changed();
}

bool ArtworkPanel::isRaised() const { return m_result->checkedId() == 1; }

void ArtworkPanel::setOnFlat(bool flat) {
    m_onFlat = flat;
    showRows();
}

QList<const LengthFields *> ArtworkPanel::shownLengths() const {
    QList<const LengthFields *> all{&m_bit};
    if (source() == "text"_L1)
        all << &m_height;
    if (source() == "scale"_L1)
        all << &m_scale;
    if (isFence())
        all << &m_span;
    if (isRaised() || !m_through->isChecked())
        all << &m_depth;
    return all;
}

QString ArtworkPanel::missing() const {
    if (source() == "text"_L1)
        return m_text->problem();
    if (source() == "drawing"_L1)
        return m_drawing->hasDrawing() ? QString() : !m_drawing->problem().isEmpty() ? m_drawing->problem() : m_drawing->isReading() ? tr("The file is still being read.") : tr("Choose a drawing file, or drop one on a face");
    if (source() == "sketch"_L1)
        return m_sketch->currentIndex() < 0 ? tr("Pick a sketch with a closed shape") : QString();
    return isFence() && m_opening.isEmpty() ? tr("Click the bit opening to set zero") : QString();
}

bool ArtworkPanel::read() {
    m_place->read();
    if (source() == "drawing"_L1 && !m_drawing->enter())
        return false;
    for (const auto *fields : shownLengths())
        if (!fields->enter())
            return false;
    return true;
}

QJsonObject ArtworkPanel::arguments() const {
    QJsonObject args{{u"source"_s, source()}};
    if (source() == "text"_L1) {
        m_text->addArguments(args);
    } else if (source() == "drawing"_L1) {
        m_drawing->addArguments(args);
    } else if (source() == "sketch"_L1) {
        const auto sketch = m_sketch->currentData().toString();
        args.insert("sketch"_L1, sketch);
        args.insert("regions"_L1, QJsonArray::fromStringList(sketch == m_keptSketch ? m_keptRegions : m_regions));
    } else {
        if (isFence())
            args.insert("preset"_L1, u"fence"_s);
        else
            args.insert("direction"_L1, m_direction->currentData().toString());
        if (!m_opening.isEmpty())
            args.insert("opening"_L1, m_opening);
        if (isFence() && m_leftRight->isChecked())
            args.insert("leftRight"_L1, true);
    }
    auto create = createArgument(source() == "drawing"_L1 ? m_drawing->width().create() : QList<NewParameter>());
    for (const auto *fields : shownLengths()) {
        const auto lengths = fields->arguments();
        for (auto at = lengths.begin(); at != lengths.end(); ++at)
            if (at.key() == "create"_L1)
                for (const auto &one : at.value().toArray())
                    create.append(one);
            else if (!at.value().toString().isEmpty())
                args.insert(at.key(), at.value());
    }
    if (!create.isEmpty())
        args.insert("create"_L1, create);
    if (isRaised())
        args.insert("raise"_L1, true);
    else if (m_through->isChecked())
        args.insert("through"_L1, true);
    if (source() != "sketch"_L1) {
        m_place->addArguments(args);
        if (!m_onFlat) {
            args.remove("x"_L1);
            args.remove("y"_L1);
        }
        if (isFence())
            args.remove("angle"_L1);
    }
    return args;
}

void ArtworkPanel::enter() {
    if (source() == "text"_L1)
        m_text->words().setFocus(Qt::OtherFocusReason);
    else if (source() == "drawing"_L1)
        m_drawing->focus();
    else if (source() == "sketch"_L1)
        m_depth.enterFirst();
    else
        m_scale.enterFirst();
}

void ArtworkPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

QAbstractButton &ArtworkPanel::resultButton(bool raise) const { return *m_result->button(raise ? 1 : 0); }

ValueField &ArtworkPanel::field(const QString &key) const {
    for (const auto *fields : {&m_height, &m_scale, &m_span, &m_depth, &m_bit})
        if (auto *found = fields->field(key))
            return *found;
    Q_UNREACHABLE();
}

QString ArtworkPanel::zeroText() const { return m_zero->text(); }

bool ArtworkPanel::eventFilter(QObject *watched, QEvent *event) {
    if (!isEnter(watched, event))
        return QWidget::eventFilter(watched, event);
    emit accepted();
    return true;
}
