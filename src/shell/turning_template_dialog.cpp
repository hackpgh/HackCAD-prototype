#include "turning_template_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "page_preview.h"
#include "page_printing.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "settings.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"
#include "turning_template_drawing.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <utility>

using Qt::StringLiterals::operator""_s;

TurningTemplateDialog::Work TurningTemplateDialog::systemWork() { return {.askFile = &FileSaving::askSystem, .print = &printPages}; }

TurningTemplateDialog::TurningTemplateDialog(Project &project, Settings &settings, const QString &body, Work work, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_body(body), m_work(std::move(work)),
      m_reading(project, u"turning_template"_s, [this](const QJsonObject &made) { take(made); }) {
    setObjectName(u"DLG-WOOD-02"_s);
    setWindowTitle(tr("Turning template"));
    m_content = new QWidget;
    auto *rows = new QVBoxLayout(m_content);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 12);
    rows->addWidget(makeChoices());
    rows->addWidget(makePages(), 1);
    m_problem = new QLabel;
    m_problem->setObjectName(u"templateProblem"_s);
    m_problem->setTextFormat(Qt::PlainText);
    m_problem->setWordWrap(true);
    colourWords(*m_problem, wrongColour(palette()));
    m_problem->hide();
    rows->addWidget(m_problem);

    auto *both = new QWidget;
    nameScreenPart(*both, QLatin1StringView("DLG-WOOD-02.E5"), tr("Print or save"));
    auto *buttons = newFormRow();
    both->setLayout(buttons);
    m_save = new QPushButton(tr("Save PDF"));
    m_save->setObjectName(u"saveTemplate"_s);
    m_save->setAutoDefault(false);
    m_print = new QPushButton(tr("Print"));
    m_print->setObjectName(u"printTemplate"_s);
    m_print->setDefault(true);
    connect(m_save, &QPushButton::clicked, this, &TurningTemplateDialog::savePdf);
    connect(m_print, &QPushButton::clicked, this, &TurningTemplateDialog::print);
    buttons->addWidget(m_save);
    buttons->addWidget(m_print);
    auto *row = newFormRow();
    row->addStretch();
    row->addWidget(both);
    m_scroll = scroll_dialog::fill(*this, m_content, row);

    connect(&m_project, &Project::changed, this, &TurningTemplateDialog::read);
    connect(&m_project, &Project::bodiesChanged, this, &TurningTemplateDialog::read);
    read();
    showButtons();
    scroll_dialog::fit(*this, [this] { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_print, 960); });
}

/** E1 and E2. */
QWidget *TurningTemplateDialog::makeChoices() {
    auto *part = new QWidget;
    auto *row = newFormRow();
    setScaledSpacing(*row, 24);
    part->setLayout(row);
    auto *scale = new QWidget;
    nameScreenPart(*scale, QLatin1StringView("DLG-WOOD-02.E1"), tr("Scale 1:1"));
    scale->setToolTip(tr("A template is always as large as the part"));
    auto *words = newFormRow();
    scale->setLayout(words);
    words->addWidget(new QLabel(tr("Scale")));
    words->addWidget(boldLabel(tr("1:1")));
    auto *paper = new QWidget;
    nameScreenPart(*paper, QLatin1StringView("DLG-WOOD-02.E2"), tr("Paper"));
    auto *choice = newFormRow();
    paper->setLayout(choice);
    m_paper = new QComboBox;
    m_paper->setObjectName(u"templatePaper"_s);
    m_paper->setAccessibleName(tr("Paper"));
    m_paper->addItem(tr("Letter, tiled"), u"Letter"_s);
    m_paper->addItem(tr("Tabloid, tiled"), u"Tabloid"_s);
    connect(m_paper, &QComboBox::currentIndexChanged, this, &TurningTemplateDialog::read);
    m_count = new QLabel;
    m_count->setObjectName(u"templatePages"_s);
    choice->addWidget(new QLabel(tr("Paper")));
    choice->addWidget(m_paper);
    choice->addWidget(m_count);
    row->addWidget(scale);
    row->addWidget(paper);
    row->addStretch();
    return part;
}

/** E4 and E3. */
QWidget *TurningTemplateDialog::makePages() {
    auto *part = new QWidget;
    auto *row = newFormRow();
    part->setLayout(row);
    const auto column = [row](QWidget &shown, const QString &title, int stretch) {
        auto *rows = new QVBoxLayout;
        setScaledSpacing(*rows, 6);
        rows->addWidget(boldLabel(title));
        rows->addWidget(&shown, 1);
        row->addLayout(rows, stretch);
    };
    m_preview = new PagePreview;
    nameScreenPart(*m_preview, QLatin1StringView("DLG-WOOD-02.E4"), tr("Page preview"));
    column(*m_preview, tr("Page preview"), 1);
    m_stations = new QTableWidget(0, 3);
    nameScreenPart(*m_stations, QLatin1StringView("DLG-WOOD-02.E3"), tr("Stations"));
    showsWordsFrom(*m_stations, WordsFrom::data);
    m_stations->verticalHeader()->hide();
    m_stations->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_stations->horizontalHeader()->setHighlightSections(false);
    m_stations->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_stations->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_stations->setTabKeyNavigation(false);
    column(*m_stations, tr("Stations"), 0);
    whenScaled(*this, [this] { m_stations->setFixedWidth(scaled(270)); });
    return part;
}

/** Asks for the template on the paper that is chosen; while the model is rebuilt the core refuses, and the project says when it is done. */
void TurningTemplateDialog::read() {
    m_reading.read({{u"body"_s, m_body}, {u"paper"_s, m_paper->currentData().toString()}});
    showButtons();
}

void TurningTemplateDialog::take(const QJsonObject &made) {
    const auto problem = made.isEmpty() ? tr("The template could not be drawn") : made[u"problem"].toString();
    m_made = problem.isEmpty() ? made : QJsonObject();
    m_pages = m_made.isEmpty() ? QList<PaperPage>() : TurningTemplateDrawing::pages(m_made);
    m_preview->setPages(m_pages);
    m_count->setText(m_pages.isEmpty() ? QString() : m_pages.size() == 1 ? tr("1 page") : tr("%1 pages").arg(m_pages.size()));
    m_preview->setAccessibleDescription(m_count->text());
    showStations(m_made);
    m_problem->hide();
    if (!problem.isEmpty())
        say(problem);
    showButtons();
}

void TurningTemplateDialog::showStations(const QJsonObject &made) {
    m_stations->setRowCount(0);
    m_stations->setHorizontalHeaderLabels(TurningTemplateDrawing::heading(made));
    const auto count = made[u"stations"].toArray().size();
    for (qsizetype i = 0; i < count; ++i) {
        const auto words = TurningTemplateDrawing::row(made, i);
        m_stations->insertRow(int(i));
        for (int column = 0; column < words.size(); ++column)
            m_stations->setItem(int(i), column, new QTableWidgetItem(words[column]));
    }
}

void TurningTemplateDialog::showButtons() {
    const bool ready = !m_pages.isEmpty() && !isReading();
    for (auto *button : {m_save, m_print}) {
        button->setEnabled(ready);
        button->setToolTip(ready ? QString() : isReading() ? tr("The template is still being drawn") : m_problem->text());
    }
}

/** Shows what is wrong, with room for it, and tells screen readers. */
void TurningTemplateDialog::say(const QString &words) {
    m_problem->setText(words);
    m_problem->show();
    askSizesAgain(*this);
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}

QString TurningTemplateDialog::titleOfPages() const { return tr("%1 turning template").arg(m_made[u"name"].toString()); }

/** Reminds of Actual size and opens the print window (S1, I2). */
// trace: R-WOOD-014.C5, C6
void TurningTemplateDialog::print() {
    m_problem->hide();
    QMessageBox box(QMessageBox::Information, tr("Turning template"),
                    tr("In the print window choose Actual size, not Fit to page. Then measure the %1 square.").arg(m_made[u"check"][u"text"].toString()),
                    QMessageBox::NoButton, this);
    box.setObjectName(u"DLG-WOOD-02.S1"_s);
    box.setTextFormat(Qt::PlainText);
    auto *go = box.addButton(tr("Continue"), QMessageBox::AcceptRole);
    box.setEscapeButton(box.addButton(tr("Cancel"), QMessageBox::RejectRole));
    box.setDefaultButton(go);
    const auto pages = m_pages; // the model may change while the windows are open
    const auto title = titleOfPages();
    box.exec();
    if (box.clickedButton() == go && !m_work.print(*this, pages, title))
        say(tr("The printer did not take the template. Save it as a PDF and print that"));
}

void TurningTemplateDialog::savePdf() {
    m_problem->hide();
    const auto saved = FileSaving::save(*this, m_project, m_settings, m_work.askFile, titleOfPages(), [this] { return pagesToPdf(m_pages, titleOfPages()); });
    if (!saved.problem.isEmpty())
        say(saved.problem);
    else if (!saved.path.isEmpty()) {
        m_written = saved.path;
        accept();
    }
}
