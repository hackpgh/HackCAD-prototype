#include "setup_sheet_dialog.h"

#include "form_rows.h"
#include "interface_scale.h"
#include "page_preview.h"
#include "page_printing.h"
#include "screen_part.h"
#include "scroll_dialog.h"

#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

SetupSheetDialog::SetupSheetDialog(Project &project, Subject subject, QWidget *parent)
    : QDialog(parent), m_subject(std::move(subject)), m_preview(new PagePreview), m_paper(new QComboBox), m_count(new QLabel), m_state(new QLabel), m_print(new QPushButton(tr("Print"))),
      m_post(project, this) {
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
    m_state->setObjectName(u"setupSheetState"_s);
    m_state->setTextFormat(Qt::PlainText);
    m_state->setWordWrap(true);
    rows->addWidget(m_state);
    nameScreenPart(*m_preview, "SCR-CAM-04.E4"_L1, tr("Page preview"));
    rows->addWidget(m_preview, 1);
    auto *close = new QPushButton(tr("Close"));
    close->setObjectName(u"setupSheetClose"_s);
    close->setDefault(true);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    auto *row = newFormRow();
    row->addStretch();
    m_print->setObjectName(u"setupSheetPrint"_s);
    m_print->setAutoDefault(false);
    connect(m_print, &QPushButton::clicked, this, [this] { printPages(*this, pages(), windowTitle()); });
    row->addWidget(m_print);
    row->addWidget(close);
    auto *scroll = scroll_dialog::fill(*this, content, row);
    connect(m_paper, &QComboBox::currentIndexChanged, this, &SetupSheetDialog::showPages);
    connect(&m_post, &CamPost::answered, this, [this](const PostReport &report) {
        m_report = report;
        if (report.canPost() && !report.isDryRun && report.key != m_subject.saved.key)
            ask(true); // the job is another one than that of the files, and a new one begins with a dry run
        showPages();
    });
    ask(m_subject.saved.key.isEmpty() || m_subject.saved.isDryRun);
    showPages();
    scroll_dialog::fit(*this, [this, content, scroll, close] { return scroll_dialog::wantedSize(*this, *content, *scroll, *close, 960); });
}

/** As the files that were saved; without any it is a sheet for a dry run, which comes first. */
void SetupSheetDialog::ask(bool isDryRun) {
    auto question = m_subject.question;
    question.request[u"project"_s] = m_subject.project;
    question.request[u"date"_s] = QDate::currentDate().toString(Qt::ISODate);
    question.request[u"dryRun"_s] = isDryRun;
    m_post.ask(question);
}

SetupSheet::Run SetupSheetDialog::run() const {
    const bool isSaved = !m_report.key.isEmpty() && m_report.key == m_subject.saved.key && m_report.isDryRun == m_subject.saved.isDryRun;
    return {.project = m_subject.project, .date = QLocale().toString(QDate::currentDate(), QLocale::ShortFormat), .report = m_report, .saved = isSaved ? m_subject.saved.names : QStringList()};
}

QList<PaperPage> SetupSheetDialog::pages() const { return SetupSheet::pages(m_subject.job, run(), m_paper->currentIndex() == 0); }

// trace: R-CAM-028.C6, SCR-CAM-04.S2
void SetupSheetDialog::showPages() {
    const auto shown = pages();
    const auto now = run();
    m_print->setVisible(now.isReady());
    m_state->setText(isBusy()             ? tr("Checking the job …")
                     : !now.isReady()     ? tr("Not ready to run: this job cannot be posted yet, and the sheet is printed only for a job that can be.")
                     : now.saved.isEmpty() ? tr("The files are not saved yet: post them before you go to the machine.")
                                          : tr("The sheet belongs to the files that you saved last."));
    m_preview->setPages(shown);
    m_count->setText(shown.size() == 1 ? tr("1 page") : tr("%1 pages").arg(shown.size()));
    // What the picture says, for a reader that cannot see it.
    const auto &job = m_subject.job;
    QStringList words{!now.isReady() ? tr("Not ready to run") : now.report.isDryRun ? tr("Dry run") : QString(), now.report.untested};
    for (qsizetype i = 0; i < job.setups.size(); ++i)
        words << job.setups[i].name << SetupSheet::steps(job, i, now) << SetupSheet::freeSpace(now.report, job.setups[i].id) << job.setups[i].turn["check"_L1].toString();
    words << SetupSheet::checks(now.report) << SetupSheet::boardChecks(job);
    words.removeAll(QString());
    m_preview->setAccessibleDescription(words.join(u'\n'));
}
