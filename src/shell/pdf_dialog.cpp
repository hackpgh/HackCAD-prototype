#include "pdf_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "project.h"
#include "project_files.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "settings.h"
#include "sheet_drawing.h"
#include "sheet_pdf.h"
#include "steady_scroll_area.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QSaveFile>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {
QString cannotDraw() { return PdfDialog::tr("A sheet could not be drawn. Look at it in Drawing"); }
} // namespace

/** A page of the PDF, drawn as the PDF is, as large as there is room for. */
class PagePreview : public QWidget {
public:
    PagePreview() { setScaledMinimumSize(*this, {504, 396}); }

    void setSheet(const QJsonObject &sheet) {
        m_sheet = sheet;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.fillRect(rect(), palette().color(QPalette::Mid));
        if (m_sheet.isEmpty())
            return;
        painter.setRenderHint(QPainter::Antialiasing);
        const auto paper = paperSize(m_sheet);
        const double around = scaled(10.0);
        const auto perMm = std::min((width() - 2 * around) / paper.width(), (height() - 2 * around) / paper.height());
        const auto page = paper * perMm;
        painter.translate((width() - page.width()) / 2, (height() - page.height()) / 2);
        painter.fillRect(QRectF(QPointF(), page), Qt::white);
        // Drawn large and made smaller, so that each word breaks and ends where it does on paper.
        constexpr double FINE = 100;
        painter.scale(perMm / FINE, perMm / FINE);
        drawSheet(painter, m_sheet, FINE);
    }

private:
    QJsonObject m_sheet;
};

PdfDialog::Work PdfDialog::systemWork() {
    return {.askFile = [](QWidget &over, const QString &suggested) {
        return QFileDialog::getSaveFileName(&over, tr("Save the PDF"), suggested, tr("PDF files (*.pdf)"));
    }};
}

PdfDialog::PdfDialog(Project &project, Settings &settings, const QString &open, Work work, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_work(std::move(work)),
      m_reading(project, u"sheet"_s, [this](const QJsonObject &sheet) { take(sheet); }) {
    setObjectName(u"DLG-EXPORT-03"_s);
    setWindowTitle(tr("PDF options"));
    takeSheets(open);

    m_content = new QWidget;
    auto *rows = new QVBoxLayout(m_content);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 12);
    if (m_sheets.isEmpty()) {
        rows->addWidget(makeEmpty());
    } else {
        rows->addWidget(makeSheets());
        rows->addWidget(makePages(), 1);
    }
    rows->addWidget(makeNotes());

    auto *buttons = newFormRow();
    auto *advice = new QLabel(tr("Print at Actual size to keep the scale"));
    nameScreenPart(*advice, QLatin1StringView("DLG-EXPORT-03.E3"), advice->text());
    advice->setToolTip(tr("Fit to page in the print dialog makes the drawing smaller than its scale says"));
    m_export = new QPushButton(tr("Export PDF"));
    nameScreenPart(*m_export, QLatin1StringView("DLG-EXPORT-03.E4"), tr("Export PDF"));
    m_export->setAutoDefault(!m_sheets.isEmpty());
    m_export->setDefault(!m_sheets.isEmpty());
    connect(m_export, &QPushButton::clicked, this, &PdfDialog::exportFile);
    buttons->addWidget(advice);
    buttons->addStretch();
    buttons->addWidget(m_export);
    m_scroll = scroll_dialog::fill(*this, m_content, buttons);

    const auto again = [this] { // the model may be built now, for which a sheet had to wait
        if (!isReading())
            readNext();
    };
    connect(&m_project, &Project::changed, this, again);
    connect(&m_project, &Project::bodiesChanged, this, again);
    readNext();
    showPage();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

QSize PdfDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_export, 536); }

/** The sheets of the project in their order; each is read later. */
void PdfDialog::takeSheets(const QString &open) {
    const auto view = QJsonDocument::fromJson(m_project.query(u"sheets"_s).value_or(QByteArray())).object();
    for (const auto &value : view[u"sheets"].toArray()) {
        const auto sheet = value.toObject();
        if (sheet[u"id"].toString() == open)
            m_open = m_sheets.size();
        m_sheets << Sheet{.id = sheet[u"id"].toString(), .name = sheet[u"name"].toString(), .read = {}};
    }
}

/** S1. */
QWidget *PdfDialog::makeEmpty() {
    auto *part = new QWidget;
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    auto *words = new QLabel(tr("There's no drawing yet"));
    words->setObjectName(u"noDrawing"_s);
    auto *fresh = new QPushButton(tr("New drawing"));
    fresh->setObjectName(u"newDrawing"_s);
    fresh->setDefault(true);
    connect(fresh, &QPushButton::clicked, this, [this] {
        m_wantsNewSheet = true;
        reject();
    });
    rows->addWidget(words);
    rows->addWidget(fresh, 0, Qt::AlignLeft);
    return part;
}

/** E1. */
QWidget *PdfDialog::makeSheets() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-EXPORT-03.E1"), tr("Sheets"));
    auto *row = newFormRow();
    part->setLayout(row);
    row->addWidget(boldLabel(tr("Sheets")));
    auto *choice = new QWidget;
    auto *both = newFormRow();
    choice->setLayout(both);
    m_this = new QRadioButton(tr("This sheet"));
    m_this->setObjectName(u"thisSheet"_s);
    m_this->setToolTip(m_sheets[m_open].name);
    m_all = new QRadioButton(tr("All sheets"));
    m_all->setObjectName(u"allSheets"_s);
    m_all->setToolTip(tr("One PDF with a page for each sheet"));
    m_all->setChecked(true);
    both->addWidget(m_this);
    both->addWidget(m_all);
    row->addWidget(choice);
    row->addStretch();
    connect(m_all, &QRadioButton::toggled, this, [this](bool all) {
        m_page = all ? int(m_open) : 0; // the page that was seen, or is to be
        showPage();
    });
    return part;
}

/** E2. */
QWidget *PdfDialog::makePages() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-EXPORT-03.E2"), tr("Page preview"));
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    m_preview = new PagePreview;
    m_preview->setObjectName(u"pagePreview"_s);
    rows->addWidget(m_preview, 1);
    auto *row = newFormRow();
    const auto arrow = [this, row](const QString &sign, const QString &name, const QString &words, int by) {
        auto *button = new QPushButton(sign);
        button->setObjectName(name);
        button->setAccessibleName(words);
        button->setToolTip(words);
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, [this, by] { turn(by); });
        row->addWidget(button);
        return button;
    };
    m_back = arrow(u"◀"_s, u"pageBack"_s, tr("Previous page"), -1);
    m_number = new QLabel;
    m_number->setObjectName(u"pageNumber"_s);
    row->addWidget(m_number);
    m_on = arrow(u"▶"_s, u"pageOn"_s, tr("Next page"), 1);
    m_scale = boldLabel({});
    m_scale->setObjectName(u"pageScale"_s);
    row->addStretch();
    row->addWidget(m_scale);
    rows->addLayout(row);
    return part;
}

/** S2 and S3. */
QWidget *PdfDialog::makeNotes() {
    auto *part = new QWidget;
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    m_review = new QWidget;
    m_review->setObjectName(u"dimensionsToReview"_s);
    auto *row = newFormRow();
    m_review->setLayout(row);
    m_lost = new QLabel;
    m_lost->setObjectName(u"lostDimensions"_s);
    m_lost->setToolTip(tr("A dimension that lost its edge is not in the PDF until it measures an edge again"));
    colourWords(*m_lost, checkColour(palette()));
    auto *show = new QPushButton(tr("Show me"));
    show->setObjectName(u"showDimension"_s);
    show->setAutoDefault(false);
    connect(show, &QPushButton::clicked, this, &PdfDialog::showMe);
    row->addWidget(m_lost);
    row->addWidget(show);
    row->addStretch();
    m_problem = new QLabel;
    m_problem->setObjectName(u"pdfProblem"_s);
    m_problem->setTextFormat(Qt::PlainText);
    m_problem->setWordWrap(true);
    colourWords(*m_problem, wrongColour(palette()));
    rows->addWidget(m_review);
    rows->addWidget(m_problem);
    m_review->hide();
    m_problem->hide();
    return part;
}

/** Reads the next sheet that is not there yet; while the model is rebuilt the core refuses, and the project says when it is done. */
void PdfDialog::readNext() {
    if (m_next < m_sheets.size())
        m_reading.read({{u"sheet"_s, m_sheets[m_next].id}, {u"exported"_s, true}});
}

void PdfDialog::take(const QJsonObject &sheet) {
    if (sheet.contains(u"id"))
        m_sheets[m_next].read = sheet;
    else
        m_failed = true;
    ++m_next;
    readNext();
    showPage();
}

/** The sheets that the PDF has, as E1 says. */
QList<const PdfDialog::Sheet *> PdfDialog::pages() const {
    QList<const Sheet *> pages;
    for (qsizetype i = 0; i < m_sheets.size(); ++i)
        if (m_all->isChecked() || i == m_open)
            pages << &m_sheets[i];
    return pages;
}

/** Goes to another page and says which (A1). */
void PdfDialog::turn(int by) {
    m_page += by;
    showPage();
    m_said = tr("%1, %2").arg(m_number->text(), m_scale->text());
    QAccessibleAnnouncementEvent event(m_preview, m_said);
    QAccessible::updateAccessibility(&event);
}

void PdfDialog::showPage() {
    if (m_sheets.isEmpty()) {
        m_export->setEnabled(false);
        m_export->setToolTip(tr("There's no drawing yet"));
        return;
    }
    const auto all = pages();
    const auto &shown = all[m_page]->read;
    m_preview->setSheet(shown);
    m_preview->setAccessibleName(all[m_page]->name);
    m_number->setText(tr("Page %1 of %2").arg(m_page + 1).arg(all.size()));
    m_scale->setText(shown.isEmpty() ? QString() : tr("%1 on %2").arg(shown[u"scaleText"].toString(), shown[u"size"].toString()));
    m_back->setEnabled(m_page > 0);
    m_on->setEnabled(m_page + 1 < all.size());
    const bool ready = std::ranges::none_of(all, [](const Sheet *sheet) { return sheet->read.isEmpty(); });
    m_export->setEnabled(ready);
    m_export->setToolTip(ready ? QString() : m_failed ? cannotDraw() : tr("The sheets are still being drawn"));
    showNotes();
}

void PdfDialog::showNotes() {
    qsizetype lost = 0;
    for (const auto *sheet : pages())
        lost += sheet->read[u"leftOut"].toArray().size();
    m_lost->setText(lost == 1 ? tr("1 dimension needs a look") : tr("%1 dimensions need a look").arg(lost));
    if (lost == 0)
        m_review->hide();
    else if (m_review->isHidden())
        showNote(*m_review, m_lost->text());
    if (m_failed && m_problem->text() != cannotDraw()) {
        m_problem->setText(cannotDraw());
        showNote(*m_problem, cannotDraw());
    }
}

/** Shows a note below the pages, with room for it, and tells screen readers. */
void PdfDialog::showNote(QWidget &note, const QString &words) {
    note.show();
    askSizesAgain(*this);
    fitToScreen(*this, wantedSize().expandedTo(size())); // never smaller under the pointer
    m_scroll->ensureWidgetVisible(&note);                // on a small screen it scrolls
    m_said = words;
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}

/** Closes the dialog for the first dimension that is left out. */
void PdfDialog::showMe() {
    for (const auto *sheet : pages())
        if (const auto lost = sheet->read[u"leftOut"].toArray(); !lost.isEmpty()) {
            m_toShow = {.sheet = sheet->id, .id = lost.first().toString()};
            return reject();
        }
}

/** Asks where and writes the file, all of it or nothing (A-XCH-1 K1). */
void PdfDialog::exportFile() {
    const auto all = pages();
    const auto last = m_settings.lastExport(m_project.path()).value_or(Settings::Export{});
    const auto part = all.size() < m_sheets.size() ? all.first()->name : QString();
    const auto path = ProjectFiles::withEnding(m_work.askFile(*this, ProjectFiles::suggestedPath(m_project, m_settings, last.folder, part, u"pdf"_s)), u"pdf"_s);
    if (path.isEmpty())
        return;
    QList<QJsonObject> sheets;
    for (const auto *sheet : all)
        sheets << sheet->read;
    const QFileInfo target(path);
    QSaveFile file(path);
    const auto bytes = sheetsToPdf(sheets, part.isEmpty() ? m_project.name() : part);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        m_problem->setText(QFileInfo(target.path()).isWritable()
                               ? tr("Close %1 in the other program, or save under another name").arg(target.fileName())
                               : tr("Nothing can be saved in %1. Choose another folder").arg(QFileInfo(target.path()).fileName()));
        showNote(*m_problem, m_problem->text());
        return;
    }
    m_written = path;
    m_settings.setLastExport(m_project.path(), {.format = last.format, .quality = last.quality, .folder = target.absolutePath()});
    accept();
}
