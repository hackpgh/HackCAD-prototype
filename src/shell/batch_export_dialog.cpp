#include "batch_export_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "printer_dialog.h"
#include "printer_profiles.h"
#include "project.h"
#include "project_files.h"
#include "screen_part.h"
#include "settings.h"
#include "slicers.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDir>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

#include <memory>
#include <utility>

namespace {

/** How often the bar of S4 looks how far the batch is. */
constexpr int LOOK_EVERY = 100;

QString text(const QJsonValue &value, const char *key) { return value.toObject()[QLatin1String(key)].toString(); }

QLabel *redLabel(const QString &name) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    auto palette = label->palette();
    palette.setColor(QPalette::WindowText, wrongColour(palette));
    label->setPalette(palette);
    label->hide();
    return label;
}

/** A row of the form with a part that has its own layout. */
void addRow(QGridLayout &form, const QString &word, QWidget &part) {
    auto *row = newFormRow();
    row->addWidget(&part);
    addFormRow(form, word, part, row);
}

} // namespace

BatchExportDialog::BatchExportDialog(Project &project, Settings &settings, ExportDialog::Work work, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_work(std::move(work)),
      m_job([make = m_work.make, write = m_work.write](const BatchJob &job, const JobToken &token) { return runBatch(job, make, write, token.flag()); },
            [](const BatchJob &) { return true; }, [this](const BatchJob &, const BatchEnd &end) { ended(end); }) {
    setObjectName(QStringLiteral("DLG-PARAM-04"));
    setWindowTitle(tr("Batch export"));
    auto *column = new QVBoxLayout(this);
    setScaledSpacing(*column, 12);
    auto *form = new QGridLayout;
    setScaledSpacing(*form, 10);
    form->setColumnStretch(1, 1);
    column->addLayout(form);
    makeFormat(*form);
    makeName(*form);
    makeIncludes(*form);
    m_message = redLabel(QStringLiteral("batchMessage"));
    showsWordsFrom(*m_message, WordsFrom::core); // the core says why the files cannot be written
    column->addWidget(m_message);
    m_list = new QListWidget;
    nameScreenPart(*m_list, QLatin1StringView("DLG-PARAM-04.E5"), tr("The files"));
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    showsWordsFrom(*m_list, WordsFrom::data); // the names of the files
    column->addWidget(m_list, 1);
    auto *place = new QGridLayout;
    setScaledSpacing(*place, 10);
    place->setColumnStretch(1, 1);
    makeFolder(*place);
    column->addLayout(place);
    column->addWidget(makeQuestion());
    m_working = new QLabel;
    m_working->setObjectName(QStringLiteral("batchWorking"));
    m_bar = new QProgressBar;
    m_bar->setObjectName(QStringLiteral("batchProgress"));
    m_bar->setAccessibleName(tr("How far the export is"));
    m_working->hide();
    m_bar->hide();
    column->addWidget(m_working);
    column->addWidget(m_bar);
    column->addWidget(makeEnd());

    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    m_cancel = new QPushButton(tr("Cancel"));
    m_cancel->setObjectName(QStringLiteral("batchCancel"));
    m_cancel->setAutoDefault(false);
    m_export = new QPushButton;
    nameScreenPart(*m_export, QLatin1StringView("DLG-PARAM-04.E7"), tr("Export"));
    m_export->setDefault(true);
    buttons->addWidget(m_cancel);
    buttons->addWidget(m_export);
    column->addLayout(buttons);
    connect(m_cancel, &QPushButton::clicked, this, &BatchExportDialog::reject);
    connect(m_export, &QPushButton::clicked, this, &BatchExportDialog::exportFiles);

    m_look.setInterval(LOOK_EVERY);
    connect(&m_look, &QTimer::timeout, this, &BatchExportDialog::showProgress);
    const auto retry = [this] {
        if (m_waits)
            start(m_existing);
    };
    connect(&m_project, &Project::rebuildMoved, this, retry);
    connect(&m_project, &Project::bodiesChanged, this, retry);
    showFiles();
    makeRoomToHit(*this);
    setScaledMinimumWidth(*this, 520);
    fitWhenScaled(*this, [this] { return naturalSize(*this); }); // smaller again when the scale is
    fitToScreen(*this, naturalSize(*this)); // and the same size when it opens at that scale
    m_name->setFocus();
}

BatchExportDialog::~BatchExportDialog() {
    if (m_progress)
        m_progress->stop = true;
}

/** E1: 3MF or STL, as last time. */
QWidget *BatchExportDialog::makeFormat(QGridLayout &form) {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-PARAM-04.E1"), tr("Format"));
    auto *row = newFormRow();
    part->setLayout(row);
    m_3mf = new QRadioButton(tr("3MF"));
    m_3mf->setObjectName(QStringLiteral("batch3mf"));
    m_3mf->setToolTip(tr("For a slicer: the bodies of a variant with their names and colours"));
    m_stl = new QRadioButton(tr("STL"));
    m_stl->setObjectName(QStringLiteral("batchStl"));
    m_stl->setToolTip(tr("Triangles only, which every slicer reads"));
    auto *one = new QButtonGroup(part);
    one->addButton(m_3mf);
    one->addButton(m_stl);
    const auto last = m_settings.lastExport(m_project.path());
    (last && last->format == QLatin1String("stl") ? m_stl : m_3mf)->setChecked(true);
    row->addWidget(m_3mf);
    row->addWidget(m_stl);
    row->addStretch(1);
    connect(one, &QButtonGroup::buttonClicked, this, &BatchExportDialog::showFiles);
    addRow(form, tr("Format"), *part);
    return part;
}

/** E2 and E3: the parameters that vary, which a click puts where the cursor is, and the name of each file. */
QWidget *BatchExportDialog::makeName(QGridLayout &form) {
    const auto view = QJsonDocument::fromJson(m_project.query(QStringLiteral("variants")).value_or(QByteArray())).object();
    auto *inserts = new QWidget;
    nameScreenPart(*inserts, QLatin1StringView("DLG-PARAM-04.E2"), tr("Parameters for the name"));
    auto *buttons = newFormRow();
    inserts->setLayout(buttons);
    showsWordsFrom(*inserts, WordsFrom::data); // the names of the parameters
    for (const auto &column : view[QLatin1String("columns")].toArray()) {
        const auto name = text(column, "name");
        auto *button = new QPushButton(QLatin1Char('{') + name + QLatin1Char('}'));
        button->setObjectName(QStringLiteral("insert:") + name);
        button->setFocusPolicy(Qt::NoFocus); // the cursor stays in the name
        button->setAutoDefault(false);
        button->setToolTip(tr("Puts {%1} into the name, where the cursor is").arg(name));
        connect(button, &QPushButton::clicked, this, [this, name] {
            m_name->insert(QLatin1Char('{') + name + QLatin1Char('}'));
            m_name->setFocus();
        });
        buttons->addWidget(button);
    }
    buttons->addStretch(1);
    addRow(form, tr("Insert"), *inserts);

    auto *part = new QWidget;
    auto *row = newFormRow();
    part->setLayout(row);
    m_name = new QLineEdit(QStringLiteral("{variant}"));
    nameScreenPart(*m_name, QLatin1StringView("DLG-PARAM-04.E3"), tr("Name of each file"));
    m_name->setToolTip(tr("{variant} is the name of the row; a parameter in braces is its value"));
    m_ending = quietLabel({});
    showsWordsFrom(*m_ending, WordsFrom::data); // .3mf or .stl
    row->addWidget(m_name, 1);
    row->addWidget(m_ending);
    connect(m_name, &QLineEdit::textChanged, this, &BatchExportDialog::showFiles);
    addRow(form, tr("Name"), *part);
    return part;
}

/** E4: a part that is not varied, as a baseplate, with a name of its own; left out unless ticked (C4). */
void BatchExportDialog::makeIncludes(QGridLayout &form) {
    const auto view =
        QJsonDocument::fromJson(m_project.query(QStringLiteral("batch_files"), R"({"pattern":"{variant}"})").value_or(QByteArray())).object();
    const auto others = view[QLatin1String("others")].toArray();
    if (others.isEmpty())
        return;
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-PARAM-04.E4"), tr("Parts to include"));
    auto *rows = new QGridLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 6);
    rows->setColumnStretch(1, 1);
    for (const auto &other : others) {
        const auto id = text(other, "part");
        auto *box = new QCheckBox(tr("Include %1").arg(text(other, "name")));
        box->setObjectName(QStringLiteral("include:") + id);
        auto *name = new QLineEdit(text(other, "pattern"));
        name->setObjectName(QStringLiteral("includeName:") + id);
        name->setAccessibleName(tr("Name of the file of %1").arg(text(other, "name")));
        name->setEnabled(false);
        connect(box, &QCheckBox::toggled, this, [this, name](bool on) {
            name->setEnabled(on);
            showFiles();
        });
        connect(name, &QLineEdit::textChanged, this, &BatchExportDialog::showFiles);
        const int at = rows->rowCount();
        rows->addWidget(box, at, 0);
        rows->addWidget(name, at, 1);
        m_includes.insert(id, {box, name});
    }
    addRow(form, tr("Also"), *part);
}

/** E6. */
QWidget *BatchExportDialog::makeFolder(QGridLayout &form) {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-PARAM-04.E6"), tr("Save to"));
    auto *row = newFormRow();
    part->setLayout(row);
    const auto last = m_settings.lastExport(m_project.path());
    const bool keeps = last && QFileInfo(last->folder).isDir();
    m_folder = new QLineEdit(QDir::toNativeSeparators(keeps ? last->folder : ProjectFiles::folderOf(m_project, m_settings)));
    m_folder->setObjectName(QStringLiteral("batchFolder"));
    m_folder->setAccessibleName(tr("Folder"));
    connect(m_folder, &QLineEdit::textChanged, this, &BatchExportDialog::showFiles);
    auto *browse = new QPushButton(tr("Browse…"));
    browse->setObjectName(QStringLiteral("batchBrowse"));
    browse->setAutoDefault(false);
    connect(browse, &QPushButton::clicked, this, [this] {
        if (const auto folder = m_work.askFolder(*this, QDir::fromNativeSeparators(m_folder->text())); !folder.isEmpty())
            m_folder->setText(QDir::toNativeSeparators(folder));
    });
    row->addWidget(m_folder, 1);
    row->addWidget(browse);
    addRow(form, tr("Save to"), *part);
    return part;
}

/** S3. */
QWidget *BatchExportDialog::makeQuestion() {
    m_asking = new QWidget;
    auto *row = new QHBoxLayout(m_asking);
    row->setContentsMargins(0, 0, 0, 0);
    m_question = new QLabel;
    m_question->setObjectName(QStringLiteral("batchQuestion"));
    auto *replace = new QPushButton(tr("Replace"));
    replace->setObjectName(QStringLiteral("batchReplace"));
    replace->setAutoDefault(false);
    auto *keep = new QPushButton(tr("Cancel"));
    keep->setObjectName(QStringLiteral("batchKeep"));
    keep->setAutoDefault(false);
    row->addWidget(m_question, 1);
    row->addWidget(keep);
    row->addWidget(replace);
    connect(replace, &QPushButton::clicked, this, [this] {
        m_asking->hide();
        start(ExportOptions::Existing::Replace);
    });
    connect(keep, &QPushButton::clicked, this, [this] {
        m_asking->hide();
        showFiles();
        m_export->setFocus();
    });
    m_asking->hide();
    return m_asking;
}

/** S5. */
QWidget *BatchExportDialog::makeEnd() {
    m_end = new QWidget;
    auto *row = new QHBoxLayout(m_end);
    row->setContentsMargins(0, 0, 0, 0);
    m_result = new QLabel;
    m_result->setObjectName(QStringLiteral("batchResult"));
    m_result->setTextFormat(Qt::PlainText);
    m_result->setWordWrap(true);
    showsWordsFrom(*m_result, WordsFrom::core); // why a variant was left out
    m_showFolder = new QPushButton(tr("Show in folder"));
    m_showFolder->setObjectName(QStringLiteral("batchShowFolder"));
    m_showFolder->setAutoDefault(false);
    connect(m_showFolder, &QPushButton::clicked, this, [this] { m_work.showFolder(QDir::fromNativeSeparators(m_folder->text())); });
    row->addWidget(m_result, 1);
    row->addWidget(m_showFolder, 0, Qt::AlignTop);
    m_end->hide();
    return m_end;
}

QString BatchExportDialog::extension() const { return m_stl->isChecked() ? QStringLiteral(".stl") : QStringLiteral(".3mf"); }

/** E5 and E7 as the name is typed; why the files cannot be written (S1, S2). */
void BatchExportDialog::showFiles() {
    QJsonArray include;
    for (auto [id, fields] : m_includes.asKeyValueRange())
        if (fields.first->isChecked())
            include.append(QJsonObject{{QStringLiteral("part"), id}, {QStringLiteral("pattern"), fields.second->text()}});
    const QJsonObject arguments{{QStringLiteral("pattern"), m_name->text()}, {QStringLiteral("include"), include}};
    const auto view =
        QJsonDocument::fromJson(m_project.query(QStringLiteral("batch_files"), QJsonDocument(arguments).toJson(QJsonDocument::Compact)).value_or(QByteArray()))
            .object();
    m_files = view[QLatin1String("files")].toArray();
    m_parts.clear();
    for (const auto &part : view[QLatin1String("parts")].toArray())
        m_parts << part.toString();
    const auto problem = view[QLatin1String("problem")].toString();
    m_ending->setText(extension());

    QHash<QString, int> seen;
    for (const auto &file : std::as_const(m_files))
        ++seen[text(file, "name").toLower()];
    m_list->clear();
    m_red.clear();
    const auto wrong = wrongColour(m_list->palette());
    for (const auto &file : std::as_const(m_files)) {
        auto *item = new QListWidgetItem(text(file, "name") + extension(), m_list);
        item->setToolTip(text(file, "who"));
        const bool red = seen.value(text(file, "name").toLower()) > 1;
        if (red)
            item->setForeground(wrong);
        m_red << red;
    }
    if (problem != m_message->text() || m_message->isHidden() != problem.isEmpty()) {
        m_message->setText(problem);
        m_message->setVisible(!problem.isEmpty());
        if (!problem.isEmpty())
            say(problem);
    }
    const auto count = static_cast<int>(m_files.size());
    m_export->setText(count == 1 ? tr("Export 1 file") : tr("Export %1 files").arg(count));
    const bool working = m_job.isRunning() || m_waits;
    m_export->setEnabled(problem.isEmpty() && count > 0 && !m_folder->text().trimmed().isEmpty() && !working && m_asking->isHidden());
}

/** E7: asks first when files are there already (S3). */
void BatchExportDialog::exportFiles() {
    showFiles();
    if (!m_export->isEnabled())
        return;
    const QDir folder(QDir::fromNativeSeparators(m_folder->text().trimmed()));
    if (!folder.exists()) {
        m_message->setText(tr("There is no folder %1").arg(m_folder->text().trimmed()));
        m_message->show();
        return;
    }
    int there = 0;
    for (const auto &file : std::as_const(m_files))
        there += QFileInfo::exists(folder.filePath(text(file, "name") + extension())) ? 1 : 0;
    if (there == 0)
        return start(ExportOptions::Existing::Ask);
    m_question->setText(there == 1 ? tr("1 of these files exists already") : tr("%1 of these files exist already").arg(there));
    m_asking->show();
    m_export->setEnabled(false);
    say(m_question->text());
}

/** Takes an export of each file from the core, then builds and writes them on a thread (S4); waits while the model is rebuilt. */
void BatchExportDialog::start(ExportOptions::Existing existing) {
    m_existing = existing;
    m_waits = false;
    const auto last = m_settings.lastExport(m_project.path());
    const auto quality = last && !last->quality.isEmpty() ? last->quality : QStringLiteral("normal");
    QList<BatchItem> items;
    for (const auto &value : std::as_const(m_files)) {
        const auto file = value.toObject();
        QJsonObject request{{QStringLiteral("quality"), quality}};
        if (file.contains(QLatin1String("variant"))) {
            request[QStringLiteral("variant")] = file[QLatin1String("variant")];
            request[QStringLiteral("parts")] = QJsonArray::fromStringList(m_parts);
        } else {
            request[QStringLiteral("parts")] = QJsonArray{file[QLatin1String("part")]};
        }
        BatchItem item{.name = text(file, "name"), .who = text(file, "who"), .taken = nullptr, .problem = {}};
        item.taken = m_project.takeExport(QJsonDocument(request).toJson(QJsonDocument::Compact), &item.problem);
        if (!item.taken && (m_project.rebuild().isRunning || m_project.rebuildWaits())) {
            m_waits = true; // again when the rebuild has moved on
            m_working->setText(tr("Waiting for the model to be rebuilt…"));
            m_working->show();
            m_export->setEnabled(false);
            return;
        }
        items << item;
    }
    const PrinterProfiles profiles(m_settings);
    const auto *printer = profiles.find(PrinterDialog::printerOf(m_project));
    const auto slicer = printer && !printer->slicer.isEmpty() ? printer->slicer : slicers::known().value(0).id;
    const ExportOptions options{.project = QFileInfo(m_project.path()).completeBaseName(),
                                .format = m_stl->isChecked() ? QStringLiteral("stl") : QStringLiteral("3mf"),
                                .slicer = slicer,
                                .folder = QDir::fromNativeSeparators(m_folder->text().trimmed()),
                                .onePerBody = false,
                                .inInches = false,
                                .names = {},
                                .existing = existing};
    m_progress = std::make_shared<BatchProgress>();
    if (m_stopAfter >= 0)
        m_progress->stopAfter = m_stopAfter;
    m_finished = false;
    m_outcome.clear();
    m_failed.clear();
    m_end->hide();
    m_bar->setRange(0, static_cast<int>(items.size()));
    m_bar->setValue(0);
    m_bar->show();
    m_working->show();
    m_job.start({.items = std::move(items), .options = options, .progress = m_progress});
    showProgress();
    m_look.start();
    m_export->setEnabled(false);
    m_cancel->setFocus();
}

/** S4: which variant is made, and how many are done. */
void BatchExportDialog::showProgress() {
    if (!m_progress)
        return;
    const auto at = m_progress->index.load();
    m_bar->setValue(at);
    if (at < m_files.size())
        m_working->setText(tr("%1 (%2 of %3)").arg(text(m_files.at(at), "who")).arg(at + 1).arg(m_files.size()));
}

/** S5 and I2: what was written, what was left out and why. */
void BatchExportDialog::ended(const BatchEnd &end) {
    m_look.stop();
    m_progress.reset();
    m_bar->hide();
    m_working->hide();
    m_failed = end.failed;
    const auto count = static_cast<int>(end.written.size());
    if (end.stopped)
        m_outcome = end.written.isEmpty() ? tr("Stopped; no file was written")
                                          : tr("Stopped; these files are kept: %1").arg(end.written.join(QStringLiteral(", ")));
    else
        m_outcome = count == 1 ? tr("1 file written") : tr("%1 files written").arg(count);
    if (!m_failed.isEmpty())
        m_outcome += QLatin1Char('\n') + tr("Left out:") + QLatin1Char('\n') + m_failed.join(QLatin1Char('\n'));
    m_result->setText(m_outcome);
    m_showFolder->setVisible(count > 0);
    m_end->show();
    if (count > 0) {
        const auto last = m_settings.lastExport(m_project.path());
        m_settings.setLastExport(m_project.path(), {.format = m_stl->isChecked() ? QStringLiteral("stl") : QStringLiteral("3mf"),
                                                    .quality = last ? last->quality : QStringLiteral("normal"),
                                                    .folder = QDir::fromNativeSeparators(m_folder->text().trimmed())});
    }
    m_cancel->setText(tr("Close"));
    m_finished = true;
    showFiles();
    say(m_outcome);
}

void BatchExportDialog::reject() {
    if (m_progress) {
        m_progress->stop = true; // ended() says which files are kept
        return;
    }
    m_waits = false;
    QDialog::reject();
}

void BatchExportDialog::say(const QString &text) {
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}
