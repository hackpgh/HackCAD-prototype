#include "wiring_panel.h"

#include "cable_panel.h"
#include "cards.h"
#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "preset_row.h"
#include "project.h"
#include "screen_part.h"
#include "settings.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

/** A list of pins in which typing a part of a name finds it. */
QComboBox *pinList(const QString &name, const QString &spoken) {
    auto *list = new QComboBox;
    list->setObjectName(name);
    list->setAccessibleName(spoken);
    list->setEditable(true);
    list->setInsertPolicy(QComboBox::NoInsert);
    list->completer()->setCompletionMode(QCompleter::PopupCompletion);
    list->completer()->setFilterMode(Qt::MatchContains);
    showsWordsFrom(*list, WordsFrom::data);
    operation_panel::mayBeNarrow(*list);
    return list;
}

/** The pin whose name stands in the list; empty when it is none. */
QString pinOf(const QComboBox &list) { return list.itemData(list.findText(list.currentText().trimmed(), Qt::MatchFixedString)).toString(); }

} // namespace

WiringPanel::WiringPanel(Project &project, Settings &settings)
    : m_presets(new PresetRow(project, "SCR-ELEC-06.E2"_L1, "presetBox"_L1)), m_cable(new CablePanel(project)), m_from(pinList(u"wiringFrom"_s, tr("From"))), m_to(pinList(u"wiringTo"_s, tr("To"))),
      m_connect(new QPushButton(tr("Connect"))), m_clear(new QPushButton(tr("Work the length out"))), m_problem(new WrappedLabel), m_chosen(new QWidget),
      m_name(new WrappedLabel), m_length(new LengthField(project)), m_typed(quietLabel(tr("typed"))) {
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget;
    auto *column = operation_panel::panelLayout(*fields);
    column->addWidget(m_presets);
    auto *paste = new QPushButton(tr("Paste pin list"));
    nameScreenPart(*paste, "SCR-ELEC-06.E3"_L1, tr("Paste pin list"));
    paste->setToolTip(tr("Adds connections from lines of text"));
    column->addWidget(paste, 0, Qt::AlignLeft);
    auto *shows = new QCheckBox(tr("Show wires"));
    shows->setObjectName(u"wiringShow"_s);
    shows->setChecked(settings.showsWires());
    column->addWidget(shows);

    // trace: SCR-ELEC-06.E7
    nameScreenPart(*m_chosen, "SCR-ELEC-06.E7"_L1, tr("Chosen connection"));
    auto *chosen = operation_panel::panelLayout(*m_chosen);
    auto bold = m_name->font();
    bold.setBold(true);
    m_name->setFont(bold);
    m_name->setObjectName(u"wiringName"_s);
    showsWordsFrom(*m_name, WordsFrom::data);
    chosen->addWidget(m_name);
    auto *form = operation_panel::formOf(*new QWidget(m_chosen));
    m_length->setObjectName(u"wiringLength"_s);
    m_length->setAccessibleName(tr("Length"));
    m_length->explain(tr("How long the wire is, before the spare"));
    m_typed->setObjectName(u"wiringTyped"_s);
    form->addRow(tr("Length"), operation_panel::rowOf(m_length, m_typed));
    chosen->addWidget(form->parentWidget());
    m_clear->setObjectName(u"wiringClear"_s);
    m_clear->setToolTip(tr("Forgets the typed length and works it out from where the parts are"));
    chosen->addWidget(m_clear, 0, Qt::AlignLeft);
    auto *remove = new QPushButton(tr("Delete connection"));
    remove->setObjectName(u"wiringDelete"_s);
    chosen->addWidget(remove, 0, Qt::AlignLeft);
    column->addWidget(m_chosen);
    m_chosen->hide();
    column->addWidget(m_cable);

    // trace: SCR-ELEC-06.A1
    column->addWidget(operation_panel::headingOf(tr("New connection")));
    auto *names = operation_panel::formOf(*new QWidget(fields));
    names->addRow(tr("From"), m_from);
    names->addRow(tr("To"), m_to);
    column->addWidget(names->parentWidget());
    m_connect->setObjectName(u"wiringConnect"_s);
    column->addWidget(m_connect, 0, Qt::AlignLeft);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_problem->setObjectName(u"wiringProblem"_s);
    m_problem->showText({});
    column->addWidget(m_problem);
    column->addStretch(1);
    operation_panel::addScrolled(*layout, fields);

    connect(paste, &QPushButton::clicked, this, &WiringPanel::pasteWanted);
    connect(shows, &QCheckBox::toggled, &settings, &Settings::setShowsWires);
    connect(&settings, &Settings::wiresChanged, shows, [shows, &settings] { shows->setChecked(settings.showsWires()); });
    for (auto *list : {m_from, m_to})
        connect(list, &QComboBox::editTextChanged, this, &WiringPanel::offer);
    connect(m_connect, &QPushButton::clicked, this, [this] { emit connectWanted(pinOf(*m_from), pinOf(*m_to)); });
    connect(m_length, &LengthField::lengthChanged, this, &WiringPanel::lengthTyped);
    connect(m_clear, &QPushButton::clicked, this, &WiringPanel::lengthCleared);
    connect(remove, &QPushButton::clicked, this, &WiringPanel::deleteWanted);
    offer();
}

void WiringPanel::offer() {
    const auto from = pinOf(*m_from), to = pinOf(*m_to);
    m_connect->setEnabled(!from.isEmpty() && !to.isEmpty() && from != to);
}

void WiringPanel::showPins(const QList<LooseWires::Pin> &pins) {
    for (auto *list : {m_from, m_to}) {
        const auto words = list->currentText();
        const QSignalBlocker quiet(list);
        list->clear();
        for (const auto &pin : pins)
            list->addItem(pin.label, pin.id);
        list->setCurrentIndex(list->findText(words));
        list->setEditText(words);
    }
    offer();
}

void WiringPanel::showFirst(const QString &pin) {
    m_from->setCurrentIndex(m_from->findData(pin));
    if (pin.isEmpty())
        m_from->setEditText({});
    m_to->setCurrentIndex(-1);
    m_to->setEditText({});
}

void WiringPanel::showConnection(const QJsonObject &row) {
    m_chosen->setVisible(!row.isEmpty());
    if (row.isEmpty())
        return;
    const bool isTyped = row[u"typed"].toBool();
    m_name->showText(tr("%1 to %2").arg(row[u"from_label"].toString(), row[u"to_label"].toString()));
    m_length->setLength(row[u"length"].toDouble());
    if (row[u"length"].isNull())
        m_length->clear();
    m_typed->setVisible(isTyped);
    m_clear->setVisible(isTyped);
}

void WiringPanel::tellProblem(const QString &problem) {
    m_problem->showText(problem);
    colourWords(*m_problem, wrongColour(palette()));
}
