#include "paste_pins_dialog.h"

#include "board_words.h"
#include "cards.h"
#include "cut_tables.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "sketch_command.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

constexpr int SOON = 150;                ///< In ms.
constexpr qsizetype LONGEST = 64 * 1024; ///< What the core reads; a longer text is cut one letter after it, and refused there.

} // namespace

// trace: R-ELEC-033.C4, SCR-ELEC-06.E3, S3
PastePinsDialog::PastePinsDialog(Project &project, const QString &text, QWidget *parent)
    : QDialog(parent), m_project(project), m_text(new QPlainTextEdit),
      m_lines(CutTables::make(u"pasteLines"_s, tr("What each line gives"), {tr("Line"), tr("From"), tr("To"), tr("Net"), tr("Result")})), m_problem(new WrappedLabel),
      m_add(new QPushButton), m_reader(project, u"pin_list_preview"_s, [this](const QJsonObject &preview) { take(preview); }) {
    setObjectName(u"pastePins"_s);
    setWindowTitle(tr("Paste pin list"));
    auto *content = new QWidget;
    auto *column = new QVBoxLayout(content);
    column->setContentsMargins({});
    setScaledSpacing(*column, 8);
    auto *about = quietLabel(tr("One connection on each line: a part and its pin, then where it goes, for example \"ESP32 13 -> LED DIN\"."));
    about->setWordWrap(true);
    column->addWidget(about);
    m_text->setObjectName(u"pasteText"_s);
    m_text->setAccessibleName(tr("Pin list"));
    m_text->setTabChangesFocus(true);
    m_text->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_text->setPlainText(text.left(LONGEST + 1));
    whenScaled(*m_text, [this] { m_text->setFixedHeight(scaled(130)); });
    column->addWidget(m_text);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_problem->setObjectName(u"pasteProblem"_s);
    m_problem->showText({});
    column->addWidget(m_problem);
    whenScaled(*m_lines, [this] { m_lines->setMinimumHeight(scaled(180)); });
    column->addWidget(m_lines, 1);

    m_add->setObjectName(u"pasteAdd"_s);
    m_add->setDefault(true);
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(u"pasteCancel"_s);
    cancel->setAutoDefault(false);
    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(m_add);
    const auto *scroll = scroll_dialog::fill(*this, content, buttons);

    m_soon.setSingleShot(true);
    m_soon.setInterval(SOON);
    const auto read = [this] { m_reader.read({{u"text"_s, m_text->toPlainText().left(LONGEST + 1)}}); };
    connect(&m_soon, &QTimer::timeout, this, read);
    connect(m_text, &QPlainTextEdit::textChanged, this, [this] {
        m_add->setEnabled(false); // until the lines fit the text again
        m_reader.cancel();
        m_soon.start();
    });
    for (const auto moved : {&Project::changed, &Project::rebuildMoved})
        connect(&project, moved, &m_soon, qOverload<>(&QTimer::start));
    connect(m_lines, &QTableWidget::itemChanged, this, &PastePinsDialog::count);
    connect(m_add, &QPushButton::clicked, this, &PastePinsDialog::add);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    count();
    read();
    scroll_dialog::fit(*this, [this, content, scroll] { return scroll_dialog::wantedSize(*this, *content, *scroll, *m_add, 640); });
}

PastePinsDialog::~PastePinsDialog() = default;

void PastePinsDialog::take(const QJsonObject &preview) {
    const auto wrong = wrongColour(palette());
    {
        const QSignalBlocker quiet(m_lines);
        m_lines->setRowCount(0);
        const auto lines = preview[u"lines"].toArray();
        for (const auto &line : lines) {
            const bool isGood = line[u"good"].toBool();
            const auto reason = line[u"reason"].toString();
            const auto from = isGood ? line[u"from"].toString() : line[u"text"].toString();
            const int row = CutTables::addRow(*m_lines, {QString::number(line[u"number"].toInt()), from, line[u"to"].toString(), line[u"net"].toString(), isGood ? tr("Good") : reason},
                                              isGood ? line[u"text"].toString() : reason);
            auto *tick = m_lines->item(row, 0);
            tick->setData(Qt::UserRole, line[u"number"].toInt());
            tick->setCheckState(isGood ? Qt::Checked : Qt::Unchecked);
            tick->setFlags(isGood ? Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable : Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            if (!isGood)
                m_lines->item(row, m_lines->columnCount() - 1)->setForeground(wrong);
        }
    }
    m_problem->showText(preview[u"problem"].toString());
    colourWords(*m_problem, wrong);
    count();
}

void PastePinsDialog::count() {
    int ticked = 0;
    for (int row = 0; row < m_lines->rowCount(); ++row)
        ticked += m_lines->item(row, 0)->checkState() == Qt::Checked;
    m_add->setEnabled(ticked > 0 && !isReading());
    m_add->setText(ticked == 1 ? tr("Add 1 connection") : tr("Add %1 connections").arg(ticked));
}

void PastePinsDialog::add() {
    QJsonArray lines;
    for (int row = 0; row < m_lines->rowCount(); ++row)
        if (const auto *tick = m_lines->item(row, 0); tick->checkState() == Qt::Checked)
            lines << tick->data(Qt::UserRole).toInt();
    if (m_project.execute(commandText(u"add_pin_list"_s, {{u"text"_s, m_text->toPlainText()}, {u"lines"_s, lines}}, newId()))) {
        accept();
        return;
    }
    m_problem->showText(board_words::withoutCode(m_project.problem()));
}
