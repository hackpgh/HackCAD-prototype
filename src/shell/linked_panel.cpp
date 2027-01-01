#include "linked_panel.h"

#include "board_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "length_field.h"
#include "link_chip.h"
#include "link_texts.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QDateTime>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QTimer>
#include <QVBoxLayout>

#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

QPushButton *button(const QString &name, const QString &words) {
    auto *made = new QPushButton(words);
    made->setObjectName(name);
    made->setAutoDefault(false);
    return made;
}

} // namespace

// trace: SCR-ELEC-04.E1, E3, E4, E5, E6, S5
LinkedPanel::LinkedPanel(Project &project) : m_project(project), m_chip(new LinkChip), m_file(new QLabel), m_state(new WrappedLabel), m_problem(new WrappedLabel), m_leftOut(new WrappedLabel) {
    nameScreenPart(*this, "SCR-ELEC-04"_L1, tr("Linked board"));
    auto *all = new QWidget;
    auto *column = operation_panel::panelLayout(*all);
    auto *heading = new QHBoxLayout;
    heading->addWidget(operation_panel::headingOf(tr("Linked board")), 1);
    nameScreenPart(*m_chip, "SCR-ELEC-04.E1"_L1, m_chip->text());
    heading->addWidget(m_chip);
    column->addLayout(heading);

    m_file->setObjectName(u"linkedFile"_s);
    m_file->setTextFormat(Qt::PlainText);
    m_file->setWordWrap(true);
    showsWordsFrom(*m_file, WordsFrom::data);
    column->addWidget(m_file);
    m_state->setObjectName(u"linkedState"_s);
    column->addWidget(m_state);
    m_problem->setObjectName(u"linkedProblem"_s);
    showsWordsFrom(*m_problem, WordsFrom::core);
    column->addWidget(m_problem);
    m_locate = button({}, tr("Locate file"));
    nameScreenPart(*m_locate, "SCR-ELEC-04.E5"_L1, m_locate->text());
    m_retry = button(u"linkedPanelRetry"_s, tr("Try again"));
    m_copy = button({}, tr("Make a copy"));
    nameScreenPart(*m_copy, "SCR-ELEC-04.E4"_L1, m_copy->text());
    for (auto *one : {m_locate, m_retry, m_copy})
        column->addWidget(one, 0, Qt::AlignLeft);

    m_changesBox = new QWidget;
    nameScreenPart(*m_changesBox, "SCR-ELEC-04.E3"_L1, tr("Last changes"));
    auto *changes = operation_panel::panelLayout(*m_changesBox);
    changes->addWidget(operation_panel::headingOf(tr("Last changes")));
    m_changes = operation_panel::rowList(u"linkedChangeList"_s, tr("Last changes"));
    changes->addWidget(m_changes);
    column->addWidget(m_changesBox);

    auto *partsBox = new QWidget;
    nameScreenPart(*partsBox, "SCR-ELEC-04.E6"_L1, tr("Parts"));
    auto *parts = operation_panel::panelLayout(*partsBox);
    parts->addWidget(operation_panel::headingOf(tr("Parts")));
    m_parts = operation_panel::rowList(u"linkedPartList"_s, tr("Parts and their heights"));
    parts->addWidget(m_parts);
    column->addWidget(partsBox);

    m_leftOut->setObjectName(u"linkedLeftOut"_s);
    showsWordsFrom(*m_leftOut, WordsFrom::core);
    column->addWidget(m_leftOut);
    operation_panel::addScrolled(*operation_panel::panelLayout(*this), all);

    connect(m_locate, &QPushButton::clicked, this, &LinkedPanel::locateWanted);
    connect(m_retry, &QPushButton::clicked, this, &LinkedPanel::retryWanted);
    connect(m_copy, &QPushButton::clicked, this, &LinkedPanel::copyWanted);
    const auto chooseChange = [this](const QListWidgetItem *row) {
        const auto change = m_changed[m_changes->row(row)].toObject();
        const auto place = change[u"at"].toArray();
        const bool isPart = change[u"what"].toString() != "hole"_L1;
        const auto id = change[u"how"].toString() == "removed"_L1 ? QString() : change[isPart ? u"name" : u"id"].toString();
        emit changeChosen(id, place.size() == 2 ? std::optional(QPointF(place[0].toDouble(), place[1].toDouble())) : std::nullopt);
    };
    const auto choosePart = [this](const QListWidgetItem *row) { emit partChosen(m_link[u"parts"][m_parts->row(row)][u"part"].toString()); };
    for (const auto chosen : {&QListWidget::itemClicked, &QListWidget::itemActivated}) { // Enter too
        connect(m_changes, chosen, this, chooseChange);
        connect(m_parts, chosen, this, choosePart);
    }
}

void LinkedPanel::showBoard(const QJsonObject &board, const LinkedBoard &state) {
    const auto link = board[u"link"].toObject();
    showState(state);
    m_chip->showTip(link_texts::chipTip(state, QDateTime::currentDateTime()));
    m_file->setText(state.file);
    const auto refused = link[u"no_copy"].toString();
    m_copy->setEnabled(refused.isEmpty());
    m_copy->setToolTip(board_words::withoutCode(refused).toHtmlEscaped());
    m_copy->setAccessibleDescription(board_words::withoutCode(refused));

    if (m_changed != state.changes || m_changes->count() == 0) {
        m_changed = state.changes;
        m_changes->clear();
        for (const auto &one : std::as_const(m_changed))
            m_changes->addItem(link_texts::changeText(one.toObject()));
        operation_panel::fitRows(*m_changes);
    }
    m_changesBox->setVisible(!m_changed.isEmpty());

    QStringList rows;
    const auto parts = link[u"parts"].toArray();
    for (const auto &one : parts) {
        const auto height = exactLength(m_project, one[u"height"].toDouble());
        rows << (one[u"estimated"].toBool() ? tr("%1 · %2 estimated").arg(one[u"part"].toString(), height) : tr("%1 · %2").arg(one[u"part"].toString(), height));
    }
    QStringList shown;
    for (int i = 0; i < m_parts->count(); ++i)
        shown << m_parts->item(i)->text();
    if (rows != shown) { // else the list would lose its place
        m_parts->clear();
        m_parts->addItems(rows);
        operation_panel::fitRows(*m_parts);
    }
    m_link = link;

    const QChar LINE(QChar::LineSeparator); // the label takes an ordinary line break for a space
    QStringList leftOut;
    const auto sentences = link[u"left_out"].toArray();
    for (const auto &one : sentences)
        leftOut << one.toString();
    m_leftOut->showText(leftOut.isEmpty() ? QString() : tr("Not taken from the file:") + LINE + leftOut.join(LINE));
}

// trace: SCR-ELEC-04.S1, S2, S3, S6
void LinkedPanel::showState(const LinkedBoard &state) {
    const auto words = link_texts::stateText(state, QDateTime::currentDateTime());
    m_state->showText(state.state == LinkState::UpToDate ? u"✓ "_s + words : words);
    if (state.state == LinkState::UpToDate)
        colourWords(*m_state, rightColour(palette()));
    else if (state.state == LinkState::Reading)
        colourWords(*m_state, palette().color(QPalette::WindowText));
    else
        colourWords(*m_state, checkColour(palette()));
    m_problem->showText(state.state == LinkState::Unreadable ? board_words::withoutCode(state.problem) : QString());
    m_locate->setVisible(state.state == LinkState::Missing);
    m_retry->setVisible(state.state == LinkState::Unreadable || state.state == LinkState::Away || state.state == LinkState::Newer);
    m_retry->setText(state.state == LinkState::Unreadable ? tr("Try again") : tr("Reload"));
}

void LinkedPanel::revealChanges() {
    QTimer::singleShot(0, this, [this] { // once the layout knows its height
        for (auto *above = m_changesBox->parentWidget(); above; above = above->parentWidget())
            if (auto *area = qobject_cast<QScrollArea *>(above))
                return area->ensureWidgetVisible(m_changesBox, 0, 0);
    });
    if (m_changes->count() > 0)
        m_changes->setCurrentRow(0);
    m_changes->setFocus();
}
