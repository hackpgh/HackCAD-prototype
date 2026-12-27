#include "drawers_panel.h"

#include "drawer_section.h"
#include "interface_scale.h"
#include "project.h"
#include "stock_facts.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int MOST = 12;           ///< R-WOOD-009 C3.
constexpr double OVERLAY = 9.525;  ///< How far a front covers the sides, in mm (C4); features/cabinet.h has the same.
constexpr double INSET = 3.175;    ///< How far it stays off them.
constexpr auto KEY = "choice";     ///< What a picture stands for in the command.

/** Whether two slides are the same size of the same part. */
bool areSame(const QJsonObject &one, const QJsonObject &other) { return one["id"_L1] == other["id"_L1] && one["size"_L1] == other["size"_L1]; }

QString chosenOf(const QButtonGroup &group) { return group.checkedButton() ? group.checkedButton()->property(KEY).toString() : QString(); }

void choose(const QButtonGroup &group, const QString &key) {
    for (auto *button : group.buttons())
        if (button->property(KEY).toString() == key)
            button->setChecked(true);
}

} // namespace

DrawersPanel::DrawersPanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_count(new QSpinBox), m_heights(new QButtonGroup(this)), m_fronts(new QButtonGroup(this)), m_slides(new QComboBox),
      m_section(new DrawerSection), m_cabinet(new WrappedLabel), m_outcome(new WrappedLabel), m_problem(new QLabel), m_shorter(new QPushButton) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    auto *rows = formOf(*fields);
    m_cabinet->setObjectName(u"drawersCabinet"_s);
    rows->addRow(m_cabinet);

    auto *numbers = new QWidget; // E4
    auto *form = formOf(*numbers);
    m_count->setRange(1, MOST);
    m_count->setAccessibleName(tr("Number of drawers"));
    m_count->setToolTip(tr("1 to 12 drawers, one above the other"));
    m_count->installEventFilter(this);
    connect(m_count, &QSpinBox::valueChanged, this, &DrawersPanel::edited);
    form->addRow(tr("Drawers"), m_count);
    form->addRow(headingOf(tr("Heights")));
    form->addRow(pictures(*m_heights, tr("Heights"), {{u"even"_s, tr("Even")}, {u"graduated"_s, tr("Graduated")}}));
    m_heights->buttons().at(0)->setToolTip(tr("All fronts have the same height"));
    m_heights->buttons().at(1)->setToolTip(tr("Graduated: the smallest on top, each lower one a step higher"));
    rows->addRow(numbers);
    m_parts.append({numbers, "DLG-WOOD-01.E4"_L1});

    m_slides->setAccessibleName(tr("Slides"));
    m_slides->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // a long name ends in "…"
    m_slides->setMinimumContentsLength(8);
    showsWordsFrom(*m_slides, WordsFrom::data);
    connect(m_slides, &QComboBox::activated, this, &DrawersPanel::edited);
    addPart(m_parts, *rows, tr("Slides"), m_slides, m_slides, "DLG-WOOD-01.E5"_L1);

    auto *fronts = new QWidget; // E6
    auto *kinds = formOf(*fronts);
    kinds->addRow(headingOf(tr("Fronts")));
    kinds->addRow(pictures(*m_fronts, tr("Fronts"), {{u"overlay"_s, tr("Overlay")}, {u"inset"_s, tr("Inset")}}));
    auto *boxes = new QLabel(tr("1/2 in, rabbet joints"));
    boxes->setToolTip(tr("The boxes are 1/2 in plywood with rabbet joints and a 1/4 in bottom in a groove. Each part can get another sheet afterwards"));
    kinds->addRow(tr("Boxes"), boxes);
    rows->addRow(fronts);
    m_parts.append({fronts, "DLG-WOOD-01.E6"_L1});

    rows->addRow(m_section);
    m_parts.append({m_section, "DLG-WOOD-01.E7"_L1});
    m_outcome->setObjectName(u"drawersOutcome"_s);
    showsWordsFrom(*m_outcome, WordsFrom::data);
    rows->addRow(m_outcome);
    addScrolled(*layout, fields);
    m_foot = addFoot(*layout); // so that a refusal is seen however far the fields are scrolled
    m_problem->setObjectName(u"drawersProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_foot->addRow(m_problem);
    m_shorter->setObjectName(u"drawersShorter"_s);
    connect(m_shorter, &QPushButton::clicked, this, [this] { // S3
        fillSlides(m_shorterSlides);
        emit edited();
    });
    m_foot->addRow(m_shorter);
    const auto buttons = addOkCancel(*layout, "drawers"_L1);
    attachStatus(*this, *m_foot, *m_problem, nullptr, *buttons.ok);
    connect(buttons.ok, &QPushButton::clicked, this, &DrawersPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &DrawersPanel::cancelled);
    reset();
    nameParts(false);
}

QWidget *DrawersPanel::pictures(QButtonGroup &group, const QString &name, const QList<std::pair<QString, QString>> &choices) {
    auto *row = new QWidget;
    row->setAccessibleName(name);
    auto *line = new QHBoxLayout(row);
    line->setContentsMargins(0, 0, 0, 0);
    for (const auto &[key, words] : choices) {
        auto *button = pictureChoice(words, u"drawer-"_s + key, {96, 64});
        button->setProperty(KEY, key);
        button->installEventFilter(this);
        group.addButton(button);
        line->addWidget(button);
        connect(button, &QToolButton::clicked, this, [this] {
            showSection();
            emit edited();
        });
    }
    return row;
}

void DrawersPanel::reset() {
    m_isThere = false;
    m_own = {};
    const QSignalBlocker quiet(m_count);
    m_count->setValue(3);
    choose(*m_heights, u"even"_s);
    choose(*m_fronts, u"overlay"_s);
    fillSlides({});
    showCabinet({});
    showPreview({});
}

void DrawersPanel::load(const QJsonObject &settings) {
    m_isThere = true;
    const QSignalBlocker quiet(m_count);
    m_count->setValue(settings["count"_L1].toInt(1));
    choose(*m_heights, settings["heights"_L1].toString());
    choose(*m_fronts, settings["fronts"_L1].toString());
    m_own = settings["slides"_L1].toObject();
    fillSlides(m_own);
    showPreview({});
}

void DrawersPanel::showCabinet(const QString &name) { m_cabinet->showText(name.isEmpty() ? tr("Click the cabinet that gets the drawers") : tr("In %1").arg(name)); }

void DrawersPanel::offerSlides(const QList<QJsonObject> &slides, const QStringList &parts) {
    m_offered = slides;
    m_offeredParts = parts;
    fillSlides(m_slides->currentData().toJsonObject());
}

/** The slides of the library, with those the drawers already have in place of the same size, as a project keeps its own copy. */
void DrawersPanel::fillSlides(const QJsonObject &chosen) {
    m_slides->clear();
    if (!m_isThere)
        m_slides->addItem(tr("Longest that fits"), QJsonObject());
    const bool isOne = std::ranges::all_of(m_offeredParts, [&](const auto &name) { return name == m_offeredParts.first(); });
    const auto add = [&](const QJsonObject &slide, const QString &part) {
        const auto size = tr("%1, %2 gap").arg(slide["name"_L1].toString(), lengthWords(m_project, slide["gap"_L1].toDouble()));
        m_slides->addItem(isOne || part.isEmpty() ? size : u"%1 · %2"_s.arg(size, part), slide);
        m_slides->setItemData(m_slides->count() - 1, part.isEmpty() ? size : u"%1, %2"_s.arg(part, size), Qt::ToolTipRole);
    };
    for (qsizetype i = 0; i < m_offered.size(); ++i)
        add(areSame(m_offered[i], m_own) ? m_own : m_offered[i], m_offeredParts.value(i));
    const auto isOffered = [&](const QJsonObject &slide) { return std::ranges::any_of(m_offered, [&](const auto &one) { return areSame(one, slide); }); };
    if (!m_own.isEmpty() && !isOffered(m_own))
        add(m_own, {});
    if (!chosen.isEmpty() && !isOffered(chosen) && !areSame(chosen, m_own))
        add(chosen, {});
    for (int i = 0; i < m_slides->count(); ++i)
        if (const auto here = m_slides->itemData(i).toJsonObject(); !chosen.isEmpty() ? areSame(here, chosen) : here.isEmpty())
            m_slides->setCurrentIndex(i);
}

void DrawersPanel::showPreview(const QJsonObject &preview) {
    refuse(preview["problem"_L1].toString());
    m_shorterSlides = preview["shorter"_L1].toObject();
    m_shorter->setText(tr("Use %1 slides").arg(m_shorterSlides.value("name"_L1).toString()));
    m_foot->setRowVisible(m_shorter, !m_shorterSlides.isEmpty());
    if (!m_isThere && m_slides->count() > 0) {
        const auto slide = m_slides->currentIndex() == 0 ? preview["slide"_L1].toString() : QString();
        m_slides->setItemText(0, slide.isEmpty() ? tr("Longest that fits") : tr("Longest that fits: %1").arg(slide));
    }
    m_gap = preview["gap"_L1]["text"_L1].toString();
    QStringList heights;
    for (const auto &one : preview["fronts"_L1].toArray())
        heights << one["text"_L1].toString();
    const bool isSame = std::ranges::all_of(heights, [&](const auto &one) { return one == heights.first(); });
    m_outcome->showText(heights.isEmpty() ? QString() : isSame ? tr("Fronts %1 high").arg(heights.first()) : tr("Fronts from the top: %1").arg(heights.join(u", "_s)));
    showSection();
}

/** Shows the fronts under the pointer, else the chosen ones. */
void DrawersPanel::showSection() {
    const bool overlay = (m_pointed.isEmpty() ? chosenOf(*m_fronts) : m_pointed) != "inset"_L1;
    const auto slide = m_slides->currentData().toJsonObject();
    const auto gap = !slide.isEmpty() ? lengthWords(m_project, slide["gap"_L1].toDouble()) : m_gap.isEmpty() ? lengthWords(m_project, 12.7) : m_gap;
    m_section->show(overlay, tr("%1 slide gap").arg(gap),
                    overlay ? tr("%1 overlay").arg(lengthWords(m_project, OVERLAY)) : tr("%1 inside the sides").arg(lengthWords(m_project, INSET)));
}

QJsonArray DrawersPanel::choices() const {
    QJsonArray all;
    for (const auto &one : m_offered)
        all.append(one);
    return all;
}

QJsonObject DrawersPanel::arguments() const {
    QJsonObject args{{u"count"_s, m_count->value()}, {u"heights"_s, chosenOf(*m_heights)}, {u"fronts"_s, chosenOf(*m_fronts)}};
    if (const auto slide = m_slides->currentData().toJsonObject(); !slide.isEmpty())
        args.insert(u"slides"_s, slide);
    return args;
}

void DrawersPanel::enter() {
    m_count->setFocus(Qt::TabFocusReason);
    m_count->selectAll();
}

void DrawersPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

bool DrawersPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    if (const auto type = event->type(); type == QEvent::Enter || type == QEvent::FocusIn || type == QEvent::Leave || type == QEvent::FocusOut)
        if (auto *button = qobject_cast<QToolButton *>(watched); button && m_fronts->buttons().contains(button)) {
            m_pointed = type == QEvent::Enter || type == QEvent::FocusIn ? button->property(KEY).toString() : QString();
            showSection();
        }
    return ToolPanel::eventFilter(watched, event);
}
