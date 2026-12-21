#include "import_dialog.h"

#include "cards.h"
#include "export_preview.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "short_label.h"
#include "sketch_command.h"
#include "steady_scroll_area.h"
#include "theme.h"

#include "hackcad/hc_api.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QByteArray>
#include <QComboBox>
#include <QCoreApplication>
#include <QFileInfo>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <atomic>
#include <memory>
#include <utility>

namespace {

constexpr int LOOK_EVERY = 50;                         ///< Milliseconds between two looks at the progress.
constexpr int WHOLE_FILE = 100;                        ///< The progress of a file that is read.
constexpr double INCH = 25.4;                          ///< Millimetres.
constexpr double LEAST_LIKELY = 1, MOST_LIKELY = 10000; ///< Millimetres of the longest side between which nothing is asked (S4).

/** "1 part", "2 parts, 5 bodies" or "1 mesh". */
QString kindText(const ImportReport &report) {
    if (report.isMesh())
        return ImportDialog::tr("1 mesh");
    const auto parts = report.parts == 1 ? ImportDialog::tr("1 part") : ImportDialog::tr("%1 parts").arg(report.parts);
    if (report.bodies == report.parts)
        return parts;
    return ImportDialog::tr("%1, %2 bodies").arg(parts).arg(report.bodies);
}

/** A reason of the core as the end of a sentence: "It holds no triangles." becomes "it holds no triangles". */
QString asEnd(QString reason) {
    if (reason.startsWith(QLatin1String("It")) || reason.startsWith(QLatin1String("The ")))
        reason[0] = reason[0].toLower();
    if (reason.endsWith(QLatin1Char('.')))
        reason.chop(1);
    return reason;
}

} // namespace

ImportDialog::Read ImportDialog::systemRead() {
    return [](const QString &path, const ImportProgress &progress) {
        return readImport(path, QCoreApplication::applicationFilePath(), progress);
    };
}

ImportDialog::ImportDialog(Project &project, const QString &path, Read read, QWidget *parent)
    : QDialog(parent), m_project(project), m_name(QFileInfo(path).fileName()),
      m_reading(
          [read = std::move(read)](const Reading &reading, const JobToken &token) {
              return read(reading.path, [&](double done) {
                  *reading.done = done;
                  return token.isCancelled();
              });
          },
          [](const Reading &) { return true; }, [this](const Reading &, ImportRead found) { wasRead(std::move(found)); }) {
    setObjectName(QStringLiteral("DLG-EXPORT-04"));
    setWindowTitle(tr("Import"));

    m_content = new QWidget;
    auto *column = new QVBoxLayout(m_content);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 14);
    auto *what = new QWidget;
    nameScreenPart(*what, QLatin1StringView("DLG-EXPORT-04.E1"), tr("The file"));
    auto *line = newFormRow();
    what->setLayout(line);
    m_what = new ShortLabel(ShortLabel::Takes, Qt::ElideMiddle);
    m_what->setObjectName(QStringLiteral("whatToImport"));
    auto bold = m_what->font();
    bold.setBold(true);
    m_what->setFont(bold);
    m_what->showText(m_name);
    m_size = new QLabel;
    m_size->setObjectName(QStringLiteral("importSize"));
    m_size->setTextFormat(Qt::PlainText);
    line->addWidget(m_what, 1);
    line->addWidget(m_size);
    column->addWidget(what);
    m_choices = makeChoices();
    column->addWidget(m_choices);

    auto *picture = new QWidget;
    nameScreenPart(*picture, QLatin1StringView("DLG-EXPORT-04.E4"), tr("Preview"));
    auto *rows = new QVBoxLayout(picture);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 6);
    m_wait = boldLabel(tr("Reading the file…"));
    m_progress = new QProgressBar;
    m_progress->setObjectName(QStringLiteral("importProgress"));
    m_progress->setAccessibleName(tr("How much of the file is read"));
    m_progress->setRange(0, WHOLE_FILE);
    m_preview = new ExportPreview({516, 294});
    m_preview->setObjectName(QStringLiteral("importPicture"));
    m_preview->setAccessibleName(tr("What is in the file, beside a bar of 100 mm"));
    auto keepsRoom = m_progress->sizePolicy(); // or the dialog would want to be lower once the file is read
    keepsRoom.setRetainSizeWhenHidden(true);
    m_progress->setSizePolicy(keepsRoom);
    auto *state = newFormRow();
    state->addWidget(m_wait);
    state->addWidget(m_progress, 1);
    rows->addLayout(state);
    rows->addWidget(m_preview, 1);
    column->addWidget(picture, 1);
    m_notes = new QWidget;
    auto *notes = new QVBoxLayout(m_notes);
    notes->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*notes, 6);
    m_notes->hide();
    column->addWidget(m_notes);
    m_scroll = new SteadyScrollArea; // for large letters on a small screen
    m_scroll->setWidget(m_content);
    m_scroll->setFocusPolicy(Qt::NoFocus);

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 14);
    layout->addWidget(m_scroll, 1);
    layout->addLayout(makeButtons());
    makeRoomToHit(*this);
    fitToScreen(*this, wantedSize());
    fitWhenScaled(*this, [this] { return wantedSize(); });

    auto done = std::make_shared<std::atomic<double>>(0);
    m_look.setInterval(LOOK_EVERY);
    connect(&m_look, &QTimer::timeout, this, [this, done] { m_progress->setValue(int(*done * WHOLE_FILE)); });
    m_look.start();
    m_reading.start({.path = path, .done = done});
}

QSize ImportDialog::wantedSize() const {
    const int width = std::min(std::max(m_content->sizeHint().width(), scaled(516)), roomFor(*this).width() - scaled(34));
    return {width + scaled(34), m_scroll->contentHeight(width) + m_import->sizeHint().height() + scaled(48)};
}

/** Makes room for what has come into the dialog; it never gets smaller under the pointer. */
void ImportDialog::makeRoom() {
    makeRoomToHit(*this);
    askSizesAgain(*this);
    fitToScreen(*this, wantedSize().expandedTo(size()));
}

/** E2 and E3. */
QWidget *ImportDialog::makeChoices() {
    auto *parts = new QWidget;
    auto *form = new QGridLayout(parts);
    form->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*form, 10);
    form->setColumnStretch(1, 1);

    auto *as = new QWidget;
    nameScreenPart(*as, QLatin1StringView("DLG-EXPORT-04.E2"), tr("Bring in as:"));
    auto *lines = new QVBoxLayout(as);
    lines->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lines, 4);
    auto *kinds = newFormRow();
    m_asPart = new QRadioButton(tr("Part"));
    m_asPart->setObjectName(QStringLiteral("asPart"));
    m_asPart->setToolTip(tr("Bodies to work on: cut them, join them, print them"));
    m_asPart->setChecked(true);
    m_asReference = new QRadioButton(tr("Reference"));
    m_asReference->setObjectName(QStringLiteral("asReference"));
    m_asReference->setToolTip(tr("Something to model around: grey and see-through, and left out of every export"));
    kinds->addWidget(m_asPart);
    kinds->addWidget(m_asReference);
    kinds->addStretch();
    m_noFaces = quietLabel(tr("A mesh has no exact faces to change"));
    m_noFaces->setObjectName(QStringLiteral("noFaces"));
    m_noFaces->hide();
    lines->addLayout(kinds);
    lines->addWidget(m_noFaces);
    auto *asRow = newFormRow();
    asRow->addWidget(as, 1);
    addFormRow(*form, tr("Bring in as:"), *as, asRow, m_asPart);

    m_units = new QWidget;
    nameScreenPart(*m_units, QLatin1StringView("DLG-EXPORT-04.E3"), tr("The file's units:"));
    auto *unitRow = newFormRow();
    m_units->setLayout(unitRow);
    m_unit = new QComboBox;
    m_unit->setObjectName(QStringLiteral("fileUnits"));
    m_unit->setAccessibleName(tr("The file's units:"));
    m_unit->addItems({tr("Millimetres"), tr("Inches")});
    setScaledMinimumWidth(*m_unit, 150);
    connect(m_unit, &QComboBox::currentIndexChanged, this, &ImportDialog::showSize);
    auto *word = new QLabel(tr("The file's units:"));
    word->setBuddy(m_unit);
    unitRow->addWidget(word);
    unitRow->addWidget(m_unit);
    unitRow->addStretch();
    m_units->hide();
    form->addWidget(m_units, form->rowCount(), 0, 1, 2);
    m_oddSize = new QLabel;
    m_oddSize->setObjectName(QStringLiteral("oddSize"));
    m_oddSize->setWordWrap(true);
    auto colours = palette();
    colours.setColor(QPalette::WindowText, checkColour(palette()));
    m_oddSize->setPalette(colours);
    m_oddSize->hide();
    form->addWidget(m_oddSize, form->rowCount(), 0, 1, 2);
    parts->setEnabled(false); // until the file is read
    return parts;
}

/** E5. */
QHBoxLayout *ImportDialog::makeButtons() {
    m_cancel = new QPushButton(tr("Cancel"));
    m_cancel->setObjectName(QStringLiteral("cancelImport"));
    m_cancel->setAutoDefault(false);
    connect(m_cancel, &QPushButton::clicked, this, &ImportDialog::reject);
    m_import = new QPushButton(tr("Import"));
    nameScreenPart(*m_import, QLatin1StringView("DLG-EXPORT-04.E5"), tr("Import"));
    m_import->setDefault(true);
    m_import->setEnabled(false);
    connect(m_import, &QPushButton::clicked, this, &ImportDialog::accept);
    auto *buttons = newFormRow();
    buttons->addStretch();
    buttons->addWidget(m_cancel);
    buttons->addWidget(m_import);
    return buttons;
}

/** The file is read, or cannot be (S2, S3). */
void ImportDialog::wasRead(ImportRead read) {
    m_look.stop();
    m_read = std::move(read);
    m_progress->hide();
    if (!m_read.import) {
        m_wait->hide();
        m_preview->hide();
        m_cancel->setText(tr("Close"));
        m_cancel->setFocus();
        return refuse(tr("Can't read %1: %2").arg(m_name, asEnd(m_read.problem)));
    }
    const auto &report = m_read.report;
    m_wait->setText(tr("Preview"));
    m_what->showText(tr("%1 · %2").arg(m_name, kindText(report)));
    m_asPart->setEnabled(!report.isMesh());
    m_asReference->setChecked(report.isMesh());
    m_noFaces->setVisible(report.isMesh());
    m_units->setVisible(report.isMesh() && report.unit <= 0);
    m_choices->setEnabled(true);
    if (m_read.mesh)
        m_preview->setBodies({m_read.mesh});
    const QLocale numbers;
    if (report.failed > 0) {
        addNote(QStringLiteral("facesFailed"),
                tr("%1 of %2 faces couldn't be read").arg(numbers.toString(report.failed), numbers.toString(report.faces)), true);
        m_import->setText(tr("Import anyway"));
    }
    if (report.surfaces > 0)
        addNote(QStringLiteral("notClosed"),
                report.surfaces == 1 ? tr("1 body is not closed and comes in as a surface")
                                     : tr("%1 bodies are not closed and come in as surfaces").arg(numbers.toString(report.surfaces)),
                true);
    m_import->setEnabled(true);
    m_import->setFocus();
    showSize();
    makeRoom();
}

/** How many millimetres one number of the file is. */
double ImportDialog::unit() const {
    if (!m_read.report.isMesh())
        return 1; // the core has turned them into millimetres
    if (m_read.report.unit > 0)
        return m_read.report.unit;
    return m_unit->currentIndex() == 1 ? INCH : 1;
}

/** E1's size and S4, for the unit that is chosen. */
void ImportDialog::showSize() {
    const auto &report = m_read.report;
    const auto length = [&](double number) { return m_project.show(number * unit()).text; };
    const auto size = tr("%1 × %2 × %3 %4").arg(length(report.x), length(report.y), length(report.z),
                                          m_project.units().id == QLatin1String("mm") ? tr("mm") : tr("in"));
    m_size->setText(size);
    m_preview->setUnit(unit());
    const double longest = std::max({report.x, report.y, report.z}) * unit();
    const bool isSmall = longest < LEAST_LIKELY, isLarge = longest > MOST_LIKELY;
    m_oddSize->setText(isSmall   ? tr("That's very small. Are the units right?")
                       : isLarge ? tr("That's very large. Are the units right?")
                                 : QString());
    m_oddSize->setVisible(isSmall || isLarge);
    if (std::exchange(m_shownSize, size) != size) {
        auto heard = QStringList{size};
        if (isSmall || isLarge)
            heard << m_oddSize->text();
        say(heard.join(QStringLiteral(". ")));
    }
    makeRoom();
}

/** What cannot be done stands in the place of the notes. */
void ImportDialog::refuse(const QString &problem) {
    if (auto *before = m_notes->findChild<QLabel *>(QStringLiteral("importProblem")))
        delete before;
    addNote(QStringLiteral("importProblem"), problem, true);
    say(problem);
    makeRoom();
}

void ImportDialog::addNote(const QString &name, const QString &text, bool isWarning) {
    auto *note = new QLabel(text);
    note->setObjectName(name);
    note->setTextFormat(Qt::PlainText); // it may name the file
    note->setWordWrap(true);
    auto colours = palette();
    if (isWarning)
        colours.setColor(QPalette::WindowText, checkColour(palette()));
    note->setPalette(colours);
    m_notes->layout()->addWidget(note);
    note->show(); // now, for makeRoom(); the layout would do it with a later event
    m_notes->show();
}

void ImportDialog::accept() {
    if (!m_import->isEnabled() || !m_read.import)
        return;
    QGuiApplication::setOverrideCursor(Qt::WaitCursor); // a large file takes a moment to go into the project
    const char *args = nullptr;
    const bool isTaken = hc_import_command(m_read.import.get(), m_asReference->isChecked() ? 1 : 0, unit(), &args) == HC_OK;
    const auto problem = isTaken ? QString() : QString::fromUtf8(hc_last_error());
    const bool isIn = isTaken && m_project.execute(QByteArray(R"({"schema":1,"id":")") + newId().toUtf8() + R"(","type":"import","args":)" + args + '}');
    QGuiApplication::restoreOverrideCursor();
    if (!isIn)
        return refuse(isTaken ? m_project.problem() : problem);
    QDialog::accept();
}

void ImportDialog::reject() {
    m_reading.cancel();
    QDialog::reject();
}

/** For who cannot see it change (A1). */
void ImportDialog::say(const QString &text) {
    QAccessibleAnnouncementEvent event(this, text);
    QAccessible::updateAccessibility(&event);
}
