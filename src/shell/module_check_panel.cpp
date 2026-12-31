#include "module_check_panel.h"

#include "cards.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "stock_facts.h"
#include "theme.h"
#include "wrapped_label.h"

#include <QHBoxLayout>
#include <QJsonArray>
#include <QListWidget>
#include <QPushButton>
#include <QSet>
#include <QTimer>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

ModuleCheckPanel::ModuleCheckPanel(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_rows(operation_panel::rowList(u"moduleFindings"_s, tr("What the design check found"))),
      m_result(new WrappedLabel), m_again(new QPushButton(tr("Run again"))) {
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
    layout->addWidget(m_result);
    layout->addWidget(m_rows);
    layout->addLayout(buttons);
    layout->addStretch(1); // the room left over is below, not around the sentence
    const auto choose = [this](const QListWidgetItem *item) { emit chosen(item->data(Qt::UserRole).toJsonObject()); };
    connect(m_rows, &QListWidget::itemClicked, this, choose);
    connect(m_rows, &QListWidget::itemActivated, this, choose);
    connect(m_again, &QPushButton::clicked, this, &ModuleCheckPanel::runWanted);
    connect(close, &QPushButton::clicked, this, &ModuleCheckPanel::closeWanted);
    showState(State::running);
}

// trace: SCR-ELEC-09.S4
void ModuleCheckPanel::showState(State state) {
    m_again->setVisible(state == State::outOfDate || state == State::failed);
    m_result->showText(state == State::running  ? tr("Checking the modules…")
                      : state == State::failed ? tr("The modules could not be checked.")
                      : state == State::done   ? m_found
                                               : tr("Out of date: something changed since this check."));
}

// trace: SCR-ELEC-09.E5, SCR-ELEC-09.A1
QString ModuleCheckPanel::words(const QJsonObject &row) const {
    const auto kind = row["kind"_L1].toString(), state = row["state"_L1].toString(), port = row["port"_L1].toString();
    const auto length = [this, &row](QLatin1StringView key) { return lengthWords(m_project, row[key].toDouble()); };
    if (kind == "unchecked"_L1)
        return tr("Not inside a case, so there is nothing to measure");
    if (kind == "clearance"_L1) {
        if (row["level"_L1].toString() == "error"_L1)
            return tr("Touches a part or cuts into it");
        return row["level"_L1].toString() == "ok"_L1 ? tr("%1 clear around every part").arg(length("distance"_L1)) : tr("Only %1 clear to the next part").arg(length("distance"_L1));
    }
    if (state == "aligned"_L1)
        return tr("%1 port lines up with the side hole").arg(port);
    if (state == "off"_L1)
        return tr("%1 port is %2 off the middle of the side hole").arg(port, length("offset"_L1));
    return state == "blocked"_L1 ? tr("%1 port has a wall in front of it and no hole").arg(port) : tr("Nothing is in front of the %1 port").arg(port);
}

void ModuleCheckPanel::showRows(const QJsonObject &answer) {
    m_rows->clear();
    const auto all = answer["rows"_L1].toArray();
    QSet<QString> free;
    int problems = 0;
    for (const auto &one : all) {
        const auto row = one.toObject();
        const auto module = row["feature"_L1].toString(), level = row["level"_L1].toString();
        if (row["kind"_L1].toString() == "unchecked"_L1)
            free.insert(module);
        else if (free.contains(module) && row["state"_L1].toString() == "open"_L1)
            continue; // a module that lies free has nothing before any port
        const bool isRight = level == "ok"_L1;
        problems += isRight ? 0 : 1;
        const auto word = isRight ? free.contains(module) ? tr("Not checked") : tr("OK") : level == "error"_L1 ? tr("Error") : tr("Warning");
        auto *item = new QListWidgetItem(tr("%1: %2 (%3)").arg(word, words(row), row["name"_L1].toString()), m_rows);
        item->setData(Qt::UserRole, row);
        if (!isRight)
            item->setForeground(wrongColour(palette()));
        else if (!free.contains(module))
            item->setForeground(rightColour(palette()));
    }
    m_found = problems > 0 ? tr("%n problem(s) found.", nullptr, problems) : tr("No problems found.");
    m_rows->setVisible(m_rows->count() > 0);
    operation_panel::fitRows(*m_rows);
    QTimer::singleShot(0, this, [this] { operation_panel::fitRows(*m_rows); }); // once it has its width
    showState(State::done);
}
