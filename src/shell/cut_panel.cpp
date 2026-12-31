#include "cut_panel.h"

#include "bit_editor.h"
#include "bit_icon.h"
#include "bit_words.h"
#include "cards.h"
#include "cut_shape.h"
#include "focus_tip.h"
#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "rate_field.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "theme.h"
#include "translations.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRadioButton>
#include <QScopedValueRollback>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int PICTURE = 28; ///< Of the bit, at 100 %.

QLabel *noteOf(const QString &name, std::optional<WordsFrom> from = {}) {
    auto *note = new QLabel;
    note->setObjectName(name);
    note->setWordWrap(true);
    if (from)
        showsWordsFrom(*note, *from);
    return note;
}

std::optional<double> numberIn(const QJsonObject &object, QLatin1StringView name) {
    const auto value = object[name];
    return value.isDouble() ? std::optional(value.toDouble()) : std::nullopt;
}

QString angleText(double degrees) { return CutPanel::tr("%1°").arg(QLocale().toString(degrees, 'g', 6)); }

/** Where a bit lies, as the shop says it. */
QString placeOf(const QJsonObject &bit) {
    const auto drawer = bit["drawer"_L1].toString();
    if (!bit["owned"_L1].toBool())
        return CutPanel::tr("%1 · not in the space").arg(bit["kind"_L1].toString());
    return drawer.isEmpty() ? bit["kind"_L1].toString() : CutPanel::tr("%1 · %2").arg(drawer, bit["kind"_L1].toString());
}

} // namespace

CutPanel::CutPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_heading(headingOf(tr("Cut"))), m_line(quietLabel({})), m_name(new QLineEdit), m_types(new QComboBox),
      m_materials(new QComboBox), m_angle(new QLineEdit), m_depth(new LengthField(project)), m_picture(new QLabel), m_bitName(boldLabel({})), m_bitPlace(quietLabel({})),
      m_why(noteOf(u"SCR-CAM-02.E4"_s, WordsFrom::core)), m_missing(noteOf(u"cutNeeds"_s, WordsFrom::core)), m_use(new SentenceButton), m_other(new SentenceButton), m_library(new SentenceButton),
      m_add(new SentenceButton), m_others(new QVBoxLayout), m_presets(new QButtonGroup(this)), m_speed(new RateField(RateField::Kind::speed, project)),
      m_feed(new RateField(RateField::Kind::feed, project)), m_plunge(new RateField(RateField::Kind::feed, project)), m_perPass(new LengthField(project)), m_over(noteOf(u"cutOver"_s)), m_chipLoad(new QLabel),
      m_passes(quietLabel({})), m_limited(noteOf(u"cutLimited"_s)), m_ask(noteOf(u"cutAsk"_s, WordsFrom::core)),
      m_origin(noteOf(u"cutOrigin"_s, WordsFrom::data)), m_careful(noteOf(u"cutCareful"_s)), m_problem(noteOf(u"cutProblem"_s, WordsFrom::core)),
      m_warning(noteOf(u"cutWarning"_s, WordsFrom::core)), m_shape(new CutShape(project, *this)), m_reset(new SentenceButton) {
    auto *layout = panelLayout(*this);
    layout->addWidget(m_heading);
    auto *fields = new QWidget;
    m_form = formOf(*fields);

    m_types->setObjectName(u"cutType"_s);
    for (const auto &kind : cutKinds())
        if (!kind.isForBoards)
            m_types->addItem(kind.name, kind.id);
    m_name->setObjectName(u"cutName"_s);
    m_name->setAccessibleName(tr("Name of the cut"));
    m_line->setObjectName(u"cutLine"_s);
    m_line->setWordWrap(true);
    m_form->addRow(tr("Cut"), m_types);
    addNamedRow(*m_form, tr("Name"), m_name, rowOf(m_name), "SCR-CAM-02.E1"_L1);
    m_form->addRow(m_line);
    m_shape->addShape(*m_form);
    addNeeds(*m_form);
    m_reset->setObjectName(u"cutResetToModel"_s);
    m_reset->setText(tr("Reset to model"));
    m_reset->setToolTip(tr("Takes the sizes, the side and the depth from the model again."));
    m_form->addRow(m_reset);
    connect(m_reset, &QPushButton::clicked, this, &CutPanel::resetToModel);
    m_shape->addWay(*m_form);
    m_shape->addPath(*m_form);
    connect(m_shape, &CutShape::edited, this, &CutPanel::change);
    connect(m_shape, &CutShape::smallerWanted, this, &CutPanel::lookForSmaller);
    m_materials->setObjectName(u"cutMaterial"_s);
    m_materials->setToolTip(tr("It counts for all cuts of this job."));
    mayBeNarrow(*m_materials);
    m_form->addRow(tr("Material"), m_materials);
    m_form->addRow(makeBitCard());
    m_form->addRow(makeMissingCard());
    m_form->addRow(makePresets());
    addNumbers(*m_form);
    addScrolled(*layout, fields);

    auto *foot = addFoot(*layout);
    foot->addRow(m_problem);
    foot->addRow(m_warning);
    const auto buttons = addOkCancel(*layout, "cut"_L1);
    m_ok = buttons.ok;
    connect(buttons.ok, &QPushButton::clicked, this, [this] {
        for (auto *field : {m_speed, m_feed, m_plunge})
            field->read(); // what is typed counts, though the field still has the keys
        for (const auto &row : std::as_const(m_needs))
            row.field->read();
        m_depth->read();
        m_perPass->read();
        const auto isWrong = [](const auto *field) { return !field->problem().isEmpty(); };
        for (const auto *field : {m_speed, m_feed, m_plunge})
            if (isWrong(field)) {
                refuse(tr("%1: %2").arg(field->accessibleName(), field->problem()));
                return;
            }
        emit accepted();
    });
    connect(buttons.cancel, &QPushButton::clicked, this, &CutPanel::cancelled);
    attachStatus(*this, *foot, *m_problem, m_warning, *buttons.ok);
    refuse({});
    warn({});

    connect(m_types, &QComboBox::activated, this, [this] {
        m_type = m_types->currentData().toString();
        m_bit = {}; // it was chosen for the other cut
        m_tool.clear();
        m_typed = m_kept = {};
        m_shape->forgetDifference();
        showType();
        change();
    });
    connect(m_materials, &QComboBox::activated, this, &CutPanel::change);
}

/** What the cut asks of its bit. Each kind of cut shows its own rows. */
void CutPanel::addNeeds(QFormLayout &form) {
    const auto add = [&](const QString &id, const QString &label, const QString &tip) {
        auto *field = new LengthField(m_project);
        field->setObjectName(u"cut-"_s + id);
        field->setAccessibleName(label);
        field->explain(tip);
        showsTipOnFocus(*field);
        form.addRow(label, field);
        m_needs << NeedRow{.id = id, .field = field};
        connect(field, &LengthField::lengthChanged, this, [this, id] {
            std::ranges::find(m_needs, id, &NeedRow::id)->isTyped = true;
            change();
        });
    };
    add(u"narrowest"_s, tr("Narrowest place"), tr("How wide the narrowest place is that the bit has to go through."));
    add(u"corner"_s, tr("Inside corner"), tr("The radius of the tightest inside corner. A bit makes no corner tighter than half its width."));
    add(u"hole"_s, tr("Hole"), tr("The diameter of the hole."));
    add(u"head"_s, tr("Screw head"), tr("The diameter of the screw head."));
    add(u"line"_s, tr("Line width"), tr("How wide the engraved lines are to be."));
    m_angle->setObjectName(u"cut-angle"_s);
    m_angle->setPlaceholderText(tr("such as 82°"));
    m_angle->setAccessibleName(tr("Angle of the cone"));
    form.addRow(tr("Angle"), m_angle);
    connect(m_angle, &QLineEdit::textEdited, this, [this](const QString &text) { m_hasAngle = !text.trimmed().isEmpty(); });
    connect(m_angle, &QLineEdit::editingFinished, this, [this] {
        if (m_angle->text() != m_shownAngle)
            m_hasAngle = !m_angle->text().trimmed().isEmpty();
        change();
    });
    m_depth->setObjectName(u"cutDepth"_s);
    m_depth->setAccessibleName(tr("Depth"));
    m_depth->explain(tr("How deep the cut goes in all."));
    showsTipOnFocus(*m_depth);
    addNamedRow(form, tr("Depth"), m_depth, rowOf(m_depth), "SCR-CAM-02.E2"_L1);
    connect(m_depth, &LengthField::lengthChanged, this, [this] {
        m_hasDepth = true;
        change();
    });
}

/** The bit that suits, or the one that was chosen (E3), with the reason (E4). */
QWidget *CutPanel::makeBitCard() {
    m_bitCard = new QWidget;
    nameScreenPart(*m_bitCard, "SCR-CAM-02.E3"_L1, tr("Bit"));
    auto *column = new QVBoxLayout(m_bitCard);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 4);
    m_bitName->setObjectName(u"cutBit"_s);
    m_bitName->setWordWrap(true);
    m_bitPlace->setObjectName(u"cutBitPlace"_s);
    m_bitPlace->setWordWrap(true);
    for (auto *label : {m_bitName, m_bitPlace})
        showsWordsFrom(*label, WordsFrom::data);
    auto *words = new QVBoxLayout;
    setScaledSpacing(*words, 0);
    words->addWidget(m_bitName);
    words->addWidget(m_bitPlace);
    auto *top = new QHBoxLayout;
    setScaledSpacing(*top, 8);
    top->addWidget(m_picture, 0, Qt::AlignTop);
    top->addLayout(words, 1);
    column->addLayout(top);
    m_why->setAccessibleName(tr("Why this bit"));
    column->addWidget(m_why);
    m_use->setObjectName(u"cutUseBit"_s);
    m_other->setObjectName(u"cutOtherBit"_s);
    m_other->setText(tr("Choose another"));
    column->addWidget(m_use);
    column->addWidget(m_other);
    connect(m_use, &QPushButton::clicked, this, [this] { setBit(m_recommended); });
    connect(m_other, &QPushButton::clicked, this, &CutPanel::otherBitWanted);
    return m_bitCard;
}

/** No bit of the space suits: what others would change, and a way to add the one that does (E6). */
QWidget *CutPanel::makeMissingCard() {
    m_missingCard = new QWidget;
    nameScreenPart(*m_missingCard, "SCR-CAM-02.E6"_L1, tr("Missing bit"));
    auto *column = new QVBoxLayout(m_missingCard);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 6);
    column->addWidget(m_missing);
    setScaledSpacing(*m_others, 4);
    column->addLayout(m_others);
    m_add->setObjectName(u"cutAddBit"_s);
    m_add->setText(tr("Add bit"));
    m_add->setToolTip(tr("Opens the tool library with the sizes that this cut needs."));
    column->addWidget(m_add);
    m_library->setObjectName(u"cutFromLibrary"_s);
    m_library->setText(tr("Choose from the library"));
    column->addWidget(m_library);
    connect(m_library, &QPushButton::clicked, this, &CutPanel::otherBitWanted);
    connect(m_add, &QPushButton::clicked, this, [this] { emit newBitWanted(newBit()); });
    return m_missingCard;
}

QWidget *CutPanel::makePresets() {
    m_presetRow = new QWidget;
    nameScreenPart(*m_presetRow, "SCR-CAM-02.E5"_L1, tr("How fast"));
    auto *row = new QHBoxLayout(m_presetRow);
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 8);
    for (const auto &[id, name] : {std::pair{u"gentle"_s, tr("Gentle")}, {u"normal"_s, tr("Normal")}, {u"fast"_s, tr("Fast")}}) {
        auto *button = new QRadioButton(name);
        button->setObjectName(u"preset-"_s + id);
        button->setProperty("preset", id);
        m_presets->addButton(button);
        row->addWidget(button);
    }
    row->addStretch();
    connect(m_presets, &QButtonGroup::buttonClicked, this, [this] {
        m_typed = {}; // the numbers are those of the preset
        change();
    });
    return m_presetRow;
}

// trace: R-CAM-007.C11
void CutPanel::addNumbers(QFormLayout &form) {
    const auto emptied = tr("Empty it to work the number out again.");
    for (const auto &[field, key, name, label] : {std::tuple{m_speed, u"spindleSpeed"_s, u"cutSpeed"_s, tr("Spindle speed")}, std::tuple{m_feed, u"feed"_s, u"cutFeed"_s, tr("Feed")},
                                                  std::tuple{m_plunge, u"plungeFeed"_s, u"cutPlunge"_s, tr("Plunge feed")}}) {
        field->setObjectName(name);
        field->setAccessibleName(label);
        form.addRow(label, field);
        connect(field, &RateField::typed, this, [this, key](std::optional<double> rate) {
            if (rate)
                m_typed.insert(key, *rate);
            else
                m_typed.remove(key);
            change();
        });
    }
    int row = 0;
    form.getWidgetPosition(m_feed, &row, nullptr);
    form.insertRow(row + 1, m_over);
    m_perPass->setObjectName(u"cutPerPass"_s);
    m_perPass->setAccessibleName(tr("Depth per pass"));
    m_perPass->setPlaceholderText(tr("not known"));
    m_perPass->explain(tr("How deep the bit goes at once. A deep cut is made in several passes."));
    form.addRow(tr("Depth per pass"), m_perPass);
    connect(m_perPass, &LengthField::lengthChanged, this, [this](double depth) {
        m_typed.insert(u"depthPerPass"_s, depth);
        change();
    });
    m_passes->setObjectName(u"cutPasses"_s);
    form.addRow(QString(), m_passes);
    m_chipLoad->setObjectName(u"cutChipLoad"_s);
    m_chipLoad->setAccessibleName(tr("Chip load"));
    m_chipLoad->setToolTip(tr("How much each cutting edge takes off per turn. It comes with the bit."));
    m_chipLoad->setFocusPolicy(Qt::TabFocus); // so that its tip can be read without a pointer
    showsTipOnFocus(*m_chipLoad);
    showsWordsFrom(*m_chipLoad, WordsFrom::core);
    form.addRow(tr("Chip load"), m_chipLoad);
    for (auto *note : {m_limited, m_ask, m_origin, m_careful})
        form.addRow(note);
    makeQuiet(*m_origin, true);
    makeQuiet(*m_careful, true);
    m_origin->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_careful->setText(tr("Nobody has cut with these numbers here yet. They come from the makers of the bits, and the limits from the published data of the machine, "
                          "not from measuring yours. Start with Gentle on a piece of scrap."));
}

QString CutPanel::type() const { return m_type; }

QString CutPanel::preset() const {
    const auto *chosen = m_presets->checkedButton();
    return chosen ? chosen->property("preset").toString() : u"normal"_s;
}

void CutPanel::change() {
    if (!m_isFilling)
        emit edited();
}

void CutPanel::showType() {
    const auto *kind = cutKind(m_type);
    m_types->setCurrentIndex(m_types->findData(m_type));
    m_heading->setText(kind ? kind->name : m_name->text());
    m_name->setPlaceholderText(kind ? kind->name : QString());
    m_line->setText(kind ? kind->line : QString());
    m_form->setRowVisible(m_line, kind);
    for (const auto &row : std::as_const(m_needs))
        m_form->setRowVisible(row.field, kind && kind->needs.contains(row.id));
    m_form->setRowVisible(m_angle, kind && kind->needs.contains(u"angle"_s));
    m_shape->showType(m_type);
    m_form->setRowVisible(m_reset, false);
    const bool isTap = m_type == "tap"_L1;
    m_feed->setReadOnly(isTap);
    m_feed->explain(isTap ? tr("It follows from the pitch of the tap and the spindle speed. Any other feed would tear the thread.") : QString());
}

void CutPanel::start(const CamJob &job, const QString &operation, const QString &type) {
    m_job = job.id;
    m_operation = operation;
    m_type = type;
    m_bit = m_recommended = m_suggested = m_typed = m_kept = {};
    m_tool.clear();
    m_name->clear();
    m_angle->clear();
    m_shownAngle.clear();
    m_hasDepth = m_hasAngle = false;
    m_depth->clear();
    for (auto &row : m_needs) {
        row.isTyped = false;
        row.field->clear();
    }
    m_presets->buttons().at(1)->setChecked(true); // Normal (R-CAM-007 C2)
    m_jobMaterial = job.material["id"_L1].toString();
    m_form->setRowVisible(m_types, operation.isEmpty());
    m_ok->setText(operation.isEmpty() ? tr("Add cut") : tr("Save"));
    for (auto *part : {m_bitCard, m_missingCard})
        part->hide(); // until the core has looked at it
    showNumbers({});
    refuse({});
    warn({});
    setAcceptable(true); // a cut may wait for its bit (R-CAM-008 C2)
    m_materials->clear();
}

void CutPanel::begin(const CamJob &job, const QString &setup, const QString &type, const QJsonArray &geometry) {
    const QScopedValueRollback filling(m_isFilling, true);
    m_setup = setup;
    start(job, {}, type);
    m_shape->start(nullptr);
    m_shape->setGeometry(geometry);
    showType();
    m_shape->showPath(nullptr);
    m_opened = {};
}

void CutPanel::edit(const CamJob &job, const CamOperation &operation) {
    const QScopedValueRollback filling(m_isFilling, true);
    start(job, operation.id, operation.type);
    m_tool = operation.tool;
    m_shape->start(&operation);
    m_name->setText(operation.name);
    for (auto &row : m_needs)
        if (const auto length = numberIn(operation.need, QLatin1StringView(row.id.toLatin1()))) {
            row.field->setLength(*length);
            row.isTyped = true;
        }
    m_kept = operation.need;
    if (const auto angle = numberIn(operation.need, "angle"_L1)) {
        m_shownAngle = angleText(*angle);
        m_angle->setText(m_shownAngle);
        m_hasAngle = true;
    }
    if (const auto depth = numberIn(operation.settings, "depth"_L1)) {
        m_depth->setLength(*depth);
        m_hasDepth = true;
    }
    for (auto *button : m_presets->buttons())
        if (button->property("preset").toString() == operation.settings["preset"_L1].toString())
            button->setChecked(true);
    for (const auto &key : {u"feed"_s, u"plungeFeed"_s, u"spindleSpeed"_s, u"depthPerPass"_s})
        if (operation.settings[key].isDouble())
            m_typed.insert(key, operation.settings[key]);
    showType();
    m_shape->showPath(&operation);
    m_opened = arguments();
}

void CutPanel::setMachine(const QJsonObject &machine) {
    m_machine = machine;
    const auto feed = machine["maxFeed"_L1].toObject(), spindle = machine["spindle"_L1].toObject();
    m_feed->setLimits({}, numberIn(feed, "xy"_L1));
    m_plunge->setLimits({}, numberIn(feed, "z"_L1));
    m_speed->setLimits(numberIn(spindle, "lowest"_L1), numberIn(spindle, "highest"_L1));
}

// trace: R-CAM-008.C6
void CutPanel::setBit(const QJsonObject &bit) {
    if (bit["id"_L1].toString() != m_tool) {
        m_typed = {}; // they were for the other bit
        m_shape->forgetDifference();
    }
    m_bit = bit;
    m_tool = bit["id"_L1].toString();
    change();
}

QJsonObject CutPanel::need() const {
    const auto *kind = cutKind(m_type);
    if (!kind)
        return {};
    auto need = m_kept; // also what has no row, such as how narrow the drill before a bore may be
    for (const auto &id : kind->needs)
        need.remove(id);
    for (const auto &row : m_needs)
        if (row.isTyped && row.field->length() > 0 && kind->needs.contains(row.id))
            need.insert(row.id, row.field->length());
    if (auto text = m_angle->text().trimmed(); m_hasAngle && kind->needs.contains(u"angle"_s)) {
        text.remove(u'°');
        if (const auto angle = BitEditor::numberIn(text); angle && *angle > 0 && *angle <= 180)
            need.insert(u"angle"_s, *angle);
    }
    return need;
}

QJsonObject CutPanel::question() const {
    auto settings = m_typed;
    settings.insert(u"preset"_s, preset());
    if (m_hasDepth && m_depth->length() > 0)
        settings.insert(u"depth"_s, m_depth->length());
    const auto way = m_shape->settings();
    for (auto one = way.begin(); one != way.end(); ++one)
        settings.insert(one.key(), one.value());
    QJsonObject question{{u"job"_s, m_job}, {u"type"_s, type()}, {u"need"_s, need()}, {u"settings"_s, settings}};
    if (!m_machine.isEmpty())
        question.insert(u"machine"_s, m_machine);
    if (!m_operation.isEmpty())
        question.insert(u"operation"_s, m_operation);
    else
        question.insert(u"setup"_s, m_setup);
    if (const auto geometry = m_shape->newGeometry(); !geometry.isEmpty())
        question.insert(u"geometry"_s, geometry);
    if (const auto chosen = material(); chosen && !chosen->isEmpty())
        question.insert(u"material"_s, *chosen);
    if (!m_tool.isEmpty() || !m_operation.isEmpty()) // else the core takes the bit that the operation has
        question.insert(u"tool"_s, m_tool);
    return question;
}

std::optional<QString> CutPanel::material() const {
    if (m_materials->currentIndex() < 0 || m_materials->currentData().toString() == m_jobMaterial)
        return {};
    return m_materials->currentData().toString();
}

QJsonObject CutPanel::arguments() const {
    auto settings = question()["settings"_L1].toObject();
    QJsonObject args{{u"need"_s, need()}};
    if (m_operation.isEmpty()) {
        args.insert(u"setup"_s, m_setup);
        args.insert(u"type"_s, type());
    } else {
        args.insert(u"operation"_s, m_operation);
        for (const auto &key : {u"feed"_s, u"plungeFeed"_s, u"spindleSpeed"_s, u"depthPerPass"_s, u"depth"_s, u"side"_s, u"stepover"_s, u"tabs"_s, u"passes"_s, u"below"_s, u"acceptedDifference"_s})
            if (!settings.contains(key))
                settings.insert(key, QJsonValue::Null);
    }
    args.insert(u"settings"_s, settings);
    if (const auto name = m_name->text().trimmed(); !name.isEmpty())
        args.insert(u"name"_s, name);
    if (const auto geometry = m_shape->newGeometry(); !geometry.isEmpty())
        args.insert(u"geometry"_s, geometry);
    if (!m_bit.isEmpty())
        args.insert(u"bit"_s, m_bit);
    const auto feed = m_machine["maxFeed"_L1].toObject(), spindle = m_machine["spindle"_L1].toObject();
    QJsonObject limits;
    for (const auto &[name, value] : {std::pair{u"feedXY"_s, feed["xy"_L1]}, {u"feedZ"_s, feed["z"_L1]}, {u"lowest"_s, spindle["lowest"_L1]}, {u"highest"_s, spindle["highest"_L1]}})
        if (value.isDouble())
            limits.insert(name, value);
    if (!limits.isEmpty())
        args.insert(u"limits"_s, limits);
    return args;
}

/** What is known of the bit that this cut needs, for the tool library to start from. */
QJsonObject CutPanel::newBit() const {
    if (!m_suggested.isEmpty())
        return m_suggested;
    const auto wanted = need();
    const bool isMetric = m_project.units().id == "mm"_L1;
    const auto sizeOf = [&](QLatin1StringView name) { return wanted[name].toDouble() / (isMetric ? 1 : 25.4); };
    static const QHash<QString, QString> TYPES{{u"countersink"_s, u"countersink"_s}, {u"engrave"_s, u"v_bit"_s}, {u"v_carve"_s, u"v_bit"_s}, {u"spot"_s, u"v_bit"_s}, {u"drill"_s, u"drill"_s}, {u"peck_drill"_s, u"drill"_s},
                                               {u"tap"_s, u"tap"_s}, {u"face"_s, u"surfacing"_s}, {u"relief_finish"_s, u"ball"_s}};
    QJsonObject bit{{u"type"_s, TYPES.value(m_type, u"flat"_s)}, {u"unit"_s, isMetric ? u"mm"_s : u"in"_s}, {u"flutes"_s, 2}};
    if (wanted.contains("angle"_L1))
        bit.insert(u"angle"_s, wanted["angle"_L1]);
    if (const double size = sizeOf(wanted.contains("head"_L1) ? "head"_L1 : "hole"_L1); size > 0)
        bit.insert(u"diameter"_s, size);
    return bit;
}

void CutPanel::showChoice(const QJsonObject &choice) {
    if (choice.isEmpty() || choice["stopped"_L1].toBool())
        return;
    const QScopedValueRollback filling(m_isFilling, true);
    const auto stock = choice["material"_L1].toObject();
    if (m_materials->count() == 0) {
        m_materials->addItem(tr("As the stock"), QString());
        for (const auto &one : cutMaterials())
            m_materials->addItem(one.name, one.id);
        m_materials->setCurrentIndex(std::max(0, m_materials->findData(m_jobMaterial)));
    }
    if (m_materials->currentIndex() == 0) // what the stock comes to
        m_materials->setItemText(0, stock["name"_L1].toString().isEmpty() ? tr("As the stock · not known") : tr("As the stock · %1").arg(stock["name"_L1].toString()));
    m_recommended = choice["recommended"_L1]["bit"_L1].toObject();
    m_suggested = choice["suggested"_L1].toObject();
    m_shape->showDifference(choice["difference"_L1].toObject());
    showBit(choice);
    showMissing(choice);
    showNumbers(choice);
    const auto measured = choice["measured"_L1].toObject();
    showMeasured(measured);
    const auto wrong = measured["problem"_L1].toString();
    warn(!wrong.isEmpty() || m_tool.isEmpty() ? wrong : choice["problem"_L1].toString());
}

/** What the model gives stands in the rows in which nobody typed. */
// trace: SCR-CAM-02.E2
void CutPanel::showMeasured(const QJsonObject &measured) {
    if (!hasToolpath(m_type))
        return;
    bool isTyped = m_hasDepth || m_hasAngle || m_shape->isSideTyped(measured);
    const auto put = [&measured](LengthField &field, QLatin1StringView name) {
        if (field.hasFocus() && field.isModified())
            return; // somebody is typing
        if (const auto length = numberIn(measured, name))
            field.setLength(*length);
        else
            field.clear();
    };
    for (const auto &row : std::as_const(m_needs)) {
        isTyped = isTyped || row.isTyped;
        if (!row.isTyped)
            put(*row.field, QLatin1StringView(row.id.toLatin1()));
    }
    if (!m_hasAngle && !m_angle->hasFocus()) {
        const auto angle = numberIn(measured, "angle"_L1);
        m_shownAngle = angle ? angleText(*angle) : QString();
        m_angle->setText(m_shownAngle);
    }
    if (!m_hasDepth)
        put(*m_depth, "depth"_L1);
    m_shape->showMeasured(measured);
    m_form->setRowVisible(m_reset, isTyped && !measured.isEmpty());
}

void CutPanel::resetToModel() {
    for (auto &row : m_needs)
        row.isTyped = false;
    m_hasDepth = m_hasAngle = false;
    m_shape->resetSide();
    change();
}

/** Asks for a bit that gets into the places that the one of now leaves; a corner is as tight as the bit is wide. */
// trace: SCR-CAM-02.E8
void CutPanel::lookForSmaller(double narrowest, double corner) {
    for (const auto &[id, length] : {std::pair{u"narrowest"_s, narrowest}, {u"corner"_s, corner / 2}})
        if (length > 0) {
            auto &row = *std::ranges::find(m_needs, id, &NeedRow::id);
            row.field->setLength(length);
            row.isTyped = true;
        }
    m_tool.clear();
    m_bit = m_typed = {};
    change();
}

// trace: SCR-CAM-02.E3, SCR-CAM-02.E4, R-CAM-006.C6
void CutPanel::showBit(const QJsonObject &choice) {
    const bool isChosen = !m_tool.isEmpty();
    const auto bit = isChosen ? choice["bit"_L1].toObject() : m_recommended;
    m_bitCard->setVisible(!bit.isEmpty());
    if (bit.isEmpty())
        return;
    const bool isBest = bit["id"_L1] == m_recommended.value("id"_L1);
    m_picture->setPixmap(bitIcon(bit["type"_L1].toString(), palette()).pixmap(scaled(PICTURE)));
    m_bitName->setText(bit["name"_L1].toString());
    m_bitPlace->setText(placeOf(bit));
    const auto reason = choice["recommended"_L1]["reason"_L1].toString();
    m_why->setText(isBest || m_recommended.isEmpty() ? isBest ? reason : QString() : tr("Recommended is %1. %2").arg(m_recommended.value("name"_L1).toString(), reason));
    m_why->setVisible(!m_why->text().isEmpty());
    m_use->setText(isBest || !isChosen ? tr("Use this tool") : tr("Use the recommended bit"));
    m_use->setVisible(!m_recommended.isEmpty() && !(isChosen && isBest));
}

// trace: SCR-CAM-02.E6, R-CAM-008.C3, R-CAM-008.C4, R-CAM-008.C5
void CutPanel::showMissing(const QJsonObject &choice) {
    const auto needed = choice["needed"_L1].toString();
    const bool isMissing = (m_tool.isEmpty() || m_shape->isRefused()) && !needed.isEmpty();
    m_missingCard->setVisible(isMissing);
    while (const auto *item = m_others->takeAt(0)) {
        if (auto *widget = item->widget()) {
            widget->hide();
            widget->setObjectName({}); // the one that takes its place has the same
            widget->deleteLater(); // one of them may be the button that was just pressed
        }
        delete item;
    }
    if (!isMissing)
        return;
    m_missing->setText(needed);
    m_library->setVisible(m_bitCard->isHidden()); // else the card of the bit has "Choose another"
    colourWords(*m_missing, checkColour(palette()));
    for (const auto &one : choice["substitutes"_L1].toArray()) {
        const auto bit = one["bit"_L1].toObject();
        auto *effect = noteOf(u"cutEffect-"_s + bit["id"_L1].toString(), WordsFrom::core);
        effect->setText(one["text"_L1].toString());
        auto *button = new SentenceButton;
        button->setObjectName(u"cutInstead-"_s + bit["id"_L1].toString());
        const auto use = tr("Use %1").arg(bit["name"_L1].toString());
        button->setText(one["safe"_L1].toBool() ? tr("%1 · Safe choice").arg(use) : use);
        showsWordsFrom(*button, WordsFrom::data);
        connect(button, &QPushButton::clicked, this, [this, bit] { setBit(bit); });
        m_others->addWidget(effect);
        m_others->addWidget(button);
    }
}

// trace: R-CAM-007.C15
void CutPanel::showOver(const QJsonObject &choice) {
    const auto numbers = choice["numbers"_L1].toObject();
    const int over = numbers["over"_L1].toInt();
    m_form->setRowVisible(m_over, over > 0);
    if (over <= 0) {
        m_over->clear();
        return;
    }
    const bool isPublished = !choice["sources"_L1]["numbers"_L1].toObject().isEmpty();
    const bool isFast = preset() == "fast"_L1 && !m_typed.contains("feed"_L1);
    const auto sentence = isPublished ? isFast ? tr("Fast: %1 % above the published feed, which is %2 at this spindle speed.")
                                               : tr("This feed is %1 % above the published one, which is %2 at this spindle speed.")
                          : isFast    ? tr("Fast: %1 % above what the chip load of this bit gives, which is %2 at this spindle speed.")
                                      : tr("This feed is %1 % above what the chip load of this bit gives, which is %2 at this spindle speed.");
    m_over->setText(sentence.arg(QString::number(over), numbers["texts"_L1]["plainFeed"_L1].toString()));
    colourWords(*m_over, checkColour(palette()));
}

// trace: R-CAM-007.C5, R-CAM-007.C8, R-CAM-007.C11, SCR-CAM-02.A1
void CutPanel::showNumbers(const QJsonObject &choice) {
    const auto numbers = choice["numbers"_L1].toObject();
    const auto texts = numbers["texts"_L1].toObject();
    const bool hasBit = !numbers.isEmpty();
    const bool isTap = m_type == "tap"_L1, isAtOnce = isTap || m_type == "spot"_L1 || m_type == "countersink"_L1;
    m_form->setRowVisible(m_presetRow, hasBit && !isTap);
    for (const auto &[field, key] : {std::pair{m_speed, "speed"_L1}, {m_feed, "feed"_L1}, {m_plunge, "plunge"_L1}}) {
        m_form->setRowVisible(field, hasBit);
        if (field->problem().isEmpty()) // else somebody still has to put it right
            field->setRate(numberIn(numbers, key), texts[key].toString());
        else if (!hasBit)
            field->setRate({});
    }
    m_form->setRowVisible(m_plunge, hasBit && !isTap); // the same as its feed
    showOver(choice);
    m_form->setRowVisible(m_perPass, hasBit && !isAtOnce);
    if (const auto depth = numberIn(numbers, "depth"_L1))
        m_perPass->setLength(*depth);
    else
        m_perPass->clear();
    const int passes = numbers["passes"_L1].toInt();
    m_passes->setText(passes == 1 ? tr("1 pass") : tr("%n passes", nullptr, passes));
    m_form->setRowVisible(m_passes, passes > 0);
    m_chipLoad->setText(texts["chipLoad"_L1].toString());
    m_form->setRowVisible(m_chipLoad, !m_chipLoad->text().isEmpty());

    QStringList limited;
    for (const auto &[key, name] : {std::pair{"speedLimited"_L1, tr("spindle speed")}, {"feedLimited"_L1, tr("feed")}, {"plungeLimited"_L1, tr("plunge feed")}})
        if (numbers[key].toBool())
            limited << name;
    m_limited->setText(limited.isEmpty() ? QString() : tr("Limited by the machine: %1").arg(limited.join(tr(", "))));
    colourWords(*m_limited, checkColour(palette()));
    m_form->setRowVisible(m_limited, !limited.isEmpty());
    QStringList missing;
    if (const auto question = choice["ask"_L1].toString(); !question.isEmpty())
        missing << question;
    if (numbers["usualSpeed"_L1].toBool())
        missing << tr("Its maker names no speed for this material, so it is the usual one.");
    if (hasBit && !isAtOnce && !numbers.contains("depth"_L1))
        missing << tr("Its maker names no depth per pass. Type one, and start shallow.");
    m_ask->setText(missing.join(u' '));
    colourWords(*m_ask, checkColour(palette()));
    m_form->setRowVisible(m_ask, !missing.isEmpty());

    const auto from = choice["sources"_L1]["numbers"_L1].toObject();
    QStringList origin;
    if (const auto note = choice["note"_L1].toString(); !note.isEmpty())
        origin << note;
    if (!from.isEmpty())
        origin << tr("From %1, checked %2.").arg(from["source"_L1].toString(), from["date"_L1].toString());
    m_origin->setText(origin.join(u' '));
    m_origin->setToolTip(from["link"_L1].toString());
    m_form->setRowVisible(m_origin, !origin.isEmpty());
    m_form->setRowVisible(m_careful, hasBit);

    for (const auto &one : choice["presets"_L1].toArray())
        for (auto *button : m_presets->buttons())
            if (button->property("preset") == one["id"_L1].toString()) {
                const auto feed = one["numbers"_L1]["texts"_L1]["feed"_L1].toString();
                button->setAccessibleName(feed.isEmpty() ? button->text() : tr("%1, %2").arg(button->text(), feed));
                button->setToolTip(feed);
            }
}
