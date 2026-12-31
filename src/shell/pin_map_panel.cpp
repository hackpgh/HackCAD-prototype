#include "pin_map_panel.h"

#include "cards.h"
#include "operation_panel_parts.h"
#include "preset_row.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

constexpr int LONGEST_NAME = 64; ///< Of a name in a program, as the core takes it.

QComboBox *listOf(const QString &name) {
    auto *list = new QComboBox;
    list->setObjectName(name);
    showsWordsFrom(*list, WordsFrom::data);
    operation_panel::mayBeNarrow(*list);
    return list;
}

QWidget *groupIn(QVBoxLayout &column, QLatin1StringView clause, const QString &spoken) {
    auto *group = new QWidget;
    nameScreenPart(*group, clause, spoken);
    operation_panel::panelLayout(*group);
    column.addWidget(group);
    return group;
}

WrappedLabel *words(QWidget &group, const QString &name, WordsFrom from) {
    auto *label = new WrappedLabel;
    label->setObjectName(name);
    showsWordsFrom(*label, from);
    label->showText({});
    group.layout()->addWidget(label);
    return label;
}

} // namespace

PinMapPanel::PinMapPanel(Project &project)
    : m_presets(new PresetRow(project, "SCR-ELEC-07.E2"_L1, "SCR-ELEC-07.E3"_L1)), m_controllers(listOf(u"pinController"_s)), m_wired(listOf(u"pinWired"_s)),
      m_part(listOf(u"pinPart"_s)), m_target(listOf(u"pinTarget"_s)), m_controllerName(new QLabel(tr("Controller"))), m_toRoute(boldLabel({})), m_file(quietLabel({})),
      m_name(new QLineEdit), m_connect(new QPushButton(tr("Connect"))), m_export(new QPushButton(tr("Export as Arduino header"))) {
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget;
    auto *column = operation_panel::panelLayout(*fields);
    m_none = new WrappedLabel;
    m_none->setObjectName(u"pinNone"_s);
    m_none->showText({});
    column->addWidget(m_none);
    m_work = new QWidget;
    auto *work = operation_panel::panelLayout(*m_work);
    column->addWidget(m_work);
    auto *top = operation_panel::formOf(*new QWidget(m_work));
    m_controllerName->setBuddy(m_controllers);
    m_controllers->setAccessibleName(tr("Controller"));
    top->addRow(m_controllerName, m_controllers);
    work->addWidget(top->parentWidget());
    work->addWidget(m_presets);
    nameScreenPart(*m_toRoute, "SCR-ELEC-07.E4"_L1, {});
    work->addWidget(m_toRoute);

    // trace: SCR-ELEC-07.I2, E6
    m_pin = groupIn(*work, "pinChosen"_L1, tr("Chosen pin"));
    m_pinName = words(*m_pin, u"pinName"_s, WordsFrom::data);
    auto bold = m_pinName->font();
    bold.setBold(true);
    m_pinName->setFont(bold);
    m_pinNote = words(*m_pin, u"pinNote"_s, WordsFrom::core);
    auto *pin = operation_panel::formOf(*new QWidget(m_pin));
    m_wired->setAccessibleName(tr("Wired to"));
    pin->addRow(tr("Wired to"), m_wired);
    m_name->setMaxLength(LONGEST_NAME);
    m_name->setToolTip(tr("What a program calls the pin. Leave it empty for a name from the part."));
    operation_panel::addNamedRow(*pin, tr("Name in code"), m_name, m_name, "SCR-ELEC-07.E6"_L1);
    m_pin->layout()->addWidget(pin->parentWidget());

    work->addWidget(operation_panel::headingOf(tr("Connect a part")));
    auto *join = operation_panel::formOf(*new QWidget(m_work));
    m_part->setPlaceholderText(tr("Choose a pin"));
    m_part->setAccessibleName(tr("Pin of the part"));
    m_target->setAccessibleName(tr("Pin of the controller"));
    join->addRow(tr("Part"), m_part);
    join->addRow(tr("Goes to"), m_target);
    work->addWidget(join->parentWidget());
    m_connect->setObjectName(u"pinConnect"_s);
    work->addWidget(m_connect, 0, Qt::AlignLeft);
    m_adc = groupIn(*work, "pinAdc"_L1, tr("No free analog pin"));
    m_adcText = words(*m_adc, u"pinAdcText"_s, WordsFrom::core);
    m_adcText->showText(tr("No free analog pin · add an ADC"));
    auto *add = new QPushButton(tr("Add"));
    add->setObjectName(u"pinAdcAdd"_s);
    m_adc->layout()->addWidget(add);
    m_adc->layout()->setAlignment(add, Qt::AlignLeft);
    m_problem = words(*m_work, u"pinProblem"_s, WordsFrom::core);

    // trace: SCR-ELEC-07.E5
    auto *header = groupIn(*work, "SCR-ELEC-07.E5"_L1, tr("Arduino header"));
    m_export->setObjectName(u"pinExport"_s);
    header->layout()->addWidget(m_export);
    m_file->setObjectName(u"pinFile"_s);
    showsWordsFrom(*m_file, WordsFrom::data);
    header->layout()->addWidget(m_file);
    column->addStretch(1);
    operation_panel::addScrolled(*layout, fields);

    connect(m_controllers, &QComboBox::activated, this, [this] { emit controllerChosen(m_controllers->currentData().toString()); });
    connect(m_wired, &QComboBox::activated, this, [this] { emit wiredTo(m_wired->currentData().toString()); });
    connect(m_name, &QLineEdit::editingFinished, this, [this] {
        if (m_name->isModified()) {
            m_name->setModified(false);
            emit named(m_name->text().trimmed());
        }
    });
    connect(m_part, &QComboBox::activated, this, [this] {
        m_target->clear();
        m_connect->setEnabled(false); // until the pins that fit are read
        tellProblem({});
        emit partChosen();
    });
    connect(m_connect, &QPushButton::clicked, this, [this] { emit connectWanted(m_target->currentData().toString()); });
    connect(add, &QPushButton::clicked, this, [this] { emit connectWanted({}); });
    connect(m_export, &QPushButton::clicked, this, &PinMapPanel::exportWanted);
    showMap({});
    showPin({});
}

QString PinMapPanel::part() const { return m_part->currentData().toString(); }

// trace: SCR-ELEC-07.S1, E4
void PinMapPanel::showMap(const QJsonObject &map) {
    const auto chosen = part();
    m_map = map;
    const auto controller = map[u"controller"].toString();
    m_work->setVisible(!controller.isEmpty());
    m_none->showText(controller.isEmpty() && !map.isEmpty() ? tr("Place a controller first, for example an ESP32 DevKit.") : QString());
    m_controllers->clear();
    const auto controllers = map[u"controllers"].toArray();
    for (const auto &one : controllers)
        m_controllers->addItem(u"%1 · %2"_s.arg(one[u"designator"].toString(), one[u"name"].toString()), one[u"designator"].toString());
    m_controllers->setCurrentIndex(m_controllers->findData(controller));
    m_controllers->setVisible(controllers.size() > 1);
    m_controllerName->setVisible(controllers.size() > 1);
    const int toRoute = map[u"to_route"].toInt();
    m_toRoute->setText(tr("%1 to route").arg(toRoute));
    m_toRoute->setToolTip(tr("Connections that no trace or wire on a board makes yet"));
    m_toRoute->setVisible(toRoute > 0);

    m_part->clear();
    const auto parts = map[u"parts"].toArray();
    for (const auto &one : parts) {
        const auto on = one[u"on_label"].toString();
        m_part->addItem(on.isEmpty() ? one[u"said"].toString() : tr("%1 (on %2)").arg(one[u"said"].toString(), on), one[u"pin"].toString());
    }
    m_part->setCurrentIndex(m_part->findData(chosen));
    showTargets();
    const auto problem = map[u"header_problem"].toString();
    m_export->setEnabled(problem.isEmpty());
    m_export->setToolTip(problem.isEmpty() ? tr("Saves the names and numbers of the pins for a program") : problem);
}

void PinMapPanel::showTargets() {
    m_target->clear();
    const auto fitting = m_map[u"fitting"].toArray();
    if (!fitting.isEmpty())
        m_target->addItem(tr("First free pin"), QString());
    for (const auto &one : fitting) {
        m_target->addItem(one[u"label"].toString(), one[u"pin"].toString());
        m_target->setItemData(m_target->count() - 1, one[u"note"].toString(), Qt::ToolTipRole);
    }
    m_connect->setEnabled(!part().isEmpty() && !fitting.isEmpty());
    m_adc->setVisible(!part().isEmpty() && m_map[u"adc"].toBool());
}

void PinMapPanel::showPin(const QJsonObject &row) {
    m_pin->setVisible(!row.isEmpty());
    if (row.isEmpty())
        return;
    const auto pin = row[u"pin"].toString();
    const auto can = row[u"can"].toArray();
    m_pinName->showText(row[u"label"].toString());
    const auto problem = row[u"problem"].toString();
    m_pinNote->showText(problem.isEmpty() ? row[u"note"].toString() : problem);
    colourWords(*m_pinNote, problem.isEmpty() ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    m_wired->clear();
    m_wired->addItem(tr("Nothing"), QString());
    int now = 0;
    const auto parts = m_map[u"parts"].toArray();
    for (const auto &one : parts) {
        const auto on = one[u"on"].toString();
        if (on != pin && (row[u"reserved"].toBool() || !can.contains(one[u"ability"])))
            continue;
        const auto said = one[u"said"].toString();
        m_wired->addItem(on.isEmpty() || on == pin ? said : tr("%1 (on %2)").arg(said, one[u"on_label"].toString()), one[u"pin"].toString());
        if (on == pin && now == 0)
            now = m_wired->count() - 1;
    }
    m_wired->setCurrentIndex(now);
    m_wired->setEnabled(m_wired->count() > 1);
    if (!m_name->hasFocus() || !m_name->isModified()) {
        m_name->setText(row[u"name"].toString());
        m_name->setPlaceholderText(row[u"code"].toString());
    }
    m_name->setEnabled(!row[u"name"].toString().isEmpty());
}

void PinMapPanel::editPin() {
    if (!m_pin->isHidden())
        m_wired->setFocus(Qt::OtherFocusReason);
}

void PinMapPanel::tellProblem(const QString &problem) {
    m_problem->showText(problem);
    colourWords(*m_problem, wrongColour(palette()));
}

void PinMapPanel::showFile(const QString &file) { m_file->setText(file); }
