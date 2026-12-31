#include "process_export_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "printer_dialog.h"
#include "printer_profiles.h"
#include "process_chips.h"
#include "project.h"
#include "project_files.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "selection.h"
#include "settings.h"
#include "short_label.h"
#include "slicers.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <atomic>
#include <memory>
#include <utility>
#include <vector>

namespace {

const QString ELECTRONICS = QStringLiteral("electronics");
constexpr int CHIP_COLUMN = 66; ///< As wide as the widest chip, so that the texts of all rows start below each other.

QString text(const QJsonValue &value, const char *key) { return value.toObject()[QLatin1String(key)].toString(); }

/** How often a body is made. */
int countOf(const QJsonValue &body) { return body.toObject()[QLatin1String("count")].toInt(1); }

/** "Board × 12, Rail": each name once, with how many of it are made; then those that stand nowhere in the assembly. */
QString namesOf(const QJsonArray &bodies) {
    QList<std::pair<QString, int>> names;
    QStringList notPlaced;
    for (const auto &body : bodies) {
        const auto name = text(body, "name");
        if (body.toObject()[QLatin1String("notPlaced")].toBool() && !notPlaced.contains(name))
            notPlaced << name;
        if (countOf(body) == 0)
            continue;
        const auto found = std::ranges::find(names, name, &std::pair<QString, int>::first);
        if (found == names.end())
            names.emplace_back(name, countOf(body));
        else
            found->second += countOf(body);
    }
    QStringList said;
    for (const auto &[name, count] : std::as_const(names))
        said << (count == 1 ? name : ProcessExportDialog::tr("%1 × %2").arg(name).arg(count));
    QStringList parts;
    if (!said.isEmpty())
        parts << said.join(QStringLiteral(", "));
    if (!notPlaced.isEmpty())
        parts << ProcessExportDialog::tr("Not placed in Assembly: %1").arg(notPlaced.join(QStringLiteral(", ")));
    return parts.join(QStringLiteral(" · "));
}

QStringList filesOf(const QJsonObject &group) {
    QStringList files;
    for (const auto &file : group[QLatin1String("files")].toArray())
        files << file.toString();
    return files;
}

/** "Cut · 12 parts · cut-list.csv". */
QString titleOf(const QJsonObject &group) {
    const auto process = group[QLatin1String("process")].toString();
    const auto files = filesOf(group);
    auto count = process == ELECTRONICS ? files.size() : 0;
    for (const auto &body : group[QLatin1String("bodies")].toArray())
        count += countOf(body);
    QStringList parts{processGroup(process)};
    if (process == ELECTRONICS)
        parts << (count == 1 ? ProcessExportDialog::tr("1 list") : ProcessExportDialog::tr("%1 lists").arg(count));
    else
        parts << (count == 1 ? ProcessExportDialog::tr("1 part") : ProcessExportDialog::tr("%1 parts").arg(count));
    if (!files.isEmpty())
        parts << files.join(QStringLiteral(", "));
    return parts.join(QStringLiteral(" · "));
}

} // namespace

ProcessExportDialog::ProcessExportDialog(Project &project, Settings &settings, Selection &selection, ExportDialog::Work work, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_selection(selection), m_work(std::move(work)),
      m_job([](const ProcessExportJob &job, const JobToken &token) { return runProcessExport(job, token.flag()); },
            [](const ProcessExportJob &) { return true; }, [this](const ProcessExportJob &job, const ProcessExportEnd &end) { ended(job, end); }) {
    setObjectName(QStringLiteral("processExport"));
    setWindowTitle(tr("Export"));
    m_content = new QWidget;
    auto *column = new QVBoxLayout(m_content);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 10);
    column->addWidget(boldLabel(tr("By process"), 1));
    auto *groups = new QWidget;
    nameScreenPart(*groups, QLatin1StringView("SCR-WOOD-09.E4"), tr("By process"));
    m_rows = new QVBoxLayout(groups);
    m_rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_rows, 2);
    column->addWidget(groups);
    m_nothing = new QLabel(tr("Nothing here is made: every body is a reference or is bought. Click the chip of a body in the model tree to change that."));
    m_nothing->setObjectName(QStringLiteral("processNothing"));
    m_nothing->setWordWrap(true);
    m_nothing->hide();
    column->addWidget(m_nothing);
    column->addWidget(makeFolder());
    m_message = new QLabel;
    m_message->setObjectName(QStringLiteral("processMessage"));
    m_message->setTextFormat(Qt::PlainText);
    m_message->setWordWrap(true);
    colourWords(*m_message, wrongColour(palette()));
    showsWordsFrom(*m_message, WordsFrom::core);
    m_message->hide();
    column->addWidget(m_message);
    column->addWidget(makeQuestion());
    m_working = new QLabel;
    m_working->setObjectName(QStringLiteral("processWorking"));
    column->addWidget(m_working);
    column->addWidget(makeEnd());
    column->addStretch(1);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    m_cancel = new QPushButton(tr("Cancel"));
    m_cancel->setObjectName(QStringLiteral("processCancel"));
    m_cancel->setAutoDefault(false);
    m_export = new QPushButton(tr("Export all"));
    m_export->setObjectName(QStringLiteral("processExportAll"));
    m_export->setDefault(true);
    buttons->addWidget(m_cancel);
    buttons->addWidget(m_export);
    connect(m_cancel, &QPushButton::clicked, this, &ProcessExportDialog::reject);
    connect(m_export, &QPushButton::clicked, this, [this] { write(false); });
    m_scroll = scroll_dialog::fill(*this, m_content, buttons);

    const auto retry = [this] {
        if (!m_taken)
            take();
    };
    connect(&m_project, &Project::rebuildMoved, this, retry);
    connect(&m_project, &Project::bodiesChanged, this, retry);
    take();
    showState();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
    m_folder->setFocus();
}

ProcessExportDialog::~ProcessExportDialog() {
    if (m_stop)
        *m_stop = true;
}

QSize ProcessExportDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_export, 520); }

QString ProcessExportDialog::folder() const { return QDir::fromNativeSeparators(m_folder->text().trimmed()); }

QWidget *ProcessExportDialog::makeFolder() {
    auto *part = new QWidget;
    auto *row = newFormRow();
    part->setLayout(row);
    nameScreenPart(*part, QLatin1StringView("SCR-WOOD-09.E5"), tr("Save to"));
    const auto last = m_settings.lastExport(m_project.path());
    const bool keeps = last && QFileInfo(last->folder).isDir();
    m_folder = new QLineEdit(QDir::toNativeSeparators(keeps ? last->folder : ProjectFiles::folderOf(m_project, m_settings)));
    m_folder->setObjectName(QStringLiteral("processFolder"));
    m_folder->setAccessibleName(tr("Save to"));
    connect(m_folder, &QLineEdit::textChanged, this, [this] {
        m_message->hide();
        m_asking->hide();
        showState();
    });
    auto *word = new QLabel(tr("Save to"));
    word->setBuddy(m_folder);
    auto *browse = new QPushButton(tr("Browse…"));
    browse->setObjectName(QStringLiteral("processBrowse"));
    browse->setAutoDefault(false);
    connect(browse, &QPushButton::clicked, this, [this] {
        if (const auto chosen = m_work.askFolder(*this, folder()); !chosen.isEmpty())
            m_folder->setText(QDir::toNativeSeparators(chosen));
    });
    row->addWidget(word);
    row->addWidget(m_folder, 1);
    row->addWidget(browse);
    return part;
}

/** C5. */
QWidget *ProcessExportDialog::makeQuestion() {
    m_asking = new QWidget;
    m_asking->setObjectName(QStringLiteral("processAsking"));
    auto *row = new QHBoxLayout(m_asking);
    row->setContentsMargins(0, 0, 0, 0);
    m_question = new QLabel;
    m_question->setObjectName(QStringLiteral("processQuestion"));
    m_question->setTextFormat(Qt::PlainText);
    m_question->setWordWrap(true);
    showsWordsFrom(*m_question, WordsFrom::data); // the name of the folder
    auto *keep = new QPushButton(tr("Keep"));
    keep->setObjectName(QStringLiteral("processKeep"));
    keep->setAutoDefault(false);
    auto *replace = new QPushButton(tr("Replace"));
    replace->setObjectName(QStringLiteral("processReplace"));
    replace->setAutoDefault(false);
    row->addWidget(m_question, 1);
    row->addWidget(keep);
    row->addWidget(replace);
    connect(replace, &QPushButton::clicked, this, [this] { write(true); });
    connect(keep, &QPushButton::clicked, this, [this] {
        m_asking->hide();
        showState();
        m_export->setFocus();
    });
    m_asking->hide();
    return m_asking;
}

QWidget *ProcessExportDialog::makeEnd() {
    m_end = new QWidget;
    auto *row = new QHBoxLayout(m_end);
    row->setContentsMargins(0, 0, 0, 0);
    m_result = new QLabel;
    m_result->setObjectName(QStringLiteral("processResult"));
    m_result->setTextFormat(Qt::PlainText);
    m_result->setWordWrap(true);
    m_showFolder = new QPushButton(tr("Show in folder"));
    m_showFolder->setObjectName(QStringLiteral("processShowFolder"));
    m_showFolder->setAutoDefault(false);
    row->addWidget(m_result, 1);
    row->addWidget(m_showFolder, 0, Qt::AlignTop);
    m_end->hide();
    return m_end;
}

/** Takes the bodies from the core and has their files planned; again when a rebuild that is in the way has moved on. */
void ProcessExportDialog::take() {
    const PrinterProfiles profiles(m_settings);
    const auto *printer = profiles.find(PrinterDialog::printerOf(m_project));
    const auto last = m_settings.lastExport(m_project.path());
    const QJsonObject request{
        {QStringLiteral("project"), m_project.path().isEmpty() ? m_project.name() : QFileInfo(m_project.path()).completeBaseName()},
        {QStringLiteral("quality"), last && !last->quality.isEmpty() ? last->quality : QStringLiteral("normal")},
        {QStringLiteral("slicer"), printer && !printer->slicer.isEmpty() ? printer->slicer : slicers::known().value(0).id}};
    QString problem;
    m_taken = m_project.takeProcessExport(QJsonDocument(request).toJson(QJsonDocument::Compact), &problem);
    if (m_taken) {
        m_message->hide();
        m_working->setText(tr("Looking at what can be written…"));
        m_job.start({.taken = m_taken, .project = {}, .writes = false, .folder = {}, .replaces = false});
    } else if (m_project.rebuild().isRunning || m_project.rebuildWaits()) {
        m_working->setText(tr("Waiting for the model to be rebuilt…"));
    } else {
        m_working->clear();
        m_message->setText(problem);
        m_message->show();
    }
    showState();
}

/** Selects the bodies of a row, so that the member sees in the model which ones they are. */
void ProcessExportDialog::select(const QStringList &bodies) {
    std::vector<render::Item> items;
    for (const auto &id : bodies)
        items.push_back({.body = id.toStdString(), .kind = render::Kind::body, .number = 0});
    m_selection.set(std::move(items));
}

QAbstractButton *ProcessExportDialog::makeRow(const QJsonObject &group, const QString &reason) {
    const auto process = group[QLatin1String("process")].toString();
    const auto bodies = group[QLatin1String("bodies")].toArray();
    const auto title = titleOf(group), names = process == ELECTRONICS ? tr("The wires of the circuit") : namesOf(bodies);
    auto *row = new CardButton(title, reason.isEmpty() ? names : tr("%1. %2").arg(names, reason), false);
    row->setObjectName(QStringLiteral("processRow"));
    row->setAutoDefault(false);
    row->setToolTip(names);
    showsWordsFrom(*row, WordsFrom::data); // the names of bodies and files
    auto *layout = new QHBoxLayout(row);
    setScaledMargins(*layout, 6);
    setScaledSpacing(*layout, 10);
    auto *left = new QWidget;
    auto *mark = new QHBoxLayout(left);
    mark->setContentsMargins(0, 0, 0, 0);
    if (process != ELECTRONICS) {
        auto *chip = new ProcessChip;
        chip->setObjectName(QStringLiteral("processMark"));
        chip->setFocusPolicy(Qt::NoFocus);
        chip->showProcess({}, process);
        mark->addWidget(chip, 0, Qt::AlignLeft | Qt::AlignVCenter);
    }
    setScaledMinimumWidth(*left, CHIP_COLUMN);
    layout->addWidget(left);
    auto *texts = new QVBoxLayout;
    setScaledSpacing(*texts, 1);
    auto *heading = new ShortLabel(ShortLabel::Takes), *line = new ShortLabel(ShortLabel::Takes);
    heading->showText(title);
    line->showText(names);
    if (reason.isEmpty())
        makeBold(*heading, 0);
    else
        makeQuiet(*heading, false);
    makeQuiet(*line, true);
    texts->addWidget(heading);
    texts->addWidget(line);
    layout->addLayout(texts, 1);
    row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    whenScaled(*row, [row, layout] { row->setFixedHeight(layout->sizeHint().height()); });
    for (auto *child : row->findChildren<QWidget *>())
        child->setAttribute(Qt::WA_TransparentForMouseEvents);
    QStringList ids;
    for (const auto &body : bodies)
        ids << text(body, "id");
    if (!ids.isEmpty()) // the wires of the circuit are no bodies
        connect(row, &QPushButton::clicked, this, [this, ids] { select(ids); });
    return row;
}

/** E4 and S3: a row for each group, and below one that cannot be written the reason. */
void ProcessExportDialog::showGroups(const QJsonArray &groups) {
    while (auto *item = m_rows->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    m_reasons.clear();
    m_canWrite = false;
    for (const auto &value : groups) {
        const auto group = value.toObject();
        const auto problem = group[QLatin1String("problem")].toObject();
        const auto reason = problem.isEmpty() ? QString() : sayMessage(problem);
        m_canWrite = m_canWrite || reason.isEmpty();
        m_reasons << reason;
        const auto add = [this](QWidget *widget) {
            m_rows->addWidget(widget);
            widget->show(); // now and not with the next events: the dialog asks for its size right after this
        };
        add(makeRow(group, reason));
        if (reason.isEmpty())
            continue;
        auto *why = quietLabel(reason, true);
        why->setObjectName(QStringLiteral("processReason"));
        why->setTextFormat(Qt::PlainText);
        why->setWordWrap(true);
        showsWordsFrom(*why, WordsFrom::core);
        whenScaled(*why, [why] { why->setContentsMargins(scaled(CHIP_COLUMN + 16), 0, scaled(6), scaled(4)); });
        add(why);
    }
    m_nothing->setVisible(groups.isEmpty());
}

/** What can be used now. */
void ProcessExportDialog::showState() {
    m_export->setEnabled(m_planned && m_canWrite && !m_stop && m_asking->isHidden() && !folder().isEmpty());
    m_folder->setEnabled(!m_stop);
    m_working->setVisible(m_stop || (!m_planned && !m_working->text().isEmpty()));
    if (isVisible())
        fitToScreen(*this, size().expandedTo(wantedSize()));
}

/** I3. */
void ProcessExportDialog::write(bool replaces) {
    m_asking->hide();
    m_end->hide();
    m_message->hide();
    if (!QFileInfo(folder()).isDir()) {
        m_message->setText(tr("There is no folder %1").arg(m_folder->text().trimmed()));
        m_message->show();
        say(m_message->text());
        return showState();
    }
    m_finished = false;
    m_outcome.clear();
    m_stop = std::make_shared<std::atomic<bool>>(false);
    m_working->setText(tr("Writing the files…"));
    m_job.start({.taken = m_taken, .project = m_project.name(), .writes = true, .folder = folder(), .replaces = replaces, .stop = m_stop});
    showState();
    m_cancel->setFocus();
}

void ProcessExportDialog::ended(const ProcessExportJob &job, const ProcessExportEnd &end) {
    m_stop.reset();
    if (!job.writes) {
        if (end.how == ProcessExportEnd::Done) {
            showGroups(end.groups);
        } else {
            m_message->setText(end.problem);
            m_message->setVisible(!end.problem.isEmpty());
        }
        m_planned = true;
        return showState();
    }
    if (end.how == ProcessExportEnd::Exists) {
        m_question->setText(tr("There is a folder %1 already. Replace the files in it that have the same names? Its other files stay.").arg(end.folder));
        m_asking->show();
        m_asking->findChild<QPushButton *>(QStringLiteral("processKeep"))->setFocus();
        say(m_question->text());
        return showState();
    }
    qsizetype count = 0;
    if (end.how == ProcessExportEnd::Done) {
        QStringList left;
        for (const auto &value : end.groups) {
            const auto group = value.toObject();
            if (group.contains(QLatin1String("problem")))
                left << processGroup(group[QLatin1String("process")].toString());
            else
                count += group[QLatin1String("files")].toArray().size();
        }
        m_outcome = count == 1 ? tr("1 file written into %1").arg(end.folder) : tr("%1 files written into %2").arg(count).arg(end.folder);
        if (!left.isEmpty())
            m_outcome += QLatin1Char('\n') + tr("Left out: %1").arg(left.join(QStringLiteral(", ")));
        showGroups(end.groups);
    } else {
        m_outcome = end.how == ProcessExportEnd::Stopped ? tr("Stopped; no file was written") : end.problem;
    }
    m_result->setText(m_outcome);
    m_showFolder->setVisible(count > 0);
    disconnect(m_showFolder, nullptr, this, nullptr);
    connect(m_showFolder, &QPushButton::clicked, this, [this, at = QDir(job.folder).filePath(end.folder)] { m_work.showFolder(at); });
    m_end->show();
    if (count > 0) {
        const auto last = m_settings.lastExport(m_project.path());
        m_settings.setLastExport(m_project.path(), {.format = last ? last->format : QStringLiteral("3mf"),
                                                    .quality = last ? last->quality : QStringLiteral("normal"),
                                                    .folder = job.folder});
        m_cancel->setText(tr("Close"));
    }
    m_finished = true;
    showState();
    m_cancel->setFocus();
    say(m_outcome);
}

void ProcessExportDialog::reject() {
    if (m_stop) {
        *m_stop = true; // ended() says what became of it
        return;
    }
    QDialog::reject();
}

void ProcessExportDialog::say(const QString &text) {
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}
