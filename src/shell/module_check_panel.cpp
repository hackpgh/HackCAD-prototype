#include "module_check_panel.h"

#include "battery_points.h"
#include "cards.h"
#include "module_check_words.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "wrapped_label.h"

#include <QHBoxLayout>
#include <QJsonArray>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

ModuleCheckPanel::ModuleCheckPanel(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_rows(operation_panel::rowList(u"moduleFindings"_s, tr("What the design check found"))),
      m_result(new WrappedLabel),
      m_limits(new WrappedLabel), m_points(new BatteryPoints), m_again(new QPushButton(tr("Run again"))) {
    nameScreenPart(*this, "SCR-ELEC-09"_L1, tr("Design check"));
    nameScreenPart(*m_rows, "SCR-ELEC-09.E1"_L1, tr("What the design check found"));
    auto *layout = operation_panel::panelLayout(*this);
    m_result->setObjectName(u"moduleResult"_s);
    m_again->setObjectName(u"moduleRunAgain"_s);
    m_again->setAutoDefault(false);
    auto *close = new QPushButton(tr("Close"));
    close->setObjectName(u"moduleCheckClose"_s);
    close->setAutoDefault(false);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_again);
    buttons->addStretch(1);
    buttons->addWidget(close);
    auto *content = new QWidget;
    auto *shown = operation_panel::panelLayout(*content);
    shown->addWidget(m_result);
    shown->addWidget(m_rows);
    shown->addWidget(m_points);
    auto *limits = new QWidget;
    nameScreenPart(*limits, "SCR-ELEC-09.E7"_L1, tr("What the check does not look at"));
    auto *lines = new QVBoxLayout(limits);
    lines->setContentsMargins({});
    auto *promise = new WrappedLabel;
    promise->setObjectName(u"modulePromise"_s);
    m_limits->setObjectName(u"moduleLimits"_s);
    promise->showText(tr("This check helps you to find mistakes. It does not certify a machine."));
    m_limits->showText({});
    lines->addWidget(promise);
    lines->addWidget(m_limits);
    shown->addWidget(limits);
    // In a small window or with large letters nothing is squeezed or cut off: what was not checked is never cut short
    auto *area = new FittingScrollArea;
    area->setWidget(content);
    area->mayBeLower(true);
    area->keepRoomForBar(); // the list of what was found is as high as its rows are at the width that it has
    layout->addWidget(area);
    layout->addLayout(buttons);
    layout->addStretch(1); // the room left over is below, not around the sentence
    const auto choose = [this](const QListWidgetItem *item) { emit chosen(item->data(Qt::UserRole).toJsonObject()); };
    connect(m_rows, &QListWidget::itemClicked, this, choose);
    connect(m_rows, &QListWidget::itemActivated, this, choose);
    connect(m_again, &QPushButton::clicked, this, &ModuleCheckPanel::runWanted);
    connect(close, &QPushButton::clicked, this, &ModuleCheckPanel::closeWanted);
    connect(m_points, &BatteryPoints::confirmed, this, &ModuleCheckPanel::confirmed);
    showState(State::running);
}

// trace: SCR-ELEC-09.S4
void ModuleCheckPanel::showState(State state) {
    m_again->setVisible(state == State::outOfDate || state == State::failed);
    m_result->showText(state == State::running  ? tr("Checking the electronics…")
                      : state == State::failed ? tr("The electronics could not be checked.")
                      : state == State::done   ? m_found
                                               : tr("Out of date: something changed since this check."));
}

// trace: SCR-ELEC-09.E1, SCR-ELEC-09.S2
void ModuleCheckPanel::showRows(const QJsonObject &answer) {
    m_rows->clear();
    const auto all = answer["rows"_L1].toArray();
    const ModuleCheckWords words(m_project, all);
    int problems = 0, unchecked = 0;
    const auto rank = [&](const QJsonObject &row) {
        const auto level = row["level"_L1].toString();
        return level == "error"_L1 ? 0 : level == "warning"_L1 ? 1 : words.isUnchecked(row) ? 2 : 3;
    };
    for (const int wanted : {0, 1, 2, 3}) // what matters most is seen without scrolling
        for (const auto &one : all) {
            const auto row = one.toObject();
            if (rank(row) != wanted)
                continue;
            const bool isUnchecked = wanted == 2;
            if (isUnchecked && row["kind"_L1].toString() == "port"_L1 && row["state"_L1].toString() == "open"_L1)
                continue; // a module that lies free has nothing before any port
            const bool isRight = wanted > 1;
            problems += isRight ? 0 : 1;
            unchecked += isUnchecked ? 1 : 0;
            auto *item = new QListWidgetItem(words.row(row), m_rows);
            item->setData(Qt::UserRole, row);
            if (!isUnchecked)
                item->setForeground(wanted == 0 ? wrongColour(palette()) : wanted == 1 ? checkColour(palette()) : rightColour(palette()));
        }
    m_found = problems > 0 ? tr("%n problem(s) found.", nullptr, problems) : tr("No problems found.");
    if (unchecked > 0)
        m_found += u" "_s + tr("%n thing(s) could not be checked.", nullptr, unchecked);
    m_rows->setVisible(m_rows->count() > 0);
    m_points->showRows(all);
    m_limits->showText(words.notLookedAt());
    operation_panel::fitRows(*m_rows);
    QTimer::singleShot(0, this, [this] { operation_panel::fitRows(*m_rows); }); // once it has its width
    showState(State::done);
}
