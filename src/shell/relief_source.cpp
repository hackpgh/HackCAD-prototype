#include "relief_source.h"

#include "interface_scale.h"
#include "project.h"
#include "stock_facts.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLocale>
#include <QPixmap>
#include <QPushButton>
#include <QToolButton>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr QSize SMALL{96, 66}; ///< DLG-CAM-05, the picture in the panel at 100 %.

} // namespace

ReliefSource::ReliefSource(Project &project, QObject *parent)
    : QObject(parent), m_project(project), m_choose(new QToolButton), m_fromModel(new QToolButton), m_clear(crossOf(tr("Take the picture away"))),
      m_small(new QLabel), m_words(new WrappedLabel), m_save(new QPushButton(tr("Save depth picture…"))),
      m_file([this](const DepthPicture &read) { take(read); }), m_reader(project, u"depths_of_model"_s, [this](const QJsonObject &answer) { takeModel(answer); }) {
    for (auto *button : {m_choose, m_fromModel})
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_choose->setText(tr("Choose image"));
    m_choose->setToolTip(tr("A PNG, JPEG or TIFF picture: the brighter a place is, the higher it stands. You can also drop one on the view."));
    m_fromModel->setText(tr("From a model"));
    m_fromModel->setToolTip(tr("How high a body of this project is, seen from one side"));
    m_fromModel->setCheckable(true);
    m_small->setAccessibleName(tr("The depth picture, bright is high"));
    m_words->setObjectName(u"reliefSourceWords"_s);
    m_words->keepAllLines();
    m_save->setObjectName(u"reliefSavePicture"_s);
    m_save->setToolTip(tr("Saves the heights as a PNG picture with 16 bits, for another relief or another program"));
    connect(m_choose, &QToolButton::clicked, this, [this] {
        if (const auto path = m_ask ? m_ask() : QString(); !path.isEmpty())
            read(path);
    });
    connect(m_fromModel, &QToolButton::clicked, this, [this](bool on) {
        reset();
        m_fromModel->setChecked(on);
        if (on)
            readModel();
        showRows();
        emit edited();
    });
    connect(m_clear, &QToolButton::clicked, this, [this] {
        reset();
        emit edited();
    });
    connect(m_save, &QPushButton::clicked, this, &ReliefSource::saveWanted);
    connect(&project, &Project::rebuildMoved, this, [this] {
        if (m_waits)
            readModel();
    });
}

void ReliefSource::addTo(QFormLayout &form, NamedParts &parts) {
    m_form = &form;
    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 6);
    row->addWidget(m_choose);
    row->addWidget(m_fromModel);
    form.addRow(buttons);
    parts.append({buttons, "DLG-CAM-05.E1"_L1});
    m_body = addChoice(form, u"reliefBody"_s, tr("Body"), tr("The body whose surface becomes the relief"), {});
    m_side = addChoice(form, u"reliefSide"_s, tr("Seen from"), tr("The side that is carved"),
                       {{tr("Above"), QJsonArray{0, 0, 1}},
                        {tr("Below"), QJsonArray{0, 0, -1}},
                        {tr("The front"), QJsonArray{0, -1, 0}},
                        {tr("The back"), QJsonArray{0, 1, 0}},
                        {tr("The left"), QJsonArray{-1, 0, 0}},
                        {tr("The right"), QJsonArray{1, 0, 0}}});
    mayBeNarrow(*m_body);
    for (auto *box : {m_body, m_side})
        connect(box, &QComboBox::currentIndexChanged, this, [this] {
            if (!m_filling && m_fromModel->isChecked())
                readModel();
        });
    m_pictureRow = new QWidget;
    auto *shown = new QHBoxLayout(m_pictureRow);
    shown->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*shown, 8);
    shown->addWidget(m_small, 0, Qt::AlignTop);
    shown->addWidget(m_words, 1);
    shown->addWidget(m_clear, 0, Qt::AlignTop);
    form.addRow(m_pictureRow);
    form.addRow(m_save);
    whenScaled(*m_small, [this] { showWords(); });
}

void ReliefSource::setBodies(const QList<std::pair<QString, QString>> &bodies, const QString &first) {
    const bool filling = std::exchange(m_filling, true);
    m_body->clear();
    for (const auto &[id, name] : bodies)
        m_body->addItem(name, id);
    m_body->setCurrentIndex(std::max(bodies.isEmpty() ? -1 : 0, m_body->findData(first)));
    m_filling = filling;
    m_fromModel->setEnabled(!bodies.isEmpty());
}

void ReliefSource::reset() {
    m_file.cancel();
    m_reader.cancel();
    m_waits = m_isStored = m_opensStored = false;
    m_picture = {};
    m_model.reset();
    m_coming.reset();
    m_problem.clear();
    m_reading.clear();
    m_fromModel->setChecked(false);
    showWords();
}

void ReliefSource::load(const QString &relief) {
    reset();
    m_opensStored = true;
    m_reading = tr("the picture");
    const auto found = m_project.query(u"depths_of_relief"_s, QJsonDocument(QJsonObject{{u"feature"_s, relief}}).toJson());
    const auto answer = QJsonDocument::fromJson(found.value_or(QByteArray())).object();
    m_picture.report = answer["report"_L1].toObject();
    m_picture.kept = answer["depths"_L1].toString();
    m_isStored = true;
    if (hasPicture())
        m_file.open(m_picture.kept); // for the small picture
    showWords();
}

void ReliefSource::read(const QString &path) {
    reset();
    m_reading = shortFileName(QFileInfo(path).fileName());
    m_file.read(path);
    showWords();
    emit edited();
}

// trace: R-CAM-032.C1
void ReliefSource::readModel() {
    m_file.cancel();
    m_picture = {};
    m_model.reset();
    m_problem.clear();
    m_isStored = false;
    m_reading = m_body->currentText();
    m_waits = !m_reader.read({{u"body"_s, m_body->currentData().toString()}, {u"direction"_s, m_side->currentData().toJsonArray()}});
    showWords();
    emit edited();
}

void ReliefSource::takeModel(const QJsonObject &answer) {
    m_problem = answer["problem"_L1].toString();
    const auto kept = answer["depths"_L1].toString();
    if (m_problem.isEmpty() && kept.isEmpty())
        m_problem = tr("HackCAD could not read the heights of this body.");
    if (m_problem.isEmpty()) {
        m_coming = Model{.width = answer["width"_L1].toDouble(),
                         .height = answer["height"_L1].toDouble(),
                         .range = answer["range"_L1].toDouble(),
                         .hidden = answer["hidden"_L1].toDouble(),
                         .spacing = answer["spacing"_L1].toDouble(),
                         .isCoarser = answer["coarser"_L1].toBool()};
        m_file.open(kept);
        return;
    }
    m_reading.clear();
    showWords();
    emit edited();
}

void ReliefSource::take(const DepthPicture &read) {
    m_reading.clear();
    if (std::exchange(m_opensStored, false)) {
        m_picture.thumbnail = read.thumbnail;
        showWords();
        return;
    }
    if (!read.problem.isEmpty()) { // DLG-CAM-05.S4
        m_problem = read.name.isEmpty() ? read.problem : tr("%1: %2").arg(shortFileName(read.name), read.problem);
    } else {
        m_picture = read;
        m_model = std::exchange(m_coming, std::nullopt);
        emit picked();
    }
    showWords();
    emit edited();
}

QLabel &ReliefSource::words() const { return *m_words; }

void ReliefSource::focus() {
    (m_fromModel->isChecked() ? static_cast<QWidget *>(m_body) : m_choose)->setFocus(Qt::OtherFocusReason);
}

void ReliefSource::showWords() {
    const QLocale locale;
    QStringList lines;
    const auto &report = m_picture.report;
    if (!m_reading.isEmpty() && !(m_isStored && hasPicture())) {
        lines << tr("Reading %1…").arg(m_reading);
    } else if (hasPicture()) {
        if (m_model)
            lines << tr("%1, seen from one side").arg(m_body->currentText());
        else
            lines << (m_isStored ? tr("The picture in the project") : shortFileName(m_picture.name));
        if (!m_model)
            lines << tr("%1 × %2 pixels").arg(locale.toString(report["across"_L1].toDouble(), 'f', 0), locale.toString(report["down"_L1].toDouble(), 'f', 0));
        else
            lines << tr("a height every %1").arg(lengthWords(m_project, m_model->spacing));
        if (const int levels = report["levels"_L1].toInt(); !m_model)
            lines << (levels > 256 ? tr("16-bit") : levels == 256 ? tr("8-bit") : tr("%1 levels").arg(levels));
        if (report["coloured"_L1].toBool()) // DLG-CAM-05.I2
            lines << tr("The colours were turned into grey.");
        if (report["seeThrough"_L1].toBool())
            lines << tr("See-through places count as black.");
    } else if (!m_fromModel->isChecked() && m_problem.isEmpty()) {
        lines << tr("Choose a grayscale picture, or use a model"); // DLG-CAM-05.S1
    }
    m_words->showText(lines.join(u'\n'));
    const auto size = scaled(SMALL);
    const auto ratio = m_small->devicePixelRatioF();
    auto shown = m_picture.thumbnail.isNull() ? QPixmap() : QPixmap::fromImage(m_picture.thumbnail.scaled(size * ratio, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    shown.setDevicePixelRatio(ratio);
    m_small->setPixmap(shown);
    m_small->setVisible(!shown.isNull());
    showRows();
}

void ReliefSource::showRows() {
    if (!m_form)
        return;
    for (auto *box : {m_body, m_side})
        m_form->setRowVisible(box, m_fromModel->isChecked());
    m_form->setRowVisible(m_pictureRow, !m_words->text().isEmpty());
    m_form->setRowVisible(m_save, hasPicture());
    m_clear->setVisible(hasPicture() && !m_isStored);
}
