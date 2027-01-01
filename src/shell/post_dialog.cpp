#include "post_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "settings.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QCheckBox>
#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

QLabel *lines(const QString &name) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

QPushButton *plainButton(const QString &text, const QString &name) {
    auto *button = new QPushButton(text);
    button->setObjectName(name);
    button->setAutoDefault(false);
    return button;
}

/** Shows words, and takes no room without them. */
void say(QLabel &label, const QString &words) {
    label.setText(words);
    label.setVisible(!words.isEmpty());
}

QString savedText(int files) { return files == 1 ? PostDialog::tr("1 file saved") : PostDialog::tr("%1 files saved").arg(files); }

} // namespace

PostDialog::Work PostDialog::systemWork() {
    Work work;
    work.askFolder = [](QWidget &over, const QString &folder) { return QFileDialog::getExistingDirectory(&over, tr("Save to"), folder); };
    // trace: DLG-CAM-03.I2, DLG-CAM-03.A2, R-CAM-027.C12, R-CAM-027.C13, UXR-CAM-001
    work.askCut = [](QWidget &over, const QString &untested) {
        QMessageBox box(QMessageBox::Warning, tr("Dry run"), tr("Cut for real on your first run?"), QMessageBox::NoButton, &over);
        box.setObjectName(u"cutForReal"_s);
        box.setTextFormat(Qt::PlainText);
        box.setInformativeText(tr("Nobody has said yet that a dry run went well on this machine. Cut for real makes files in which the spindle turns and the bit goes into the blank. "
                                  "A dry run shows in air whether the zero, the directions and the clamps are right.") +
                               (untested.isEmpty() ? QString() : u"\n\n"_s + untested));
        auto *keep = box.addButton(tr("Keep dry run"), QMessageBox::RejectRole);
        auto *cut = box.addButton(tr("Cut for real"), QMessageBox::DestructiveRole);
        cut->setAutoDefault(false); // Enter does not press it, wherever the focus is
        box.setDefaultButton(keep);
        box.setEscapeButton(keep);
        box.exec();
        return box.clickedButton() == cut;
    };
    // trace: DLG-CAM-03.I3
    work.askExisting = [](QWidget &over, const QStringList &names) {
        QMessageBox box(QMessageBox::Question, over.windowTitle(), names.size() == 1 ? tr("A file with this name is there already.") : tr("%1 files with these names are there already.").arg(names.size()), QMessageBox::NoButton, &over);
        box.setObjectName(u"filesExist"_s);
        box.setTextFormat(Qt::PlainText);
        box.setInformativeText(names.join(u'\n'));
        const auto *replace = box.addButton(tr("Replace"), QMessageBox::DestructiveRole);
        auto *rename = box.addButton(tr("Save with a new name"), QMessageBox::AcceptRole);
        auto *cancel = box.addButton(tr("Cancel"), QMessageBox::RejectRole);
        box.setDefaultButton(rename);
        box.setEscapeButton(cancel);
        box.exec();
        return box.clickedButton() == replace ? Existing::Replace : box.clickedButton() == rename ? Existing::Rename : Existing::Cancel;
    };
    work.openFolder = [](const QString &folder) { QDesktopServices::openUrl(QUrl::fromLocalFile(folder)); };
    return work;
}

PostDialog::PostDialog(Project &project, Settings &settings, Subject subject, Work work, QWidget *parent)
    : QDialog(parent), m_settings(settings), m_subject(std::move(subject)), m_work(std::move(work)), m_folder(m_subject.folder), m_isOld(m_subject.job.isPostOld && !m_subject.before.key.isEmpty()),
      m_before(m_subject.before), m_post(project, this) {
    setObjectName(u"DLG-CAM-03"_s);
    setWindowTitle(tr("Post G-code"));
    auto *content = makeContent();
    const auto *scroll = scroll_dialog::fill(*this, content, makeButtons());
    m_wantedSize = [this, content, scroll] { return scroll_dialog::wantedSize(*this, *content, *scroll, *m_close, 560, 720); };
    connect(&m_post, &CamPost::answered, this, &PostDialog::take);
    refresh();
    check();
    scroll_dialog::fit(*this, m_wantedSize);
}

QWidget *PostDialog::makeContent() {
    auto *content = new QWidget;
    auto *rows = new QVBoxLayout(content);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 10);
    auto *machine = lines(u"postMachine"_s);
    machine->setText(tr("%1 · %2").arg(m_subject.job.machineName, m_subject.way));
    nameScreenPart(*machine, "DLG-CAM-03.E1"_L1, tr("Machine"));
    rows->addWidget(machine);
    m_state = lines(u"postState"_s);
    makeBold(*m_state, 1);
    rows->addWidget(m_state);
    m_what = lines(u"postProblem"_s);
    showsWordsFrom(*m_what, WordsFrom::core);
    rows->addWidget(m_what);
    m_untested = lines(u"postUntested"_s);
    showsWordsFrom(*m_untested, WordsFrom::core);
    rows->addWidget(m_untested);
    m_old = lines(u"postOld"_s);
    rows->addWidget(m_old);
    m_stale = lines(u"postStale"_s);
    showsWordsFrom(*m_stale, WordsFrom::data);
    rows->addWidget(m_stale);
    m_beside = lines(u"postBeside"_s);
    showsWordsFrom(*m_beside, WordsFrom::data);
    rows->addWidget(m_beside);
    m_reasonPart = new QWidget;
    nameScreenPart(*m_reasonPart, "DLG-CAM-03.E5"_L1, tr("What is in the way"));
    m_reasons = new QVBoxLayout(m_reasonPart);
    m_reasons->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_reasons, 8);
    rows->addWidget(m_reasonPart);
    rows->addWidget(makeFiles());
    rows->addWidget(makeRun());
    m_notes = lines(u"postNotes"_s);
    showsWordsFrom(*m_notes, WordsFrom::core);
    rows->addWidget(m_notes);

    m_folderPart = new QWidget;
    nameScreenPart(*m_folderPart, "DLG-CAM-03.E6"_L1, tr("Folder"));
    auto *folder = newFormRow();
    m_folderPart->setLayout(folder);
    folder->addWidget(new QLabel(tr("Folder")));
    m_folderText = lines(u"postFolder"_s);
    showsWordsFrom(*m_folderText, WordsFrom::data);
    folder->addWidget(m_folderText, 1);
    m_change = plainButton(tr("Change folder"), u"postChange"_s);
    connect(m_change, &QPushButton::clicked, this, &PostDialog::changeFolder);
    folder->addWidget(m_change);
    rows->addWidget(m_folderPart);
    rows->addStretch();
    return content;
}

QWidget *PostDialog::makeFiles() {
    m_filePart = new QWidget;
    auto *rows = new QVBoxLayout(m_filePart);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 6);
    m_files = operation_panel::rowList(u"postFiles"_s, tr("Files, in the order they run"));
    nameScreenPart(*m_files, "DLG-CAM-03.E2"_L1, tr("Files, in the order they run"));
    showsWordsFrom(*m_files, WordsFrom::data);
    connect(m_files, &QListWidget::currentRowChanged, this, &PostDialog::showHeading);
    rows->addWidget(m_files);
    auto *start = new QWidget;
    nameScreenPart(*start, "DLG-CAM-03.E3"_L1, tr("How the file starts"));
    auto *startRows = new QVBoxLayout(start);
    startRows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*startRows, 6);
    m_headingOf = lines(u"postHeadingOf"_s);
    startRows->addWidget(m_headingOf);
    m_heading = new QPlainTextEdit;
    m_heading->setObjectName(u"postHeading"_s);
    showsWordsFrom(*m_heading, WordsFrom::core);
    m_heading->setAccessibleName(tr("How the file starts"));
    m_heading->setReadOnly(true);
    m_heading->setTabChangesFocus(true);
    m_heading->setLineWrapMode(QPlainTextEdit::NoWrap);
    whenScaled(*m_heading, [this] {
        auto font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        font.setPointSizeF(this->font().pointSizeF());
        m_heading->setFont(font);
        m_heading->setFixedHeight(QFontMetrics(font).lineSpacing() * 8 + scaled(12));
    });
    startRows->addWidget(m_heading);
    rows->addWidget(start);
    return m_filePart;
}

// trace: DLG-CAM-03.E4, DLG-CAM-03.E8
QWidget *PostDialog::makeRun() {
    auto *part = new QWidget;
    nameScreenPart(*part, "DLG-CAM-03.E4"_L1, tr("Dry run"));
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    m_dryRun = new QCheckBox(tr("Dry run"));
    m_dryRun->setObjectName(u"postDryRun"_s);
    m_dryRun->setChecked(true);
    connect(m_dryRun, &QCheckBox::clicked, this, &PostDialog::setDryRun);
    rows->addWidget(m_dryRun);
    m_first = lines(u"postDryRunWords"_s);
    rows->addWidget(m_first);
    m_why = lines(u"postDryRunWhy"_s);
    m_why->setText(tr("On because nobody has confirmed a dry run of yours on this machine yet."));
    rows->addWidget(m_why);
    m_wentWell = new QCheckBox(tr("The dry run went well"));
    nameScreenPart(*m_wentWell, "DLG-CAM-03.E8"_L1, m_wentWell->text());
    m_wentWell->setToolTip(tr("Tick it only when you watched the whole run in air on this machine."));
    connect(m_wentWell, &QCheckBox::clicked, this, [this](bool isOn) {
        auto kept = m_settings.dryRun(m_subject.job.machine);
        kept.confirmed = isOn ? m_report.trialKey : QString();
        m_settings.setDryRun(m_subject.job.machine, kept);
        m_isChosen = true; // the switch does not move under the pointer
        if (!isOn && !m_isDryRun && m_agreed != m_report.trialKey)
            setDryRun(true);
        showRun();
    });
    rows->addWidget(m_wentWell);
    return part;
}

QLayout *PostDialog::makeButtons() {
    auto *row = newFormRow();
    m_open = plainButton(tr("Open folder"), u"postOpen"_s);
    connect(m_open, &QPushButton::clicked, this, [this] { m_work.openFolder(m_folder); });
    m_sheet = plainButton(tr("Print setup sheet"), u"postSheet"_s);
    connect(m_sheet, &QPushButton::clicked, this, &PostDialog::sheetWanted);
    m_close = plainButton(tr("Close"), u"postClose"_s);
    connect(m_close, &QPushButton::clicked, this, &PostDialog::reject);
    m_save = plainButton(tr("Save files"), u"postSave"_s);
    nameScreenPart(*m_save, "DLG-CAM-03.E7"_L1, tr("Save files"));
    connect(m_save, &QPushButton::clicked, this, [this] { ask(true); });
    row->addWidget(m_open);
    row->addWidget(m_sheet);
    row->addStretch();
    row->addWidget(m_close);
    row->addWidget(m_save);
    return row;
}

/** Whether the member said that a dry run went well on the machine as it is now. */
// trace: R-CAM-027.C7, R-CAM-027.C9
bool PostDialog::isConfirmed() const { return !m_report.trialKey.isEmpty() && m_settings.dryRun(m_subject.job.machine).confirmed == m_report.trialKey; }

// trace: R-CAM-023.C8, R-CAM-024.C20
void PostDialog::ask(bool isSaving, const QString &existing) {
    if (m_isSaving)
        return; // its answer comes first
    auto question = m_subject.question();
    question.request[u"project"_s] = m_subject.project;
    question.request[u"date"_s] = QDate::currentDate().toString(Qt::ISODate);
    question.request[u"dryRun"_s] = m_isDryRun;
    if (isSaving) {
        question.request[u"folder"_s] = m_folder;
        question.request[u"existing"_s] = existing;
    }
    m_isSaving = isSaving;
    m_post.ask(question);
    refresh();
}

void PostDialog::take(const PostReport &report) {
    const bool wasSaving = std::exchange(m_isSaving, false);
    m_report = report;
    if (!report.trialKey.isEmpty() && !wasSaving) {
        // trace: R-CAM-027.C8
        const bool mayCut = isConfirmed() || m_agreed == report.trialKey;
        const bool wanted = mayCut ? m_isDryRun && (m_isChosen || !isConfirmed()) : true;
        if (wanted != m_isDryRun) {
            m_isDryRun = wanted;
            ask(false);
            return;
        }
    }
    if (report.state == "saved"_L1) {
        m_isOld = false;
        if (report.isDryRun) {
            auto kept = m_settings.dryRun(m_subject.job.machine);
            kept.tried = report.trialKey;
            m_settings.setDryRun(m_subject.job.machine, kept);
        }
        m_before = {.key = report.key, .when = QDateTime::currentDateTime(), .folder = m_folder, .names = report.saved, .isDryRun = report.isDryRun, .older = left()};
        emit posted(m_before);
    } else if (report.state == "exists"_L1)
        QMetaObject::invokeMethod(this, &PostDialog::askExisting, Qt::QueuedConnection);
    refresh();
    fitToScreen(*this, m_wantedSize().expandedTo(size())); // never smaller under the pointer
    if (!std::exchange(m_isAnnounced, true) || wasSaving)
        announce();
}

void PostDialog::askExisting() {
    const auto choice = m_work.askExisting(*this, m_report.existing);
    if (choice != Existing::Cancel)
        ask(true, choice == Existing::Replace ? u"replace"_s : u"rename"_s);
}

void PostDialog::refresh() {
    const auto &state = m_report.state;
    const bool isBlocked = state == "blocked"_L1, isSaved = state == "saved"_L1;
    say(*m_state, m_isSaving          ? tr("Saving the files …")
                  : isBusy()          ? tr("Checking the job …")
                  : isBlocked         ? tr("This job cannot be posted yet")
                  : isSaved           ? savedText(int(m_report.saved.size()))
                  : state == "failed"_L1 ? tr("Nothing was saved")
                                      : QString());
    colourWords(*m_state, state == "failed"_L1 ? wrongColour(palette()) : palette().color(QPalette::WindowText));
    say(*m_what, isBusy() ? QString() : m_report.problem);
    say(*m_untested, isBusy() ? QString() : m_report.untested);
    colourWords(*m_untested, wrongColour(palette()));
    // trace: R-CAM-023.C15, DLG-CAM-03.S6
    say(*m_old, m_isOld ? tr("The files from %1 no longer match this job. Do not run them.").arg(QLocale().toString(m_subject.before.when, QLocale::ShortFormat)) : QString());
    colourWords(*m_old, wrongColour(palette()));
    showLeft();
    showReasons();
    showFiles();
    showRun();
    say(*m_notes, m_report.canPost() ? m_report.notes.join(u'\n') : QString());
    m_folderText->setText(QDir::toNativeSeparators(m_folder));
    m_folderPart->setVisible(m_report.canPost());
    m_change->setEnabled(!isBusy());
    showButtons();
}

/** The files of earlier posts that are there and that the files shown here do not replace. */
// trace: R-CAM-023.C16
QList<PostedFile> PostDialog::left() const {
    QStringList names = m_report.saved;
    if (names.isEmpty())
        for (const auto &file : m_report.files)
            names << file.name;
    return m_before.besides(m_folder, names);
}

/** Names what is left of earlier posts, as it is easily taken for a file of this one. HackCAD deletes none of it. */
// trace: R-CAM-023.C16, DLG-CAM-03.S7
void PostDialog::showLeft() {
    QStringList stale, beside;
    if (!isBusy() && !m_report.state.isEmpty())
        for (const auto &file : left()) {
            if (!QFileInfo::exists(file.path()))
                continue;
            const bool isStale = !m_report.key.isEmpty() ? file.key != m_report.key : file.key != m_before.key || m_isOld;
            const bool isHere = isSamePlace(file.folder, m_folder);
            (isStale ? stale : beside) << (isHere ? file.name : QDir::toNativeSeparators(file.path()));
        }
    say(*m_stale, stale.isEmpty() ? QString() : tr("From an earlier post, and no longer matching this job: %1. Do not run them. HackCAD does not delete them.").arg(stale.join(u", "_s)));
    colourWords(*m_stale, wrongColour(palette()));
    say(*m_beside, beside.isEmpty() || !m_report.canPost() ? QString() : tr("Also there from an earlier post of the same job: %1. Look at the name before you start a file.").arg(beside.join(u", "_s)));
}

/** Save files is there only when nothing is in the way, and not for files that were just saved. */
// trace: R-CAM-023.C13, DLG-CAM-03.S1, DLG-CAM-03.S4
void PostDialog::showButtons() {
    const bool isSaved = m_report.state == "saved"_L1;
    m_save->setVisible(m_report.canPost() && !isSaved);
    m_save->setEnabled(!isBusy());
    m_open->setVisible(isSaved);
    m_sheet->setVisible(isSaved);
    m_sheet->setEnabled(!isBusy());
    m_close->setEnabled(!m_isSaving);
    auto *first = m_save->isVisibleTo(this) ? m_save : m_close;
    first->setDefault(true);
}

// trace: R-CAM-023.C10, R-CAM-023.C12, DLG-CAM-03.E5, DLG-CAM-03.A1
void PostDialog::showReasons() {
    while (auto *item = m_reasons->takeAt(0)) {
        if (auto *old = item->widget()) {
            old->hide();
            old->deleteLater(); // a button of it may be what was pressed
        }
        delete item;
    }
    for (const auto &reason : std::as_const(m_report.reasons)) {
        auto *part = new QWidget;
        auto *row = newFormRow();
        part->setLayout(row);
        auto *words = lines(u"postReason"_s);
        showsWordsFrom(*words, WordsFrom::core);
        words->setText(reason.text);
        row->addWidget(words, 1);
        auto *fix = plainButton(fixWords(fixOf(reason)), u"postFix"_s);
        fix->setAccessibleDescription(reason.text);
        connect(fix, &QPushButton::clicked, this, [this, reason] {
            reject();
            emit fixWanted(reason);
        });
        row->addWidget(fix, 0, Qt::AlignTop);
        m_reasons->addWidget(part);
    }
    m_reasonPart->setAccessibleDescription(m_report.reasons.size() == 1 ? tr("1 thing in the way") : tr("%1 things in the way").arg(m_report.reasons.size()));
    m_reasonPart->setVisible(!m_report.reasons.isEmpty());
}

// trace: DLG-CAM-03.E2
void PostDialog::showFiles() {
    const int chosen = std::max(m_files->currentRow(), 0);
    {
        const QSignalBlocker quiet(m_files);
        m_files->clear();
        for (qsizetype i = 0; i < m_report.files.size(); ++i) {
            const auto &file = m_report.files[i];
            const auto *setup = setupOf(m_subject.job, file.setup);
            QStringList bits;
            for (const auto &bit : file.bits)
                bits << tr("T%1 %2").arg(bit.number).arg(bit.name);
            const auto name = i < m_report.saved.size() ? m_report.saved[i] : file.name;
            m_files->addItem(tr("%1. %2\nSetup %3 · %4 · %5").arg(QString::number(i + 1), name, setup ? setup->name : QString(), bits.join(u", "_s), file.time));
        }
        m_files->setCurrentRow(std::min(chosen, m_files->count() - 1));
    }
    m_filePart->setVisible(m_files->count() > 0);
    operation_panel::fitRows(*m_files);
    showHeading();
}

void PostDialog::showHeading() {
    const int row = m_files->currentRow();
    if (row < 0 || row >= m_report.files.size())
        return;
    const auto &file = m_report.files[row];
    m_headingOf->setText(tr("%1 starts with").arg(row < m_report.saved.size() ? m_report.saved[row] : file.name));
    m_heading->setPlainText(file.heading.join(u'\n'));
}

// trace: R-CAM-027.C1, R-CAM-027.C8, DLG-CAM-03.E4, DLG-CAM-03.E8
void PostDialog::showRun() {
    m_dryRun->setChecked(m_isDryRun);
    m_dryRun->setEnabled(!isBusy() && !m_report.trialKey.isEmpty());
    m_first->setText(m_isDryRun ? tr("Runs the whole job in air, spindle off, 10 mm or more above the blank.") : tr("The files cut for real: the spindle turns and the bit goes into the blank."));
    m_why->setVisible(m_isDryRun && !m_report.trialKey.isEmpty() && !isConfirmed());
    const auto kept = m_settings.dryRun(m_subject.job.machine);
    m_wentWell->setVisible(!m_report.trialKey.isEmpty() && (kept.tried == m_report.trialKey || isConfirmed()));
    m_wentWell->setChecked(isConfirmed());
    m_wentWell->setEnabled(!isBusy());
}

// trace: R-CAM-027.C12, DLG-CAM-03.I2
void PostDialog::setDryRun(bool isOn) {
    if (!isOn && !isConfirmed() && m_agreed != m_report.trialKey) {
        if (!m_work.askCut(*this, m_report.untested)) {
            showRun();
            return;
        }
        m_agreed = m_report.trialKey;
    }
    m_isDryRun = isOn;
    m_isChosen = true;
    ask(false);
}

// trace: R-CAM-024.C21, DLG-CAM-03.E6
void PostDialog::changeFolder() {
    const auto folder = m_work.askFolder(*this, m_folder);
    if (folder.isEmpty())
        return;
    m_folder = folder;
    ask(false); // also what was saved is not in this folder
}

void PostDialog::reject() {
    if (!m_isSaving) // else what was saved would not be remembered
        QDialog::reject();
}

// trace: DLG-CAM-03.A1
void PostDialog::announce() {
    const auto words = m_report.reasons.isEmpty() ? m_state->text() : tr("%1. %2").arg(m_state->text(), m_reasonPart->accessibleDescription());
    if (words.isEmpty())
        return;
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}
