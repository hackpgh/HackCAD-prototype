#include "print_feature_panel.h"

#include "parameters.h"
#include "screen_part.h"
#include "step_edit.h"
#include "value_field.h"

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QJsonValue>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QPalette>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

constexpr std::size_t SNAP = 0, HINGE = 1, SPRING = 2, DIFFUSER = 3;

/** A size as a formula takes it, without the digits a float adds. */
QString number(double value) { return QString::number(value, 'g', 6); }

/** A size in a field, with its unit, so that the field has nothing to add below it while it is edited. */
QString millimetres(double value) { return number(value) + u" mm"_s; }

/** The value a size of the view print_feature_sizes has, and whether the printer gives it. */
std::pair<double, bool> sizeOf(const QJsonObject &sizes, const char *name, double otherwise) {
    const auto size = sizes[u"sizes"_s][QLatin1StringView(name)].toObject();
    return {size[u"value"_s].toDouble(otherwise), size[u"printer"_s].toBool()};
}

} // namespace

PrintFeaturePanel::PrintFeaturePanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_width(new ValueField(project, u"length"_s)),
      m_hookThickness(new ValueField(project, u"length"_s)), m_overlap(new ValueField(project, u"length"_s)),
      m_stripThickness(new ValueField(project, u"length"_s)), m_travel(new ValueField(project, u"length"_s)),
      m_clearance(new ValueField(project, u"length"_s)), m_diffuserThickness(new ValueField(project, u"length"_s)),
      m_inset(new ValueField(project, u"length"_s)), m_kind(new QComboBox), m_type(new QComboBox), m_direction(new QComboBox),
      m_shown(new QComboBox), m_material(new QComboBox), m_number(new QSpinBox), m_turns(new QSpinBox), m_gap(new QLabel), m_why(new WrappedLabel), m_problem(new QLabel) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    const auto edits = [this] { changed(); };
    // A value field goes in whole, with what it shows below its line; the label is the line's.
    const auto row = [](QFormLayout *form, const QString &label, QWidget *field, QWidget *beside = nullptr, QWidget *buddy = nullptr) {
        auto *name = new QLabel(label);
        name->setBuddy(buddy ? buddy : field);
        auto *line = rowOf(field, beside);
        form->addRow(name, line);
        return line;
    };
    const auto combo = [&](QComboBox *box, const QString &name) {
        box->setAccessibleName(name);
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // a long name does not widen the panel
        box->setMinimumContentsLength(8);
        box->installEventFilter(this);
        connect(box, &QComboBox::currentIndexChanged, this, edits);
    };
    const auto length = [&](QFormLayout *form, ValueField *field, const QString &label, const QString &words, const QString &tip) {
        field->setLabel(words);
        field->line()->setAccessibleName(label);
        field->setToolTip(tip);
        connect(field, &ValueField::entered, this, &PrintFeaturePanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, edits);
        return row(form, label, field, nullptr, field->line());
    };
    const auto spin = [&](QSpinBox *box, const QString &name, int lowest, int highest) {
        box->setRange(lowest, highest);
        box->setAccessibleName(name);
        box->installEventFilter(this);
        connect(box, &QSpinBox::valueChanged, this, edits);
    };

    // I1: one tool in the Print features group makes all three.
    m_kind->addItem(tr("Snap fit"), u"snap_fit"_s);
    m_kind->addItem(tr("Living hinge"), u"living_hinge"_s);
    m_kind->addItem(tr("Spring"), u"spring"_s);
    m_kind->addItem(tr("Diffuser"), u"diffuser"_s);
    combo(m_kind, tr("Make"));
    m_kind->setObjectName(u"printFeatureMake"_s); // I1 is an interaction, no part the screen check knows
    row(m_form, tr("Make"), m_kind);
    connect(m_kind, &QComboBox::currentIndexChanged, this, &PrintFeaturePanel::showRows);

    // E1: the hooks on one body, the catches in the other.
    QFormLayout *form = nullptr;
    m_boxes[SNAP] = kindBox(form, tr("Body with hook"), tr("Body with catch"), SNAP);
    spin(m_number, tr("Number"), 1, 12);
    row(form, tr("Number"), m_number);
    length(form, m_width, tr("Width"), tr("hook width"), tr("How wide each hook is"));
    length(form, m_hookThickness, tr("Thickness"), tr("hook thickness"), tr("How thick the arm of a hook is; its length follows"));
    length(form, m_overlap, tr("Overlap"), tr("overlap"), tr("How far the barb reaches under the catch"));

    // E2: a thin strip over the gap between two bodies side by side.
    m_boxes[HINGE] = kindBox(form, tr("Body 1"), tr("Body 2"), HINGE);
    length(form, m_stripThickness, tr("Thickness"), tr("strip thickness"), tr("How thick the strip is that bends"));
    m_gap->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_gap->setToolTip(tr("The space between the two bodies, measured; move a body to change it"));
    row(form, tr("Gap"), m_gap);
    auto *lasting = new WrappedLabel;
    lasting->showText(tr("PETG, PP or TPU last longer in a hinge than PLA."));
    lasting->setForegroundRole(QPalette::PlaceholderText);
    lasting->setObjectName(u"printFeatureLasting"_s);
    // In the panel's own form: a form across a row of another gives its wrapped lines no height.
    m_lastingRow = rowOf(lasting);

    // E3: a zigzag spring between a moving body and a fixed one.
    m_boxes[SPRING] = kindBox(form, tr("Moving body"), tr("Fixed body"), SPRING);
    m_type->addItem(tr("Zigzag flexure"), u"zigzag"_s);
    combo(m_type, tr("Type"));
    row(form, tr("Type"), m_type);
    spin(m_turns, tr("Turns"), 1, 50);
    row(form, tr("Turns"), m_turns);
    length(form, m_travel, tr("Travel"), tr("travel"), tr("How far the moving body goes when it is pressed"));
    const std::pair<QString, QString> ways[] = {{tr("Down (−Z)"), u"-z"_s}, {tr("Up (+Z)"), u"+z"_s}, {tr("Left (−X)"), u"-x"_s},
        {tr("Right (+X)"), u"+x"_s}, {tr("Back (+Y)"), u"+y"_s}, {tr("Front (−Y)"), u"-y"_s}};
    for (const auto &[words, way] : ways)
        m_direction->addItem(words, way);
    combo(m_direction, tr("Pressed"));
    m_direction->setToolTip(tr("The way the moving body goes when it is pressed"));
    row(form, tr("Pressed"), m_direction);
    m_shown->addItem(tr("Released"), u"released"_s);
    m_shown->addItem(tr("Compressed"), u"compressed"_s);
    combo(m_shown, tr("Show"));
    m_shown->setObjectName(u"printFeatureShown"_s);
    m_shown->setToolTip(tr("Shows the spring as printed, or pressed by the whole travel"));
    row(form, tr("Show"), m_shown);

    // E4: a translucent body in a closed opening.
    diffuserBox(form, combo);
    length(form, m_diffuserThickness, tr("Thickness"), tr("diffuser thickness"), tr("How thick the diffuser is, from the surface inwards"));
    length(form, m_inset, tr("Inset"), tr("inset"), tr("The gap it keeps from the sides of the opening, all round"));
    row(form, tr("Material"), m_material);

    // E6, E5: the clearance with Test fit beside it, and where the suggested value comes from.
    m_clearance->setLabel(tr("clearance"));
    m_clearance->line()->setAccessibleName(tr("Clearance"));
    connect(m_clearance, &ValueField::entered, this, &PrintFeaturePanel::accepted);
    connect(m_clearance->line(), &QLineEdit::textEdited, this, edits);
    m_testFit = new QPushButton(tr("Test fit"));
    m_testFit->setToolTip(tr("Make test pieces to print, as in the Fit tool, and keep the gap that fitted"));
    m_parts.append({m_testFit, QLatin1StringView("SCR-MODEL-15.E6")});
    connect(m_testFit, &QPushButton::clicked, this, &PrintFeaturePanel::testFitWanted);
    m_clearanceRow = row(m_form, tr("Clearance"), m_clearance, m_testFit, m_clearance->line());
    QPalette grey = m_why->palette();
    grey.setColor(QPalette::WindowText, grey.color(QPalette::PlaceholderText));
    m_why->setPalette(grey);
    m_form->addRow(QString(), m_lastingRow);
    m_parts.append({m_why, QLatin1StringView("SCR-MODEL-15.E5")});
    m_whyRow = rowOf(m_why);
    m_form->addRow(QString(), m_whyRow);

    m_problem->setWordWrap(true);
    m_problem->setObjectName(u"printFeatureProblem"_s);
    m_form->addRow(m_problem);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, QLatin1StringView("printFeature"));
    m_ok = buttons.ok;
    attachStatus(*this, *m_form, *m_problem, nullptr, *m_ok);
    connect(buttons.ok, &QPushButton::clicked, this, &PrintFeaturePanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &PrintFeaturePanel::cancelled);
    reset();
    nameParts(false);
}

/** The box of the diffuser (E4) with the row of its edge and its material; `form` gets its form for the rows that follow. */
void PrintFeaturePanel::diffuserBox(QFormLayout *&form, const std::function<void(QComboBox *, const QString &)> &combo) {
    auto *box = new QWidget;
    form = formOf(*box);
    m_parts.append({box, QLatin1StringView("SCR-MODEL-15.E4")});
    m_edge = new QLineEdit;
    m_edge->setReadOnly(true);
    m_edge->setAccessibleName(tr("Opening edge"));
    m_edge->setPlaceholderText(tr("Click an edge round the opening to fill"));
    auto *cross = crossOf(tr("Pick another edge"));
    connect(cross, &QToolButton::clicked, this, &PrintFeaturePanel::edgeCleared);
    auto *name = new QLabel(tr("Opening edge"));
    name->setBuddy(m_edge);
    form->addRow(name, rowOf(m_edge, cross));
    m_material->addItem(tr("Translucent white"), u"Translucent white"_s); // R-FEAT-033 C3
    m_material->setEditable(true); // another material can be typed
    m_material->setToolTip(tr("What the diffuser is printed in; it is a body of its own, so it can have another filament"));
    combo(m_material, tr("Material"));
    connect(m_material, &QComboBox::editTextChanged, this, [this] { changed(); });
    m_boxes[DIFFUSER] = box;
    m_form->addRow(box);
}

/** The box of one kind (E1 to E3) with the rows of its two bodies; `form` gets its form for the rows that follow. */
QWidget *PrintFeaturePanel::kindBox(QFormLayout *&form, const QString &first, const QString &second, int index) {
    auto *box = new QWidget;
    form = formOf(*box);
    static const char *const CLAUSES[] = {"SCR-MODEL-15.E1", "SCR-MODEL-15.E2", "SCR-MODEL-15.E3"};
    m_parts.append({box, QLatin1StringView(CLAUSES[index])});
    for (int which = 0; which < 2; ++which) {
        auto *pick = new QLineEdit;
        pick->setReadOnly(true);
        pick->setAccessibleName(which == 0 ? first : second);
        auto *cross = crossOf(tr("Pick another body"));
        connect(cross, &QToolButton::clicked, this, [this, which] { emit bodyCleared(which); });
        auto *name = new QLabel(which == 0 ? first : second);
        name->setBuddy(pick);
        form->addRow(name, rowOf(pick, cross));
        m_picks[static_cast<std::size_t>(index)][static_cast<std::size_t>(which)] = pick;
    }
    m_form->addRow(box);
    return box;
}

void PrintFeaturePanel::changed() {
    showWhy();
    if (!m_filling)
        emit edited();
}

QString PrintFeaturePanel::kind() const { return m_kind->currentData().toString(); }

void PrintFeaturePanel::setKind(const QString &kind) { m_kind->setCurrentIndex(std::max(0, m_kind->findData(kind))); }

void PrintFeaturePanel::reset() {
    m_filling = true;
    // The hooks as R-FEAT-030 has them (2, 8 mm wide, 1.6 mm thick, 0.8 mm overlap) and the strip of R-FEAT-031 (0.5 mm, see
    // suggest()). The documents give the spring no turns and no travel: 4 turns, as in R-FEAT-032 TC-1, and a short 10 mm of travel.
    m_kind->setCurrentIndex(0);
    m_number->setValue(2);
    m_width->setFormula(u"8 mm"_s);
    m_hookThickness->setFormula(u"1.6 mm"_s);
    m_overlap->setFormula(u"0.8 mm"_s);
    m_turns->setValue(4);
    m_travel->setFormula(u"10 mm"_s);
    m_direction->setCurrentIndex(0);
    m_shown->setCurrentIndex(0);
    // The diffuser as R-FEAT-033 C5 has it: 1.2 mm thick, 0.2 mm in from the sides, in Translucent white (C3).
    m_diffuserThickness->setFormula(u"1.2 mm"_s);
    m_inset->setFormula(u"0.2 mm"_s);
    m_material->setCurrentIndex(0);
    m_material->setEditText(m_material->itemText(0));
    m_gap->clear();
    setEdge({});
    setBodies({}, {});
    m_suggestedClearance.clear();
    m_suggestedStrip.clear();
    suggest(m_sizes);
    m_filling = false;
    showRows();
    refuse({});
    setAcceptable(true);
}

void PrintFeaturePanel::load(const Project &project, const QString &type, const QJsonObject &settings, const QJsonObject &formulas) {
    const auto text = [&](const char *key) { return settingText(project, settings, formulas, QLatin1String(key)); };
    reset();
    m_filling = true;
    setKind(type);
    suggest(m_sizes); // the gap of this kind, before the step's own
    m_number->setValue(settings[u"number"_s].toInt(2));
    m_turns->setValue(settings[u"turns"_s].toInt(4));
    m_direction->setCurrentIndex(std::max(0, m_direction->findData(settings[u"direction"_s].toString(u"-z"_s))));
    m_shown->setCurrentIndex(std::max(0, m_shown->findData(settings[u"shown"_s].toString(u"released"_s))));
    const std::pair<const char *, ValueField *> sizes[] = {
        {"width", m_width}, {"overlap", m_overlap}, {"travel", m_travel}, {"clearance", m_clearance}, {"inset", m_inset}};
    for (const auto &[key, field] : sizes)
        if (settings.contains(QLatin1StringView(key)))
            field->setFormula(text(key));
    if (settings.contains(u"thickness"_s))
        (type == u"living_hinge"_s ? m_stripThickness : type == u"diffuser"_s ? m_diffuserThickness : m_hookThickness)->setFormula(text("thickness"));
    if (settings.contains(u"material"_s))
        m_material->setEditText(settings[u"material"_s].toString());
    m_filling = false;
    showRows();
}

void PrintFeaturePanel::suggest(const QJsonObject &sizes) {
    m_sizes = sizes;
    const bool wasFilling = std::exchange(m_filling, true);
    const auto take = [](ValueField &field, QString &suggested, const QString &now) {
        if (suggested.isEmpty() || (field.formula() == suggested && !field.isEdited()))
            field.setFormula(now);
        suggested = now;
    };
    const double clearance = sizeOf(sizes, kind() == u"spring"_s ? "hinge" : "slip", kind() == u"spring"_s ? 0.4 : 0.2).first;
    take(*m_clearance, m_suggestedClearance, millimetres(clearance));
    take(*m_stripThickness, m_suggestedStrip, millimetres(std::max(0.5, sizeOf(sizes, "nozzle", 0.4).first)));
    m_filling = wasFilling;
    showWhy();
}

/** E5: one line under the value suggested, while the field shows it. */
void PrintFeaturePanel::showWhy() {
    const auto made = kind();
    const bool hinge = made == u"living_hinge"_s;
    const auto &field = hinge ? *m_stripThickness : *m_clearance;
    const auto &suggested = hinge ? m_suggestedStrip : m_suggestedClearance;
    const bool printer = !m_sizes[u"printer"_s].toString().isEmpty();
    QString words;
    if (hinge) {
        const auto [nozzle, known] = sizeOf(m_sizes, "nozzle", 0.4);
        words = known ? tr("%1: bends well, and this printer's nozzle (%2 mm) can make it").arg(suggested, number(nozzle))
                      : tr("%1: bends well · built-in nozzle of 0.4 mm · Choose a printer").arg(suggested);
    } else {
        const bool known = sizeOf(m_sizes, made == u"spring"_s ? "hinge" : "slip", 0.0).second;
        const auto what = made == u"spring"_s ? tr("print-in-place gap") : tr("slip fit");
        words = known && printer ? tr("%1: %2 for this printer").arg(suggested, what)
                                 : tr("%1: built-in %2 · Choose a printer").arg(suggested, what);
    }
    m_why->setText(words);
    m_why->setAccessibleName(words);
    m_form->setRowVisible(m_whyRow, made != u"diffuser"_s && !suggested.isEmpty() && field.formula() == suggested && !field.isEdited());
}

void PrintFeaturePanel::setBodies(const QString &first, const QString &second) {
    for (auto &picks : m_picks)
        for (std::size_t which = 0; which < picks.size(); ++which) {
            picks[which]->setText(which == 0 ? first : second);
            picks[which]->setPlaceholderText(which == 0 ? tr("Click a body") : tr("Then the body it moves against"));
        }
    changed();
}

void PrintFeaturePanel::setEdge(const QString &edge) {
    m_edge->setText(edge);
    changed();
}

void PrintFeaturePanel::setGap(const QString &gap) { m_gap->setText(gap.isEmpty() ? tr("Pick both bodies") : gap); }

/** The box of the kind, and the clearance for a snap fit and a spring. */
void PrintFeaturePanel::showRows() {
    const auto made = kind();
    const std::size_t shown = made == u"living_hinge"_s ? HINGE : made == u"spring"_s ? SPRING : made == u"diffuser"_s ? DIFFUSER : SNAP;
    for (std::size_t i = 0; i < m_boxes.size(); ++i)
        m_form->setRowVisible(m_boxes[i], i == shown);
    m_form->setRowVisible(m_clearanceRow, shown == SNAP || shown == SPRING);
    m_form->setRowVisible(m_lastingRow, shown == HINGE);
    if (!m_filling)
        suggest(m_sizes); // a snap fit and a spring take different gaps
    changed();
}

bool PrintFeaturePanel::read() {
    for (auto *field : {m_width, m_hookThickness, m_overlap, m_stripThickness, m_travel, m_clearance, m_diffuserThickness, m_inset})
        if (field->isVisibleTo(this) && field->isEdited() && !field->enter()) {
            field->line()->setFocus();
            return false;
        }
    return true;
}

QString PrintFeaturePanel::commandType() const { return u"add_"_s + kind(); }

std::array<QString, 2> PrintFeaturePanel::bodyKeys() const {
    const auto made = kind();
    if (made == u"living_hinge"_s)
        return {u"first"_s, u"second"_s};
    if (made == u"spring"_s)
        return {u"moving"_s, u"fixed"_s};
    return {u"hook"_s, u"catch"_s};
}

QJsonObject PrintFeaturePanel::arguments() const {
    const auto made = kind();
    QJsonObject args;
    QList<NewParameter> create;
    const auto put = [&args, &create](const char *name, const ValueField &field) {
        create.append(field.create());
        args.insert(QLatin1String(name), field.liveFormula());
    };
    // A clearance that is still the printer's is left out, so that the step follows the printer (R-FEAT-030 C2, R-FEAT-032 C3).
    const bool ownClearance = m_clearance->isEdited() || m_clearance->formula() != m_suggestedClearance;
    if (made == u"snap_fit"_s) {
        args.insert(u"number"_s, m_number->value());
        put("width", *m_width);
        put("thickness", *m_hookThickness);
        put("overlap", *m_overlap);
    } else if (made == u"living_hinge"_s) {
        put("thickness", *m_stripThickness);
    } else if (made == u"diffuser"_s) {
        put("thickness", *m_diffuserThickness);
        put("inset", *m_inset);
        if (const auto material = m_material->currentText().trimmed(); !material.isEmpty() && material != m_material->itemData(0).toString())
            args.insert(u"material"_s, material);
    } else {
        args.insert(u"turns"_s, m_turns->value());
        put("travel", *m_travel);
        args.insert(u"direction"_s, m_direction->currentData().toString());
        args.insert(u"shown"_s, m_shown->currentData().toString());
    }
    if ((made == u"snap_fit"_s || made == u"spring"_s) && ownClearance)
        put("clearance", *m_clearance);
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

QString PrintFeaturePanel::gap() const { return m_gap->text(); }

void PrintFeaturePanel::enter() {
    const auto made = kind();
    auto *field = made == u"living_hinge"_s ? m_stripThickness : made == u"spring"_s ? m_travel : made == u"diffuser"_s ? m_diffuserThickness : m_width;
    field->line()->setFocus(Qt::OtherFocusReason);
    field->line()->selectAll();
}

void PrintFeaturePanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter adds the step, in a list as in a field. */
bool PrintFeaturePanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
