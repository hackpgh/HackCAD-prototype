#include "cutting_dialog.h"

#include "cards.h"
#include "choice_button.h"
#include "cutting_preview.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "project.h"
#include "project_files.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "settings.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonValue>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

const QString DXF = u"dxf"_s, SVG = u"svg"_s, LEAVE_OUT = u"leave_out"_s, FIRST_PROFILE = u"hackpgh-laser"_s;
/** Gaps smaller than this are closed by Join without asking (S2), in mm. */
constexpr double TINY_GAP = 0.01;
constexpr double MOST_KERF = 5;

/** The operations of E5, as `cutting_options` names them and as the list shows them. */
QList<std::pair<QString, QString>> operationWords() {
    return {{u"cut"_s, CuttingDialog::tr("Cut")},
            {u"score"_s, CuttingDialog::tr("Score")},
            {u"engrave"_s, CuttingDialog::tr("Engrave")},
            {LEAVE_OUT, CuttingDialog::tr("Leave out")}};
}

QString millimetres(double value) { return QLocale().toString(value, 'g', 3); }

QString laterText() { return CuttingDialog::tr("Comes in a later version"); }

/** The colour of a label's words. */
void colourWords(QLabel &label, const QColor &colour) {
    auto colours = label.palette();
    colours.setColor(QPalette::WindowText, colour);
    label.setPalette(colours);
}

} // namespace

CuttingDialog::Work CuttingDialog::systemWork() {
    Work work;
    work.askFile = [](QWidget &over, const QString &suggested, const QString &format) {
        return QFileDialog::getSaveFileName(&over, tr("Save the cutting file"), suggested,
                                            format == SVG ? tr("SVG files (*.svg)") : tr("DXF files (*.dxf)"));
    };
    work.ask = [](QWidget &over, const QString &question) {
        QMessageBox box(QMessageBox::Question, tr("Join"), question, QMessageBox::NoButton, &over);
        box.setObjectName(u"closeGap"_s);
        box.setTextFormat(Qt::PlainText);
        const auto *close = box.addButton(tr("Close it"), QMessageBox::AcceptRole);
        auto *leave = box.addButton(tr("Leave it"), QMessageBox::RejectRole);
        box.setEscapeButton(leave);
        box.exec();
        return box.clickedButton() == close;
    };
    return work;
}

CuttingDialog::CuttingDialog(Project &project, Settings &settings, Source source, Work work, QWidget *parent)
    : QDialog(parent), m_project(project), m_settings(settings), m_source(std::move(source)), m_work(std::move(work)),
      m_profiles(loadCutProfiles(settings.spaceFolder())) {
    setObjectName(u"DLG-EXPORT-02"_s);
    setWindowTitle(tr("Cutting file options"));
    m_taken = m_project.takeCutting(m_source.request, &m_problem);

    m_content = new QWidget;
    auto *columns = new QHBoxLayout(m_content);
    columns->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*columns, 20);
    columns->addWidget(makePreview(), 1);
    auto *right = new QVBoxLayout;
    setScaledSpacing(*right, 10);
    right->addWidget(makeForm());
    right->addWidget(makeList(), 1);
    columns->addLayout(right);

    auto *buttons = newFormRow();
    buttons->addStretch();
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(u"cancelCutting"_s);
    cancel->setAutoDefault(false);
    connect(cancel, &QPushButton::clicked, this, &CuttingDialog::reject);
    auto *actions = new QWidget;
    nameScreenPart(*actions, QLatin1StringView("DLG-EXPORT-02.E8"), tr("Export"));
    auto *both = newFormRow();
    actions->setLayout(both);
    auto *openWith = new QPushButton(tr("Open with…"));
    openWith->setObjectName(u"openWith"_s);
    openWith->setAutoDefault(false);
    openWith->setEnabled(false);
    openWith->setToolTip(laterText());
    m_export = new QPushButton(tr("Export"));
    m_export->setObjectName(u"exportCutting"_s);
    m_export->setDefault(true);
    connect(m_export, &QPushButton::clicked, this, &CuttingDialog::exportFile);
    both->addWidget(openWith);
    both->addWidget(m_export);
    buttons->addWidget(cancel);
    buttons->addWidget(actions);
    m_scroll = scroll_dialog::fill(*this, m_content, buttons);

    restore();
    check();
    m_preview->fit();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

CuttingDialog::~CuttingDialog() = default;

QSize CuttingDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_export, 800, 620); }

/** E4 and E7. */
QWidget *CuttingDialog::makePreview() {
    auto *part = new QWidget;
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    rows->addWidget(boldLabel(tr("Preview")));
    m_preview = new CuttingPreview;
    nameScreenPart(*m_preview, QLatin1StringView("DLG-EXPORT-02.E4"), tr("Preview"));
    connect(m_preview, &CuttingPreview::clicked, this, &CuttingDialog::choose);
    rows->addWidget(m_preview, 1);
    auto *check = new QWidget;
    nameScreenPart(*check, QLatin1StringView("DLG-EXPORT-02.E7"), tr("Contour check"));
    auto *line = newFormRow();
    check->setLayout(line);
    m_tick = new QLabel(u"✓"_s);
    m_tick->setObjectName(u"contourTick"_s);
    m_tick->setAccessibleName(tr("All closed"));
    m_count = new QLabel;
    m_count->setObjectName(u"contourCheck"_s);
    m_count->setTextFormat(Qt::PlainText);
    auto bold = m_count->font();
    bold.setBold(true);
    m_count->setFont(bold);
    m_tick->setFont(bold);
    m_join = new QPushButton(tr("Join"));
    m_join->setObjectName(u"joinGaps"_s);
    m_join->setAutoDefault(false);
    m_join->setToolTip(tr("Closes the gaps with straight lines; asks for those of 0.01 mm or more"));
    connect(m_join, &QPushButton::clicked, this, &CuttingDialog::join);
    line->addWidget(m_tick);
    line->addWidget(m_count);
    line->addWidget(m_join);
    line->addStretch();
    rows->addWidget(check);
    return part;
}

void CuttingDialog::addChoices(QWidget &part, QList<ChoiceButton *> &buttons, const QStringList &ids, const QStringList &words,
                               const QString &now) {
    auto *row = newFormRow();
    part.setLayout(row);
    auto *one = new QButtonGroup(&part);
    for (qsizetype i = 0; i < ids.size(); ++i) {
        auto *button = new ChoiceButton(words[i]);
        button->setObjectName(part.objectName() + u'-' + ids[i]);
        button->setProperty("choice", ids[i]);
        button->setAutoDefault(false);
        button->setChecked(ids[i] == now);
        one->addButton(button);
        row->addWidget(button);
        buttons << button;
        connect(button, &QAbstractButton::clicked, this, &CuttingDialog::check);
    }
    row->addStretch();
}

/** E1, E2, E3 and E6. */
QWidget *CuttingDialog::makeForm() {
    auto *parts = new QWidget;
    auto *form = new QGridLayout(parts);
    form->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*form, 10);
    form->setColumnStretch(1, 1);

    auto *formats = new QWidget;
    formats->setObjectName(u"format"_s);
    addChoices(*formats, m_formats, {DXF, SVG}, {tr("DXF"), tr("SVG")}, {});
    nameScreenPart(*formats, QLatin1StringView("DLG-EXPORT-02.E1"), tr("Format"));
    auto *formatRow = newFormRow();
    formatRow->addWidget(formats);
    addFormRow(*form, tr("Format"), *formats, formatRow);

    m_versionPart = new QWidget;
    m_versionPart->setObjectName(u"version"_s);
    addChoices(*m_versionPart, m_versions, {u"2000"_s, u"r12"_s}, {tr("2000"), tr("R12")}, u"2000"_s);
    nameScreenPart(*m_versionPart, QLatin1StringView("DLG-EXPORT-02.E2"), tr("DXF version"));
    m_polylines = new QCheckBox(tr("Polylines"));
    m_polylines->setObjectName(u"polylines"_s);
    m_polylines->setToolTip(tr("Splines and ellipses as short straight lines within 0.01 mm, for a program that cannot read them; "
                                  "R12 always writes them so"));
    connect(m_polylines, &QCheckBox::toggled, this, &CuttingDialog::check);
    static_cast<QHBoxLayout *>(m_versionPart->layout())->insertWidget(m_versions.size(), m_polylines);
    auto *versionRow = newFormRow();
    versionRow->addWidget(m_versionPart);
    addFormRow(*form, tr("DXF version"), *m_versionPart, versionRow);

    m_profile = new QComboBox;
    nameScreenPart(*m_profile, QLatin1StringView("DLG-EXPORT-02.E3"), tr("Profile"));
    showsWordsFrom(*m_profile, WordsFrom::data);
    for (const auto &profile : std::as_const(m_profiles.profiles))
        m_profile->addItem(profile.name, profile.id);
    auto tip = tr("Layers, colours and line widths of the file");
    if (!m_profiles.problems.isEmpty())
        tip += u"\n\n"_s + tr("Not used:") + u'\n' + m_profiles.problems.join(u'\n');
    else if (!m_profiles.reached)
        tip += u"\n\n"_s + tr("The space's folder did not answer: its profiles are missing");
    m_profile->setToolTip(tip);
    connect(m_profile, &QComboBox::currentIndexChanged, this, [this] {
        if (const auto *chosen = profile()) {
            const QSignalBlocker quiet(m_kerf);
            m_kerf->setValue(chosen->kerf);
        }
        check();
    });
    auto *profileRow = newFormRow();
    profileRow->addWidget(m_profile);
    profileRow->addStretch();
    addFormRow(*form, tr("Profile"), *m_profile, profileRow);

    m_kerf = new QDoubleSpinBox;
    nameScreenPart(*m_kerf, QLatin1StringView("DLG-EXPORT-02.E6"), tr("Kerf"));
    m_kerf->setRange(0, MOST_KERF);
    m_kerf->setDecimals(3);
    m_kerf->setSingleStep(0.05);
    m_kerf->setSuffix(tr(" mm"));
    m_kerf->setToolTip(tr("The width of the cut; the cut lines move out by half of it, the holes in. 0 means no offset"));
    connect(m_kerf, &QDoubleSpinBox::valueChanged, this, &CuttingDialog::check);
    auto *kerfRow = newFormRow();
    kerfRow->addWidget(m_kerf);
    auto *sample = new QLabel;
    whenScaled(*sample, [this, sample] { sample->setPixmap(cutLineSample({}, LEAVE_OUT, devicePixelRatioF())); });
    sample->setToolTip(tr("The kerf's path in the preview"));
    kerfRow->addWidget(sample);
    kerfRow->addStretch();
    addFormRow(*form, tr("Kerf"), *m_kerf, kerfRow);
    return parts;
}

/** E5, and what only the member can settle (S4 to S6). */
QWidget *CuttingDialog::makeList() {
    auto *part = new QWidget;
    auto *column = new QVBoxLayout(part);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);
    column->addWidget(boldLabel(tr("Contours")));
    auto *list = new QFrame;
    nameScreenPart(*list, QLatin1StringView("DLG-EXPORT-02.E5"), tr("Contours"));
    list->setFrameShape(QFrame::StyledPanel);
    list->setBackgroundRole(QPalette::Base);
    list->setAutoFillBackground(true);
    m_rows = new QVBoxLayout(list);
    m_rows->setContentsMargins(0, 0, 0, 0);
    m_rows->setSpacing(0);
    setScaledMinimumWidth(*list, 300);
    column->addWidget(list);
    m_openAgreed = new QCheckBox;
    m_openAgreed->setObjectName(u"openAgreed"_s);
    connect(m_openAgreed, &QCheckBox::toggled, this, &CuttingDialog::showNotes);
    column->addWidget(m_openAgreed);
    m_note = new QLabel;
    m_note->setObjectName(u"cuttingNote"_s);
    showsWordsFrom(*m_note, WordsFrom::core);
    m_note->setTextFormat(Qt::PlainText);
    m_note->setWordWrap(true);
    column->addWidget(m_note);
    column->addStretch();
    return part;
}

/** The choices of the last cutting file of the project, or those of the profile (R-XCH-013 C5). */
void CuttingDialog::restore() {
    const auto last = m_settings.lastCutting(m_project.path());
    auto wanted = last[u"profile"].toString();
    if (wanted.isEmpty())
        wanted = m_settings.lastCuttingProfile();
    auto index = m_profile->findData(wanted.isEmpty() ? FIRST_PROFILE : wanted);
    if (index < 0)
        index = std::max(0, int(m_profile->findData(FIRST_PROFILE)));
    {
        const QSignalBlocker quiet(m_profile);
        m_profile->setCurrentIndex(index);
    }
    const auto *chosen = profile();
    const bool same = !last.isEmpty() && chosen && last[u"profile"].toString() == chosen->id;
    {
        const QSignalBlocker quiet(m_kerf);
        m_kerf->setValue(same ? last[u"kerf"].toDouble() : chosen ? chosen->kerf : 0.0);
    }
    auto format = m_source.format;
    if (format.isEmpty())
        format = last[u"format"].toString();
    if (format != DXF && format != SVG)
        format = chosen ? chosen->format : DXF;
    for (auto *button : std::as_const(m_formats))
        button->setChecked(button->property("choice").toString() == format);
    const auto version = last[u"version"].toString(u"2000"_s);
    for (auto *button : std::as_const(m_versions))
        button->setChecked(button->property("choice").toString() == version);
    {
        const QSignalBlocker quiet(m_polylines);
        m_polylines->setChecked(last[u"polylines"].toBool());
    }
    const auto operations = last[u"operations"][m_source.key].toObject();
    for (auto it = operations.begin(); it != operations.end(); ++it)
        m_operations[it.key()] = it.value().toString();
}

const CutProfile *CuttingDialog::profile() const {
    const auto id = m_profile->currentData().toString();
    const auto found = std::find_if(m_profiles.profiles.cbegin(), m_profiles.profiles.cend(),
                                    [&](const CutProfile &profile) { return profile.id == id; });
    return found == m_profiles.profiles.cend() ? nullptr : &*found;
}

CutOptions CuttingDialog::options() const {
    CutOptions options;
    options.operations = m_operations;
    options.kerf = m_kerf->value();
    for (auto *button : m_formats)
        if (button->isChecked())
            options.format = button->property("choice").toString();
    for (auto *button : m_versions)
        if (button->isChecked())
            options.version = button->property("choice").toString();
    options.polylines = m_polylines->isChecked();
    if (const auto *chosen = profile())
        options.layers = chosen->layers;
    options.openConfirmed = m_openAgreed->isChecked();
    return options;
}

/** Checks the contours again with what is chosen now, and shows them. */
void CuttingDialog::check() {
    m_versionPart->setEnabled(options().format == DXF);
    m_versionPart->setToolTip(m_versionPart->isEnabled() ? QString() : tr("For DXF files only"));
    if (m_taken) {
        m_report = checkCutting(*m_taken, options());
        if (!m_report.problem.isEmpty())
            m_problem = m_report.problem;
    }
    m_preview->showReport(m_report, options().layers);
    m_preview->setChosen(m_chosen);
    showRows();
    showCount();
    showNotes();
}

/** E5: a row for each contour, with the line it would be drawn with. */
void CuttingDialog::showRows() {
    QStringList keys;
    for (const auto &contour : std::as_const(m_report.contours))
        keys << contour.key;
    const auto layers = options().layers;
    if (keys != m_shownKeys) {
        for (const auto &row : std::as_const(m_rowOf))
            delete row.frame;
        m_rowOf.clear();
        for (const auto &contour : std::as_const(m_report.contours)) {
            auto *frame = new QFrame;
            frame->setObjectName(u"contour-"_s + contour.key);
            frame->setAutoFillBackground(true);
            auto *line = newFormRow();
            setScaledMargins(*line, 6, 3, 6, 3);
            frame->setLayout(line);
            auto *sample = new QLabel;
            auto *name = new QLabel(contour.name);
            name->setTextFormat(Qt::PlainText);
            showsWordsFrom(*name, WordsFrom::data);
            auto *operation = new QComboBox;
            operation->setObjectName(u"operation"_s);
            operation->setAccessibleName(contour.name);
            for (const auto &[id, word] : operationWords())
                operation->addItem(word, id);
            setScaledMinimumWidth(*operation, 96);
            line->addWidget(sample);
            line->addWidget(name, 1);
            line->addWidget(operation);
            m_rows->addWidget(frame);
            const auto key = contour.key;
            connect(operation, &QComboBox::activated, this, [this, key, operation] {
                m_operations[key] = operation->currentData().toString();
                choose(key);
                check();
            });
            m_rowOf.insert(key, Row{.frame = frame, .sample = sample, .operation = operation});
            whenScaled(*sample, [this, sample, key] { // the line drawn anew at the size of the scale
                if (const auto at = m_rowOf.constFind(key); at != m_rowOf.constEnd() && at->sample == sample)
                    sample->setPixmap(cutLineSample(options().layers, at->operation->currentData().toString(), devicePixelRatioF()));
            });
        }
        m_shownKeys = keys;
    }
    for (const auto &contour : std::as_const(m_report.contours)) {
        const auto &row = m_rowOf[contour.key];
        const QSignalBlocker quiet(row.operation);
        row.operation->setCurrentIndex(std::max(0, int(row.operation->findData(contour.operation))));
        row.sample->setPixmap(cutLineSample(layers, contour.operation, devicePixelRatioF()));
        row.frame->setBackgroundRole(contour.key == m_chosen ? QPalette::AlternateBase : QPalette::Base);
    }
}

/** E7, S1. */
void CuttingDialog::showCount() {
    const bool good = m_taken && m_report.open == 0 && m_report.gaps.isEmpty();
    m_count->setText(tr("%1 closed · %2 open").arg(m_report.closed).arg(m_report.open));
    colourWords(*m_count, good ? rightColour(palette()) : wrongColour(palette()));
    colourWords(*m_tick, rightColour(palette()));
    m_count->setVisible(m_taken != nullptr);
    m_tick->setVisible(good);
    m_join->setVisible(!m_report.gaps.isEmpty());
}

/** S4, S5 and S6, and whether Export can go. */
void CuttingDialog::showNotes() {
    const int open = m_report.open;
    m_openAgreed->setText(open == 1 ? tr("1 open line will be exported as it is")
                                    : tr("%1 open lines will be exported as they are").arg(open));
    m_openAgreed->setVisible(m_taken && open > 0);
    QStringList notes;
    if (!m_taken || !m_report.problem.isEmpty())
        notes << m_problem;
    for (const auto &trouble : std::as_const(m_report.troubles))
        notes << trouble.reason;
    if (!notes.isEmpty() || m_problem.isEmpty()) {
        m_note->setText(notes.join(u'\n'));
        colourWords(*m_note, wrongColour(palette()));
    }
    QStringList warnings;
    for (const auto &names : std::as_const(m_report.duplicates))
        warnings << tr("%1 lie on each other: the laser would cut there twice").arg(names.join(tr(" and ")));
    for (const auto &names : std::as_const(m_report.crossings))
        warnings << tr("%1 cross each other").arg(names.join(tr(" and ")));
    if (notes.isEmpty() && !warnings.isEmpty()) {
        m_note->setText(warnings.join(u'\n'));
        colourWords(*m_note, palette().color(QPalette::WindowText));
    }
    m_note->setVisible(!m_note->text().isEmpty());
    const bool can = m_taken && m_report.problem.isEmpty() && m_report.troubles.isEmpty() && (open == 0 || m_openAgreed->isChecked());
    m_export->setEnabled(can);
    m_export->setToolTip(can ? QString()
                         : !m_taken || !m_report.problem.isEmpty() ? m_problem
                         : !m_report.troubles.isEmpty()            ? tr("A contour is narrower than the cut: make the kerf smaller, or leave it out")
                                                                   : tr("Tick that the open lines are exported as they are first"));
}

/** A click on a contour in the preview chooses its row, and the other way round (E5). */
void CuttingDialog::choose(const QString &key) {
    m_chosen = key;
    m_preview->setChosen(key);
    for (auto it = m_rowOf.cbegin(); it != m_rowOf.cend(); ++it)
        it->frame->setBackgroundRole(it.key() == key ? QPalette::AlternateBase : QPalette::Base);
    if (const auto row = m_rowOf.constFind(key); row != m_rowOf.cend() && !row->operation->hasFocus())
        row->operation->setFocus(Qt::OtherFocusReason);
}

/** Join: gaps under 0.01 mm close at once (S2), each other one when the member says so (S3). */
void CuttingDialog::join() {
    QList<int> closing;
    for (const auto &gap : std::as_const(m_report.gaps))
        if (gap.size < TINY_GAP
            || m_work.ask(*this, tr("Close a %1 mm gap with a straight line?").arg(millimetres(gap.size))))
            closing << gap.index;
    if (closing.isEmpty())
        return;
    if (const auto failed = closeCuttingGaps(*m_taken, closing); !failed.isEmpty())
        m_problem = failed;
    check();
}

QString CuttingDialog::suggestedPath() const {
    const auto last = m_settings.lastCutting(m_project.path())[u"folder"].toString();
    const auto folder = QFileInfo(last).isDir() ? last : ProjectFiles::folderOf(m_project, m_settings);
    auto name = m_project.name() + u" - "_s + m_source.name;
    for (const auto bad : {u'/', u'\\', u':', u'*', u'?', u'"', u'<', u'>', u'|'})
        name.replace(bad, u'-');
    return QDir(folder).filePath(name + u'.' + options().format);
}

/** E8: asks where, writes the file and remembers what was chosen. */
void CuttingDialog::exportFile() {
    if (!m_taken || !m_export->isEnabled())
        return;
    auto wanted = options();
    auto path = m_work.askFile(*this, suggestedPath(), wanted.format);
    if (path.isEmpty())
        return;
    if (QFileInfo(path).suffix().isEmpty())
        path += u'.' + wanted.format;
    wanted.path = path;
    if (const auto failed = writeCutting(*m_taken, wanted); !failed.isEmpty()) {
        m_note->setText(failed);
        colourWords(*m_note, wrongColour(palette()));
        m_note->show();
        return;
    }
    m_written = path;
    remember(QFileInfo(path).absolutePath());
    accept();
}

/** R-XCH-013 C5: the choices for the project, the operations for each face or sketch. */
void CuttingDialog::remember(const QString &folder) {
    const auto wanted = options();
    auto choices = m_settings.lastCutting(m_project.path());
    auto all = choices[u"operations"].toObject();
    QJsonObject mine;
    for (auto it = m_operations.cbegin(); it != m_operations.cend(); ++it)
        mine[it.key()] = it.value();
    all[m_source.key] = mine;
    choices[u"operations"] = all;
    choices[u"profile"] = m_profile->currentData().toString();
    choices[u"format"] = wanted.format;
    choices[u"version"] = wanted.version;
    choices[u"polylines"] = wanted.polylines;
    choices[u"kerf"] = wanted.kerf;
    choices[u"folder"] = folder;
    m_settings.setLastCutting(m_project.path(), choices);
}
