#include "joint_panel.h"

#include "interface_scale.h"
#include "parameters.h"
#include "pictures.h"
#include "project.h"
#include "screen_part.h"
#include "step_edit.h"
#include "stock_facts.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QEvent>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <utility>

namespace {

using namespace Qt::StringLiterals;
using namespace operation_panel;

struct Type {
    QLatin1StringView kind, picture;
    const char *words;
};
// In the order of the mockup.
constexpr Type TYPES[] = {
    {"dado"_L1, "joint-dado"_L1, QT_TRANSLATE_NOOP("JointPanel", "Dado")},
    {"rabbet"_L1, "joint-rabbet"_L1, QT_TRANSLATE_NOOP("JointPanel", "Rabbet")},
    {"tenon"_L1, "joint-tenon"_L1, QT_TRANSLATE_NOOP("JointPanel", "Mortise and tenon")},
    {"dowel"_L1, "joint-dowel"_L1, QT_TRANSLATE_NOOP("JointPanel", "Dowel")},
    {"pocket"_L1, "joint-pocket"_L1, QT_TRANSLATE_NOOP("JointPanel", "Pocket hole")},
    {"box"_L1, "joint-box"_L1, QT_TRANSLATE_NOOP("JointPanel", "Box joint")},
};

/** The name of a group of fields, in bold. */
QLabel *headingOf(const QString &text) {
    auto *heading = new QLabel(text);
    auto font = heading->font();
    font.setBold(true);
    heading->setFont(font);
    return heading;
}

} // namespace

/** A size of a joint: its name in add_joint, what people call it, and the kinds that have it. */
struct JointPanel::Size {
    QString key, label, spoken, tip;
    QStringList kinds;
};

const QList<JointPanel::Size> &JointPanel::sizes() {
    static const QList<Size> all{
        {u"thickness"_s, tr("Tenon thickness"), tr("tenon thickness"), tr("How thick the tenon is; by itself a third of the part, to the nearest 1/16 in"), {u"tenon"_s}},
        {u"length"_s, tr("Length"), tr("tenon length"), tr("How far the tenon goes into the other part, which gets longer by it"), {u"tenon"_s}},
        {u"shoulder"_s, tr("Shoulders all round"), tr("shoulder"), tr("How much of the part stays outside the mortise beside the narrow sides of the tenon"), {u"tenon"_s}},
        {u"diameter"_s, tr("Dowel diameter"), tr("dowel diameter"), tr("How thick the dowels are, and so the holes"), {u"dowel"_s}},
        {u"depth"_s, tr("Depth"), tr("joint depth"), tr("How deep the groove is, or a dowel hole in each of the two parts"), {u"dado"_s, u"rabbet"_s, u"dowel"_s}},
        {u"screw"_s, tr("Screw length"), tr("screw length"), tr("How long the pocket-hole screws are; by itself what fits the thickness of the board"), {u"pocket"_s}},
        {u"edge"_s, tr("From the edges"), tr("distance from the edges"), tr("How far the outer ones are from the edges of the part"), {u"dowel"_s, u"pocket"_s}},
        {u"spacing"_s, tr("At most apart"), tr("spacing"), tr("The widest that two of them may be apart; there are as many as that takes"), {u"dowel"_s, u"pocket"_s}},
        {u"gap"_s, tr("Gap for glue"), tr("gap"), tr("How much wider the groove is than what goes in: 0 to 1/16 in"), {u"dado"_s, u"rabbet"_s, u"tenon"_s, u"box"_s}},
    };
    return all;
}

JointPanel::JointPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_kinds(new QButtonGroup(this)), m_fingers(new QSpinBox), m_otherFace(new QCheckBox(tr("Pockets on the other face"))),
      m_all(new QCheckBox), m_who(new WrappedLabel), m_outcome(new WrappedLabel), m_swap(new QPushButton(tr("Swap"))), m_warning(new QLabel), m_problem(new QLabel) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    const auto edits = [this] { changed(); };

    m_form->addRow(headingOf(tr("Joint type")));
    m_form->addRow(pictures());
    m_form->addRow(headingOf(tr("Parts")));
    m_form->addRow(m_who); // in the panel's own form: a form in a row of another gives wrapped lines no height
    m_form->addRow(partsRow());

    m_sizeBox = new QWidget;
    m_sizeForm = formOf(*m_sizeBox);
    m_parts.append({m_sizeBox, "SCR-WOOD-03.E3"_L1});
    m_sizeForm->addRow(headingOf(tr("Sizes")));
    for (const auto &size : sizes()) {
        auto *field = new ValueField(project, u"length"_s);
        field->setLabel(size.spoken);
        field->line()->setAccessibleName(size.label);
        field->setToolTip(size.tip);
        connect(field, &ValueField::entered, this, &JointPanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, edits);
        auto *name = new QLabel(size.label);
        name->setBuddy(field->line());
        auto *row = rowOf(field);
        m_sizeForm->addRow(name, row);
        m_fields.insert(size.key, field);
        m_names.insert(size.key, name);
        m_rows.insert(size.key, row);
    }
    m_fingers->setRange(3, 199);
    m_fingers->setSingleStep(2); // R-WOOD-005 C4: both corners of the first part keep their finger
    m_fingers->setAccessibleName(tr("Fingers"));
    m_fingers->setToolTip(tr("How many fingers the two parts have together: an odd number, so that both corners look the same"));
    m_fingers->installEventFilter(this);
    connect(m_fingers, &QSpinBox::valueChanged, this, edits);
    m_sizeForm->addRow(tr("Fingers"), m_fingers);
    m_otherFace->setObjectName(u"joineryOtherFace"_s);
    m_otherFace->setToolTip(tr("Puts the pockets on the face where they are not seen"));
    m_otherFace->installEventFilter(this);
    connect(m_otherFace, &QCheckBox::toggled, this, edits);
    m_sizeForm->addRow(m_otherFace);
    m_form->addRow(m_sizeBox);

    m_all->setToolTip(tr("Joins every two parts that have the same stock and the same sizes and meet in the same way, in one step of undo"));
    m_all->installEventFilter(this);
    m_parts.append({m_all, "SCR-WOOD-03.E4"_L1});
    connect(m_all, &QCheckBox::toggled, this, edits);
    m_form->addRow(m_all);

    m_outcome->setObjectName(u"joineryOutcome"_s);
    m_form->addRow(m_outcome);
    for (auto *line : {m_warning, m_problem})
        line->setWordWrap(true);
    showsWordsFrom(*m_warning, WordsFrom::core);
    showsWordsFrom(*m_problem, WordsFrom::core); // why the parts cannot be joined
    m_warning->setObjectName(u"joineryWarning"_s);
    m_problem->setObjectName(u"joineryProblem"_s);
    m_form->addRow(m_warning);
    m_form->addRow(m_problem);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, "joinery"_L1);
    attachStatus(*this, *m_form, *m_problem, m_warning, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &JointPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &JointPanel::cancelled);
    reset();
    nameParts(false);
}

/** E1: a picture with its name for each kind. */
QWidget *JointPanel::pictures() {
    auto *types = new QWidget;
    auto *grid = new QGridLayout(types);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 4);
    for (std::size_t i = 0; i < std::size(TYPES); ++i) {
        const auto &type = TYPES[i];
        auto *button = new QToolButton;
        button->setCheckable(true);
        button->setAutoRaise(true);
        button->setText(tr(type.words));
        button->setAccessibleName(tr(type.words));
        button->setIcon(pictureIcon(type.picture));
        whenScaled(*button, [button] { button->setIconSize(scaled(QSize(76, 48))); });
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setProperty("kind", QString(type.kind));
        m_kinds->addButton(button, int(i));
        grid->addWidget(button, int(i) / 2, int(i) % 2);
    }
    nameScreenPart(*types, "SCR-WOOD-03.E1"_L1, tr("Joint type"));
    m_parts.append({types, "SCR-WOOD-03.E1"_L1});
    connect(m_kinds, &QButtonGroup::idClicked, this, [this](int id) { choose(TYPES[id].kind); });
    return types;
}

/** E2: Swap, and a cross to pick other parts, under the line that says which part gets what. */
QWidget *JointPanel::partsRow() {
    m_swap->setObjectName(u"joinerySwap"_s);
    connect(m_swap, &QPushButton::clicked, this, &JointPanel::swapWanted);
    m_clear = crossOf(tr("Pick other parts"));
    m_clear->setObjectName(u"joineryClear"_s);
    connect(m_clear, &QToolButton::clicked, this, &JointPanel::clearWanted);
    m_parts.append({m_who, "SCR-WOOD-03.E2"_L1});
    return rowOf(m_swap, m_clear);
}

void JointPanel::changed() {
    if (!m_filling)
        emit edited();
}

QToolButton *JointPanel::picture(const QString &kind) const {
    for (auto *button : m_kinds->buttons())
        if (button->property("kind").toString() == kind)
            return qobject_cast<QToolButton *>(button);
    return nullptr;
}

QString JointPanel::kind() const {
    const auto *button = m_kinds->checkedButton();
    return button ? button->property("kind").toString() : QString();
}

/** The sizes of one kind say nothing about another; the gap for the glue stays. */
void JointPanel::choose(const QString &kind) {
    auto *button = picture(kind);
    if (!button)
        return;
    if (kind != m_chosen)
        forgetSizes();
    m_chosen = kind;
    button->setChecked(true);
    showRows();
    changed();
}

void JointPanel::forgetSizes() {
    const bool wasFilling = std::exchange(m_filling, true);
    for (const auto &size : sizes())
        if (size.key != "gap"_L1) {
            m_fields[size.key]->setFormula({});
            m_suggested.remove(size.key);
        }
    m_suggestedFingers = m_fingers->value();
    m_otherFace->setChecked(false);
    m_filling = wasFilling;
}

void JointPanel::reset() {
    m_filling = true;
    m_chosen.clear();
    m_kinds->setExclusive(false);
    for (auto *button : m_kinds->buttons())
        button->setChecked(false);
    m_kinds->setExclusive(true);
    m_fields[u"gap"_s]->setFormula({});
    m_suggested.clear();
    forgetSizes();
    m_all->setChecked(true); // as the mockup has it; the ghost shows every place
    m_filling = false;
    showPreview({});
    refuse({});
    warn({});
}

void JointPanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    reset();
    m_filling = true;
    m_chosen = settings["kind"_L1].toString();
    if (auto *button = picture(m_chosen))
        button->setChecked(true);
    for (const auto &size : sizes())
        if (settings.contains(size.key))
            m_fields[size.key]->setFormula(settingText(m_project, settings, formulas, size.key));
    if (settings.contains("fingers"_L1)) {
        m_fingers->setValue(settings["fingers"_L1].toInt());
        m_suggestedFingers = 0;
    }
    m_otherFace->setChecked(settings["otherFace"_L1].toBool());
    m_filling = false;
    showRows();
}

/** Whether somebody gave the size, so that it is not worked out from the parts. */
bool JointPanel::isOwn(const QString &key) const {
    const auto &field = *m_fields[key];
    return field.isEdited() || (!field.formula().isEmpty() && field.formula() != m_suggested.value(key));
}

/** The sizes that the joint gets by itself go into the fields that nobody has touched. */
void JointPanel::suggest(const QJsonObject &sizes) {
    const bool wasFilling = std::exchange(m_filling, true);
    const auto unit = usesMillimetres(m_project) ? u" mm"_s : u" in"_s;
    for (const auto &size : JointPanel::sizes()) {
        if (isOwn(size.key) || !sizes.contains(size.key))
            continue;
        const auto now = m_project.show(sizes[size.key].toDouble()).text + unit;
        m_fields[size.key]->setFormula(now);
        m_suggested.insert(size.key, now);
    }
    if (m_fingers->value() == m_suggestedFingers && sizes.contains("fingers"_L1)) {
        m_suggestedFingers = sizes["fingers"_L1].toInt();
        m_fingers->setValue(m_suggestedFingers);
    }
    m_filling = wasFilling;
}

bool JointPanel::isShown(const Size &size) const { return size.kinds.contains(kind()); }

void JointPanel::showRows() {
    const auto made = kind();
    m_form->setRowVisible(m_sizeBox, !made.isEmpty());
    for (const auto &size : sizes())
        m_sizeForm->setRowVisible(m_rows[size.key], isShown(size));
    m_names[u"depth"_s]->setText(made == "dowel"_L1 ? tr("Depth in each part") : tr("Depth"));
    m_sizeForm->setRowVisible(m_fingers, made == "box"_L1);
    m_sizeForm->setRowVisible(m_otherFace, made == "pocket"_L1);
}

/** S2: a kind that these parts cannot have is grey and says why. */
void JointPanel::showKinds(const QJsonObject &preview) {
    QHash<QString, QString> reasons;
    for (const auto &one : preview["kinds"_L1].toArray())
        reasons.insert(one["kind"_L1].toString(), one["reason"_L1].toString());
    for (auto *button : m_kinds->buttons()) {
        const auto kind = button->property("kind").toString();
        const auto reason = reasons.value(kind);
        button->setEnabled(reason.isEmpty() || kind == m_chosen); // what somebody chose can be left again
        button->setToolTip(reason.isEmpty() ? button->text() : reason);
        button->setAccessibleDescription(reason);
    }
    if (m_chosen.isEmpty())
        if (auto *button = picture(preview["kind"_L1].toString()))
            button->setChecked(true);
}

void JointPanel::showParts(const QJsonObject &preview) {
    const auto first = preview["firstName"_L1].toString(), second = preview["secondName"_L1].toString();
    const auto made = kind();
    const bool both = !first.isEmpty() && !second.isEmpty();
    QString who;
    if (!both)
        who = tr("Pick two parts that meet"); // S1
    else if (made == "tenon"_L1)
        who = tr("%1 gets the mortise · %2 goes in").arg(first, second);
    else if (made == "rabbet"_L1)
        who = tr("%1 gets the rabbet · %2 goes in").arg(first, second);
    else if (made == "box"_L1)
        who = tr("%1 has the outer fingers · %2 goes between them").arg(first, second);
    else if (made == "dowel"_L1)
        who = tr("%1 and %2 both get holes").arg(first, second);
    else if (made == "pocket"_L1)
        who = tr("%2 gets the pockets · its screws go into %1").arg(first, second);
    else
        who = tr("%1 gets the groove · %2 goes in").arg(first, second);
    m_who->showText(who);
    const auto reason = preview["swap"_L1].toString();
    m_swap->setEnabled(both && reason.isEmpty());
    m_swap->setToolTip(!both ? QString() : reason.isEmpty() ? tr("The two parts change places") : reason);
    m_swap->setAccessibleDescription(reason);
    m_clear->setVisible(both);
}

void JointPanel::showPreview(const QJsonObject &preview) {
    showKinds(preview);
    showParts(preview);
    showRows();
    suggest(preview["sizes"_L1].toObject());
    const int like = preview["like"_L1].toInt();
    m_all->setText(tr("Apply to all %1 places like this").arg(std::max(like, 2)));
    m_form->setRowVisible(m_all, like > 1);

    QString said;
    if (const int joints = preview["joints"_L1].toInt(); joints > 0) {
        const auto parts = preview["parts"_L1].toArray();
        said = joints == 1 ? tr("1 joint") : tr("%1 joints").arg(joints); // no plural forms without a translation
        QStringList notes;                                               // parts that change alike in one text
        for (const auto &part : parts)
            if (const auto note = part["note"_L1].toString(); !notes.contains(note))
                notes << note;
        if (!parts.isEmpty())
            said = tr("%1 · %2: %3").arg(said, parts.size() == 1 ? tr("1 part gets longer") : tr("%1 parts get longer").arg(parts.size()), notes.join(u", "_s));
    }
    m_outcome->showText(said);
    m_form->setRowVisible(m_outcome, !said.isEmpty());
}

bool JointPanel::read() {
    for (const auto &size : sizes())
        if (auto *field = m_fields[size.key]; isShown(size) && field->isEdited() && !field->enter()) {
            field->line()->setFocus();
            return false;
        }
    return true;
}

QJsonObject JointPanel::arguments() const {
    QJsonObject args;
    const auto made = kind();
    if (!m_chosen.isEmpty())
        args.insert(u"kind"_s, m_chosen);
    QList<NewParameter> create;
    for (const auto &size : sizes())
        if (isShown(size) && isOwn(size.key)) {
            create.append(m_fields[size.key]->create());
            args.insert(size.key, m_fields[size.key]->liveFormula());
        }
    if (made == "box"_L1 && m_fingers->value() != m_suggestedFingers)
        args.insert(u"fingers"_s, m_fingers->value());
    if (made == "pocket"_L1 && m_otherFace->isChecked())
        args.insert(u"otherFace"_s, true);
    if (m_all->isChecked())
        args.insert(u"all"_s, true);
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

QStringList JointPanel::viewSizes() const {
    QStringList shown;
    for (const auto &size : sizes())
        if (shown.size() < 2 && isShown(size) && size.key != "gap"_L1 && size.key != "edge"_L1)
            shown << tr("%1 %2").arg(m_names[size.key]->text(), m_fields[size.key]->liveFormula());
    return shown;
}

QString JointPanel::who() const { return m_who->text(); }
QString JointPanel::outcome() const { return m_outcome->text(); }

void JointPanel::enter() {
    for (const auto &size : sizes())
        if (isShown(size)) {
            m_fields[size.key]->line()->setFocus(Qt::OtherFocusReason);
            m_fields[size.key]->line()->selectAll();
            return;
        }
    m_kinds->buttons().front()->setFocus(Qt::OtherFocusReason);
}

void JointPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter makes the joint, in a box as in a field. */
bool JointPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
