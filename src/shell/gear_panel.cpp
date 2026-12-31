#include "gear_panel.h"

#include "flow_layout.h"
#include "gear_preview.h"
#include "interface_scale.h"
#include "length_field.h"
#include "project.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** The sizes of teeth with their modules, as the core names them (R-MOT-003 C1). */
struct ToothSize {
    QLatin1StringView name;
    double module;
};
constexpr std::array SIZES{ToothSize{"fine"_L1, 0.8}, ToothSize{"medium"_L1, 1}, ToothSize{"coarse"_L1, 1.5}};
constexpr double RATIO = 3, MODULE = 1;
/** The most that can be typed; what makes a good pair the core says. */
constexpr double MOST_RATIO = 1000;
constexpr int MOST_TEETH = 9999;

QString sizeName(const QString &name) {
    return name == "fine"_L1 ? GearPanel::tr("Fine") : name == "medium"_L1 ? GearPanel::tr("Medium") : GearPanel::tr("Coarse");
}

/** Widgets below each other, as the panel is too narrow for them side by side. */
QWidget *stackOf(std::initializer_list<QWidget *> widgets) {
    auto *stack = new QWidget;
    auto *rows = new QVBoxLayout(stack);
    rows->setContentsMargins(0, 0, 0, 0);
    for (auto *widget : widgets)
        rows->addWidget(widget);
    return stack;
}

} // namespace

GearPanel::GearPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_ratio(new QDoubleSpinBox), m_angle(new QDoubleSpinBox), m_pinion(new QSpinBox), m_gear(new QSpinBox),
      m_onFace(new ChoiceButton(tr("Flat face"))), m_onShafts(new ChoiceButton(tr("Two shafts"))), m_moduleSaid(new QLabel), m_least(new QLabel),
      m_distance(new QLabel), m_lock(new QLabel(tr("fixed by the shafts"))), m_fromPrinter(new QLabel(tr("from your printer"))), m_problem(new QLabel),
      m_warning(new QLabel), m_real(new WrappedLabel), m_module(new LengthField(project)), m_backlash(new LengthField(project)), m_width(new LengthField(project)),
      m_more(new QToolButton), m_follow(new QToolButton), m_place(new QWidget), m_details(new QWidget), m_offerRow(new QWidget), m_preview(new GearPreview) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    m_form->addRow(m_preview);
    m_parts.append({m_preview, "DLG-MOTION-01.E8"_L1});

    m_ratio->setObjectName(u"gearRatio"_s);
    m_ratio->setRange(0, MOST_RATIO);
    m_ratio->setDecimals(3);
    m_ratio->setSingleStep(0.5);
    m_ratio->setSuffix(u" : 1"_s);
    m_ratio->setKeyboardTracking(false);
    m_ratio->setAccessibleName(tr("Ratio"));
    m_ratio->setToolTip(tr("How many turns of the small gear make one turn of the large one. The large gear turns that much slower, and that much stronger."));
    addPart(m_parts, *m_form, tr("Ratio"), m_ratio, rowOf(m_ratio), "DLG-MOTION-01.E1"_L1);
    m_real->setObjectName(u"gearReal"_s);
    m_form->addRow(m_real);

    auto *sizes = new QWidget;
    auto *sizeRows = new QVBoxLayout(sizes);
    sizeRows->setContentsMargins(0, 0, 0, 0);
    auto *sizeRow = new FlowLayout; // wide letters take two lines
    setScaledSpacing(*sizeRow, 3);
    const std::array tips{tr("Small teeth, for small gears that turn smoothly"), tr("Right for most printed gears"), tr("Large teeth, which are the strongest")};
    for (std::size_t i = 0; i < SIZES.size(); ++i) {
        auto *button = m_sizes[i] = new ChoiceButton(sizeName(SIZES[i].name));
        button->setObjectName(u"gearSize-"_s + SIZES[i].name);
        button->beNarrow(); // three fit beside each other
        button->setToolTip(tips[i]);
        sizeRow->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, module = SIZES[i].module] { askModule(module); });
    }
    sizeRows->addLayout(sizeRow);
    m_moduleSaid->setObjectName(u"gearModuleSaid"_s);
    m_least->setObjectName(u"gearLeast"_s);
    m_least->setWordWrap(true);
    sizeRows->addWidget(m_moduleSaid);
    sizeRows->addWidget(m_least);
    addPart(m_parts, *m_form, tr("Tooth size"), m_sizes[1], sizes, "DLG-MOTION-01.E2"_L1);

    for (const auto &[field, name, words] : {std::tuple(m_pinion, u"gearPinionTeeth"_s, tr("Teeth of the small gear")),
                                             std::tuple(m_gear, u"gearGearTeeth"_s, tr("Teeth of the large gear"))}) {
        field->setObjectName(name);
        field->setRange(0, MOST_TEETH);
        field->setSpecialValueText(u"–"_s); // while no pair fits
        field->setKeyboardTracking(false);
        field->setAccessibleName(words);
        field->setToolTip(words);
        connect(field, &QSpinBox::valueChanged, this, &GearPanel::askTeeth);
    }
    auto *teeth = new QWidget;
    auto *teethRow = new FlowLayout(teeth);
    teethRow->setContentsMargins(0, 0, 0, 0);
    auto *between = new QLabel(tr("and", "20 and 60 teeth"));
    whenScaled(*between, [this, between] { between->setMinimumHeight(m_pinion->sizeHint().height()); }); // in the middle of the line
    for (auto *widget : std::initializer_list<QWidget *>{m_pinion, between, m_gear})
        teethRow->addWidget(widget);
    addPart(m_parts, *m_form, tr("Teeth"), m_pinion, teeth, "DLG-MOTION-01.E3"_L1);

    auto *placeRows = new QVBoxLayout(m_place);
    placeRows->setContentsMargins(0, 0, 0, 0);
    auto *kinds = new FlowLayout;
    for (auto *button : {m_onFace, m_onShafts}) {
        kinds->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, button] { stand(button == m_onShafts); });
    }
    m_onFace->setObjectName(u"gearOnFace"_s);
    m_onFace->setToolTip(tr("The gears stand beside each other on a flat face, at the distance that their teeth need"));
    m_onShafts->setObjectName(u"gearOnShafts"_s);
    m_onShafts->setToolTip(tr("The gears sit on two shafts that are there, whose distance decides which teeth fit"));
    placeRows->addLayout(kinds);
    for (const auto pick : {Face, Pinion, Gear}) {
        auto *button = m_places[pick] = new SentenceButton;
        button->setObjectName(u"gearPick-"_s + QString::number(pick));
        button->setCheckable(true);
        placeRows->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, pick] {
            m_wanted = pick;
            showPlace();
        });
    }
    addPart(m_parts, *m_form, tr("Place on"), m_onFace, m_place, "DLG-MOTION-01.E4"_L1);

    m_distance->setObjectName(u"gearDistance"_s);
    m_lock->setObjectName(u"gearLock"_s);
    auto *distance = stackOf({m_distance, m_lock});
    nameScreenPart(*distance, "DLG-MOTION-01.E5"_L1, tr("Distance between the centres"));
    m_parts.append({distance, "DLG-MOTION-01.E5"_L1});
    m_form->addRow(distance);

    m_more->setObjectName(u"gearMore"_s);
    m_more->setText(tr("More"));
    m_more->setCheckable(true);
    m_more->setAutoRaise(true);
    m_more->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_more->setArrowType(Qt::RightArrow);
    m_more->setToolTip(tr("What a good pair needs nobody to set: module, pressure angle, backlash and width"));
    m_form->addRow(m_more);
    auto *details = formOf(*m_details);
    details->setRowWrapPolicy(QFormLayout::WrapLongRows);
    const auto detail = [&](const QString &label, QWidget *field, QWidget *row, const QString &name, const QString &tip) {
        field->setObjectName(name);
        field->setAccessibleName(label);
        field->setAccessibleDescription(tip);
        if (auto *length = qobject_cast<LengthField *>(field)) {
            length->showExactly();
            length->explain(tip);
        } else {
            field->setToolTip(tip);
        }
        auto *words = new QLabel(label);
        words->setBuddy(field);
        words->setToolTip(tip);
        details->addRow(words, row);
    };
    detail(tr("Module"), m_module, m_module, u"gearModule"_s,
           tr("The size of the teeth: the diameter on which the gears roll, divided by the number of teeth. Only gears with the same module fit."));
    m_angle->setRange(0, 90);
    m_angle->setDecimals(2);
    m_angle->setSuffix(u"°"_s);
    m_angle->setKeyboardTracking(false);
    detail(tr("Pressure angle"), m_angle, m_angle, u"gearAngle"_s, tr("How steep the sides of the teeth are. 20° is the usual one, which most bought gears have too."));
    m_follow->setText(tr("Use the printer's"));
    m_follow->setToolTip(tr("Takes the gap from the printer again, and follows it"));
    m_follow->setObjectName(u"gearFollow"_s);
    auto *gap = stackOf({m_backlash, m_fromPrinter, m_follow});
    detail(tr("Backlash"), m_backlash, gap, u"gearBacklash"_s, tr("The gap between the teeth, so that printed gears do not jam. Both gears give half of it."));
    detail(tr("Width"), m_width, m_width, u"gearWidth"_s, tr("How thick the gears are. Wider ones carry more."));
    nameScreenPart(*m_details, "DLG-MOTION-01.E6"_L1, tr("More"));
    m_parts.append({m_details, "DLG-MOTION-01.E6"_L1});
    m_form->addRow(m_details);
    addScrolled(*layout, fields);
    m_area = findChild<QScrollArea *>();

    m_foot = addFoot(*layout);
    showsWordsFrom(*m_problem, WordsFrom::core); // why no pair fits
    m_problem->setObjectName(u"gearProblem"_s);
    m_problem->setWordWrap(true);
    m_foot->addRow(m_problem);
    auto *offerRows = new QVBoxLayout(m_offerRow);
    offerRows->setContentsMargins(0, 0, 0, 0);
    nameScreenPart(*m_offerRow, "DLG-MOTION-01.E7"_L1, tr("What fits instead"));
    m_parts.append({m_offerRow, "DLG-MOTION-01.E7"_L1});
    m_foot->addRow(m_offerRow);
    showsWordsFrom(*m_warning, WordsFrom::core); // what is worth a look
    m_warning->setObjectName(u"gearWarning"_s);
    m_warning->setWordWrap(true);
    m_foot->addRow(m_warning);
    const auto buttons = addOkCancel(*layout, "gear"_L1);
    attachStatus(*this, *m_foot, *m_problem, m_warning, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &GearPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &GearPanel::cancelled);

    connect(m_ratio, &QDoubleSpinBox::valueChanged, this, [this](double ratio) {
        if (m_isFilling)
            return;
        m_asked.remove("teeth"_L1);
        ask(u"ratio"_s, ratio);
    });
    connect(m_module, &LengthField::lengthChanged, this, &GearPanel::askModule);
    connect(m_angle, &QDoubleSpinBox::valueChanged, this, [this](double angle) { ask(u"angle"_s, angle); });
    connect(m_width, &LengthField::lengthChanged, this, [this](double width) { ask(u"width"_s, width); });
    connect(m_backlash, &LengthField::lengthChanged, this, [this](double backlash) {
        m_asked.remove("follow"_L1);
        ask(u"backlash"_s, backlash);
    });
    connect(m_follow, &QToolButton::clicked, this, [this] {
        m_asked.remove("backlash"_L1);
        ask(u"follow"_s, true);
    });
    connect(m_more, &QToolButton::toggled, this, [this](bool isOpen) {
        m_more->setArrowType(isOpen ? Qt::DownArrow : Qt::RightArrow);
        m_form->setRowVisible(m_details, isOpen);
    });
    for (auto *field : std::initializer_list<QWidget *>{m_ratio, m_pinion, m_gear, m_module, m_angle, m_backlash, m_width})
        field->installEventFilter(this);
    m_form->setRowVisible(m_details, false);
    m_foot->setRowVisible(m_offerRow, false);
    begin();
    refuse({});
    warn({});
    nameParts(false);
}

void GearPanel::begin() {
    m_isNew = true;
    m_asked = {{"ratio"_L1, RATIO}, {"module"_L1, MODULE}};
    m_picked = {};
    m_form->setRowVisible(m_place, true);
    m_lock->hide();
    m_isFilling = true;
    m_ratio->setValue(RATIO);
    m_width->setLength(8);
    m_isFilling = false;
    showSize(MODULE);
    m_isOnShafts = false;
    m_wanted = Face;
    showPlace();
    setAcceptable(false);
}

void GearPanel::change(bool isFixed) {
    m_isNew = false;
    m_asked = {};
    m_isOnShafts = isFixed;
    m_form->setRowVisible(m_place, false);
    setAcceptable(false);
}

void GearPanel::enter() {
    m_ratio->setFocus();
    m_ratio->selectAll();
    // In large letters the picture alone fills the panel; the first plan, which shows it, comes after this.
    QTimer::singleShot(0, this, [this] { m_area->ensureWidgetVisible(m_ratio, 0, 0); });
}

void GearPanel::nameParts(bool isNamed) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(isNamed ? QString(clause) : QString());
}

ChoiceButton &GearPanel::size(const QString &name) const {
    const auto at = std::ranges::find_if(SIZES, [&](const auto &one) { return name == one.name; });
    return *m_sizes[at == SIZES.end() ? 1 : std::size_t(at - SIZES.begin())];
}

QString GearPanel::distance() const { return m_distance->text(); }
QString GearPanel::real() const { return m_real->text(); }

/** Something is asked for anew; whoever has the panel lets the core work it out. */
void GearPanel::ask(const QString &name, const QJsonValue &value) {
    if (m_isFilling)
        return;
    m_asked.insert(name, value);
    emit edited();
}

void GearPanel::askTeeth() {
    if (m_isFilling)
        return;
    m_asked.remove("ratio"_L1);
    ask(u"teeth"_s, QJsonArray{m_pinion->value() ? m_pinion->value() : m_teeth[0], m_gear->value() ? m_gear->value() : m_teeth[1]});
}

/** Between shafts teeth of another size are others in number, so typed ones become the ratio that they gave. */
void GearPanel::keepRatio() {
    if (!m_isOnShafts || !m_asked.contains("teeth"_L1))
        return;
    m_asked.remove("teeth"_L1);
    m_asked.insert("ratio"_L1, m_ratio->value());
}

void GearPanel::askModule(double module) {
    keepRatio();
    showSize(module);
    ask(u"module"_s, module);
}

void GearPanel::stand(bool onShafts) {
    m_isOnShafts = onShafts;
    m_wanted = !onShafts ? Face : m_picked[Pinion] && !m_picked[Gear] ? Gear : Pinion;
    keepRatio();
    showPlace();
    emit edited();
}

void GearPanel::take(Picked picked) {
    m_picked[m_wanted] = std::move(picked);
    if (m_isOnShafts)
        m_wanted = m_picked[Pinion] ? Gear : Pinion;
    showPlace();
    emit edited();
}

bool GearPanel::isPlaced() const {
    if (!m_isNew)
        return true;
    return m_isOnShafts ? m_picked[Pinion].has_value() && m_picked[Gear].has_value() : m_picked[Face].has_value();
}

void GearPanel::showPlace() {
    m_onFace->setChecked(!m_isOnShafts);
    m_onShafts->setChecked(m_isOnShafts);
    const std::array missing{tr("Click a flat face"), tr("Click the shaft of the small gear"), tr("Click the shaft of the large gear")};
    const std::array names{tr("Stands on"), tr("Shaft of the small gear"), tr("Shaft of the large gear")};
    for (const auto pick : {Face, Pinion, Gear}) {
        auto *button = m_places[pick];
        const auto &its = m_picked[pick];
        button->setVisible((pick != Face) == m_isOnShafts);
        button->setChecked(pick == m_wanted);
        button->setText(its ? its->words : missing[pick]);
        button->setAccessibleName(its ? tr("%1: %2", "what was picked, as in: Shaft of the small gear: Motor · Round face").arg(names[pick], its->words) : missing[pick]);
    }
}

QJsonObject GearPanel::arguments() const {
    auto all = m_asked;
    if (!m_isNew || !isPlaced())
        return all;
    if (m_isOnShafts) {
        all.insert("shafts"_L1, QJsonArray{m_picked[Pinion]->pick, m_picked[Gear]->pick});
    } else {
        all.insert("host"_L1, m_picked[Face]->pick);
        all.insert("at"_L1, m_picked[Face]->at);
    }
    return all;
}

void GearPanel::read() {
    for (auto *field : std::initializer_list<QAbstractSpinBox *>{m_ratio, m_pinion, m_gear, m_angle})
        if (field->hasFocus())
            field->interpretText();
    for (auto *field : {m_module, m_backlash, m_width})
        if (field->hasFocus())
            field->read();
}

void GearPanel::showSize(double module) {
    for (std::size_t i = 0; i < SIZES.size(); ++i)
        m_sizes[i]->setChecked(std::abs(SIZES[i].module - module) < 1e-6);
    m_moduleSaid->setText(tr("module %1", "the size of the teeth of a gear").arg(locale().toString(module, 'g', 6)));
}

void GearPanel::show(const QJsonObject &plan) {
    m_isFilling = true;
    const auto pair = plan["pair"_L1].toObject();
    const bool fits = plan["fits"_L1].toBool();
    if (plan.contains("asked"_L1) && !m_asked.contains("ratio"_L1)) // what was typed stays as it was typed
        m_ratio->setValue(plan["asked"_L1].toDouble());
    m_ratio->setAccessibleDescription(tr("%1 to 1", "a ratio, read aloud").arg(locale().toString(m_ratio->value(), 'g', 4)));
    if (fits) {
        const auto teeth = pair["teeth"_L1].toArray();
        const double module = pair["module"_L1].toDouble();
        m_teeth = {teeth.at(0).toInt(), teeth.at(1).toInt()};
        showSize(module);
        m_module->setLength(module);
        m_angle->setValue(plan["angle"_L1].toDouble());
        if (plan.contains("width"_L1))
            m_width->setLength(plan["width"_L1].toDouble());
        m_least->setText(tr("At least %1 teeth on this printer").arg(plan["least"_L1].toInt()));
    }
    // Typed teeth stay in sight while they do not fit, as they are what has to change.
    if (fits || !m_asked.contains("teeth"_L1)) {
        m_pinion->setValue(fits ? m_teeth[0] : 0);
        m_gear->setValue(fits ? m_teeth[1] : 0);
    }
    m_least->setVisible(fits);
    const auto number = [this](int teeth) { return locale().toString(teeth); };
    m_real->showText(!fits || plan["exact"_L1].toBool()
                         ? QString()
                         : tr("Whole teeth give %1 instead of %2, with %3 and %4 teeth.")
                               .arg(plan["realText"_L1].toString(), plan["askedText"_L1].toString(), number(m_teeth[0]), number(m_teeth[1])));
    const bool isFixed = plan.contains("fixedText"_L1);
    const auto distance = (isFixed ? plan["fixedText"_L1] : pair["distanceText"_L1]).toString();
    m_distance->setText(distance.isEmpty() ? QString() : tr("%1 between centres").arg(distance));
    m_lock->setVisible(isFixed);
    if (plan.contains("backlash"_L1))
        m_backlash->setLength(plan["backlash"_L1].toDouble());
    const bool isPrinted = plan["printed"_L1].toBool(true);
    m_fromPrinter->setVisible(isPrinted);
    m_follow->setVisible(!isPrinted);
    if (const auto outlines = plan["outlines"_L1].toArray(); !outlines.isEmpty())
        m_preview->show(outlines, pair["module"_L1].toDouble(1), isPlaced(),
                        tr("The gears with %1 and %2 teeth, and their teeth in each other enlarged").arg(number(m_teeth[0]), number(m_teeth[1])));
    m_form->setRowVisible(m_preview, fits);
    QStringList remarks;
    for (const auto &remark : plan["remarks"_L1].toArray())
        remarks << remark.toString();
    warn(remarks.join(u' '));
    refuse(plan["reason"_L1].toString());
    showOffers(plan["offers"_L1].toArray());
    setAcceptable(fits && isPlaced() && (m_isNew || isChanged()));
    m_isFilling = false;
}

/** The pairs that fit instead: a click takes one (E7). Nothing changes by itself (R-MOT-003 C5). */
void GearPanel::showOffers(const QJsonArray &offers) {
    for (auto *button : std::as_const(m_offers)) {
        button->hide();
        button->deleteLater(); // it may be the one that was clicked
    }
    m_offers.clear();
    for (const auto &one : offers) {
        const auto pair = one.toObject();
        const auto teeth = pair["teeth"_L1].toArray();
        const auto name = pair["size"_L1].toString();
        const auto size = name.isEmpty() ? tr("module %1", "the size of the teeth of a gear").arg(locale().toString(pair["module"_L1].toDouble(), 'g', 6))
                                         : tr("%1 teeth", "Fine, Medium or Coarse").arg(sizeName(name));
        auto *button = new SentenceButton;
        button->setText(tr("%1 (%2 and %3 teeth) · %4", "ratio, both numbers of teeth and the size of the teeth")
                            .arg(pair["ratioText"_L1].toString(), locale().toString(teeth.at(0).toInt()), locale().toString(teeth.at(1).toInt()), size));
        button->setObjectName(u"gearOffer-"_s + QString::number(m_offers.size()));
        m_offerRow->layout()->addWidget(button);
        m_offers << button;
        connect(button, &QPushButton::clicked, this, [this, teeth, module = pair["module"_L1].toDouble()] {
            m_asked.remove("ratio"_L1);
            m_asked.insert("module"_L1, module);
            ask(u"teeth"_s, teeth);
        });
    }
    m_foot->setRowVisible(m_offerRow, !m_offers.isEmpty());
}

bool GearPanel::eventFilter(QObject *watched, QEvent *event) {
    if (!isEnter(watched, event))
        return ToolPanel::eventFilter(watched, event);
    read();
    emit accepted();
    return true;
}
