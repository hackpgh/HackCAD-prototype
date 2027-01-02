#include "board_photo_dialog.h"

#include "cards.h"
#include "flow_layout.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "length_field.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "short_label.h"
#include "steady_scroll_area.h"
#include "stock_facts.h"
#include "theme.h"
#include "translations.h"

#include <hackcad/hc_library.h>

#include <QCheckBox>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include <array>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;

namespace {

constexpr double ZOOM = 1.4;
constexpr double USUAL_HOLE = 3.2; ///< In mm, for an M3 screw: what a click makes before somebody has drawn a hole.
constexpr int COLUMN = 300;

QLabel *newWords(const QString &name, WordsFrom from) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText); // names of files and texts of the core
    showsWordsFrom(*label, from);
    return label;
}

QVBoxLayout *newPart(QWidget &part) {
    auto *rows = new QVBoxLayout(&part);
    rows->setContentsMargins({});
    setScaledSpacing(*rows, 6);
    return rows;
}

QJsonObject tracedBoard(const QJsonObject &trace) {
    const char *answer = nullptr;
    if (hc_traced_board(QJsonDocument(trace).toJson(QJsonDocument::Compact).constData(), &answer) != HC_OK)
        return {{u"problem"_s, QString::fromUtf8(hc_last_error())}};
    return QJsonDocument::fromJson(answer).object();
}

} // namespace

BoardPhotoDialog::BoardPhotoDialog(Project &project, AskFile askFile, QWidget *parent)
    : QDialog(parent), m_project(project), m_askFile(std::move(askFile)), m_canvas(new PhotoCanvas), m_open(new QPushButton(tr("Open photo…"))),
      m_closer(new QPushButton(tr("Zoom in"))), m_farther(new QPushButton(tr("Zoom out"))), m_whole(new QPushButton(tr("Whole photo"))),
      m_use(new QPushButton(tr("Use these measurements"))), m_file(new ShortLabel(ShortLabel::Takes, Qt::ElideMiddle)), m_status(newWords(u"photoStatus"_s, WordsFrom::core)),
      m_traced(newWords(u"photoTraced"_s, WordsFrom::core)), m_tilted(newWords(u"photoTilted"_s, WordsFrom::core)), m_rulerLength(new QLineEdit),
      m_trueLength(new QLineEdit), m_keep(new QCheckBox(tr("Keep the photo in the project"))), m_content(new QWidget),
      m_reading(
          [](const Wanted &wanted, const JobToken &token) {
              return wanted.path.isEmpty() ? photo_file::decoded(QByteArray::fromBase64(wanted.kept), token.flag()) : photo_file::read(wanted.path, token.flag());
          },
          [](const Wanted &) { return true; }, [this](const Wanted &wanted, photo_file::Photo photo) { take(wanted, std::move(photo)); }) {
    nameScreenPart(*this, QLatin1StringView("DLG-ELEC-07"), tr("Board from a photo"));
    setWindowTitle(tr("Board from a photo"));
    auto *columns = new QHBoxLayout(m_content);
    columns->setContentsMargins({});
    setScaledSpacing(*columns, 16);
    columns->addWidget(makePhoto(), 1);
    columns->addWidget(makeColumn());

    auto *buttons = newFormRow();
    auto *cancel = new QPushButton(tr("Cancel"));
    buttons->addStretch(1);
    buttons->addWidget(cancel);
    buttons->addWidget(m_use);
    cancel->setAutoDefault(false);
    m_use->setObjectName(u"usePhoto"_s);
    m_use->setDefault(true);
    m_scroll = scroll_dialog::fill(*this, m_content, buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_use, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_open, &QPushButton::clicked, this, &BoardPhotoDialog::openPhoto);
    connect(m_closer, &QPushButton::clicked, m_canvas, [this] { m_canvas->zoom(ZOOM); });
    connect(m_farther, &QPushButton::clicked, m_canvas, [this] { m_canvas->zoom(1 / ZOOM); });
    connect(m_whole, &QPushButton::clicked, m_canvas, &PhotoCanvas::fit);
    connect(&m_tools, &QButtonGroup::idClicked, m_canvas, [this](int tool) { showTool(PhotoCanvas::Tool(tool)); });
    connect(m_canvas, &PhotoCanvas::edited, this, &BoardPhotoDialog::canvasEdited);
    for (auto *field : {m_rulerLength, m_trueLength})
        connect(field, &QLineEdit::textChanged, this, &BoardPhotoDialog::follow);
    follow();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

QSize BoardPhotoDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_use, 940); }

QWidget *BoardPhotoDialog::makePhoto() {
    auto *part = new QWidget;
    auto *rows = newPart(*part);
    nameScreenPart(*part, QLatin1StringView("DLG-ELEC-07.E5"), tr("Photo"));
    m_canvas->setAccessibleName(tr("Photo of the board"));
    rows->addWidget(m_canvas, 1);
    auto *buttons = new QWidget; // go on in a second line in a small window
    auto *row = new FlowLayout(buttons);
    m_open->setObjectName(u"openPhoto"_s);
    m_open->setToolTip(tr("Opens a photo that you took of the board (%1)").arg(photo_file::endings()));
    m_farther->setObjectName(u"photoFarther"_s);
    m_closer->setObjectName(u"photoCloser"_s);
    m_whole->setObjectName(u"photoWhole"_s);
    for (auto *button : {m_open, m_farther, m_closer, m_whole}) {
        button->setAutoDefault(false);
        row->addWidget(button);
    }
    rows->addWidget(buttons);
    rows->addWidget(m_file);
    m_file->setObjectName(u"photoName"_s);
    showsWordsFrom(*m_file, WordsFrom::data);
    m_file->showText(QString(QChar::Nbsp)); // its line is there from the start, so that a name does not change the size of the dialog
    auto keepsItsLine = m_file->sizePolicy();
    keepsItsLine.setRetainSizeWhenHidden(true);
    m_file->setSizePolicy(keepsItsLine);
    m_file->hide();
    return part;
}

QWidget *BoardPhotoDialog::makeColumn() {
    auto *column = new QWidget;
    setScaledFixedWidth(*column, COLUMN);
    auto *parts = newPart(*column);
    setScaledSpacing(*parts, 14);

    auto *ruler = new QWidget;
    nameScreenPart(*ruler, QLatin1StringView("DLG-ELEC-07.E6"), tr("Ruler line"));
    auto *rulerRows = newPart(*ruler);
    const auto addTool = [this](PhotoCanvas::Tool tool, const QString &name, const QString &words, const QString &tip, QBoxLayout &to) {
        auto *button = new QPushButton(words);
        button->setObjectName(name);
        button->setCheckable(true);
        button->setAutoDefault(false);
        button->setProperty("tip", tip);
        button->setToolTip(tip);
        m_tools.addButton(button, int(tool));
        to.addWidget(button);
    };
    const auto addLength = [](QLineEdit &field, const QString &name, const QString &words, QLayout &to) {
        auto *row = newFormRow();
        auto *label = new QLabel(words);
        label->setBuddy(&field);
        field.setObjectName(name);
        field.setAccessibleName(words);
        setScaledFixedWidth(field, 110);
        row->addWidget(label);
        row->addStretch(1);
        row->addWidget(&field);
        static_cast<QBoxLayout &>(to).addLayout(row);
    };
    addTool(PhotoCanvas::Tool::Ruler, u"traceRuler"_s, tr("Ruler line"), tr("Drag from one mark of the ruler to another, as far apart as you can"), *rulerRows);
    addLength(*m_rulerLength, u"rulerLength"_s, tr("Length on the ruler"), *rulerRows);
    m_rulerLength->setText(usesMillimetres(m_project) ? u"100 mm"_s : u"4 in"_s);
    parts->addWidget(ruler);

    auto *tools = new QWidget;
    nameScreenPart(*tools, QLatin1StringView("DLG-ELEC-07.E7"), tr("Trace"));
    auto *toolRows = newPart(*tools);
    auto *row = newFormRow();
    addTool(PhotoCanvas::Tool::Outline, u"traceOutline"_s, tr("Outline"), tr("Click the four corners of the board"), *row);
    addTool(PhotoCanvas::Tool::Hole, u"traceHole"_s, tr("Hole"), tr("Drag from the middle of a hole to its rim"), *row);
    addTool(PhotoCanvas::Tool::Port, u"tracePort"_s, tr("Port"), tr("Drag a box around a port, such as USB"), *row);
    toolRows->addLayout(row);
    toolRows->addWidget(m_status);
    parts->addWidget(tools);

    auto *size = new QWidget;
    nameScreenPart(*size, QLatin1StringView("DLG-ELEC-07.E8"), tr("True size"));
    auto *sizeRows = newPart(*size);
    sizeRows->addWidget(m_traced);
    addLength(*m_trueLength, u"trueLength"_s, tr("True size"), *sizeRows);
    m_trueLength->setToolTip(tr("Measure the board itself from left to right, as it lies on the photo"));
    colourWords(*m_tilted, checkColour(palette()));
    m_tilted->setText(tr("The photo may be tilted. Check the ruler line."));
    sizeRows->addWidget(m_tilted);
    parts->addWidget(size);

    m_keep->setObjectName(u"keepPhoto"_s);
    auto *about = quietLabel(tr("It is stored without the place, the date and the camera, which are in most photos."), true);
    about->setWordWrap(true);
    m_keep->setAccessibleDescription(about->text());
    auto *keep = newPart(*new QWidget(column));
    keep->addWidget(m_keep);
    keep->addWidget(about);
    parts->addWidget(keep->parentWidget());
    parts->addStretch(1);
    return column;
}

// The photo ----------------------------------------------------------------------------------------------------------------------------

void BoardPhotoDialog::openPhoto() {
    if (const auto path = m_askFile(); !path.isEmpty()) {
        m_file->showText(QFileInfo(path).fileName());
        m_file->show();
        start({.path = path, .kept = {}, .trace = {}});
    }
}

void BoardPhotoDialog::showAgain(const QJsonObject &photo, bool isKept) {
    m_keep->setChecked(isKept);
    if (const auto image = photo["image"_L1].toString(); !image.isEmpty())
        start({.path = {}, .kept = image.toLatin1(), .trace = photo["trace"_L1].toObject()});
}

void BoardPhotoDialog::start(Wanted wanted) {
    m_problem.clear();
    m_reading.start(std::move(wanted));
    follow();
}

void BoardPhotoDialog::take(const Wanted &wanted, photo_file::Photo photo) {
    m_problem = photo.problem;
    if (!m_problem.isEmpty()) {
        m_file->hide(); // the photo before it, if any, stays with its trace
        follow();
        return;
    }
    m_kept = photo.kept;
    m_canvas->setPhoto(photo.image);
    m_canvas->setTrace(wanted.trace);
    const auto show = [this](QLineEdit &field, double length) {
        if (length > 0)
            field.setText(exactLength(m_project, length));
    };
    show(*m_rulerLength, wanted.trace["ruler"_L1]["length"_L1].toDouble());
    m_trueLength->clear();
    show(*m_trueLength, wanted.trace["trueLength"_L1].toDouble());
    m_hadRuler = m_canvas->hasRuler();
    showTool(!m_hadRuler ? PhotoCanvas::Tool::Ruler : m_canvas->corners() < 4 ? PhotoCanvas::Tool::Outline : PhotoCanvas::Tool::Hole);
    follow();
    m_canvas->setFocus();
}

// trace: R-ELEC-039.C6
QJsonObject BoardPhotoDialog::photo() const {
    return m_kept.isEmpty() ? QJsonObject() : QJsonObject{{u"image"_s, QString::fromLatin1(m_kept)}, {u"trace"_s, trace()}};
}

bool BoardPhotoDialog::keepsPhoto() const { return m_keep->isChecked(); }

// The trace ----------------------------------------------------------------------------------------------------------------------------

void BoardPhotoDialog::showTool(PhotoCanvas::Tool tool) {
    m_tools.button(int(tool))->setChecked(true);
    m_canvas->setTool(tool);
}

/** After the ruler comes the outline, without a click on its button; and the ruler again when its line was taken away. */
void BoardPhotoDialog::canvasEdited() {
    if (const bool hasRuler = m_canvas->hasRuler(); hasRuler != m_hadRuler) {
        m_hadRuler = hasRuler;
        showTool(hasRuler ? PhotoCanvas::Tool::Outline : PhotoCanvas::Tool::Ruler);
    }
    follow();
}

std::optional<double> BoardPhotoDialog::lengthIn(QLineEdit &field) const {
    const auto text = field.text().trimmed();
    const auto length = text.isEmpty() ? std::nullopt : m_project.readLength(text);
    const bool isLength = length && *length > 0;
    markField(field, !text.isEmpty() && !isLength);
    return isLength ? length : std::nullopt;
}

QJsonObject BoardPhotoDialog::trace() const {
    auto trace = m_canvas->trace();
    if (const auto length = lengthIn(*m_rulerLength); length && m_canvas->hasRuler()) {
        auto ruler = trace["ruler"_L1].toObject();
        ruler.insert(u"length"_s, *length);
        trace.insert(u"ruler"_s, ruler);
    }
    if (const auto length = lengthIn(*m_trueLength))
        trace.insert(u"trueLength"_s, *length);
    return trace;
}

QString BoardPhotoDialog::nextWords(const QString &missing) const {
    if (missing == "ruler"_L1)
        return tr("Mark the ruler first. Drag from one of its marks to another, as far apart as you can.");
    if (missing == "rulerLength"_L1)
        return tr("Type how long the line is on the ruler.");
    if (missing == "corners"_L1)
        return tr("Click the four corners of the board: %1 of 4.").arg(m_canvas->corners());
    return tr("Mark the holes and the ports. Drag a mark to move it, and zoom in to be exact.");
}

/** What the board comes to, in one sentence. */
QString BoardPhotoDialog::boardWords() const {
    return tr("The board is %1 × %2.").arg(exactLength(m_project, m_board["length"_L1].toDouble()), exactLength(m_project, m_board["width"_L1].toDouble())) + u' ' +
           (m_canvas->holes() == 1 ? tr("1 hole") : tr("%n holes", nullptr, m_canvas->holes())) + u", "_s +
           (m_canvas->ports() == 1 ? tr("1 port") : tr("%n ports", nullptr, m_canvas->ports()));
}

/** All that is said and can be pressed, after each change. */
void BoardPhotoDialog::follow() {
    const bool hasPhoto = m_canvas->hasPhoto(), isReading = m_reading.isRunning();
    const auto answer = tracedBoard(trace());
    const auto missing = answer["missing"_L1].toString(), problem = answer["problem"_L1].toString();
    const double scale = answer["scale"_L1].toDouble();
    const bool isTraced = answer.contains("traced"_L1);
    m_board = isReading ? QJsonObject() : answer["board"_L1].toObject();
    if (scale > 0)
        m_canvas->setUsualHole(USUAL_HOLE / scale);

    QPolygonF outline;
    for (const auto &corner : answer["outline"_L1].toArray())
        outline.append(QPointF(corner["x"_L1].toDouble(), corner["y"_L1].toDouble()));
    const auto traced = isTraced ? exactLength(m_project, answer["traced"_L1].toDouble()) : QString();
    m_canvas->showMeasures(m_rulerLength->text().trimmed(), outline, traced);

    m_tools.button(int(PhotoCanvas::Tool::Ruler))->setEnabled(hasPhoto);
    for (const auto tool : {PhotoCanvas::Tool::Outline, PhotoCanvas::Tool::Hole, PhotoCanvas::Tool::Port}) { // S2
        auto *button = m_tools.button(int(tool));
        button->setEnabled(hasPhoto && m_canvas->hasRuler());
        button->setToolTip(button->isEnabled() ? button->property("tip").toString() : tr("Mark the ruler first."));
    }
    for (auto *button : {m_closer, m_farther, m_whole})
        button->setEnabled(hasPhoto);
    m_canvas->setEnabled(!isReading);

    const auto wrong = !m_problem.isEmpty() ? m_problem : hasPhoto ? problem : QString();
    m_status->setText(isReading ? tr("Opening the photo…") : !wrong.isEmpty() ? wrong : !hasPhoto ? tr("Open a photo first.") : !m_board.isEmpty() ? boardWords() : nextWords(missing));
    colourWords(*m_status, wrong.isEmpty() || isReading ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    m_traced->setText(isTraced ? tr("You traced %1. Type the real length.").arg(traced) : tr("After the trace, type the real length of the board here."));
    m_trueLength->setEnabled(isTraced);
    m_tilted->setVisible(answer["tilted"_L1].toBool()); // S3
    m_use->setEnabled(!m_board.isEmpty());
    m_use->setToolTip(m_board.isEmpty() ? m_status->text() : QString());
    m_keep->setEnabled(hasPhoto);
}
