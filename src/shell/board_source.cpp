#include "board_source.h"

#include "cam_job.h"
#include "cards.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "sentence_button.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QSignalBlocker>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

BoardSource::BoardSource(QWidget *parent) : QWidget(parent), m_line(new WrappedLabel), m_state(new WrappedLabel), m_changes(new WrappedLabel), m_update(new SentenceButton), m_go(new SentenceButton), m_other(new QComboBox) {
    setObjectName(u"boardSource"_s);
    setAccessibleName(tr("Board of this job"));
    auto *column = new QVBoxLayout(this);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 6);
    for (auto *label : {m_line, m_state, m_changes}) {
        label->keepAllLines();
        label->setTextFormat(Qt::PlainText);
        column->addWidget(label);
    }
    m_line->setObjectName(u"sourceLine"_s);
    m_state->setObjectName(u"sourceState"_s);
    showsWordsFrom(*m_line, WordsFrom::data);
    m_changes->setObjectName(u"sourceChanges"_s);
    showsWordsFrom(*m_state, WordsFrom::core);
    showsWordsFrom(*m_changes, WordsFrom::core);
    m_update->setText(tr("Update job"));
    m_update->setObjectName(u"sourceUpdate"_s);
    m_update->setToolTip(tr("Makes the cuts again for the board as it is now. Bits, feeds, passes and tabs that you set stay."));
    m_go->setText(tr("Go to the board"));
    m_go->setObjectName(u"sourceBoard"_s);
    m_other->setObjectName(u"sourceOther"_s);
    m_other->setAccessibleName(tr("Choose another board"));
    m_other->setPlaceholderText(tr("Choose another board"));
    showsWordsFrom(*m_other, WordsFrom::data);
    operation_panel::mayBeNarrow(*m_other);
    for (auto *part : {static_cast<QWidget *>(m_update), static_cast<QWidget *>(m_go), static_cast<QWidget *>(m_other)})
        column->addWidget(part);
    connect(m_update, &QPushButton::clicked, this, &BoardSource::bringUp);
    connect(m_go, &QPushButton::clicked, this, [this] { emit boardWanted(m_layout); });
    connect(m_other, &QComboBox::activated, this, [this](int row) { emit otherWanted(m_job, m_other->itemData(row).toString()); });
    hide();
}

// trace: R-CAM-038.C6, SCR-CAM-05.E1, SCR-CAM-05.S2, SCR-CAM-05.S3
void BoardSource::showJob(const CamJob &job) {
    using State = JobBoard::State;
    const auto &board = job.board;
    m_job = job.id;
    m_layout = board.layout;
    const bool isGone = board.state == State::Gone;
    m_line->showText(isGone ? tr("From a board that is no longer there") : tr("From the board %1 · linked").arg(job.bodyName));
    m_state->showText(board.text);
    colourWords(*m_state, isGone ? wrongColour(palette()) : checkColour(palette()));
    m_changes->showText(board.changes.isEmpty() ? QString() : tr("The last update changed:") + u'\n' + board.changes.join(u'\n'));
    colourWords(*m_changes, checkColour(palette()));
    m_update->setVisible(board.state == State::OutOfDate);
    m_go->setVisible(!isGone);
    const QSignalBlocker quiet(m_other);
    m_other->clear();
    for (const auto &[layout, name] : board.others)
        m_other->addItem(name, layout);
    m_other->setCurrentIndex(-1);
    m_other->setVisible(isGone && !board.others.isEmpty());
    setVisible(board.state != State::None);
}

void BoardSource::bringUp() { emit updateWanted(m_job); }

void BoardSource::chooseOther() {
    if (m_other->isVisible()) {
        m_other->setFocus();
        m_other->showPopup();
    }
}
