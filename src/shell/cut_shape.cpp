#include "cut_shape.h"

#include "bit_words.h"
#include "cards.h"
#include "focus_tip.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "region_pick.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "theme.h"
#include "translations.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>

#include <algorithm>
#include <cmath>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int USUAL_ROWS = 40; ///< The stepover that the core takes when none is set, in percent (R-CAM-010 C2).
constexpr double USUAL_BELOW = 0.5; ///< How far a drill goes below the blank when nobody typed it, in mm (R-CAM-009 C9).
constexpr int MOST_LAYERS = 100;

/** Whether the bit may go through the blank at a hole. */
bool goesThrough(const QString &type) { return QStringList{u"drill"_s, u"peck_drill"_s, u"bore"_s, u"tap"_s}.contains(type); }
/** Whether the bit clears an area in rows. */
bool hasRows(const QString &type) { return type == "pocket"_L1 || type == "face"_L1; }

QLabel *wrapped(const QString &name) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    return label;
}

} // namespace

// trace: SCR-CAM-02.I1
QJsonArray geometryOf(const Project &project, const std::vector<render::Item> &selected, const QString &body, const QString &type, QString &why) {
    QJsonArray geometry;
    for (const auto &item : selected) {
        if (item.kind != render::Kind::face) {
            const auto *kind = cutKind(type);
            why = CutShape::tr("Select a face: %1. Edges and whole parts cannot be taken here.").arg(kind ? kind->pick : QString());
            return {};
        }
        if (QString::fromStdString(item.body) != body) {
            why = CutShape::tr("This face belongs to another part than the one that this job cuts.");
            return {};
        }
        const auto named = nameOfFace(project, item, &why);
        if (!named["face"_L1].isObject()) {
            if (const auto problem = named["problem"_L1].toString(); !problem.isEmpty())
                why = problem;
            return {};
        }
        geometry << QJsonObject{{u"face"_s, named["face"_L1]}};
    }
    if (geometry.isEmpty())
        why = CutShape::tr("Nothing is selected. Click a face of the part in the view first.");
    return geometry;
}

CutShape::CutShape(Project &project, QObject &panel)
    : QObject(&panel), m_project(project), m_shape(wrapped(u"cutShape"_s)), m_path(wrapped(u"cutPath"_s)), m_reach(wrapped({})),
      m_wrongDrill(wrapped(u"cutDifference"_s)), m_use(new SentenceButton),
      m_smaller(new SentenceButton), m_sides(new QComboBox), m_rows(new QSpinBox), m_layers(new QSpinBox), m_count(new QSpinBox),
      m_hasTabs(new QCheckBox(tr("Tabs"))), m_isAccepted(new QCheckBox(tr("Use this drill all the same"))), m_below(new LengthField(project)), m_width(new LengthField(project)),
      m_height(new LengthField(project)) {}

void CutShape::addShape(QFormLayout &form) {
    m_form = &form;
    m_shape->setAccessibleName(tr("What this cuts"));
    form.addRow(m_shape);
    m_use->setObjectName(u"cutUseSelection"_s);
    m_use->setText(tr("Use selection"));
    form.addRow(m_use);
    connect(m_use, &QPushButton::clicked, this, &CutShape::selectionWanted);
    m_sides->setObjectName(u"cutSide"_s);
    for (const auto &[id, name] : {std::pair{u"outside"_s, tr("Outside")}, {u"inside"_s, tr("Inside")}, {u"on"_s, tr("On the line")}})
        m_sides->addItem(name, id);
    m_sides->setToolTip(tr("On which side of the line the bit runs. Outside keeps the size of a part, inside that of an opening."));
    form.addRow(tr("Side"), m_sides);
    connect(m_sides, &QComboBox::activated, this, [this] {
        m_side = m_sides->currentData().toString();
        emit edited();
    });
}

void CutShape::addWay(QFormLayout &form) {
    m_rows->setObjectName(u"cutStepover"_s);
    m_rows->setAccessibleName(tr("Stepover"));
    m_rows->setRange(5, 90);
    m_rows->setSuffix(tr(" %"));
    m_rows->setKeyboardTracking(false);
    m_rows->setToolTip(tr("How far the rows of the path are apart, in percent of the width of the bit. With 40 % each row overlaps the one before by 60 %."));
    form.addRow(tr("Stepover"), m_rows);
    connect(m_rows, &QSpinBox::valueChanged, this, [this](int percent) {
        m_stepover = percent;
        emit edited();
    });
    m_layers->setObjectName(u"cutLayers"_s);
    m_layers->setAccessibleName(tr("Passes"));
    m_layers->setRange(0, MOST_LAYERS);
    m_layers->setSpecialValueText(tr("as the bit needs"));
    m_layers->setKeyboardTracking(false);
    m_layers->setToolTip(tr("In how many layers of the same depth the top is taken off."));
    form.addRow(tr("Passes"), m_layers);
    connect(m_layers, &QSpinBox::valueChanged, this, [this](int count) {
        m_layersTyped = count > 0 ? std::optional(count) : std::nullopt;
        emit edited();
    });
    m_below->setObjectName(u"cutBelow"_s);
    m_below->setAccessibleName(tr("Below the blank"));
    m_below->explain(tr("How far the bit goes on below the blank where a hole goes through, so that it comes out clean. Put a board under the work that may be drilled into."));
    form.addRow(tr("Below the blank"), m_below);
    connect(m_below, &LengthField::lengthChanged, this, [this](double length) {
        m_belowTyped = length;
        emit edited();
    });
    m_wrongDrill->setAccessibleName(tr("Size of the drill"));
    showsWordsFrom(*m_wrongDrill, WordsFrom::core);
    form.addRow(m_wrongDrill);
    m_isAccepted->setObjectName(u"cutAccept"_s);
    m_isAccepted->setToolTip(tr("The hole becomes as wide as the drill and not as it is drawn. Tick it only when that does not matter."));
    form.addRow(m_isAccepted);
    connect(m_isAccepted, &QCheckBox::toggled, this, [this](bool isOn) {
        m_accepted = isOn ? std::optional(m_difference) : std::nullopt;
        emit edited();
    });
    for (QWidget *field : {static_cast<QWidget *>(m_rows), static_cast<QWidget *>(m_layers), static_cast<QWidget *>(m_below), static_cast<QWidget *>(m_isAccepted)})
        showsTipOnFocus(*field);
    m_hasTabs->setObjectName(u"cutTabs"_s);
    m_hasTabs->setToolTip(tr("Small bridges that hold the part in the blank until you cut them by hand. Without them the part comes loose at the end."));
    m_tabRow = rowOf(m_hasTabs);
    nameScreenPart(*m_tabRow, "SCR-CAM-02.E7"_L1, tr("Tabs"));
    form.addRow(m_tabRow);
    m_count->setObjectName(u"cutTabCount"_s);
    m_count->setAccessibleName(tr("Number of tabs"));
    m_count->setRange(1, 1000);
    m_count->setKeyboardTracking(false);
    form.addRow(tr("Number of tabs"), m_count);
    for (const auto &[field, name, label, tip] : {std::tuple{m_width, u"cutTabWidth"_s, tr("Tab width"), tr("How long each bridge is along the outline.")},
                                                  std::tuple{m_height, u"cutTabHeight"_s, tr("Tab height"), tr("How much material stays above the bottom of the blank.")}}) {
        field->setObjectName(name);
        field->setAccessibleName(label);
        field->explain(tip);
        showsTipOnFocus(*field);
        form.addRow(label, field);
        connect(field, &LengthField::lengthChanged, this, &CutShape::typeTabs);
    }
    connect(m_hasTabs, &QCheckBox::toggled, this, &CutShape::typeTabs);
    connect(m_count, &QSpinBox::valueChanged, this, &CutShape::typeTabs);
}

void CutShape::addPath(QFormLayout &form) {
    m_path->setAccessibleName(tr("Toolpath"));
    form.addRow(m_path);
    showsWordsFrom(*m_reach, WordsFrom::core);
    nameScreenPart(*m_reach, "SCR-CAM-02.E8"_L1, tr("Cannot reach"));
    form.addRow(m_reach);
    m_smaller->setObjectName(u"cutSmaller"_s);
    m_smaller->setText(tr("Use a smaller bit"));
    m_smaller->setToolTip(tr("Looks for a bit that gets into the places marked in the view."));
    form.addRow(m_smaller);
    connect(m_smaller, &QPushButton::clicked, this, [this] { emit smallerWanted(m_narrowest, m_corner); });
}

void CutShape::typeTabs() {
    m_tabs = {{u"count"_s, m_hasTabs->isChecked() ? m_count->value() : 0}, {u"width"_s, m_width->length()}, {u"height"_s, m_height->length()}};
    showTabs(m_tabs);
    emit edited();
}

void CutShape::showTabs(const QJsonObject &tabs) {
    const bool isContour = m_type == "contour"_L1 && !tabs.isEmpty();
    const int count = tabs["count"_L1].toInt();
    const QSignalBlocker quiet(m_hasTabs), quietToo(m_count);
    m_hasTabs->setChecked(count > 0);
    if (count > 0)
        m_count->setValue(count);
    m_width->setLength(tabs["width"_L1].toDouble());
    m_height->setLength(tabs["height"_L1].toDouble());
    m_form->setRowVisible(m_tabRow, isContour);
    for (QWidget *field : {static_cast<QWidget *>(m_count), static_cast<QWidget *>(m_width), static_cast<QWidget *>(m_height)})
        m_form->setRowVisible(field, isContour && count > 0);
}

void CutShape::start(const CamOperation *operation) {
    m_side.reset();
    for (auto *typed : {&m_stepover, &m_belowTyped, &m_accepted})
        typed->reset();
    m_layersTyped.reset();
    m_tabs = {};
    if (operation) {
        const auto &settings = operation->settings;
        if (settings["side"_L1].isString())
            m_side = settings["side"_L1].toString();
        for (const auto &[typed, key] : {std::pair{&m_stepover, "stepover"_L1}, {&m_belowTyped, "below"_L1}, {&m_accepted, "acceptedDifference"_L1}})
            if (settings[key].isDouble())
                *typed = settings[key].toDouble();
        if (settings["passes"_L1].isDouble())
            m_layersTyped = settings["passes"_L1].toInt();
        m_tabs = settings["tabs"_L1].toObject();
    }
    const QSignalBlocker quiet(m_rows), quietToo(m_layers);
    m_rows->setValue(qRound(m_stepover.value_or(USUAL_ROWS)));
    m_layers->setValue(m_layersTyped.value_or(0));
    m_below->setLength(m_belowTyped.value_or(USUAL_BELOW));
    setGeometry(operation ? operation->geometry : QJsonArray());
    m_isNew = false;
}

void CutShape::setGeometry(const QJsonArray &geometry) {
    m_geometry = geometry;
    m_isNew = true;
    showShape();
}

bool CutShape::isRefused() const { return m_difference > 0 && !m_isAccepted->isChecked(); }

bool CutShape::isShapeMissing() const { return hasToolpath(m_type) && m_type != "face"_L1 && m_geometry.isEmpty(); }

void CutShape::showShape() {
    const bool isMissing = isShapeMissing();
    m_shape->setText(isMissing              ? tr("Nothing to cut is chosen yet. Click it in the view, then Use selection.")
                     : m_geometry.isEmpty() ? tr("Cuts the whole top of the part.")
                                            : tr("Cuts %n shape(s) of the model.", nullptr, int(m_geometry.size())));
    colourWords(*m_shape, isMissing ? checkColour(m_shape->palette()) : m_shape->palette().text().color());
}

void CutShape::refuse(const QString &why) {
    m_shape->setText(why);
    colourWords(*m_shape, wrongColour(m_shape->palette()));
}

QJsonArray CutShape::geometry() const { return hasToolpath(m_type) ? m_geometry : QJsonArray(); }

QJsonArray CutShape::newGeometry() const { return m_isNew ? geometry() : QJsonArray(); }

QJsonObject CutShape::settings() const {
    QJsonObject settings;
    if (m_type == "contour"_L1 && m_side)
        settings.insert(u"side"_s, *m_side);
    if (m_type == "contour"_L1 && !m_tabs.isEmpty())
        settings.insert(u"tabs"_s, m_tabs);
    if (hasRows(m_type) && m_stepover)
        settings.insert(u"stepover"_s, *m_stepover);
    if (m_type == "face"_L1 && m_layersTyped)
        settings.insert(u"passes"_s, *m_layersTyped);
    if (goesThrough(m_type) && m_belowTyped)
        settings.insert(u"below"_s, *m_belowTyped);
    if (goesThrough(m_type) && m_accepted)
        settings.insert(u"acceptedDifference"_s, *m_accepted);
    return settings;
}

void CutShape::showType(const QString &type) {
    m_type = type;
    m_form->setRowVisible(m_shape, hasToolpath(type));
    m_form->setRowVisible(m_use, hasToolpath(type));
    m_form->setRowVisible(m_sides, type == "contour"_L1);
    m_form->setRowVisible(m_rows, hasRows(type));
    m_form->setRowVisible(m_layers, type == "face"_L1);
    m_form->setRowVisible(m_below, goesThrough(type));
    if (const auto *kind = cutKind(type); kind && !kind->pick.isEmpty())
        m_use->setToolTip(tr("Takes the faces that are selected in the view: %1.").arg(kind->pick));
    showShape();
    showDifference({});
    showMeasured({});
}

// trace: SCR-CAM-02.E2, SCR-CAM-02.E7
void CutShape::showMeasured(const QJsonObject &measured) {
    const auto side = m_side.value_or(measured["side"_L1].toString(u"outside"_s));
    m_sides->setCurrentIndex(std::max(0, m_sides->findData(side)));
    showTabs(m_tabs.isEmpty() ? measured["tabs"_L1].toObject() : m_tabs);
}

// trace: R-CAM-013.C7, R-CAM-013.C8
void CutShape::showDifference(const QJsonObject &difference) {
    m_difference = std::abs(difference["value"_L1].toDouble());
    const QSignalBlocker quiet(m_isAccepted);
    m_isAccepted->setChecked(m_accepted && *m_accepted >= m_difference);
    m_wrongDrill->setText(difference["text"_L1].toString());
    colourWords(*m_wrongDrill, checkColour(m_wrongDrill->palette()));
    for (QWidget *row : {static_cast<QWidget *>(m_wrongDrill), static_cast<QWidget *>(m_isAccepted)})
        m_form->setRowVisible(row, m_difference > 0);
}

// trace: SCR-CAM-02.S1, SCR-CAM-02.E8
void CutShape::showPath(const CamOperation *operation) {
    const bool isKnown = hasToolpath(m_type);
    QStringList words;
    if (!operation)
        words << tr("The toolpath is drawn as soon as the cut is added.");
    else if (operation->state == OperationState::Calculating)
        words << tr("The toolpath is being worked out.");
    else if (operation->state == OperationState::Ready)
        words << pathLine(*operation) << operation->warnings;
    m_path->setText(words.join(u' '));
    colourWords(*m_path, operation && !operation->warnings.isEmpty() ? checkColour(m_path->palette()) : m_path->palette().text().color());
    m_form->setRowVisible(m_path, isKnown && !words.isEmpty());
    const auto reach = operation ? operation->cannotReach : QString();
    m_narrowest = operation ? operation->narrowestPlace : 0;
    m_corner = operation ? operation->tightestCorner : 0;
    m_reach->setText(reach);
    colourWords(*m_reach, checkColour(m_reach->palette()));
    m_form->setRowVisible(m_reach, isKnown && !reach.isEmpty());
    m_form->setRowVisible(m_smaller, isKnown && !reach.isEmpty() && (m_narrowest > 0 || m_corner > 0));
}
