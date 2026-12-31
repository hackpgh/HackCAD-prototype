#include "bill_dialog.h"

#include "cards.h"
#include "cut_tables.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "page_printing.h"
#include "process_chips.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "settings.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using Qt::StringLiterals::operator""_s;
using Qt::StringLiterals::operator""_L1;

BillDialog::Work BillDialog::systemWork() { return {.askPdf = &FileSaving::askSystem, .askTable = &FileSaving::askSystemForTable, .print = &printPages}; }

BillDialog::BillDialog(Project &project, Settings &settings, Work work, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_work(std::move(work)),
      m_reading(project, u"parts_list"_s, [this](const QJsonObject &made) { take(made); }),
      m_table(project, u"parts_list_csv"_s, [this](const QJsonObject &made) { saveTable(made); }) {
    setObjectName(u"SCR-ASM-03"_s);
    setWindowTitle(tr("Bill of materials"));
    m_content = new QWidget;
    auto *rows = new QVBoxLayout(m_content);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 12);
    auto *head = newFormRow();
    m_name = boldLabel({}, 4);
    m_name->setTextFormat(Qt::PlainText);
    showsWordsFrom(*m_name, WordsFrom::data);
    m_count = new QLabel;
    m_count->setObjectName(u"billPages"_s);
    head->addWidget(m_name, 1);
    head->addWidget(m_count);
    rows->addLayout(head);
    m_said = new QLabel;
    m_said->setObjectName(u"billSaid"_s);
    m_said->setTextFormat(Qt::PlainText);
    m_said->setWordWrap(true);
    m_said->hide();
    rows->addWidget(m_said);
    auto *tables = new QWidget;
    nameScreenPart(*tables, "SCR-ASM-03.E1"_L1, tr("Groups"));
    m_tables = new QVBoxLayout(tables);
    m_tables->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_tables, 14);
    rows->addWidget(tables);
    rows->addStretch();
    m_scroll = scroll_dialog::fill(*this, m_content, makeButtons());

    connect(&m_project, &Project::changed, this, &BillDialog::read);
    connect(&m_project, &Project::bodiesChanged, this, &BillDialog::read);
    read();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

/** E5. */
QLayout *BillDialog::makeButtons() {
    auto *outer = newFormRow(); // the frame of these dialogs wants a layout, and the whole row is E5
    auto *all = new QWidget;
    nameScreenPart(*all, "SCR-ASM-03.E5"_L1, tr("Print or save"));
    outer->addWidget(all);
    auto *row = newFormRow();
    all->setLayout(row);
    const bool onLetter = m_project.units().id.startsWith("in"_L1);
    m_letter = new QRadioButton(tr("Letter"));
    m_letter->setObjectName(u"billOnLetter"_s);
    auto *a4 = new QRadioButton(tr("A4"));
    a4->setObjectName(u"billOnA4"_s);
    (onLetter ? m_letter : a4)->setChecked(true);
    connect(m_letter, &QRadioButton::toggled, this, &BillDialog::lay);
    row->addWidget(new QLabel(tr("Paper")));
    row->addWidget(m_letter);
    row->addWidget(a4);
    row->addStretch();
    const auto button = [&](const QString &words, const QString &name, const auto &work) {
        auto *made = new QPushButton(words);
        made->setObjectName(name);
        made->setAutoDefault(false);
        connect(made, &QPushButton::clicked, this, work);
        row->addWidget(made);
        return made;
    };
    m_print = button(tr("Print"), u"printBill"_s, [this] {
        m_said->hide();
        if (!m_work.print(*this, QList(m_pages), tr("%1 bill of materials").arg(m_project.name()))) // the list may change while the window is open
            say(tr("The printer did not take the list. Save it as a PDF and print that"));
    });
    m_print->setDefault(true);
    m_pdf = button(tr("PDF"), u"saveBill"_s, [this] {
        m_said->hide();
        sayWritten(FileSaving::save(*this, m_project, m_settings, m_work.askPdf, tr("bill of materials"),
                                    [this] { return pagesToPdf(m_pages, tr("%1 bill of materials").arg(m_project.name())); }));
    });
    m_pdf->setAccessibleName(tr("Save as a PDF"));
    m_csv = button(tr("CSV"), u"tableBill"_s, [this] {
        m_said->hide();
        if (!m_table.read({}))
            say(tr("The list is still being made"));
        showButtons();
    });
    m_csv->setAccessibleName(tr("Save as a table for a spreadsheet"));
    return outer;
}

QSize BillDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_print, 890); }

/** Asks for the list; while the model is rebuilt the core refuses, and the project says when it is done. */
void BillDialog::read() {
    m_isLate = true;
    m_reading.read({});
    showButtons();
}

void BillDialog::take(const QJsonObject &made) {
    m_isLate = false;
    if (made.isEmpty())
        say(tr("The list could not be made"));
    if (made != m_made || made.isEmpty()) {
        m_made = made;
        m_groups = BillPages::groups(made);
        m_notes = BillPages::notes(made);
        showGroups();
    }
    lay();
    fitToScreen(*this, wantedSize().expandedTo(size())); // never smaller under the pointer
}

/** Puts the list on the paper that is chosen. */
void BillDialog::lay() {
    m_name->setText(m_project.name());
    m_pages = BillPages::pages(m_groups, m_notes, m_project.name(), m_letter->isChecked());
    m_count->setText(m_pages.isEmpty() ? QString() : m_pages.size() == 1 ? tr("Prints on 1 page") : tr("Prints on %1 pages").arg(m_pages.size()));
    showButtons();
}

/** E1 to E4, S2. */
void BillDialog::showGroups() {
    while (auto *item = m_tables->takeAt(0)) {
        if (auto *old = item->widget()) {
            old->hide();
            old->deleteLater();
        }
        delete item;
    }
    const auto add = [this](QWidget *part) {
        m_tables->addWidget(part);
        part->show();
    };
    const auto addWords = [&](const QString &words, const QString &name) {
        auto *label = new QLabel(words);
        label->setObjectName(name);
        label->setTextFormat(Qt::PlainText);
        label->setWordWrap(true);
        add(label);
    };
    if (m_groups.isEmpty() && !m_made.isEmpty())
        addWords(tr("Reference parts are never listed. Add a part to make or buy."), u"billEmpty"_s);
    for (const auto &[table, beside] : std::as_const(m_groups)) {
        auto *group = new QWidget;
        auto *row = newFormRow();
        setScaledSpacing(*row, 16);
        group->setLayout(row);
        row->addWidget(makeTable(table, table.process.isEmpty() ? u"SCR-ASM-03.E4"_s : QString()), 3, Qt::AlignTop);
        if (!beside.rows.isEmpty())
            row->addWidget(makeTable(beside, u"SCR-ASM-03.E3"_s), 2, Qt::AlignTop);
        add(group);
    }
    for (const auto &note : std::as_const(m_notes))
        addWords(note, u"billNote"_s);
    askSizesAgain(*this);
}

/** A table with its title and chip, as high as its rows. */
QWidget *BillDialog::makeTable(const BillPages::Table &table, const QString &screenPart) {
    auto *part = new QWidget;
    if (!screenPart.isEmpty())
        nameScreenPart(*part, QLatin1StringView(screenPart.toLatin1()), table.title);
    auto *column = new QVBoxLayout(part);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 4);
    auto *head = newFormRow();
    head->addWidget(boldLabel(table.title));
    if (!table.process.isEmpty()) {
        auto *chip = new ProcessChip;
        chip->showProcess({}, table.process);
        chip->setAttribute(Qt::WA_TransparentForMouseEvents); // it only says which process it is
        chip->setFocusPolicy(Qt::NoFocus);
        head->addWidget(chip);
    }
    head->addStretch();
    column->addLayout(head);
    auto *rows = CutTables::make(u"bill-"_s + (table.process.isEmpty() ? screenPart : table.process), table.title, table.heads);
    for (const auto &cells : table.rows)
        CutTables::addRow(*rows, cells);
    rows->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rows->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    rows->horizontalHeader()->setSectionResizeMode(table.names, QHeaderView::Stretch);
    rows->horizontalHeader()->setStretchLastSection(false);
    column->addWidget(rows);
    whenScaled(*rows, [rows] {
        int height = rows->horizontalHeader()->sizeHint().height() + 2 * rows->frameWidth();
        for (int row = 0; row < rows->rowCount(); ++row)
            height += std::max(rows->rowHeight(row), rows->verticalHeader()->sectionSizeHint(row));
        rows->setFixedHeight(height);
    });
    return part;
}

void BillDialog::showButtons() {
    const bool ready = !m_isLate && !m_pages.isEmpty() && !isReading();
    for (auto *button : {m_print, m_pdf, m_csv}) {
        button->setEnabled(ready);
        button->setToolTip(ready ? QString() : m_isLate || isReading() ? tr("The list is still being made") : tr("There is nothing to make or buy yet"));
    }
}

/** Shows what became of it or what is wrong, with room for it, and tells screen readers. */
void BillDialog::say(const QString &words, bool isWrong) {
    colourWords(*m_said, isWrong ? wrongColour(palette()) : palette().color(QPalette::WindowText));
    m_said->setText(words);
    m_said->show();
    askSizesAgain(*this);
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}

/** Says where the file is; the dialog stays, as a member often prints the list and saves it as a table too. */
void BillDialog::sayWritten(const FileSaving::Result &saved) {
    if (!saved.problem.isEmpty())
        say(saved.problem);
    else if (!saved.path.isEmpty())
        say(tr("Saved as %1").arg(QFileInfo(saved.path).fileName()), false);
}

// trace: R-ASM-010.C7
void BillDialog::saveTable(const QJsonObject &made) {
    showButtons();
    if (made.isEmpty())
        return say(tr("The list could not be made"));
    sayWritten(FileSaving::save(*this, m_project, m_settings, m_work.askTable, tr("bill of materials"), [&] { return made["text"_L1].toString().toUtf8(); }, u"csv"_s));
}
