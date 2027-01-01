#include "board_mill_box.h"

#include "cards.h"
#include "operation_panel_parts.h"
#include "place_list.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

WrappedLabel *coreLine(const QString &name) {
    auto *label = new WrappedLabel;
    label->keepAllLines();
    label->setTextFormat(Qt::PlainText);
    label->setObjectName(name);
    showsWordsFrom(*label, WordsFrom::core);
    label->hide();
    return label;
}

} // namespace

BoardMillBox::BoardMillBox(QWidget *parent)
    : QWidget(parent), m_mill(new SentenceButton), m_confirm(new SentenceButton), m_finer(new SentenceButton), m_state(coreLine(u"millState"_s)), m_problem(coreLine(u"millProblem"_s)),
      m_machineRow(new QWidget), m_machine(new QComboBox), m_gaps(new PlaceList(u"millGaps"_s, tr("Narrow gaps"))), m_left(new PlaceList(u"millLeft"_s, tr("Not milled"))) {
    nameScreenPart(*this, "SCR-ELEC-02.E17"_L1, tr("Mill this board"));
    auto *column = operation_panel::panelLayout(*this);
    m_mill->setObjectName(u"millBoard"_s);
    m_confirm->setText(tr("Mill it with open connections"));
    m_confirm->setObjectName(u"millConfirm"_s);
    m_finer->setText(tr("Choose a finer bit"));
    m_finer->setObjectName(u"millFiner"_s);
    m_machine->setObjectName(u"millMachine"_s);
    m_machine->setAccessibleName(tr("Machine for this board"));
    m_machine->setPlaceholderText(tr("Choose a machine"));
    m_machine->setToolTip(tr("Say in Machine setup that a machine is for circuit boards, and it is taken without asking."));
    showsWordsFrom(*m_machine, WordsFrom::data);
    operation_panel::mayBeNarrow(*m_machine);
    operation_panel::formOf(*m_machineRow)->addRow(tr("Machine"), m_machine);

    auto *marks = new QWidget; // what the amber rings on the board say as well
    nameScreenPart(*marks, "SCR-ELEC-02.E18"_L1, tr("Narrow gaps"));
    auto *gaps = operation_panel::panelLayout(*marks);
    gaps->addWidget(m_gaps);
    gaps->addWidget(m_finer);
    for (auto *part : {static_cast<QWidget *>(m_state), static_cast<QWidget *>(m_problem), m_machineRow, static_cast<QWidget *>(m_mill), static_cast<QWidget *>(m_confirm), marks, static_cast<QWidget *>(m_left)})
        column->addWidget(part);
    connect(m_mill, &QPushButton::clicked, this, [this] { emit millWanted(false); });
    connect(m_confirm, &QPushButton::clicked, this, [this] { emit millWanted(true); });
    connect(m_finer, &QPushButton::clicked, this, &BoardMillBox::finerWanted);
    for (auto *list : {m_gaps, m_left})
        connect(list, &PlaceList::chosen, this, [this](const QJsonObject &at) { emit placeWanted({at["x"_L1].toDouble(), at["y"_L1].toDouble()}); });
    showAll();
}

QString BoardMillBox::machine() const { return m_machine->currentData().toString(); }

void BoardMillBox::setBusy(bool isBusy) {
    m_mill->setEnabled(!isBusy);
    m_confirm->setEnabled(!isBusy);
}

void BoardMillBox::showRead(const QJsonObject &read) {
    m_read = read;
    const auto chosen = machine();
    m_machine->clear();
    for (const auto &one : read["choices"_L1].toArray())
        m_machine->addItem(one["name"_L1].toString(), one["id"_L1].toString());
    m_machine->setCurrentIndex(m_machine->findData(chosen)); // nothing is taken for granted
    showAll();
}

void BoardMillBox::refuse(const QString &problem) {
    m_refused = problem;
    showAll();
}

// trace: R-ELEC-016.C4, C6, C7, C8, R-CAM-038.C3, SCR-ELEC-02.E17, SCR-ELEC-02.E18, SCR-ELEC-02.S9
void BoardMillBox::showAll() {
    const auto state = m_read["state"_L1].toString();
    const bool isOld = state == "out_of_date"_L1;
    m_mill->setText(isOld ? tr("Update job") : state == "current"_L1 ? tr("Go to the milling job") : tr("Mill this board"));
    m_mill->setToolTip(isOld ? tr("Makes the cuts again for the board as it is now. Bits, feeds, passes and tabs that you set stay.")
                       : state == "current"_L1 ? tr("The job is up to date with this board.")
                                               : tr("Makes a job that cuts around the copper, drills the holes and cuts the board out, and shows it on the CAM tab."));
    const auto anew = m_read["anew"_L1].toString();
    m_state->showText(anew.isEmpty() ? m_read["stateText"_L1].toString() : m_read["stateText"_L1].toString() + u'\n' + anew);
    colourWords(*m_state, checkColour(palette()));
    m_problem->showText(m_refused);
    colourWords(*m_problem, wrongColour(palette()));
    const bool isAsked = !m_refused.isEmpty();
    m_machineRow->setVisible(isAsked && state == "none"_L1 && m_machine->count() > 0);
    m_confirm->setVisible(isAsked && m_read["errors"_L1].toInt() == 0 && m_read["open"_L1].toInt() > 0);
    const auto gaps = m_read["gaps"_L1].toArray(), left = m_read["left"_L1].toArray();
    m_gaps->showPlaces(gaps.size() == 1 ? tr("One gap on this board is too narrow for the bit of the job. The copper on both sides stays joined.")
                                            : tr("%1 gaps on this board are too narrow for the bit of the job. The copper on both sides stays joined.").arg(gaps.size()), gaps);
    m_finer->setVisible(!gaps.isEmpty());
    m_left->showPlaces(tr("The job does not make this:"), left);
    setVisible(!m_read.isEmpty());
}
