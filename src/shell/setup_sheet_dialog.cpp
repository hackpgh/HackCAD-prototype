#include "setup_sheet_dialog.h"

#include "form_rows.h"
#include "interface_scale.h"
#include "page_preview.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "setup_sheet.h"

#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

SetupSheetDialog::SetupSheetDialog(const CamJob &job, const QString &project, QWidget *parent)
    : QDialog(parent), m_job(job), m_project(project), m_preview(new PagePreview), m_paper(new QComboBox), m_count(new QLabel) {
    setObjectName(u"SCR-CAM-04"_s);
    setWindowTitle(tr("Setup sheet"));
    auto *content = new QWidget;
    auto *rows = new QVBoxLayout(content);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 12);
    auto *paper = new QWidget;
    nameScreenPart(*paper, "SCR-CAM-04.E7"_L1, tr("Paper"));
    auto *choice = newFormRow();
    paper->setLayout(choice);
    m_paper->setObjectName(u"setupSheetPaper"_s);
    m_paper->setAccessibleName(tr("Paper"));
    m_paper->addItem(tr("Letter"));
    m_paper->addItem(tr("A4"));
    m_count->setObjectName(u"setupSheetCount"_s);
    choice->addWidget(new QLabel(tr("Paper")));
    choice->addWidget(m_paper);
    choice->addWidget(m_count);
    choice->addStretch();
    rows->addWidget(paper);
    auto *later = new QLabel(tr("Not ready to run: HackCAD cannot make the files for the machine yet, and the sheet is printed with them."));
    later->setObjectName(u"setupSheetLater"_s);
    later->setWordWrap(true);
    rows->addWidget(later);
    nameScreenPart(*m_preview, "SCR-CAM-04.E4"_L1, tr("Page preview"));
    rows->addWidget(m_preview, 1);
    auto *close = new QPushButton(tr("Close"));
    close->setObjectName(u"setupSheetClose"_s);
    close->setDefault(true);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    auto *row = newFormRow();
    row->addStretch();
    row->addWidget(close);
    auto *scroll = scroll_dialog::fill(*this, content, row);
    connect(m_paper, &QComboBox::currentIndexChanged, this, &SetupSheetDialog::showPages);
    showPages();
    scroll_dialog::fit(*this, [this, content, scroll, close] { return scroll_dialog::wantedSize(*this, *content, *scroll, *close, 960); });
}

void SetupSheetDialog::showPages() {
    const auto pages = SetupSheet::pages(m_job, m_project, QLocale().toString(QDate::currentDate(), QLocale::ShortFormat), m_paper->currentIndex() == 0);
    m_preview->setPages(pages);
    m_count->setText(tr("%n page(s)", nullptr, int(pages.size())));
    // What the picture says, for a reader that cannot see it.
    QStringList words;
    for (qsizetype i = 0; i < m_job.setups.size(); ++i)
        words << m_job.setups[i].name << SetupSheet::steps(m_job, i) << m_job.setups[i].turn["check"_L1].toString();
    words.removeAll(QString());
    m_preview->setAccessibleDescription(words.join(u'\n'));
}
