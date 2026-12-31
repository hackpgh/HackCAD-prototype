#include "link_panel.h"

#include "drive_box.h"
#include "gear_link_box.h"
#include "interface_scale.h"
#include "length_field.h"
#include "pictures.h"
#include "project.h"
#include "screen_part.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int MOST_TEETH = 100000, MOST_STEPS = 100000;
/** What driver boards split a step of the motor into. */
constexpr int MICROSTEPS[] = {1, 2, 4, 8, 16, 32, 64, 128, 256};

} // namespace

LinkPanel::LinkPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_broken(new QWidget), m_details(new QWidget), m_motorSteps(new QWidget), m_why(new WrappedLabel),
      m_driver(new QComboBox), m_driven(new QComboBox), m_microsteps(new QComboBox), m_joint(new QComboBox), m_ratio(new QLabel), m_firmware(new QLabel),
      m_others(new QLabel), m_problem(new QLabel), m_reverse(new QCheckBox(tr("Reverse direction"))), m_together(new QPushButton(tr("Drive together"))),
      m_delete(new QPushButton(tr("Delete link"))), m_ok(nullptr), m_cancel(nullptr), m_choices(new QMenu(this)), m_steps(new QSpinBox),
      m_drive(new DriveBox(project)), m_gears(new GearLinkBox(project)), m_belt(new QWidget), m_beltSaid(new WrappedLabel) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);

    // S2: a joint is gone.
    auto *help = new QHBoxLayout(m_broken);
    help->setContentsMargins(0, 0, 0, 0);
    auto *sign = new QLabel;
    whenScaled(*sign, [sign] { sign->setPixmap(pictureIcon(u"link-broken"_s).pixmap(scaled(33), scaled(24))); });
    sign->setAccessibleName(tr("Incomplete"));
    showsWordsFrom(*m_why, WordsFrom::core); // which joint is missing
    m_why->setObjectName(u"linkIncomplete"_s);
    auto *mend = new QPushButton(tr("Repair"));
    mend->setObjectName(u"linkRepair"_s);
    mend->setToolTip(tr("Choose another joint for the one that is gone"));
    connect(mend, &QPushButton::clicked, this, &LinkPanel::repair);
    help->addWidget(sign);
    help->addWidget(m_why, 1);
    help->addWidget(mend);
    m_form->addRow(m_broken);

    m_detailRows = formOf(*m_details);
    const auto joints = [&](QComboBox *list, const QString &label, const QString &name) {
        list->setObjectName(name);
        list->setAccessibleName(label);
        mayBeNarrow(*list);
        auto *words = new QLabel(label);
        words->setBuddy(list);
        m_detailRows->addRow(words, list);
    };
    joints(m_driver, tr("Driver"), u"linkDriver"_s);
    m_others->setObjectName(u"linkOthers"_s);
    m_others->setWordWrap(true);
    m_detailRows->addRow(m_others);
    m_together->setMenu(m_choices);
    m_together->setToolTip(tr("Choose more joints that turn as this one does, such as the second screw of a gantry"));
    m_parts.append({m_together, "SCR-MOTION-02.E5"_L1});
    m_detailRows->addRow(m_together);
    joints(m_driven, tr("Driven"), u"linkDriven"_s);
    addSize(u"teeth"_s, tr("Driver teeth"), tr("How many teeth the gear or pulley has that drives"));
    addSize(u"driven_teeth"_s, tr("Driven teeth"), tr("How many teeth the gear or pulley has that is driven"));
    addSize(u"pitch"_s, tr("Belt pitch"), tr("From one tooth of the belt to the next"));
    addSize(u"lead"_s, tr("Travel per turn"), tr("How far the nut goes with one turn of the screw: its pitch times the number of its starts"));
    addSize(u"module"_s, tr("Module"), tr("The size of the teeth. A rack and a gear that fit have the same module."));
    m_ratio->setObjectName(u"linkRatio"_s);
    m_detailRows->addRow(tr("Ratio"), m_ratio);
    m_reverse->setObjectName(u"linkReverse"_s);
    m_reverse->setToolTip(tr("Lets the driven joint go the other way"));
    m_detailRows->addRow(m_reverse);
    nameScreenPart(*m_details, "SCR-MOTION-02.E2"_L1, tr("Link details"));
    m_parts.append({m_details, "SCR-MOTION-02.E2"_L1});
    m_form->addRow(m_details);

    // E3
    auto *rows = formOf(*m_motorSteps);
    rows->addRow(headingOf(tr("For the firmware")));
    m_firmware->setObjectName(u"linkFirmware"_s);
    m_firmware->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_firmware->setToolTip(tr("What the firmware of a 3D printer or a CNC machine calls steps per unit"));
    rows->addRow(m_firmware);
    m_steps->setObjectName(u"linkSteps"_s);
    m_steps->setRange(1, MOST_STEPS);
    m_steps->setKeyboardTracking(false);
    m_steps->setAccessibleName(tr("Steps per turn"));
    m_steps->setToolTip(tr("Of the motor: 200 for one with 1.8° per step, 400 for 0.9°"));
    rows->addRow(tr("Steps per turn"), m_steps);
    m_microsteps->setObjectName(u"linkMicrosteps"_s);
    m_microsteps->setAccessibleName(tr("Microstepping"));
    m_microsteps->setToolTip(tr("Into how many parts the driver board of the motor splits each step"));
    for (const int part : MICROSTEPS)
        m_microsteps->addItem(u"1/%1"_s.arg(part), part);
    rows->addRow(tr("Microstepping"), m_microsteps);
    nameScreenPart(*m_motorSteps, "SCR-MOTION-02.E3"_L1, tr("For the firmware"));
    m_parts.append({m_motorSteps, "SCR-MOTION-02.E3"_L1});
    m_form->addRow(m_motorSteps);

    m_parts.append({m_gears, "SCR-MOTION-02.E6"_L1});
    m_form->addRow(m_gears);

    auto *belt = new QVBoxLayout(m_belt);
    belt->setContentsMargins(0, 0, 0, 0);
    m_beltSaid->setObjectName(u"linkBelt"_s);
    auto *change = new QPushButton(tr("Change the belt"));
    change->setObjectName(u"beltChange"_s);
    change->setToolTip(tr("Changes the kind of belt, the closed loop or the slot of the idler"));
    connect(change, &QPushButton::clicked, this, [this] { emit beltWanted(m_link.id); });
    belt->addWidget(m_beltSaid);
    belt->addWidget(change, 0, Qt::AlignLeft);
    nameScreenPart(*m_belt, "SCR-MOTION-02.E9"_L1, tr("Belt"));
    m_parts.append({m_belt, "SCR-MOTION-02.E9"_L1});
    m_form->addRow(m_belt);

    auto *driving = new QWidget;
    auto *box = new QVBoxLayout(driving);
    box->setContentsMargins(0, 0, 0, 0);
    m_joint->setObjectName(u"driveJoint"_s);
    m_joint->setAccessibleName(tr("Joint that is driven"));
    mayBeNarrow(*m_joint);
    box->addWidget(m_joint);
    box->addWidget(m_drive);
    nameScreenPart(*driving, "SCR-MOTION-02.E4"_L1, tr("Drive"));
    m_parts.append({driving, "SCR-MOTION-02.E4"_L1});
    m_form->addRow(driving);

    showsWordsFrom(*m_problem, WordsFrom::core); // why joints cannot be linked
    m_problem->setObjectName(u"linkProblem"_s);
    m_problem->setWordWrap(true);
    m_form->addRow(m_problem);
    m_delete->setObjectName(u"linkDelete"_s);
    m_form->addRow(m_delete);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, "link"_L1);
    m_ok = buttons.ok;
    m_cancel = buttons.cancel;
    attachStatus(*this, *m_form, *m_problem, nullptr, *m_ok);

    connect(m_ok, &QPushButton::clicked, this, &LinkPanel::accepted);
    connect(m_cancel, &QPushButton::clicked, this, &LinkPanel::cancelled);
    connect(m_delete, &QPushButton::clicked, this, &LinkPanel::removeWanted);
    connect(m_driver, &QComboBox::activated, this, [this] {
        auto drivers = m_link.drivers;
        const auto id = m_driver->currentData().toString();
        drivers.removeAll(id);
        if (drivers.isEmpty() || drivers.size() == m_link.drivers.size())
            drivers = QStringList{id} + drivers.mid(1); // another in the place of the first
        else
            drivers.prepend(id);
        giveDrivers(drivers);
    });
    connect(m_driven, &QComboBox::activated, this, [this] { emit given({{"driven"_L1, m_driven->currentData().toString()}}); });
    connect(m_reverse, &QCheckBox::clicked, this, [this](bool isReverse) { emit given({{"reverse"_L1, isReverse}}); });
    connect(m_steps, &QSpinBox::valueChanged, this, [this](int steps) {
        if (!m_isShowing)
            emit given({{"steps"_L1, steps}});
    });
    connect(m_microsteps, &QComboBox::activated, this, [this] { emit given({{"microsteps"_L1, m_microsteps->currentData().toInt()}}); });
    connect(m_joint, &QComboBox::activated, this, [this] { emit jointWanted(m_joint->currentData().toString()); });
    refuse({});
    nameParts(false);
}

void LinkPanel::addSize(const QString &name, const QString &label, const QString &tip) {
    SizeRow made{.row = nullptr, .field = nullptr, .fromPart = new QLabel(tr("from the part")), .follow = new QToolButton};
    const auto give = [this, name](double value) {
        if (!m_isShowing)
            emit given({{"sizes"_L1, QJsonObject{{name, value}}}});
    };
    if (name.endsWith("teeth"_L1)) {
        auto *field = new QSpinBox;
        field->setRange(1, MOST_TEETH);
        field->setKeyboardTracking(false);
        connect(field, &QSpinBox::valueChanged, this, give);
        made.field = field;
    } else {
        auto *field = new LengthField(m_project);
        field->showExactly();
        field->explain(tip);
        connect(field, &LengthField::lengthChanged, this, give);
        made.field = field;
    }
    made.field->setObjectName(u"link-"_s + name);
    made.field->setAccessibleName(label);
    if (made.field->toolTip().isEmpty())
        made.field->setToolTip(tip);
    made.follow->setText(tr("Use the part's"));
    made.follow->setToolTip(tr("Takes the value of the part again, and follows it"));
    connect(made.follow, &QToolButton::clicked, this, [this, name] { emit given({{"follow"_L1, QJsonArray{name}}}); });
    made.row = rowOf(made.field, made.fromPart);
    made.row->layout()->addWidget(made.follow);
    auto *words = new QLabel(label);
    words->setBuddy(made.field);
    m_detailRows->addRow(words, made.row);
    m_sizes.insert(name, made);
}

void LinkPanel::showSize(const SizeRow &row, const LinkList::Size &size) {
    if (auto *teeth = qobject_cast<QSpinBox *>(row.field))
        teeth->setValue(qRound(size.value));
    else if (auto *length = qobject_cast<LengthField *>(row.field))
        length->setLength(size.value);
    row.fromPart->setVisible(size.isStated && !size.isTyped);
    row.follow->setVisible(size.isStated && size.isTyped);
}

/** The joints of a list that can be there, and the one that is chosen; nothing chosen when it is missing. */
void LinkPanel::fill(QComboBox &list, const QString &chosen, bool isDriver) const {
    list.clear();
    for (const auto &joint : m_joints)
        if (isDriver ? LinkList::canDrive(m_link.kind, joint.type) : LinkList::canBeDriven(m_link.kind, joint.type))
            list.addItem(pictureIcon(u"mate-"_s + joint.type), joint.name, joint.id);
    list.setPlaceholderText(list.count() ? tr("Choose a joint") : isDriver ? tr("No joint turns yet") : tr("No joint fits yet"));
    list.setCurrentIndex(list.findData(chosen));
    list.setToolTip(list.currentText());
}

void LinkPanel::load(const LinkList::Link &link, const QList<Joint> &joints, bool isNew) {
    m_isShowing = true;
    m_link = link;
    m_joints = joints;
    m_joint->hide();
    for (auto *part : {m_details, m_motorSteps})
        m_form->setRowVisible(part, true);
    m_why->showText(link.problem);
    m_form->setRowVisible(m_broken, !link.isWhole && !isNew);
    fill(*m_driver, link.drivers.value(0), true);
    fill(*m_driven, link.driven, false);
    for (auto row = m_sizes.constBegin(); row != m_sizes.constEnd(); ++row) {
        const auto size = std::ranges::find(m_link.sizes, row.key(), &LinkList::Size::name);
        m_detailRows->setRowVisible(row->row, size != m_link.sizes.end());
        if (size != m_link.sizes.end())
            showSize(*row, *size);
    }
    m_gears->load(link);
    m_form->setRowVisible(m_gears, link.gears.has_value());
    m_form->setRowVisible(m_belt, link.belt.has_value());
    if (link.belt) {
        QStringList words;
        if (!link.belt->length.isEmpty())
            words << tr("The belt is %1 long. Buy %2.").arg(link.belt->length, link.belt->buy);
        m_beltSaid->showText((words + link.belt->remarks).join(u' '));
    }
    m_ratio->setText(link.ratio);
    m_firmware->setText(link.firmware);
    m_reverse->setChecked(link.isReverse);
    m_steps->setValue(link.steps);
    m_microsteps->setCurrentIndex(m_microsteps->findData(link.microsteps));

    m_choices->clear();
    QStringList others;
    for (const auto &joint : joints) {
        if (!LinkList::canDrive(link.kind, joint.type) || joint.id == link.drivers.value(0) || joint.id == link.driven)
            continue;
        auto *choice = m_choices->addAction(QString(joint.name).replace(u'&', u"&&"_s));
        choice->setCheckable(true);
        choice->setChecked(link.drivers.contains(joint.id));
        if (choice->isChecked())
            others << joint.name;
        connect(choice, &QAction::triggered, this, [this, id = joint.id](bool isOn) {
            auto drivers = m_link.drivers;
            drivers.removeAll(id);
            if (isOn)
                drivers << id;
            giveDrivers(drivers);
        });
    }
    m_others->setText(others.isEmpty() ? QString() : tr("Together with %1").arg(others.join(u", "_s)));
    m_detailRows->setRowVisible(m_others, !others.isEmpty());
    m_detailRows->setRowVisible(m_together, !m_choices->isEmpty() || !others.isEmpty());

    m_ok->setVisible(isNew);
    m_form->setRowVisible(m_delete, !isNew);
    m_cancel->setText(isNew ? tr("Cancel") : tr("Close"));
    m_isShowing = false;
}

void LinkPanel::loadMotor(const QString &mate, const QList<Joint> &joints) {
    m_joints = joints;
    for (auto *part : {m_broken, m_details, m_motorSteps, m_belt, static_cast<QWidget *>(m_gears), static_cast<QWidget *>(m_delete)})
        m_form->setRowVisible(part, false);
    m_joint->clear();
    for (const auto &joint : joints)
        m_joint->addItem(pictureIcon(u"mate-"_s + joint.type), joint.name, joint.id);
    m_joint->setCurrentIndex(m_joint->findData(mate));
    m_joint->show();
    m_ok->hide();
    m_cancel->setText(tr("Close"));
}

void LinkPanel::showDrive(bool isShown) { m_form->setRowVisible(m_drive->parentWidget(), isShown); }

void LinkPanel::giveDrivers(QStringList drivers) {
    drivers.removeAll(QString());
    if (!drivers.isEmpty())
        emit given({{"drivers"_L1, QJsonArray::fromStringList(drivers)}});
}

void LinkPanel::repair() {
    auto &list = m_driver->currentIndex() < 0 ? *m_driver : *m_driven;
    list.setFocus(Qt::OtherFocusReason);
    list.showPopup();
}

void LinkPanel::enter() { (m_joint->isHidden() ? static_cast<QWidget *>(m_driver) : m_joint)->setFocus(Qt::OtherFocusReason); }

void LinkPanel::nameParts(bool isNamed) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(isNamed ? QString(clause) : QString());
}

QWidget *LinkPanel::size(const QString &name) const { return m_sizes.value(name).field; }
QString LinkPanel::ratio() const { return m_ratio->text(); }
QString LinkPanel::firmware() const { return m_firmware->text(); }
