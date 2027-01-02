#include "sample_publish_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "library_space.h"
#include "pictures.h"
#include "project.h"
#include "project_files.h"
#include "project_name.h"
#include "screen_part.h"
#include "settings.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QVBoxLayout>

#include <functional>
#include <utility>

namespace {

/** The size of the picture of a sample, as the gallery shows it twice as sharp. */
constexpr QSize PICTURE(448, 288);

/** A box to tick with a grey line below that says what it is. */
QCheckBox *include(QVBoxLayout &layout, const char *name, const QString &text, const QString &line) {
    auto *box = new QCheckBox(text);
    box->setObjectName(QLatin1StringView(name));
    box->setChecked(true);
    box->setAccessibleDescription(line);
    layout.addWidget(box);
    auto *below = quietLabel(line, true);
    below->setWordWrap(true);
    layout.addWidget(below);
    return box;
}

} // namespace

SamplePublishDialog::SamplePublishDialog(Project &project, ProjectFiles &files, const Settings &settings, bool spaceReached,
                                         std::function<QImage()> picture, QWidget *parent)
    : QDialog(parent), m_project(project), m_files(files), m_settings(settings), m_picture(std::move(picture)),
      m_publishing([](const Publishing &publishing, const JobToken &) { return write(publishing); },
                   [](const Publishing &) { return true; }, // also when the dialog was closed meanwhile
                   [this](const Publishing &, const Outcome &outcome) { finish(outcome); }) {
    setWindowTitle(tr("Publish as sample project"));
    nameScreenPart(*this, QLatin1StringView("DLG-LIB-02"), windowTitle());
    auto *layout = new QVBoxLayout(this);
    setScaledSpacing(*layout, 10);

    m_saveFirst = new QWidget; // S1
    m_saveFirst->setObjectName(QStringLiteral("saveFirst"));
    auto *saveRow = new QHBoxLayout(m_saveFirst);
    saveRow->setContentsMargins(0, 0, 0, 0);
    saveRow->addWidget(new QLabel(tr("Save the project first")), 1);
    auto *save = new QPushButton(tr("Save and continue"));
    save->setObjectName(QStringLiteral("saveAndContinue"));
    connect(save, &QPushButton::clicked, this, [this] {
        m_files.save();
        showState();
    });
    saveRow->addWidget(save);
    layout->addWidget(m_saveFirst);

    auto *about = new QWidget;
    nameScreenPart(*about, QLatin1StringView("DLG-LIB-02.E1"), tr("Title and description"));
    auto *form = new QFormLayout(about);
    form->setContentsMargins(0, 0, 0, 0);
    m_title = new QLineEdit(nameOr(project.name()));
    m_title->setObjectName(QStringLiteral("sampleTitle"));
    m_title->setAccessibleName(tr("Title"));
    m_title->setMaxLength(100);
    m_description = new QPlainTextEdit;
    m_description->setObjectName(QStringLiteral("sampleDescription"));
    m_description->setAccessibleName(tr("Description"));
    m_description->setTabChangesFocus(true);
    whenScaled(*m_description, [this] { m_description->setFixedHeight(scaled(64)); });
    form->addRow(tr("Title"), m_title);
    form->addRow(tr("Description"), m_description);
    layout->addWidget(about);

    auto *where = new QWidget;
    nameScreenPart(*where, QLatin1StringView("DLG-LIB-02.E2"), tr("Gallery"));
    auto *whereRow = new QFormLayout(where);
    whereRow->setContentsMargins(0, 0, 0, 0);
    m_gallery = new QComboBox;
    m_gallery->setObjectName(QStringLiteral("sampleGallery"));
    m_gallery->setAccessibleName(tr("Gallery"));
    const auto space = QFileInfo(settings.spaceFolder()).fileName();
    m_gallery->addItem(space.isEmpty() ? tr("Space gallery") : tr("%1 gallery").arg(space));
    m_gallery->addItem(tr("My samples"));
    if (settings.spaceFolder().isEmpty() || !spaceReached) {
        if (auto *items = qobject_cast<QStandardItemModel *>(m_gallery->model()))
            items->item(0)->setEnabled(false);
        m_gallery->setCurrentIndex(1);
        m_gallery->setToolTip(tr("The space library isn't connected"));
    }
    whereRow->addRow(tr("Gallery"), m_gallery);
    layout->addWidget(where);

    // E3: only what the project has. Motion studies always go along: they are only what was asked.
    const auto offer = QJsonDocument::fromJson(project.sampleOffer().value_or(QByteArray())).object();
    auto *includes = new QWidget;
    nameScreenPart(*includes, QLatin1StringView("DLG-LIB-02.E3"), tr("Include"));
    auto *ticks = new QVBoxLayout(includes);
    ticks->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*ticks, 2);
    ticks->addWidget(boldLabel(tr("Include")));
    if (offer.value(QLatin1StringView("plates")).toBool())
        m_plates = include(*ticks, "includePlates", tr("Print plates"), tr("The plates and what is on them, ready to slice"));
    if (offer.value(QLatin1StringView("pinMap")).toBool())
        m_pinMap = include(*ticks, "includePinMap", tr("Pin map"), tr("The connections of the circuit and its board layouts"));
    if (!m_plates && !m_pinMap)
        ticks->addWidget(quietLabel(tr("The parts and their settings"), true));
    const auto linked = offer.value(QLatin1StringView("linked")).toArray();
    if (!linked.isEmpty()) { // S2
        QStringList names;
        for (const auto &one : linked)
            names << QFileInfo(one.toString()).fileName();
        auto *copied = quietLabel(tr("Linked files: %1 · A copy is included").arg(names.join(QStringLiteral(", "))), true);
        copied->setObjectName(QStringLiteral("linkedCopied"));
        copied->setWordWrap(true);
        ticks->addWidget(copied);
    }
    layout->addWidget(includes);

    m_preview = new QLabel; // E4
    nameScreenPart(*m_preview, QLatin1StringView("DLG-LIB-02.E4"), tr("Picture"));
    m_preview->setAlignment(Qt::AlignCenter);
    m_preview->setPixmap(QPixmap::fromImage(pictureOf().scaled(PICTURE / 2, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
    layout->addWidget(new QLabel(tr("Picture: the view as it is now")));
    layout->addWidget(m_preview);

    m_problem = new QLabel;
    m_problem->setObjectName(QStringLiteral("publishProblem"));
    m_problem->setTextFormat(Qt::PlainText);
    m_problem->setWordWrap(true);
    m_problem->hide();
    layout->addWidget(m_problem);

    auto *end = new QWidget;
    nameScreenPart(*end, QLatin1StringView("DLG-LIB-02.E5"), tr("Publish"));
    auto *buttons = new QHBoxLayout(end);
    buttons->setContentsMargins(0, 0, 0, 0);
    buttons->addStretch();
    m_cancel = new QPushButton;
    m_cancel->setObjectName(QStringLiteral("cancelSample"));
    connect(m_cancel, &QPushButton::clicked, this, &QDialog::reject);
    m_publish = new QPushButton;
    m_publish->setObjectName(QStringLiteral("publishSample"));
    m_publish->setDefault(true);
    connect(m_publish, &QPushButton::clicked, this, &SamplePublishDialog::publish);
    buttons->addWidget(m_cancel);
    buttons->addWidget(m_publish);
    layout->addWidget(end);

    connect(m_title, &QLineEdit::textChanged, this, &SamplePublishDialog::showState);
    connect(&project, &Project::changed, this, &SamplePublishDialog::showState);
    showState();
}

/** Asks to save first while the project has unsaved changes or no file, and enables Publish when it may go. */
void SamplePublishDialog::showState() {
    const bool unsaved = m_project.path().isEmpty() || m_project.saveState().unsaved;
    m_saveFirst->setVisible(unsaved);
    const bool titled = !m_title->text().trimmed().isEmpty();
    const bool publishing = isPublishing();
    m_publish->setText(publishing ? tr("Publishing…") : tr("Publish"));
    m_publish->setEnabled(!unsaved && titled && !m_project.isClosed() && !publishing);
    m_cancel->setText(publishing ? tr("Close") : tr("Cancel"));
    m_cancel->setToolTip(publishing ? tr("The sample is published all the same") : QString());
    m_publish->setToolTip(unsaved ? tr("Save the project first") : titled ? QString() : tr("Give the sample a title"));
}

/** The picture of the 3D view, or of the type when there is none to be had. */
QImage SamplePublishDialog::pictureOf() const {
    auto image = m_picture ? m_picture() : QImage();
    if (!image.isNull())
        return image;
    image = QImage(PICTURE, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    drawPicture(painter, QRectF(QPointF(0, 0), QSizeF(PICTURE)), pictureOfType(m_project.type()));
    return image;
}

/** Publishes on a thread beside the window, as a space folder may be on a slow drive (A-UI-1 K2). */
void SamplePublishDialog::publish() {
    const bool space = m_gallery->currentIndex() == 0;
    m_problem->hide();
    m_publishing.start({.file = m_project.path(),
                        .what = {{QStringLiteral("folder"), space ? m_settings.spaceFolder() : m_settings.memberFolder()},
                                 {QStringLiteral("space"), space},
                                 {QStringLiteral("who"), LibrarySpace::who()},
                                 {QStringLiteral("date"), QDate::currentDate().toString(Qt::ISODate)},
                                 {QStringLiteral("title"), m_title->text().trimmed()},
                                 {QStringLiteral("description"), m_description->toPlainText().trimmed()},
                                 {QStringLiteral("type"), m_project.type()},
                                 {QStringLiteral("plates"), m_plates && m_plates->isChecked()},
                                 {QStringLiteral("pinMap"), m_pinMap && m_pinMap->isChecked()}},
                        .picture = pictureOf()});
    showState();
}

SamplePublishDialog::Outcome SamplePublishDialog::write(const Publishing &publishing) {
    auto what = publishing.what;
    const QTemporaryDir folder;
    const auto picture = QDir(folder.path()).filePath(QStringLiteral("picture.png"));
    if (folder.isValid() && publishing.picture.scaled(PICTURE, Qt::KeepAspectRatio, Qt::SmoothTransformation).save(picture, "PNG"))
        what.insert(QStringLiteral("picture"), picture); // without one if it fails
    Outcome outcome;
    outcome.state = Project::publishSample(publishing.file, QJsonDocument(what).toJson(QJsonDocument::Compact), &outcome.reason).value_or(QString());
    return outcome;
}

/** Closes the dialog when the sample is written; a refusal is said here, or in a message when the dialog was closed meanwhile. */
void SamplePublishDialog::finish(const Outcome &outcome) {
    showState();
    if (!outcome.state.isEmpty()) {
        emit published(outcome.state);
        if (isVisible())
            accept();
        return;
    }
    const auto problem = tr("Can't publish: %1").arg(outcome.reason);
    m_problem->setText(problem);
    m_problem->show();
    if (isVisible())
        return;
    auto *message = new QMessageBox(QMessageBox::Warning, windowTitle(), problem, QMessageBox::Ok, parentWidget());
    message->setObjectName(QStringLiteral("sampleNotPublished"));
    message->setTextFormat(Qt::PlainText);
    message->setAttribute(Qt::WA_DeleteOnClose);
    message->open();
}
