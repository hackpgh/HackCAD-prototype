#include "board_import_panel.h"

#include "drawing_file.h"
#include "drawing_picture.h"
#include "length_field.h"
#include "machine_library.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "cards.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileInfo>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr double THICKNESS = 1.6, COPPER = 0.035;  ///< In mm, of the usual board (R-CAM-035 C10).
constexpr qint64 LARGEST = 10LL * 1024 * 1024;     ///< Bytes of a file; the core takes no larger one.

WrappedLabel *sentence(const QString &name, WordsFrom from) {
    auto *label = new WrappedLabel;
    label->keepAllLines();
    label->setObjectName(name);
    label->setTextFormat(Qt::PlainText);
    showsWordsFrom(*label, from);
    return label;
}

} // namespace

BoardImportPanel::BoardImportPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_units(new QComboBox), m_machine(new QComboBox), m_isFromBelow(new QCheckBox(tr("The bottom is drawn as seen from below"))),
      m_thickness(new LengthField(project)), m_copper(new LengthField(project)), m_empty(quietLabel(tr("Choose the board outline, and the copper of one side or of both."))),
      m_found(sentence(u"boardFound"_s, WordsFrom::core)), m_notes(sentence(u"boardNotes"_s, WordsFrom::core)), m_problem(sentence(u"boardProblem"_s, WordsFrom::core)), m_picture(new DrawingPicture), m_side(quietLabel({}, true)) {
    auto *layout = panelLayout(*this);
    layout->addWidget(headingOf(tr("Import copper layers")));
    m_empty->setObjectName(u"boardEmpty"_s);
    m_empty->setWordWrap(true);
    layout->addWidget(m_empty);
    auto *fields = new QWidget;
    nameScreenPart(*fields, "DLG-CAM-07.E1"_L1, tr("Files of the board"));
    m_form = formOf(*fields);
    m_layers.reserve(4);
    addLayer(*m_form, u"top"_s, tr("Top copper"), tr("The traces, pads and copper areas of the upper side, as SVG or DXF."));
    const auto tip = tr("The file has nothing but closed lines. They can be traces that are milled free as they are drawn, or the edges of copper that the file does not fill. Compare the picture below with your board.");
    const QList<std::pair<QString, QString>> meanings{{tr("Traces"), u"traces"_s}, {tr("Edges of copper"), u"edges"_s}};
    addLines(*m_form, tr("Lines of the top"), tip, meanings);
    addLayer(*m_form, u"bottom"_s, tr("Bottom copper"), tr("The traces, pads and copper areas of the lower side, as SVG or DXF."));
    addLines(*m_form, tr("Lines of the bottom"), tip, meanings);
    addLayer(*m_form, u"holes"_s, tr("Holes"), tr("A circle for each hole that is drilled, as SVG or DXF."));
    addLines(*m_form, tr("Size of the holes"), tr("The file draws the holes as rings. A hole can be as wide as the inside of its ring, the middle of the line or the outside. Compare the sizes below with your parts."),
             {{tr("Inside the line"), u"inside"_s}, {tr("Middle of the line"), u"middle"_s}, {tr("Outside the line"), u"outside"_s}});
    addLayer(*m_form, u"outline"_s, tr("Board outline"), tr("The closed line around the board, as SVG or DXF."));

    m_isFromBelow->setObjectName(u"boardFromBelow"_s);
    m_isFromBelow->setToolTip(tr("Most programs draw the bottom as if you looked through the board from above. Turn this on when writing on the bottom reads the right way round in the file."));
    m_form->addRow(m_isFromBelow);
    m_units->setObjectName(u"boardUnits"_s);
    for (const auto &[name, id] : {std::pair{tr("Choose the unit"), QString()}, {tr("Millimetres"), u"mm"_s}, {tr("Inches"), u"in"_s}, {tr("Pixels (96 per inch)"), u"px"_s}})
        m_units->addItem(name, id);
    m_units->setToolTip(tr("The files do not say in which unit they are drawn. Compare the size below with your board."));
    m_form->addRow(tr("Unit of the files"), m_units);
    m_thickness->setObjectName(u"boardThickness"_s);
    m_thickness->explain(tr("How thick the whole board is. Measure yours: the holes and the outline go through it."));
    m_form->addRow(tr("Thickness"), m_thickness);
    m_copper->setObjectName(u"boardCopper"_s);
    m_copper->showExactly(1);
    m_copper->explain(tr("How thick the copper on the board is. 0.035 mm is usual, sold as 1 oz."));
    m_form->addRow(tr("Copper"), m_copper);
    m_machine->setObjectName(u"boardMachine"_s);
    showsWordsFrom(*m_machine, WordsFrom::data);
    mayBeNarrow(*m_machine);
    m_form->addRow(tr("Machine"), m_machine);
    m_found->setAccessibleName(tr("What the files hold"));
    m_form->addRow(m_found);
    m_picture->setObjectName(u"boardPicture"_s);
    m_form->addRow(m_picture);
    m_form->setRowVisible(m_picture, false);
    m_side->setObjectName(u"boardSide"_s);
    m_side->setWordWrap(true);
    m_form->addRow(m_side);
    m_form->setRowVisible(m_side, false);
    // trace: R-CAM-035.C15, DLG-CAM-07.E6
    auto *safety = quietLabel(tr("Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off."), true);
    safety->setWordWrap(true);
    safety->setObjectName("DLG-CAM-07.E6"_L1);
    m_form->addRow(safety);
    addScrolled(*layout, fields);

    m_foot = addFoot(*layout);
    m_foot->addRow(m_problem);
    m_foot->addRow(m_notes);
    const auto buttons = addOkCancel(*layout, "board"_L1);
    buttons.ok->setText(tr("Make the job"));
    buttons.ok->setToolTip(tr("Puts the board into the project and plans the isolation, the holes and the outline in their order."));
    attachStatus(*this, *m_foot, *m_problem, m_notes, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, [this] {
        for (auto *field : {m_thickness, m_copper})
            field->read(); // what is typed counts, though the field still has the keys
        if (isAcceptable())
            emit accepted();
    });
    connect(buttons.cancel, &QPushButton::clicked, this, &BoardImportPanel::cancelled);
    connect(m_units, &QComboBox::activated, this, &BoardImportPanel::change);
    connect(m_isFromBelow, &QCheckBox::clicked, this, &BoardImportPanel::change);
    // OK stays as it is: it may be on its way down while the field gives its number.
    for (auto *field : {m_thickness, m_copper})
        connect(field, &LengthField::lengthChanged, this, &BoardImportPanel::edited);
}

void BoardImportPanel::addLayer(QFormLayout &form, const QString &id, const QString &label, const QString &tip) {
    auto *button = new QToolButton;
    button->setObjectName(u"boardFile-"_s + id);
    button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // a long file name ends in "…"
    showsWordsFrom(*button, WordsFrom::data);
    auto *clear = crossOf(tr("Leave this layer out"));
    clear->setObjectName(u"boardClear-"_s + id);
    m_layers.push_back({.id = id, .file = {}, .text = {}, .tip = tip, .choose = button, .clear = clear});
    auto &layer = m_layers.back();
    connect(button, &QToolButton::clicked, this, [this, &layer] { choose(layer); });
    connect(clear, &QToolButton::clicked, this, [this, &layer] {
        forget(layer);
        change();
    });
    auto *name = new QLabel(label);
    name->setBuddy(button);
    form.addRow(name, rowOf(button, clear));
}

// trace: R-CAM-035.C16, R-CAM-036.C16, DLG-CAM-07.E1
void BoardImportPanel::addLines(QFormLayout &form, const QString &label, const QString &tip, const QList<std::pair<QString, QString>> &choices) {
    auto &layer = m_layers.back();
    layer.lines = new QComboBox;
    layer.lines->setObjectName(u"boardLines-"_s + layer.id);
    mayBeNarrow(*layer.lines);
    layer.lines->addItem(tr("Choose…"), QString());
    for (const auto &[words, id] : choices)
        layer.lines->addItem(words, id);
    layer.lines->setToolTip(tip);
    connect(layer.lines, &QComboBox::activated, this, [this, &layer] {
        layer.answer = layer.lines->currentData().toString();
        change();
    });
    form.addRow(label, layer.lines);
    form.setRowVisible(layer.lines, false);
}

void BoardImportPanel::begin(const QList<CamMachine> &machines, const QString &machine) {
    const QScopedValueRollback filling(m_isFilling, true);
    for (auto &layer : m_layers)
        forget(layer);
    m_unreadable.clear();
    m_units->setCurrentIndex(0);
    m_isFromBelow->setChecked(false);
    m_thickness->setLength(THICKNESS);
    m_copper->setLength(COPPER);
    m_machines = machines;
    m_machine->clear();
    for (const auto &one : machines)
        m_machine->addItem(one.isReady ? one.name : tr("%1 · Not ready: %2").arg(one.name, one.shortly), one.id);
    const auto ready = std::ranges::find_if(machines, &CamMachine::isReady);
    const int known = m_machine->findData(machine);
    m_machine->setCurrentIndex(known >= 0 ? known : ready == machines.end() ? 0 : int(ready - machines.begin()));
    m_found->clear();
    refuse({});
    warn({});
    showLayers();
}

const BoardImportPanel::Layer *BoardImportPanel::layerOf(const QString &id) const {
    const auto found = std::ranges::find(m_layers, id, &Layer::id);
    return found == m_layers.end() ? nullptr : &*found;
}

void BoardImportPanel::forget(Layer &layer) {
    layer.file.clear();
    layer.text.clear();
    layer.answer.clear();
    layer.isWithoutUnit = layer.isAmbiguous = false;
}

void BoardImportPanel::choose(Layer &layer) {
    const auto path = m_askFile ? m_askFile() : QString();
    if (path.isEmpty())
        return;
    const auto name = QFileInfo(path).fileName();
    QFile file(path);
    if (!DrawingFile::canRead(path))
        m_unreadable = tr("%1 is neither an SVG nor a DXF file. Export the layer as one of them.").arg(name);
    else if (!file.open(QIODevice::ReadOnly))
        m_unreadable = tr("%1 cannot be read: %2").arg(name, file.errorString());
    else if (file.size() > LARGEST)
        m_unreadable = tr("%1 is larger than 10 MB. Export only this layer.").arg(name);
    else {
        m_unreadable.clear();
        if (layer.file != name)
            layer.answer.clear(); // it was about another file
        layer.file = name;
        layer.text = QString::fromLatin1(file.readAll()); // the core reads the bytes itself
        layer.isWithoutUnit = layer.isAmbiguous = false;
    }
    change();
}

void BoardImportPanel::change() {
    if (m_isFilling)
        return;
    showLayers();
    emit edited();
}

void BoardImportPanel::showLayers() {
    bool isWithoutUnit = false, hasFile = false;
    for (const auto &layer : m_layers) {
        const bool isThere = !layer.file.isEmpty();
        const auto words = isThere ? layer.file : tr("Choose a file…");
        layer.choose->setText(words);
        layer.choose->setAccessibleName(words);
        layer.choose->setToolTip(words.toHtmlEscaped() + u"<br>"_s + layer.tip); // all of the words where they have no room
        layer.clear->setVisible(isThere);
        isWithoutUnit = isWithoutUnit || layer.isWithoutUnit;
        hasFile = hasFile || isThere;
        if (layer.lines)
            m_form->setRowVisible(layer.lines, isThere && layer.isAmbiguous);
    }
    m_empty->setVisible(!hasFile);
    m_form->setRowVisible(m_units, isWithoutUnit);
    m_form->setRowVisible(m_isFromBelow, !layerOf(u"bottom"_s)->file.isEmpty());
    if (!m_unreadable.isEmpty())
        refuse(m_unreadable);
    if (!hasFile || !m_unreadable.isEmpty()) {
        m_found->clear();
        m_form->setRowVisible(m_picture, false);
        m_form->setRowVisible(m_side, false);
    }
    m_form->setRowVisible(m_found, !m_found->text().isEmpty());
    setAcceptable(false); // until the core has read them
}

QJsonObject BoardImportPanel::question() const {
    QJsonObject args{{u"thickness"_s, m_thickness->length()}, {u"copper"_s, m_copper->length()}, {u"bottomFromBelow"_s, m_isFromBelow->isChecked()}};
    const auto unit = m_units->currentData().toString();
    for (const auto &layer : m_layers) {
        if (layer.file.isEmpty())
            continue;
        QJsonObject file{{u"name"_s, layer.file}, {u"text"_s, layer.text}};
        if (layer.isWithoutUnit && !unit.isEmpty())
            file.insert(u"unit"_s, unit);
        if (!layer.answer.isEmpty())
            file.insert(u"lines"_s, layer.answer);
        args.insert(layer.id, file);
    }
    return {{u"args"_s, args}};
}

// trace: R-CAM-035.C16, R-CAM-036.C16, R-CAM-036.C17, DLG-CAM-07.E1
void BoardImportPanel::showLines(const QJsonObject &read) {
    const auto problem = read["problem"_L1].toObject();
    for (auto &layer : m_layers) {
        if (!layer.lines)
            continue;
        QString taken;
        const bool isAsked = problem["needsLines"_L1].toBool() && problem["layer"_L1].toString() == layer.id;
        for (const auto &note : read["notes"_L1].toArray())
            if (note["layer"_L1].toString() == layer.id && note["lines"_L1].isString())
                taken = note["lines"_L1].toString();
        if (isAsked || !taken.isEmpty() || problem.isEmpty())
            layer.isAmbiguous = isAsked || !taken.isEmpty(); // another problem says nothing about these lines
        const auto shown = layer.answer.isEmpty() ? taken : layer.answer;
        layer.lines->setCurrentIndex(std::max(0, layer.lines->findData(shown)));
        m_form->setRowVisible(layer.lines, layer.isAmbiguous && !layer.file.isEmpty());
    }
}

// trace: R-CAM-035.C2, DLG-CAM-07.E3
void BoardImportPanel::showRead(const QJsonObject &read) {
    if (!m_unreadable.isEmpty())
        return;
    const auto problem = read["problem"_L1].toObject();
    if (problem["needsUnit"_L1].toBool()) {
        for (auto &layer : m_layers)
            if (layer.id == problem["layer"_L1].toString() && !layer.isWithoutUnit) {
                layer.isWithoutUnit = true;
                showLayers();
                if (!m_units->currentData().toString().isEmpty()) {
                    emit edited(); // the unit of the other files is that of this one
                    return;
                }
            }
    }
    showLines(read);
    const bool hasFile = std::ranges::any_of(m_layers, [](const Layer &layer) { return !layer.file.isEmpty(); });
    refuse(hasFile ? problem["text"_L1].toString() : QString());
    QStringList found, notes;
    if (problem.isEmpty()) {
        found << read["size"_L1].toString() << read["copper"_L1].toString();
        QStringList holes;
        for (const auto &one : read["holes"_L1].toArray())
            holes << one["text"_L1].toString();
        if (!holes.isEmpty())
            found << tr("Holes: %1").arg(holes.join(tr(", ")));
        for (const auto &note : read["notes"_L1].toArray())
            notes << note["text"_L1].toString();
    }
    m_found->showText(found.join(u'\n'));
    m_form->setRowVisible(m_found, !found.isEmpty());
    // trace: R-CAM-035.C13, DLG-CAM-07.E5
    const auto lines = read["lines"_L1].toArray();
    m_picture->setLines(lines);
    const auto seen = read["side"_L1].toString() == "bottom"_L1 ? tr("Bottom copper, seen from above through the board") : tr("Top copper, seen from above");
    m_picture->setAccessibleName(seen);
    m_side->setText(seen);
    m_form->setRowVisible(m_picture, !lines.isEmpty());
    m_form->setRowVisible(m_side, !lines.isEmpty());
    warn(notes.join(u'\n'));
    setAcceptable(problem.isEmpty() && !read.isEmpty() && m_machine->currentIndex() >= 0);
}

QJsonObject BoardImportPanel::arguments(const QJsonArray &bits) const {
    auto args = question()["args"_L1].toObject();
    const auto known = std::ranges::find(m_machines, m_machine->currentData().toString(), &CamMachine::id);
    if (known == m_machines.end())
        return args;
    QJsonObject job{{u"machine"_s, QJsonObject{{u"id"_s, known->id}, {u"name"_s, known->name}}}, {u"bits"_s, bits}};
    const auto travel = known->read["travel"_L1];
    if (travel["x"_L1].isDouble() && travel["y"_L1].isDouble())
        job.insert(u"travel"_s, QJsonObject{{u"x"_s, travel["x"_L1]}, {u"y"_s, travel["y"_L1]}});
    args.insert(u"job"_s, job);
    return args;
}
