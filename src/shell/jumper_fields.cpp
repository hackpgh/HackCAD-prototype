#include "jumper_fields.h"

#include "board_words.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "wrapped_label.h"

#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// trace: SCR-ELEC-02.E15, R-ELEC-018.C1, C6
JumperFields::JumperFields(Project &project)
    : m_heading(operation_panel::headingOf({})), m_length(new QLabel), m_size(new LengthField(project)), m_drill(new LengthField(project)), m_part(new SentenceButton), m_trace(new SentenceButton),
      m_remove(new SentenceButton), m_note(new WrappedLabel) {
    nameScreenPart(*this, "SCR-ELEC-02.E15"_L1, tr("Jumper"));
    auto *column = operation_panel::panelLayout(*this);
    m_heading->setObjectName(u"jumperName"_s);
    column->addWidget(m_heading);
    auto *fields = new QWidget;
    auto *form = operation_panel::formOf(*fields);
    m_length->setObjectName(u"jumperLength"_s);
    form->addRow(tr("Length"), m_length);
    form->addRow(tr("Pad"), m_size);
    form->addRow(tr("Drill"), m_drill);
    column->addWidget(fields);
    m_size->setObjectName(u"jumperPad"_s);
    m_size->setAccessibleName(tr("Diameter of the pads"));
    m_drill->setObjectName(u"jumperDrill"_s);
    m_drill->setAccessibleName(tr("Diameter of the holes"));
    m_part->setObjectName(u"jumperPart"_s);
    m_trace->setText(tr("Make trace"));
    m_trace->setObjectName(u"jumperTrace"_s);
    m_remove->setText(tr("Delete"));
    m_remove->setObjectName(u"jumperDelete"_s);
    m_note->keepAllLines();
    m_note->setObjectName(u"jumperNote"_s);
    for (auto *part : {static_cast<QWidget *>(m_part), static_cast<QWidget *>(m_note), static_cast<QWidget *>(m_trace), static_cast<QWidget *>(m_remove)})
        column->addWidget(part);
    const auto sends = [this](LengthField *field, const QString &key) {
        connect(field, &LengthField::lengthChanged, this, [this, key](double length) { emit commandWanted(u"change_jumper"_s, {{u"jumper"_s, m_jumper[u"id"]}, {key, length}}); });
    };
    sends(m_size, u"size"_s);
    sends(m_drill, u"drill"_s);
    connect(m_part, &QPushButton::clicked, this, [this] { emit partWanted(m_jumper[u"id"].toString(), m_jumper[u"resistor"].toBool() ? u"wire"_s : u"resistor"_s); });
    connect(m_trace, &QPushButton::clicked, this, [this] { emit traceWanted(m_jumper[u"id"].toString()); });
    connect(m_remove, &QPushButton::clicked, this, [this] { emit commandWanted(u"delete_board_items"_s, {{u"items"_s, QJsonArray{m_jumper[u"id"]}}}); });
    hide();
}

void JumperFields::showJumper(const QJsonObject &jumper) {
    m_jumper = jumper;
    setVisible(!jumper.isEmpty());
    if (jumper.isEmpty())
        return;
    const auto id = jumper[u"id"].toString();
    const bool isResistor = jumper[u"resistor"].toBool(), fits = jumper[u"fits"].toBool();
    m_heading->setText(isResistor ? tr("%1 0 Ω resistor").arg(id) : tr("%1 jumper").arg(id));
    m_length->setText(tr("%1 in").arg(board_words::tenthsText(jumper[u"steps"].toInt())));
    m_size->setLength(jumper[u"size"].toDouble());
    m_drill->setLength(jumper[u"drill"].toDouble());
    m_part->setText(isResistor ? tr("Use a wire") : tr("Use 0 Ω resistor"));
    m_part->setEnabled(isResistor || fits);
    m_note->showText(isResistor || fits ? QString() : tr("Its leads do not reach over this length."));
}
