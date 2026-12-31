#include "export_dialog.h"

#include "cards.h"
#include "export_choices.h"
#include "export_preview.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "scroll_dialog.h"
#include "printer_dialog.h"
#include "printer_profiles.h"
#include "project.h"
#include "project_files.h"
#include "project_name.h"
#include "screen_part.h"
#include "short_label.h"
#include "slicers.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QCheckBox>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

constexpr int LOOK_EVERY = 50;  ///< Milliseconds between two looks at the progress.
constexpr int WHOLE_FILE = 100; ///< The progress of a file that is written.
constexpr qsizetype NOTES = 4;  ///< So many bodies have a line of their own for one reason.

/** "262 mm long; the Prusa MK4 bed is 250 mm", for a side of a body that is larger than the build volume. */
QString overText(const QJsonObject &body, const QJsonObject &over, const QString &printer) {
    const auto axis = over[QLatin1String("axis")].toString();
    const double size = body[QLatin1String("size")].toObject()[axis].toDouble();
    const auto is = PrinterProfiles::number(size), bed = PrinterProfiles::number(size - over[QLatin1String("by")].toDouble());
    if (axis == QLatin1String("x"))
        return ExportDialog::tr("%1 mm long; the %2 bed is %3 mm").arg(is, printer, bed);
    if (axis == QLatin1String("y"))
        return ExportDialog::tr("%1 mm deep; the %2 bed is %3 mm").arg(is, printer, bed);
    return ExportDialog::tr("%1 mm tall; the %2 prints up to %3 mm").arg(is, printer, bed);
}

/** What is said of each body that is larger than the bed of the project's printer (S2), by its ID. */
QHash<QString, QString> tooLarge(const Project &project) {
    const auto view = project.query(QStringLiteral("bed_check"));
    const auto json = view ? QJsonDocument::fromJson(*view).object() : QJsonObject();
    const auto printer = json[QLatin1String("printer")].toObject()[QLatin1String("name")].toString();
    QHash<QString, QString> found;
    for (const auto &value : json[QLatin1String("bodies")].toArray()) {
        const auto body = value.toObject();
        if (body[QLatin1String("fits")].toBool())
            continue;
        QStringList sides;
        for (const auto &over : body[QLatin1String("over")].toArray())
            sides << overText(body, over.toObject(), printer);
        found[body[QLatin1String("id")].toString()] =
            ExportDialog::tr("%1 is %2").arg(body[QLatin1String("name")].toString(), sides.join(ExportDialog::tr(", and it is ")));
    }
    return found;
}

} // namespace

ExportDialog::Work ExportDialog::systemWork() {
    Work work;
    work.askFolder = [](QWidget &over, const QString &folder) { return QFileDialog::getExistingDirectory(&over, tr("Save to"), folder); };
    work.showFolder = [](const QString &folder) { QDesktopServices::openUrl(QUrl::fromLocalFile(folder)); };
    work.findSlicer = slicers::find;
    work.openFiles = slicers::open;
    work.askProgram = [](QWidget &over, const QString &slicer) {
        return QFileDialog::getOpenFileName(&over, tr("Where is %1?").arg(slicers::nameOf(slicer)),
                                            QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation).value(0));
    };
    return work;
}

ExportDialog::ExportDialog(Project &project, Settings &settings, const QList<Choice> &bodies, bool isEverything, Work work, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_work(std::move(work)), m_choices(bodies), m_isEverything(isEverything),
      m_making([make = m_work.make](const Making &making, const JobToken &token) { return make(making.taken, token.flag()); },
               [this](const Making &making) { return making.key == keyOf(chosenBodies()); },
               [this](const Making &making, ExportReport report) {
                   m_reports[making.key] = std::move(report);
                   m_shown = making.key;
                   showReport();
               }),
      m_writing(
          [write = m_work.write](const Writing &writing, const JobToken &token) {
              return write(*writing.made, writing.options, [&](std::size_t file, double done) {
                  writing.progress->file = file;
                  writing.progress->done = done;
                  return writing.progress->stop || token.isCancelled();
              });
          },
          [](const Writing &) { return true; }, [this](const Writing &writing, const ExportEnd &end) { wrote(writing, end); }) {
    setObjectName(QStringLiteral("DLG-EXPORT-01"));
    setWindowTitle(tr("Export"));

    m_content = new QWidget;
    auto *column = new QVBoxLayout(m_content);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 14);
    auto *whatPart = new QWidget;
    nameScreenPart(*whatPart, QLatin1StringView("DLG-EXPORT-01.E1"), tr("What to export"));
    auto *what = newFormRow();
    whatPart->setLayout(what);
    m_what = new ShortLabel(ShortLabel::Takes);
    m_what->setObjectName(QStringLiteral("whatToExport"));
    auto bold = m_what->font();
    bold.setBold(true);
    m_what->setFont(bold);
    m_change = new QPushButton(tr("Change"));
    m_change->setObjectName(QStringLiteral("changeBodies"));
    m_change->setCheckable(true);
    m_change->setAutoDefault(false);
    what->addWidget(m_what, 1);
    what->addWidget(m_change);
    column->addWidget(whatPart);
    m_bodyList = makeBodyList();
    column->addWidget(m_bodyList);
    m_formParts = new QWidget;
    auto *columns = new QHBoxLayout(m_formParts);
    columns->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*columns, 20);
    columns->addWidget(makeForm(), 1);
    columns->addWidget(makePreview(), 1);
    column->addWidget(m_formParts);
    m_notes = new QVBoxLayout;
    setScaledSpacing(*m_notes, 6);
    column->addLayout(m_notes);
    column->addStretch();
    m_scroll = scroll_dialog::fill(*this, m_content, makeButtons()); // for many bodies, or large letters on a small screen

    m_look.setInterval(LOOK_EVERY);
    connect(&m_look, &QTimer::timeout, this, &ExportDialog::showProgress);
    connect(m_change, &QPushButton::toggled, this, [this](bool on) {
        m_bodyList->setVisible(on);
        makeRoom();
    });
    connect(&m_project, &Project::rebuildMoved, this, [this] {
        if (!m_waitsFor.isEmpty())
            make();
    });
    connect(&m_project, &Project::bodiesChanged, this, [this] { // a rebuild that ran when the dialog opened has ended
        m_reports.clear();
        make();
    });
    showWhat();
    make();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

void ExportDialog::offerCutting() {
    m_offersCutting = true;
    m_wanted->offerCutting();
    showNotes();
}

void ExportDialog::chooseFormat(const QString &format) { m_wanted->choose(format); }

QSize ExportDialog::wantedSize() const {
    return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_export, 812, 560); // more bodies than 560 scroll
}

/** Makes room for what has come into the dialog; it never gets smaller under the pointer. */
void ExportDialog::makeRoom() {
    askSizesAgain(*this);
    fitToScreen(*this, wantedSize().expandedTo(size()));
}

/** The boxes behind Change (E1). */
QWidget *ExportDialog::makeBodyList() {
    auto *list = new QWidget;
    list->setObjectName(QStringLiteral("bodyList"));
    auto *rows = new QVBoxLayout(list);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    for (const auto &body : std::as_const(m_choices)) {
        auto *box = new QCheckBox(QString(body.name).replace(QLatin1Char('&'), QStringLiteral("&&")));
        box->setObjectName(QStringLiteral("body-") + body.id);
        box->setChecked(body.chosen);
        connect(box, &QCheckBox::toggled, this, &ExportDialog::choicesChanged);
        rows->addWidget(box);
        m_bodyBoxes << box;
    }
    list->hide();
    m_change->setEnabled(!m_choices.isEmpty());
    return list;
}

/** E2 to E5, E7 and E8. */
QWidget *ExportDialog::makeForm() {
    auto *parts = new QWidget;
    auto *form = new QGridLayout(parts);
    form->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*form, 10);
    form->setColumnStretch(1, 1);
    const auto last = m_settings.lastExport(m_project.path());
    m_wanted = new ExportChoices(*form, m_project, last, this);
    connect(m_wanted, &ExportChoices::changed, this, &ExportDialog::choicesChanged);
    connect(m_wanted, &ExportChoices::ownOptionsWanted, this, [this](const QString &format) {
        m_otherFormat = format;
        reject();
    });

    auto *place = makePlace(last);
    auto *placeRow = newFormRow();
    placeRow->addWidget(place);
    addFormRow(*form, tr("Save to"), *place, placeRow, m_folder);

    const PrinterProfiles profiles(m_settings); // E8 proposes the slicer of the printer's profile (R-XCH-005 C4)
    const auto *printer = profiles.find(PrinterDialog::printerOf(m_project));
    m_wanted->addOpenWith(*form, printer ? printer->slicer : QString());
    form->setRowStretch(form->rowCount(), 1);
    return parts;
}

/** E7: the folder, and a row for each file. */
QWidget *ExportDialog::makePlace(const std::optional<Settings::Export> &last) {
    auto *place = new QWidget;
    nameScreenPart(*place, QLatin1StringView("DLG-EXPORT-01.E7"), tr("Save to"));
    auto *places = new QVBoxLayout(place);
    places->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*places, 6);
    auto *folder = newFormRow();
    const bool keeps = last && QFileInfo(last->folder).isDir();
    m_folder = new QLineEdit(QDir::toNativeSeparators(keeps ? last->folder : ProjectFiles::folderOf(m_project, m_settings)));
    m_folder->setObjectName(QStringLiteral("exportFolder"));
    m_folder->setAccessibleName(tr("Folder"));
    setScaledMinimumWidth(*m_folder, 226);
    connect(m_folder, &QLineEdit::textEdited, this, [this] {
        m_hasEnd = false;
        showFiles();
    });
    auto *browse = new QPushButton(tr("…"));
    browse->setObjectName(QStringLiteral("browseFolder"));
    browse->setAccessibleName(tr("Choose the folder"));
    browse->setToolTip(tr("Choose the folder"));
    browse->setAutoDefault(false);
    connect(browse, &QPushButton::clicked, this, &ExportDialog::chooseFolder);
    folder->addWidget(m_folder, 1);
    folder->addWidget(browse);
    places->addLayout(folder);
    m_fileRows = new QGridLayout;
    setScaledSpacing(*m_fileRows, 6);
    m_fileRows->setColumnStretch(0, 1);
    places->addLayout(m_fileRows);
    return place;
}

/** E6. */
QWidget *ExportDialog::makePreview() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-EXPORT-01.E6"), tr("Preview"));
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 6);
    m_preview = new ExportPreview;
    m_preview->setObjectName(QStringLiteral("exportPicture"));
    m_preview->setAccessibleName(tr("The bodies with their triangles"));
    m_count = new QLabel;
    m_count->setObjectName(QStringLiteral("exportCount"));
    rows->addWidget(boldLabel(tr("Preview")));
    rows->addWidget(m_preview, 1);
    rows->addWidget(m_count);
    return part;
}

/** Cancel, and E9. */
QHBoxLayout *ExportDialog::makeButtons() {
    m_cancel = new QPushButton(tr("Cancel"));
    m_cancel->setObjectName(QStringLiteral("cancelExport"));
    m_cancel->setAutoDefault(false);
    connect(m_cancel, &QPushButton::clicked, this, &ExportDialog::reject);
    auto *actions = new QWidget;
    nameScreenPart(*actions, QLatin1StringView("DLG-EXPORT-01.E9"), tr("Export"));
    auto *both = newFormRow();
    actions->setLayout(both);
    m_open = new QPushButton(tr("Save and open"));
    m_open->setObjectName(QStringLiteral("saveAndOpen"));
    m_open->setAutoDefault(false);
    connect(m_open, &QPushButton::clicked, this, [this] {
        m_opens = true;
        exportFiles();
    });
    m_export = new QPushButton(tr("Export"));
    m_export->setObjectName(QStringLiteral("exportFiles"));
    m_export->setDefault(true);
    connect(m_export, &QPushButton::clicked, this, [this] {
        m_opens = false;
        exportFiles();
    });
    both->addWidget(m_open);
    both->addWidget(m_export);
    auto *buttons = newFormRow();
    buttons->addStretch();
    buttons->addWidget(m_cancel);
    buttons->addWidget(actions);
    return buttons;
}

QStringList ExportDialog::chosenBodies() const {
    QStringList ids;
    for (qsizetype i = 0; i < m_choices.size(); ++i)
        if (m_bodyBoxes[i]->isChecked())
            ids << m_choices[i].id;
    return ids;
}

ExportOptions ExportDialog::options() const {
    ExportOptions options{.project = nameOr(m_project.name()),
                          .format = m_wanted->format(),
                          .slicer = m_wanted->fileSlicer(),
                          .folder = QDir::fromNativeSeparators(m_folder->text().trimmed()),
                          .onePerBody = m_wanted->onePerBody(),
                          .inInches = m_wanted->inInches(),
                          .names = {},
                          .existing = ExportOptions::Existing::Ask};
    return options;
}

void ExportDialog::choicesChanged() {
    for (const auto &row : std::as_const(m_rows)) // a field may be for another file now
        row.name->setModified(false);
    m_hasEnd = false;
    showWhat();
    make();
}

/** E1. */
void ExportDialog::showWhat() {
    QStringList names;
    for (qsizetype i = 0; i < m_choices.size(); ++i)
        if (m_bodyBoxes[i]->isChecked())
            names << m_choices[i].name;
    if (m_isEverything && names.size() == m_choices.size())
        m_what->showText(tr("Every visible body"));
    else if (names.isEmpty())
        m_what->showText(tr("No body"));
    else if (names.size() == 1)
        m_what->showText(tr("1 body · %1").arg(names.first()));
    else
        m_what->showText(tr("%1 bodies · %2").arg(names.size()).arg(names.join(QStringLiteral(", "))));
    m_what->setAccessibleName(tr("What to export: %1").arg(m_what->text()));
}

/** Of a report: the bodies and the quality, for the triangles of the picture are the same in every format. */
QString ExportDialog::keyOf(const QStringList &bodies) const {
    return bodies.join(QLatin1Char('/')) + QLatin1Char('/') + m_wanted->quality();
}

/** Makes the triangles of what is chosen, unless they are there from before. */
void ExportDialog::make() {
    m_waitsFor.clear();
    const auto bodies = chosenBodies();
    const auto key = keyOf(bodies);
    m_making.cancel();
    if (bodies.isEmpty() || m_reports.contains(key)) {
        m_shown = bodies.isEmpty() ? QString() : key;
        return showReport();
    }
    m_shown.clear();
    if (auto taken = m_project.takeExport(exportRequest(bodies, m_wanted->quality()), &m_waitsFor))
        m_making.start({.key = key, .taken = std::move(taken)});
    else if (m_waitsFor.isEmpty())
        m_waitsFor = tr("The bodies cannot be read now");
    m_count->setText(m_waitsFor.isEmpty() ? tr("Making the triangles…") : m_waitsFor);
    showNotes();
}

/** Shows the triangles that are there now (E6), or none. */
void ExportDialog::showReport() {
    std::vector<std::shared_ptr<const render::Body>> meshes;
    for (const auto &body : m_reports.value(m_shown).bodies)
        if (body.mesh)
            meshes.push_back(body.mesh);
    m_preview->setBodies(std::move(meshes));
    showFiles();
}

/** Works out the files, shows their names (E7) and what they come to. */
void ExportDialog::showFiles() {
    m_files.clear();
    m_fileNotes.clear();
    const auto made = m_reports.value(m_shown).made;
    QString refused;
    if (made) {
        auto wanted = options();
        if (!QDir::isAbsolutePath(wanted.folder))
            wanted.folder = QDir::rootPath(); // nothing is written there: Export waits for a folder
        m_files = planExport(*made, wanted, &refused, m_fileNotes).value_or(QList<ExportFile>());
        bool typed = false;
        for (const auto &file : std::as_const(m_files)) {
            const auto name = m_names.value(file.bodies.join(QLatin1Char('/')));
            typed = typed || !name.isEmpty();
            wanted.names << (name.isEmpty() ? QFileInfo(file.name).completeBaseName() : name);
        }
        if (typed)
            m_files = planExport(*made, wanted, &refused, m_fileNotes).value_or(QList<ExportFile>());
    }
    showRows(m_files);
    if (!m_shown.isEmpty()) {
        const auto text = countText();
        if (std::exchange(m_said, text) != text)
            say(text);
        m_count->setText(refused.isEmpty() ? text : refused);
    } else if (chosenBodies().isEmpty())
        m_count->clear();
    showNotes();
}

/** What the files come to (E6). */
QString ExportDialog::countText() const {
    qint64 triangles = 0, size = 0, faces = 0;
    for (const auto &file : m_files) {
        triangles += file.triangles;
        size += file.size;
        faces += file.faces;
    }
    if (m_wanted->isStep())
        return faces == 1 ? tr("1 face · exact, in millimetres") : tr("%1 faces · exact, in millimetres").arg(QLocale().toString(faces));
    return tr("%1 triangles · %2")
        .arg(QLocale().toString(triangles),
             QLocale().formattedDataSize(size, size < 1024 * 1024 ? 0 : 1, QLocale::DataSizeTraditionalFormat));
}

/** A field for each file; the one that is typed in keeps what is typed. */
void ExportDialog::showRows(const QList<ExportFile> &files) {
    while (m_rows.size() > files.size()) {
        const auto row = m_rows.takeLast();
        delete row.name;
        delete row.progress;
    }
    while (m_rows.size() < files.size()) {
        const auto number = m_rows.size();
        const FileRow row{.name = new QLineEdit, .progress = new QProgressBar};
        row.name->setObjectName(QStringLiteral("file-%1").arg(number));
        row.name->setAccessibleName(tr("Name of file %1").arg(number + 1));
        row.progress->setObjectName(QStringLiteral("progress-%1").arg(number));
        row.progress->setAccessibleName(tr("Progress of file %1").arg(number + 1));
        row.progress->setRange(0, WHOLE_FILE);
        row.progress->hide();
        m_fileRows->addWidget(row.name, int(number), 0);
        m_fileRows->addWidget(row.progress, int(number), 1);
        row.name->show(); // now, for the dialog to know its size
        connect(row.name, &QLineEdit::textEdited, this, [this, number](const QString &text) {
            auto name = text.trimmed();
            if (name.endsWith(QLatin1Char('.') + m_wanted->ending(), Qt::CaseInsensitive))
                name.chop(m_wanted->ending().size() + 1);
            m_names[m_files[number].bodies.join(QLatin1Char('/'))] = name;
            m_hasEnd = false;
            showFiles();
        });
        connect(row.name, &QLineEdit::editingFinished, this, [this, number] { // as it is written, with its ending
            if (number < m_files.size())
                m_rows[number].name->setText(m_files[number].name);
        });
        m_rows << row;
    }
    for (qsizetype i = 0; i < files.size(); ++i)
        if (!m_rows[i].name->isModified() && m_rows[i].name->text() != files[i].name)
            m_rows[i].name->setText(files[i].name);
}

QPushButton *ExportDialog::addNote(const QString &name, const QString &text, const QColor &colour, const QString &button) {
    auto *note = new QWidget;
    auto *row = newFormRow();
    note->setLayout(row);
    auto *label = new QLabel(text);
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    auto colours = label->palette();
    colours.setColor(QPalette::WindowText, colour);
    label->setPalette(colours);
    row->addWidget(label, 1);
    QPushButton *use = nullptr;
    if (!button.isEmpty()) {
        use = new QPushButton(button);
        use->setObjectName(name + QStringLiteral("Use"));
        use->setAutoDefault(false);
        row->addWidget(use);
    }
    m_notes->addWidget(note);
    note->show(); // now, for the dialog to know its size
    return use;
}

/** What only the member can settle, and how the last export ended (S1 to S3, S7 and S8). */
void ExportDialog::showNotes() {
    while (auto *item = m_notes->takeAt(0)) {
        item->widget()->hide();
        item->widget()->deleteLater(); // one of its buttons may have been pressed for this
        delete item;
    }
    const auto wrong = wrongColour(palette()), check = checkColour(palette());
    if (m_choices.isEmpty() && m_offersCutting)
        addNote(QStringLiteral("nothingToExport"), tr("There's no body to export. DXF and SVG save the lines of what you selected"), check);
    else if (m_choices.isEmpty())
        addNote(QStringLiteral("nothingToExport"), tr("There's nothing to export yet. Reference parts are left out"), check);
    else if (chosenBodies().isEmpty())
        addNote(QStringLiteral("nothingToExport"), tr("Choose at least one body"), check);

    const auto report = m_reports.value(m_shown);
    if (!report.problem.isEmpty())
        addNote(QStringLiteral("exportProblem"), report.problem, wrong);
    showBodyNotes(report);
    showFileNotes();

    if (!QDir::isAbsolutePath(QDir::fromNativeSeparators(m_folder->text().trimmed())))
        connect(addNote(QStringLiteral("noFolder"), tr("Choose the folder for the files"), wrong, tr("Choose a folder")),
                &QPushButton::clicked, this, &ExportDialog::chooseFolder);
    if (m_hasEnd) {
        const auto folder = QDir::toNativeSeparators(m_endFolder);
        if (m_end.stopped)
            addNote(QStringLiteral("exportStopped"), tr("Cancelled. No file was written"), check);
        else if (!m_end.problem.isEmpty())
            connect(addNote(QStringLiteral("cannotSave"), tr("Can't save to %1: %2").arg(folder, m_end.problem), wrong,
                            tr("Choose another folder")),
                    &QPushButton::clicked, this, &ExportDialog::chooseFolder);
        else
            connect(addNote(QStringLiteral("exportSaved"),
                            m_end.files.size() == 1 ? tr("%1 saved").arg(m_end.files.first().name)
                                                    : tr("%1 files saved").arg(m_end.files.size()),
                            rightColour(palette()), tr("Show in folder")),
                    &QPushButton::clicked, this, [this] { m_work.showFolder(m_endFolder); });
        if (!m_end.files.isEmpty() && !m_slicerMissing.isEmpty()) // S6: the files are kept either way
            connect(addNote(QStringLiteral("slicerMissing"),
                            (m_slicerFailed ? tr("%1 didn't start. The files are saved in %2") : tr("%1 wasn't found. The files are saved in %2"))
                                .arg(slicers::nameOf(m_slicerMissing), folder),
                            wrong, tr("Choose the program…")),
                    &QPushButton::clicked, this, &ExportDialog::chooseProgram);
    }
    showButtons();
    makeRoomToHit(*this);
    makeRoom();
}

/** What is wrong with a body (S2, S3). */
void ExportDialog::showBodyNotes(const ExportReport &report) {
    const auto wrong = wrongColour(palette()), check = checkColour(palette());
    QSet<QString> written; // a STEP file takes a body whose triangles do not close
    if (m_wanted->isStep())
        for (const auto &file : std::as_const(m_files))
            written.unite(QSet<QString>(file.bodies.cbegin(), file.bodies.cend()));
    qsizetype open = 0;
    for (const auto &body : report.bodies) {
        if ((body.problem.isEmpty() && body.openEdges.empty()) || written.contains(body.id) || ++open > NOTES)
            continue;
        if (body.openEdges.empty()) { // nothing to look at: a step of it failed
            addNote(QStringLiteral("cannotExport-") + body.id, tr("%1 is left out: %2").arg(body.name, body.problem), wrong);
            continue;
        }
        auto *show = addNote(QStringLiteral("notClosed-") + body.id, tr("%1 isn't a closed solid. It is left out").arg(body.name), wrong,
                             tr("Show me"));
        connect(show, &QPushButton::clicked, this, [this, body] {
            m_openBody = body;
            QDialog::reject();
        });
    }
    if (open > NOTES)
        addNote(QStringLiteral("moreNotClosed"), tr("%1 more are left out").arg(open - NOTES), wrong);

    if (!m_shown.isEmpty()) {
        qsizetype large = 0;
        const auto unfit = tooLarge(m_project);
        for (const auto &body : report.bodies) {
            if (!unfit.contains(body.id) || ++large > NOTES)
                continue;
            auto *split = addNote(QStringLiteral("tooLarge-") + body.id, unfit[body.id], check, tr("Split for printing"));
            connect(split, &QPushButton::clicked, this, [this, id = body.id] {
                m_splitBody = id;
                QDialog::reject();
            });
        }
        if (large > NOTES)
            addNote(QStringLiteral("moreTooLarge"), tr("%1 more are larger than the bed").arg(large - NOTES), check);
    }
}

/** What the files do not have, and what the core says about them. */
void ExportDialog::showFileNotes() {
    for (qsizetype i = 0; i < m_fileNotes.size(); ++i)
        addNote(QStringLiteral("fileNote-%1").arg(i), sayMessage(m_fileNotes[i]), checkColour(palette()));
    qint64 threads = 0;
    for (const auto &file : std::as_const(m_files))
        threads += file.plainThreads;
    if (threads > 0)
        addNote(QStringLiteral("plainThreads"),
                threads == 1 ? tr("1 thread is a plain hole in the file") : tr("%1 threads are plain holes in the file").arg(threads),
                checkColour(palette()));
    const auto view = m_project.query(QStringLiteral("imports"));
    const auto bodies = (view ? QJsonDocument::fromJson(*view).object() : QJsonObject())[QLatin1String("bodies")].toArray();
    if (!m_choices.isEmpty() &&
        std::any_of(bodies.cbegin(), bodies.cend(), [](const auto &body) { return body.toObject()[QLatin1String("reference")].toBool(); }))
        addNote(QStringLiteral("referencesLeftOut"), tr("Reference parts are left out"), palette().color(QPalette::WindowText));
}

void ExportDialog::showButtons() {
    const bool writes = m_progress != nullptr;
    m_change->setEnabled(!writes && !m_choices.isEmpty());
    m_bodyList->setEnabled(!writes);
    m_formParts->setEnabled(!writes);
    m_export->setEnabled(!writes && !m_files.isEmpty() && QDir::isAbsolutePath(options().folder));
    m_open->setEnabled(m_export->isEnabled() && !m_wanted->slicer().isEmpty());
    m_open->setToolTip(m_wanted->slicer().isEmpty() ? tr("Choose a slicer under Open with first")
                                                    : tr("Saves the files, then opens them in %1").arg(slicers::nameOf(m_wanted->slicer())));
    const bool stops = writes && m_progress->stop;
    m_cancel->setEnabled(!stops);
    m_cancel->setText(stops ? tr("Stopping…") : m_hasEnd && !m_end.files.isEmpty() ? tr("Close") : tr("Cancel"));
}

void ExportDialog::chooseFolder() {
    const auto folder = m_work.askFolder(*this, QDir::fromNativeSeparators(m_folder->text()));
    if (folder.isEmpty())
        return;
    m_folder->setText(QDir::toNativeSeparators(folder));
    m_hasEnd = false;
    showFiles();
}

/** Export: asks before it replaces files (S5). */
void ExportDialog::exportFiles() {
    showFiles(); // the folder may have changed since
    if (m_files.isEmpty())
        return;
    const auto there = std::count_if(m_files.cbegin(), m_files.cend(), [](const ExportFile &file) { return file.exists; });
    if (there == 0)
        return write(ExportOptions::Existing::Ask);
    const auto first = std::find_if(m_files.cbegin(), m_files.cend(), [](const ExportFile &file) { return file.exists; });
    QMessageBox question(QMessageBox::Question, tr("Export"),
                         there == 1 ? tr("Replace %1?").arg(first->name) : tr("Replace %1 files?").arg(there), QMessageBox::NoButton, this);
    question.setObjectName(QStringLiteral("replaceFiles"));
    question.setTextFormat(Qt::PlainText);
    question.setInformativeText(tr("Keep both saves the new files under other names"));
    const auto *replace = question.addButton(tr("Replace"), QMessageBox::DestructiveRole);
    auto *both = question.addButton(tr("Keep both"), QMessageBox::AcceptRole);
    auto *cancel = question.addButton(tr("Cancel"), QMessageBox::RejectRole);
    question.setDefaultButton(both);
    question.setEscapeButton(cancel);
    question.exec();
    if (question.clickedButton() == replace)
        write(ExportOptions::Existing::Replace);
    else if (question.clickedButton() == both)
        write(ExportOptions::Existing::KeepBoth);
}

void ExportDialog::write(ExportOptions::Existing existing) {
    auto wanted = options();
    wanted.existing = existing;
    if (!m_names.isEmpty())
        for (const auto &file : std::as_const(m_files))
            wanted.names << QFileInfo(file.name).completeBaseName();
    m_hasEnd = false;
    m_slicerMissing.clear();
    m_progress = std::make_shared<Progress>();
    m_writing.start({.made = m_reports.value(m_shown).made, .options = wanted, .progress = m_progress});
    for (const auto &row : std::as_const(m_rows)) {
        row.progress->setValue(0);
        row.progress->show();
    }
    m_look.start();
    showNotes();
    m_cancel->setFocus();
}

/** S4: each file has its own bar. */
void ExportDialog::showProgress() {
    if (!m_progress)
        return;
    const auto now = m_progress->file.load();
    for (std::size_t i = 0; i < std::size_t(m_rows.size()); ++i)
        m_rows[qsizetype(i)].progress->setValue(i < now ? WHOLE_FILE : i == now ? int(m_progress->done * WHOLE_FILE) : 0);
}

void ExportDialog::wrote(const Writing &writing, const ExportEnd &end) {
    m_look.stop();
    m_progress.reset();
    for (const auto &row : std::as_const(m_rows))
        row.progress->hide();
    m_end = end;
    m_endFolder = writing.options.folder;
    m_hasEnd = true;
    const bool saved = !end.files.isEmpty();
    if (saved)
        m_settings.setLastExport(m_project.path(), {.format = m_wanted->format(), .quality = m_wanted->quality(), .folder = m_endFolder});
    if (saved)
        emit m_project.fileMade(m_wanted->format());
    if (saved && std::exchange(m_opens, false))
        openSlicer(); // I5: only once every file is complete (R-XCH-005 C5)
    showFiles();
    (saved ? m_cancel : m_export)->setFocus();
    m_scroll->ensureVisible(0, m_content->sizeHint().height()); // how it ended stands at the foot
    if (saved && !end.message.isEmpty())
        say(sayMessage(end.message)); // "Exported 3 bodies", in the member's language
    else if (const auto *note = m_notes->count() > 0 ? m_notes->itemAt(m_notes->count() - 1)->widget()->findChild<QLabel *>() : nullptr)
        say(note->text());
}

/** Starts the slicer of E8 with the files that were written; remembers it when it is not there or does not start (S6). */
void ExportDialog::openSlicer() {
    const auto slicer = m_wanted->slicer();
    QStringList paths;
    for (const auto &file : std::as_const(m_end.files))
        paths << m_endFolder + QLatin1Char('/') + file.name;
    const auto program = m_work.findSlicer(m_settings, slicer);
    m_slicerFailed = !program.isEmpty() && !m_work.openFiles(program, paths);
    m_slicerMissing = program.isEmpty() || m_slicerFailed ? slicer : QString();
}

/** "Choose the program…" of S6: remembers the program and opens the saved files with it. */
void ExportDialog::chooseProgram() {
    const auto program = m_work.askProgram(*this, m_slicerMissing);
    if (program.isEmpty())
        return;
    m_settings.setSlicerProgram(m_slicerMissing, program);
    openSlicer();
    showNotes();
}

void ExportDialog::reject() {
    if (!m_progress)
        return QDialog::reject();
    m_progress->stop = true; // the dialog stays until the files that were begun are gone
    showButtons();
}

/** For who cannot see it change (A1). */
void ExportDialog::say(const QString &text) {
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}
