#include "measure_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"

#include <QApplication>
#include <QClipboard>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <cstddef>
#include <optional>

using Qt::StringLiterals::operator""_s;

namespace {

/** A label in the colour of the names of groups, such as "Picks". */
QLabel *secondary(const QString &text) {
    auto *label = new QLabel(text);
    QPalette palette = label->palette();
    palette.setColor(QPalette::WindowText, palette.color(QPalette::PlaceholderText));
    label->setPalette(palette);
    return label;
}

} // namespace

MeasurePanel::MeasurePanel(QWidget *parent) : QWidget(parent) {
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget; // they scroll when the window is low, as at 200 % in 1280 x 800; Clear and Done stay at the bottom
    auto *column = new QVBoxLayout(fields);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);

    auto *picks = new QWidget;
    auto *pickList = new QVBoxLayout(picks);
    pickList->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*pickList, 4);
    pickList->addWidget(secondary(tr("Picks")));
    for (std::size_t i = 0; i < m_picks.size(); ++i) {
        m_picks[i] = new QLabel;
        m_picks[i]->setObjectName(u"measurePick%1"_s.arg(i + 1));
        m_picks[i]->setTextInteractionFlags(Qt::TextSelectableByMouse);
        m_crosses[i] = operation_panel::crossOf(i == 0 ? tr("Clear the first pick") : tr("Clear the second pick"));
        m_crosses[i]->setObjectName(u"measureClearPick%1"_s.arg(i + 1));
        connect(m_crosses[i], &QToolButton::clicked, this, [this, i] { emit pickCleared(int(i)); });
        pickList->addWidget(operation_panel::rowOf(m_picks[i], m_crosses[i]));
    }
    nameScreenPart(*picks, QLatin1StringView("SCR-SHELL-10.E1"), tr("Picks"));
    column->addWidget(picks);

    m_main = addRow(true);
    nameScreenPart(*m_main.row, QLatin1StringView("SCR-SHELL-10.E2"), tr("Value"));
    nameScreenPart(*m_main.copy, QLatin1StringView("SCR-SHELL-10.E4"), tr("Copy the value"));
    column->addWidget(m_main.row);

    m_moreBox = new QWidget;
    auto *more = new QVBoxLayout(m_moreBox);
    more->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*more, 4);
    more->addWidget(secondary(tr("More values")));
    for (std::size_t i = 0; i < m_more.size(); ++i) {
        m_more[i] = addRow(false);
        m_more[i].row->setObjectName(u"measureValue%1"_s.arg(i + 1));
        more->addWidget(m_more[i].row);
    }
    nameScreenPart(*m_moreBox, QLatin1StringView("SCR-SHELL-10.E3"), tr("More values"));
    column->addWidget(m_moreBox);

    m_say = new QLabel;
    m_say->setObjectName(u"measureSay"_s);
    m_say->setWordWrap(true);
    column->addWidget(m_say);
    m_problem = new QLabel;
    m_problem->setObjectName(u"measureProblem"_s);
    m_problem->setWordWrap(true);
    QPalette palette = m_problem->palette();
    palette.setColor(QPalette::WindowText, wrongColour(palette));
    m_problem->setPalette(palette);
    column->addWidget(m_problem);
    operation_panel::addScrolled(*layout, fields);

    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    auto *clear = new QPushButton(tr("Clear"));
    clear->setObjectName(u"measureClear"_s);
    clear->setToolTip(tr("Clear both picks · Esc"));
    auto *done = new QPushButton(tr("Done"));
    done->setObjectName(u"measureDone"_s);
    done->setToolTip(tr("Close Measure · Esc twice"));
    done->setDefault(true);
    row->addWidget(clear);
    row->addWidget(done);
    nameScreenPart(*buttons, QLatin1StringView("SCR-SHELL-10.E6"), tr("Clear and Done"));
    layout->addWidget(buttons);
    connect(clear, &QPushButton::clicked, this, &MeasurePanel::cleared);
    connect(done, &QPushButton::clicked, this, &MeasurePanel::done);

    show(MeasureShown{});
}

/** A name over a value that Tab reaches and that can be selected, with Copy beside it (SCR-SHELL-10 E4, A2). */
MeasurePanel::Row MeasurePanel::addRow(bool large) {
    Row row;
    row.row = new QWidget;
    row.name = large ? secondary({}) : new QLabel;
    row.value = new QLabel;
    row.value->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    row.value->setFocusPolicy(Qt::StrongFocus);
    row.copy = new QPushButton(tr("Copy"));
    row.copy->setToolTip(tr("Put the value with its unit on the clipboard"));
    const auto *value = row.value;
    connect(row.copy, &QPushButton::clicked, this, [value] { QGuiApplication::clipboard()->setText(value->text()); });
    if (large) {
        auto *large = row.value;
        whenScaled(*large, [large] { // the letters of the app at the new scale, larger
            QFont font = QApplication::font(large);
            font.setPointSizeF(font.pointSizeF() * 1.6);
            font.setBold(true);
            large->setFont(font);
        });
        auto *layout = new QVBoxLayout(row.row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        layout->addWidget(row.name);
        layout->addWidget(operation_panel::rowOf(row.value, row.copy));
    } else {
        auto *layout = new QHBoxLayout(row.row);
        layout->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*layout, 6);
        layout->addWidget(row.name, 1);
        layout->addWidget(row.value);
        layout->addWidget(row.copy);
    }
    return row;
}

void MeasurePanel::fill(const Row &row, const std::optional<MeasureValue> &value) {
    row.row->setVisible(value.has_value());
    if (!value)
        return;
    row.name->setText(value->name);
    row.value->setText(value->text);
    row.value->setAccessibleName(value->name);
    row.copy->setAccessibleName(tr("Copy %1").arg(value->name));
}

void MeasurePanel::show(const MeasureShown &shown) {
    m_shown = shown;
    for (std::size_t i = 0; i < m_picks.size(); ++i) {
        const bool picked = qsizetype(i) < shown.picks.size();
        m_picks[i]->setText(u"%1  %2"_s.arg(i + 1).arg(picked ? shown.picks[qsizetype(i)] : u"—"_s));
        m_picks[i]->setEnabled(picked);
        m_crosses[i]->setVisible(picked);
    }
    fill(m_main, shown.main);
    for (std::size_t i = 0; i < m_more.size(); ++i)
        fill(m_more[i], qsizetype(i) < shown.more.size() ? std::optional(shown.more[qsizetype(i)]) : std::nullopt);
    m_moreBox->setVisible(!shown.more.isEmpty());
    const auto say = shown.contact.isEmpty() ? shown.prompt : shown.contact;
    m_say->setText(say);
    m_say->setVisible(!say.isEmpty());
    m_problem->setText(shown.problem);
    m_problem->setVisible(!shown.problem.isEmpty());
}
