#include "plan_set_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "plan_pages.h"
#include "plan_thumbnails.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "settings.h"
#include "sketch_command.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

bool isTemplate(const QJsonObject &sheet) { return sheet[u"kind"].toString() == u"template"_s; }
bool isChosen(const QJsonObject &sheet) { return sheet[u"chosen"].toBool(); }

QString countOf(int pages) { return pages == 1 ? PlanSetDialog::tr("1 page") : PlanSetDialog::tr("%1 pages").arg(pages); }

/** A frame around rows, as the design has around the ticks. */
QVBoxLayout *framed(QWidget &part) {
    auto *around = new QVBoxLayout(&part);
    around->setContentsMargins(0, 0, 0, 0);
    auto *frame = new QFrame;
    frame->setFrameShape(QFrame::StyledPanel);
    around->addWidget(frame);
    auto *rows = new QVBoxLayout(frame);
    setScaledMargins(*rows, 8);
    setScaledSpacing(*rows, 6);
    return rows;
}

} // namespace

PlanSetDialog::PlanSetDialog(Project &project, Settings &settings, FileSaving::AskFile askFile, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_askFile(std::move(askFile)),
      m_writing(
          [](const Set &set, const JobToken &token) {
              auto pages = set.pages;
              for (auto &page : pages)
                  page.draw = [&token, draw = page.draw](QPainter &painter, double perMm) {
                      if (!token.isCancelled())
                          draw(painter, perMm);
                  };
              return pagesToPdf(pages, set.title);
          },
          [](const Set &) { return true; }, [this](const Set &set, const QByteArray &pdf) { save(set, pdf); }),
      m_reading(project, u"plan_set"_s, [this](const QJsonObject &plans) { take(plans); }) {
    setObjectName(u"DLG-WOOD-03"_s);
    setWindowTitle(tr("Plan set"));
    m_content = new QWidget;
    auto *rows = new QVBoxLayout(m_content);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 12);
    auto *both = newFormRow();
    setScaledSpacing(*both, 18);
    both->addWidget(makeChoices());
    both->addWidget(makePreview(), 1);
    rows->addLayout(both, 1);
    m_unfinished = new QLabel;
    m_unfinished->setObjectName(u"planUnfinished"_s);
    m_unfinished->setTextFormat(Qt::PlainText);
    m_unfinished->setWordWrap(true);
    colourWords(*m_unfinished, checkColour(palette()));
    m_unfinished->hide();
    rows->addWidget(m_unfinished);
    rows->addWidget(makeWarning());
    m_problem = new QLabel;
    m_problem->setObjectName(u"planProblem"_s);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_problem->setTextFormat(Qt::PlainText);
    m_problem->setWordWrap(true);
    colourWords(*m_problem, wrongColour(palette()));
    m_problem->hide();
    rows->addWidget(m_problem);

    auto *buttons = newFormRow();
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(u"cancelPlans"_s);
    cancel->setAutoDefault(false);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    m_export = new QPushButton(tr("Export PDF"));
    nameScreenPart(*m_export, QLatin1StringView("DLG-WOOD-03.E5"), tr("Export PDF"));
    m_export->setDefault(true);
    connect(m_export, &QPushButton::clicked, this, &PlanSetDialog::makePdf);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(m_export);
    m_scroll = scroll_dialog::fill(*this, m_content, buttons);

    connect(&m_project, &Project::changed, this, &PlanSetDialog::read);
    connect(&m_project, &Project::bodiesChanged, this, &PlanSetDialog::read);
    read();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

bool PlanSetDialog::isWorking() const { return !m_isCurrent || m_writing.isRunning() || m_preview->isPainting(); }

/** E1, E3 and E2. */
QWidget *PlanSetDialog::makeChoices() {
    auto *part = new QWidget;
    setScaledFixedWidth(*part, 250);
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    rows->addWidget(boldLabel(tr("Sheets")));
    auto *sheets = new QWidget;
    nameScreenPart(*sheets, QLatin1StringView("DLG-WOOD-03.E1"), tr("Sheets"));
    m_sheetRows = framed(*sheets);
    rows->addWidget(sheets);
    m_templates = new QWidget;
    auto *lower = new QVBoxLayout(m_templates);
    lower->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lower, 8);
    lower->addWidget(boldLabel(tr("1:1 templates")));
    auto *templates = new QWidget;
    nameScreenPart(*templates, QLatin1StringView("DLG-WOOD-03.E3"), tr("1:1 templates"));
    m_templateRows = framed(*templates);
    lower->addWidget(templates);
    m_templates->hide();
    rows->addWidget(m_templates);
    auto *paper = newFormRow();
    m_paper = new QComboBox;
    nameScreenPart(*m_paper, QLatin1StringView("DLG-WOOD-03.E2"), tr("Paper"));
    m_paper->addItem(tr("Letter"), u"Letter"_s);
    m_paper->addItem(tr("Tabloid"), u"Tabloid"_s);
    connect(m_paper, &QComboBox::currentIndexChanged, this, &PlanSetDialog::read);
    paper->addWidget(boldLabel(tr("Paper")));
    paper->addWidget(m_paper);
    paper->addStretch();
    rows->addLayout(paper);
    rows->addStretch();
    return part;
}

/** E4. */
QWidget *PlanSetDialog::makePreview() {
    auto *part = new QWidget;
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    auto *top = newFormRow();
    m_count = quietLabel({});
    m_count->setObjectName(u"planPages"_s);
    top->addWidget(boldLabel(tr("Preview")));
    top->addWidget(m_count);
    top->addStretch();
    rows->addLayout(top);
    m_preview = new PlanThumbnails;
    m_preview->setObjectName(u"planPreview"_s);
    m_preview->setAccessibleName(tr("Preview"));
    nameScreenPart(*part, QLatin1StringView("DLG-WOOD-03.E4"), tr("Preview"));
    showsWordsFrom(*m_preview, WordsFrom::data);
    connect(m_preview, &PlanThumbnails::moveWanted, this, &PlanSetDialog::move);
    rows->addWidget(m_preview, 1);
    return part;
}

/** S2. */
QWidget *PlanSetDialog::makeWarning() {
    m_warning = new QWidget;
    m_warning->setObjectName(u"planWarning"_s);
    m_warning->setAccessibleName(tr("Fit of the parts"));
    auto *row = newFormRow();
    m_warning->setLayout(row);
    m_unfit = new QLabel;
    m_unfit->setObjectName(u"planUnfit"_s);
    colourWords(*m_unfit, checkColour(palette()));
    auto *look = new QPushButton(tr("Look first"));
    look->setObjectName(u"lookFirst"_s);
    look->setAutoDefault(false);
    look->setToolTip(tr("Closes this window and opens Test fit"));
    connect(look, &QPushButton::clicked, this, [this] {
        reject();
        emit testFitWanted();
    });
    row->addWidget(m_unfit);
    row->addWidget(look);
    row->addStretch();
    m_warning->hide();
    return m_warning;
}

/** What is chosen, as the command `set_plan_set` takes it. */
QJsonObject PlanSetDialog::choice() const {
    QJsonArray order, leftOut;
    for (const auto &sheet : m_sheets) {
        order << sheet[u"key"];
        if (!isChosen(sheet))
            leftOut << sheet[u"key"];
    }
    return {{u"paper"_s, m_paper->currentData().toString()}, {u"order"_s, order}, {u"leftOut"_s, leftOut}};
}

/** Asks for the pages of the choice; while the model is rebuilt the core refuses, and the project says when it is done. */
void PlanSetDialog::read() {
    m_isCurrent = false;
    QJsonObject args{{u"project"_s, m_project.name()}};
    if (!m_sheets.isEmpty())
        args[u"choice"_s] = choice();
    m_reading.read(args);
    showState();
}

// trace: R-WOOD-019.C6, C7
void PlanSetDialog::take(const QJsonObject &plans) {
    const bool isFirst = m_sheets.isEmpty();
    m_nothing = plans.isEmpty() ? tr("The pages could not be drawn") : plans[u"problem"].toString();
    m_sheets.clear();
    for (const auto &sheet : plans[u"sheets"].toArray())
        m_sheets << sheet.toObject();
    if (isFirst && !m_sheets.isEmpty()) {
        const QSignalBlocker quiet(m_paper);
        m_paper->setCurrentIndex(std::max(0, m_paper->findData(plans[u"paper"].toString())));
        m_kept = choice();
        const auto wanted = std::ranges::find_if(m_sheets, [this](const QJsonObject &one) { return one[u"key"].toString() == m_wanted; });
        if (wanted != m_sheets.end() && !isChosen(*wanted))
            return choose(m_wanted, true);
    }
    m_isCurrent = true;
    showSheets();
    showPages(plans);
    showWarning(plans[u"places"].toInt());
    showLeftOut(plans[u"unfinished"].toVariant().toStringList(), plans[u"notPlaced"].toVariant().toStringList());
    m_problem->hide();
    if (!m_nothing.isEmpty())
        say(m_nothing);
    else
        makeRoom();
    showState();
}

QSize PlanSetDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_export, 740); }

/** Makes room for what has come into the dialog; it never gets smaller under the pointer. */
void PlanSetDialog::makeRoom() {
    makeRoomToHit(*this);
    fitToScreen(*this, wantedSize().expandedTo(size()));
}

/** The ticks, in the order of the sheets; the rows are kept while the sheets are the same, so that the focus stays. */
void PlanSetDialog::showSheets() {
    const auto isShown = [this](const Line &line) {
        return std::ranges::any_of(m_sheets, [&](const QJsonObject &sheet) { return sheet[u"key"].toString() == line.sheet; });
    };
    for (const auto &line : std::as_const(m_lines))
        if (!isShown(line))
            line.row->deleteLater();
    erase_if(m_lines, [&](const Line &line) { return !isShown(line); });
    int sheets = 0, templates = 0;
    for (const auto &sheet : std::as_const(m_sheets)) {
        const auto key = sheet[u"key"].toString();
        auto line = std::ranges::find(m_lines, key, &Line::sheet);
        if (line == m_lines.end()) {
            Line made{.sheet = key, .row = new QWidget, .tick = new QCheckBox, .pages = quietLabel({})};
            auto *row = newFormRow();
            made.row->setLayout(row);
            made.row->setObjectName(u"planRow"_s);
            showsWordsFrom(*made.tick, WordsFrom::data);
            made.tick->setObjectName(u"plan-"_s + key);
            row->addWidget(made.tick, 1);
            row->addWidget(made.pages);
            connect(made.tick, &QCheckBox::toggled, this, [this, key](bool on) { choose(key, on); });
            line = m_lines.insert(m_lines.end(), made);
        }
        const auto problem = sheet[u"problem"].toString();
        const int count = sheet[u"pages"].toInt();
        const bool isOne = count == 1;
        auto name = sheet[u"title"].toString();
        const auto pages = !problem.isEmpty()   ? tr("not possible")
                           : !isTemplate(sheet) ? countOf(count)
                           : isOne              ? tr("adds 1 page")
                                                : tr("adds %1 pages").arg(count);
        if (isTemplate(sheet))
            name = name.chopped(name.endsWith(u" 1:1"_s) ? 4 : 0); // the heading says it
        const QSignalBlocker quiet(line->tick);
        const int room = scaled(130);
        line->tick->setText(line->tick->fontMetrics().elidedText(name, Qt::ElideRight, room).replace(u'&', u"&&"_s));
        line->tick->setAccessibleName(tr("%1, %2").arg(isTemplate(sheet) ? tr("Template of %1").arg(name) : name, pages));
        line->tick->setChecked(isChosen(sheet) && problem.isEmpty());
        line->tick->setEnabled(problem.isEmpty());
        line->tick->setToolTip(problem.isEmpty() ? name : problem);
        line->pages->setText(pages);
        auto *rows = isTemplate(sheet) ? m_templateRows : m_sheetRows;
        const int place = isTemplate(sheet) ? templates++ : sheets++;
        if (rows->indexOf(line->row) != place)
            rows->insertWidget(place, line->row);
        line->row->show(); // the layout would show it later, after the room for it is worked out
    }
    m_templates->setVisible(templates > 0);
}

void PlanSetDialog::showPages(const QJsonObject &plans) {
    m_pages = PlanPages::of(plans, m_project.name());
    QStringList sheets, names;
    for (const auto &value : plans[u"pages"].toArray()) {
        const auto page = value.toObject();
        sheets << page[u"key"].toString();
        names << tr("%1 %2").arg(page[u"sheet"].toInt()).arg(page[u"title"].toString());
    }
    m_preview->setPages(m_pages, sheets, names);
}

void PlanSetDialog::showWarning(int places) {
    m_unfit->setText(places == 1 ? tr("1 place doesn't fit") : tr("%1 places don't fit").arg(places));
    m_warning->setVisible(places > 0);
}

/** Names the parts that have no page, because the file alone would not tell that they are missing. */
// trace: R-WOOD-019.C8
void PlanSetDialog::showLeftOut(const QStringList &unfinished, const QStringList &notPlaced) {
    QStringList lines;
    if (!unfinished.isEmpty())
        lines << tr("Cannot be computed, no page and not in the cut list: %1").arg(unfinished.join(u", "_s));
    if (!notPlaced.isEmpty())
        lines << tr("Not placed in Assembly, no page and not in the cut list: %1").arg(notPlaced.join(u", "_s));
    m_unfinished->setText(lines.join(u'\n'));
    m_unfinished->setVisible(!lines.isEmpty());
}

/** How many pages there are, also before they are drawn, and whether they can be saved. */
void PlanSetDialog::showState() {
    int pages = 0;
    for (const auto &sheet : std::as_const(m_sheets))
        pages += isChosen(sheet) ? sheet[u"pages"].toInt() : 0;
    m_count->setText(m_sheets.isEmpty() ? (m_isCurrent ? QString() : tr("The pages are being drawn")) : countOf(pages));
    m_preview->setAccessibleDescription(m_count->text());
    const bool isReady = m_isCurrent && !m_pages.isEmpty() && !m_writing.isRunning();
    m_export->setEnabled(isReady);
    m_export->setToolTip(isReady                 ? QString()
                         : m_writing.isRunning() ? tr("The PDF is being made")
                         : !m_isCurrent          ? tr("The pages are being drawn")
                         : !m_nothing.isEmpty()  ? m_nothing
                                                 : tr("Tick a sheet first"));
}

void PlanSetDialog::choose(const QString &sheet, bool isChosen) {
    for (auto &one : m_sheets)
        if (one[u"key"].toString() == sheet)
            one[u"chosen"_s] = isChosen;
    read();
}

/** I2. */
void PlanSetDialog::move(const QString &sheet, const QString &before) {
    const auto at = [this](const QString &key) {
        return std::ranges::find_if(m_sheets, [&](const QJsonObject &one) { return one[u"key"].toString() == key; });
    };
    const auto from = at(sheet);
    if (from == m_sheets.end())
        return;
    const auto moved = *from;
    m_sheets.erase(from);
    m_sheets.insert(before.isEmpty() ? m_sheets.end() : at(before), moved);
    read();
}

/** Shows what is wrong, with room for it, and tells screen readers. */
void PlanSetDialog::say(const QString &words) {
    m_problem->setText(words);
    m_problem->show();
    makeRoom();
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}

/** Many pages take a while, so the file is made beside the window. */
// trace: R-WOOD-019.C5
void PlanSetDialog::makePdf() {
    m_problem->hide();
    m_writing.start({.pages = m_pages, .title = PlanPages::title(m_project.name())});
    showState();
}

/** Asks for the place of the file; the choice is kept with the project once it is written (I3). */
void PlanSetDialog::save(const Set &, const QByteArray &pdf) {
    showState();
    const auto saved = FileSaving::save(*this, m_project, m_settings, m_askFile, tr("plans"), [&pdf] { return pdf; });
    if (!saved.problem.isEmpty())
        return say(saved.problem);
    if (saved.path.isEmpty())
        return;
    m_written = saved.path;
    emit m_project.fileMade(u"plans"_s);
    if (const auto now = choice(); now != m_kept) {
        disconnect(&m_project, nullptr, this, nullptr); // the pages are saved, nothing is to be read again
        m_project.execute(commandText(u"set_plan_set"_s, now, {}));
    }
    accept();
}
