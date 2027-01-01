#include "drawing_fields.h"

#include "drawing_picture.h"
#include "operation_panel_parts.h"
#include "parameters.h"
#include "project.h"
#include "stock_facts.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QEvent>
#include <QFileInfo>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** The name of a file in a sentence: a long one has no space to break at and would make the panel wider, so its middle is left out. */
QString nameInWords(const QString &file) {
    constexpr qsizetype MOST = 28, END = 12; // characters; the end has the extension
    return file.size() <= MOST ? file : file.first(MOST - END - 1) + u'…' + file.last(END);
}

} // namespace

DrawingFields::DrawingFields(Project &project, QObject *parent)
    : QObject(parent), m_project(project), m_choose(new QToolButton), m_clear(crossOf(tr("Take the drawing away"))), m_show(new QToolButton),
      m_report(new WrappedLabel), m_close(new QCheckBox(tr("Close gaps under 0.01 mm"))), m_width(new ValueField(project, u"length"_s)),
      m_picture(new DrawingPicture), m_reader([this](const DrawingRead &read) { take(read); }) {
    m_choose->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // a long file name ends in "…" instead of making the panel wider
    connect(m_choose, &QToolButton::clicked, this, [this] {
        if (const auto path = m_ask ? m_ask() : QString(); !path.isEmpty())
            read(path);
    });
    connect(m_clear, &QToolButton::clicked, this, [this] {
        reset();
        emit edited();
    });
    m_show->setText(tr("Show"));
    m_show->setCheckable(true);
    m_show->setToolTip(tr("Marks the open ends in a picture of the drawing and on the part"));
    m_report->installEventFilter(this);
    m_width->setLabel(tr("width of the drawing"));
    m_width->line()->setAccessibleName(tr("Width"));
    m_width->setToolTip(tr("How wide the whole drawing becomes; its height follows"));
    m_width->setMayBeEmpty(true);
    connect(m_show, &QToolButton::toggled, this, [this] {
        showRows();
        changed();
    });
    connect(m_close, &QCheckBox::toggled, this, [this] {
        showReport();
        changed();
    });
    connect(m_width, &ValueField::entered, this, &DrawingFields::entered);
    connect(m_width->line(), &QLineEdit::textEdited, this, &DrawingFields::changed);
}

void DrawingFields::addTo(QFormLayout &form) {
    m_form = &form;
    const auto add = [&](const QString &name, QWidget *field, QWidget *row) {
        auto *label = new QLabel(name);
        label->setBuddy(field);
        form.addRow(label, row);
        return row;
    };
    m_fileRow = add(tr("Drawing file"), m_choose, rowOf(m_choose, m_clear));
    m_widthRow = add(tr("Width"), m_width->line(), rowOf(m_width));
    m_reportRow = new QWidget;
    auto *parts = new QVBoxLayout(m_reportRow);
    parts->setContentsMargins(0, 0, 0, 0);
    parts->addWidget(rowOf(m_report, m_show));
    parts->addWidget(m_picture);
    parts->addWidget(m_close);
    form.addRow(m_reportRow);
    showReport();
}

void DrawingFields::show(bool shown) {
    m_shown = shown;
    showRows();
}

void DrawingFields::showRows() {
    if (!m_form)
        return;
    const bool has = m_shown && hasDrawing();
    const bool isOpen = !m_read["asDrawn"_L1]["open"_L1].toArray().isEmpty();
    m_form->setRowVisible(m_fileRow, m_shown);
    m_form->setRowVisible(m_widthRow, has);
    m_form->setRowVisible(m_reportRow, m_shown && !m_report->text().isEmpty());
    m_show->setVisible(has && isOpen);
    m_close->setVisible(has && isOpen);
    m_picture->setVisible(has && isOpen && m_show->isChecked());
    m_clear->setVisible(hasDrawing());
}

void DrawingFields::reset() { load({}, {}, false, {}); }

void DrawingFields::load(const QString &file, const QJsonObject &report, bool closeGaps, const QString &width) {
    m_reader.cancel();
    m_filling = true;
    m_reading.clear();
    m_problem.clear();
    m_kept.clear();
    m_file = file;
    m_read = report;
    m_show->setChecked(false);
    m_close->setChecked(closeGaps);
    m_width->setFormula(!width.isEmpty() || report.isEmpty() ? width : lengthWords(m_project, report["width"_L1].toDouble()));
    m_picture->setLines(report["lines"_L1].toArray());
    m_filling = false;
    showReport();
}

void DrawingFields::read(const QString &path) {
    reset();
    m_reading = QFileInfo(path).fileName();
    m_reader.read(path);
    showReport();
    emit edited();
}

void DrawingFields::take(const DrawingRead &read) {
    if (read.problem.isEmpty()) {
        load(read.name, read.report, false, {});
        m_kept = read.kept;
        const auto open = !read.report["asDrawn"_L1]["open"_L1].toArray().isEmpty();
        m_show->setChecked(open && read.report["asDrawn"_L1]["closed"_L1].toInt() == 0); // else there is nothing to see of it
    } else {
        m_reading.clear();
        m_problem = tr("%1: %2").arg(nameInWords(read.name), read.problem); // SCR-MODEL-14.S2
        showReport();
    }
    emit edited();
}

QString DrawingFields::report() const { return m_report->text(); }

QLabel &DrawingFields::reportLabel() const { return *m_report; }

bool DrawingFields::showsEnds() const { return m_shown && hasDrawing() && m_show->isChecked(); }

void DrawingFields::fitReport() {
    auto policy = m_report->sizePolicy();
    policy.setHeightForWidth(false); // the form shares its height wrongly among rows whose height follows from their width
    m_report->setSizePolicy(policy);
    m_report->setMinimumHeight(m_report->heightForWidth(m_report->width()));
}

bool DrawingFields::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_report && (event->type() == QEvent::Resize || event->type() == QEvent::FontChange))
        fitReport();
    return QObject::eventFilter(watched, event);
}

// trace: R-FEAT-027.C4, C11
void DrawingFields::showReport() {
    m_choose->setToolTip(m_file.isEmpty() ? tr("Choose an SVG or DXF file, or drop one on a face") : tr("%1: choose another SVG or DXF file, or drop one on a face").arg(m_file));
    m_choose->setText(m_file.isEmpty() ? tr("Choose…") : m_file);
    m_choose->setAccessibleName(m_file.isEmpty() ? tr("Choose a drawing file") : tr("Drawing file: %1").arg(m_file));
    QStringList words;
    if (!m_reading.isEmpty()) {
        words << tr("Reading %1…").arg(nameInWords(m_reading));
    } else if (hasDrawing()) {
        const auto ends = m_read[m_close->isChecked() ? "gapsClosed"_L1 : "asDrawn"_L1];
        const int closed = ends["closed"_L1].toInt(), open = int(ends["open"_L1].toArray().size());
        words << (closed == 1 ? tr("1 closed outline") : tr("%1 closed outlines").arg(closed));
        if (open > 0)
            words << tr("%1 open").arg(open);
        if (const int texts = m_read["texts"_L1].toInt(); texts > 0)
            words << (texts == 1 ? tr("1 text left out: turn it into paths first") : tr("%1 texts left out: turn them into paths first").arg(texts));
        QStringList unread;
        for (const auto &one : m_read["unread"_L1].toArray())
            unread << one.toString();
        if (!unread.isEmpty())
            words << tr("not read as drawn: %1").arg(unread.join(tr(", ")));
        if (!m_read["hasUnits"_L1].toBool())
            words << tr("the file names no unit: check the width");
    }
    m_report->showText(words.join(u" · "_s));
    fitReport();
    showRows();
}

void DrawingFields::changed() {
    if (!m_filling)
        emit edited();
}

void DrawingFields::addArguments(QJsonObject &args) const {
    args.insert("file"_L1, m_file);
    if (!m_kept.isEmpty())
        args.insert("drawing"_L1, m_kept);
    if (const auto width = m_width->liveFormula(); !width.isEmpty() && width != lengthWords(m_project, m_read["width"_L1].toDouble()))
        args.insert("width"_L1, width);
    if (m_close->isChecked())
        args.insert("closeGaps"_L1, true);
}

bool DrawingFields::enter() {
    if (!hasDrawing() || !m_width->isEdited() || m_width->enter())
        return true;
    m_width->line()->setFocus();
    return false;
}

void DrawingFields::focus() {
    if (!hasDrawing()) {
        m_choose->setFocus(Qt::OtherFocusReason);
        return;
    }
    m_width->line()->setFocus(Qt::OtherFocusReason);
    m_width->line()->selectAll();
}
